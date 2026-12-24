// Copyright (C) 2026 FarSightVNC contributors.
//
// This file is part of FarSightVNC, a modified version of TightVNC.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//
// Added for FarSightVNC on 2026-12-24: input control (local activity notice
// and "Block user input").
//

#include "InputControlExchange.h"

#include "network/RfbInputGate.h"
#include "rfb/VendorDefs.h"
#include "thread/AutoLock.h"
#include "util/DateTime.h"
#include "util/Exception.h"

InputControlExchange::InputControlExchange(RfbCodeRegistrator *codeRegtor,
                                           Desktop *desktop,
                                           RfbOutputGate *output,
                                           bool enabled,
                                           std::function<bool()> isViewOnly,
                                           const StringStorage *peer,
                                           LogWriter *log)
: m_desktop(desktop),
  m_output(output),
  m_enabled(enabled),
  m_isViewOnly(isViewOnly),
  m_peer(*peer),
  m_log(log),
  m_session(this)
{
  if (!m_enabled) {
    m_log->info(_T("Input control is not offered to a view-only session"));
    return;
  }

  codeRegtor->addClToSrvCap(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE,
                            VendorDefs::FARSIGHT,
                            InputControlDefs::LOCAL_ACTIVITY_ENABLE_SIG);
  codeRegtor->addSrvToClCap(ServerMsgDefs::LOCAL_ACTIVITY_STATE,
                            VendorDefs::FARSIGHT,
                            InputControlDefs::LOCAL_ACTIVITY_STATE_SIG);
  codeRegtor->addClToSrvCap(ClientMsgDefs::INPUT_LOCK_REQUEST,
                            VendorDefs::FARSIGHT,
                            InputControlDefs::INPUT_LOCK_REQUEST_SIG);
  codeRegtor->addSrvToClCap(ServerMsgDefs::INPUT_LOCK_STATE,
                            VendorDefs::FARSIGHT,
                            InputControlDefs::INPUT_LOCK_STATE_SIG);

  codeRegtor->regCode(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE, this);
  codeRegtor->regCode(ClientMsgDefs::INPUT_LOCK_REQUEST, this);

  resume();
  m_log->message(_T("Input control handler created"));
}

InputControlExchange::~InputControlExchange()
{
  if (m_enabled) {
    terminate();
    wait();
  }
  AutoLock al(&m_sessionMutex);
  if (m_session.close()) {
    m_log->message(_T("Block user input of %s released: the session ended"),
                   m_peer.getString());
  }
}

void InputControlExchange::onRequest(UINT32 reqCode, RfbInputGate *input)
{
  switch (reqCode) {
  case ClientMsgDefs::LOCAL_ACTIVITY_ENABLE: {
    AutoLock al(&m_sessionMutex);
    m_log->info(_T("Local activity reports enabled by %s"), m_peer.getString());
    m_session.enableLocalActivity();
    break;
  }
  case ClientMsgDefs::INPUT_LOCK_REQUEST: {
    // The body is read first and in full, also for a refused request.
    bool lock = input->readUInt8() != 0;
    AutoLock al(&m_sessionMutex);
    logLockOutcome(m_session.requestLock(lock, m_isViewOnly(), DateTime::now().getTime()));
    break;
  }
  default:
    StringStorage errMess;
    errMess.format(_T("Unknown %d protocol code received by the input")
                   _T(" control handler"), (int)reqCode);
    throw Exception(errMess.getString());
  }
}

void InputControlExchange::logLockOutcome(InputControlSession::LockOutcome outcome)
{
  switch (outcome) {
  case InputControlSession::LOCK_TAKEN:
    m_log->message(_T("Block user input: %s locked the local keyboard and mouse"),
                   m_peer.getString());
    break;
  case InputControlSession::LOCK_RELEASED:
    m_log->message(_T("Block user input: %s released the local keyboard and mouse"),
                   m_peer.getString());
    break;
  case InputControlSession::LOCK_REFUSED:
    m_log->message(_T("Block user input refused: %s is a view-only session"),
                   m_peer.getString());
    break;
  case InputControlSession::LOCK_EXPIRED:
    m_log->message(_T("Block user input of %s released: not renewed or view-only"),
                   m_peer.getString());
    break;
  default:
    break;
  }
}

void InputControlExchange::execute()
{
  while (!isTerminating()) {
    m_tickEvent.waitForEvent(TICK_MS);
    if (isTerminating()) {
      break;
    }
    try {
      AutoLock al(&m_sessionMutex);
      logLockOutcome(m_session.tick(m_isViewOnly(), DateTime::now().getTime()));
    } catch (Exception &e) {
      m_log->error(_T("Input control tick failed: %s"), e.getMessage());
    }
  }
}

void InputControlExchange::onTerminate()
{
  m_tickEvent.notify();
}

bool InputControlExchange::isRemoteInputBlockedByLocalUser()
{
  return m_desktop->isRemoteInputBlockedByLocalUser();
}

void InputControlExchange::setLocalInputLock(bool acquire)
{
  m_desktop->setLocalInputLock(acquire);
}

void InputControlExchange::sendLocalActivityState(bool blocked)
{
  try {
    AutoLock al(m_output);
    m_output->writeUInt32(ServerMsgDefs::LOCAL_ACTIVITY_STATE);
    m_output->writeUInt8(blocked ? 1 : 0);
    m_output->flush();
  } catch (Exception &e) {
    m_log->error(_T("Could not send the local activity state: %s"), e.getMessage());
  }
}

void InputControlExchange::sendInputLockState(bool locked, unsigned char reason)
{
  try {
    AutoLock al(m_output);
    m_output->writeUInt32(ServerMsgDefs::INPUT_LOCK_STATE);
    m_output->writeUInt8(locked ? 1 : 0);
    m_output->writeUInt8(reason);
    m_output->flush();
  } catch (Exception &e) {
    m_log->error(_T("Could not send the input lock state: %s"), e.getMessage());
  }
}
