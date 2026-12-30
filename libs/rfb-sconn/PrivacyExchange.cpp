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
// Added for FarSightVNC on 2026-12-30: privacy mode of a viewer session.
//

#include "PrivacyExchange.h"

#include "network/RfbInputGate.h"
#include "rfb/VendorDefs.h"
#include "thread/AutoLock.h"
#include "util/DateTime.h"
#include "util/Exception.h"

PrivacyExchange::PrivacyExchange(RfbCodeRegistrator *codeRegtor, Desktop *desktop,
                                 RfbOutputGate *output, bool enabled,
                                 std::function<bool()> isViewOnly, const StringStorage *peer,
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
    m_log->info(_T("Privacy mode is not offered to a view-only session"));
    return;
  }
  codeRegtor->addClToSrvCap(ClientMsgDefs::PRIVACY_REQUEST, VendorDefs::FARSIGHT,
                            PrivacyDefs::PRIVACY_REQUEST_SIG);
  codeRegtor->addSrvToClCap(ServerMsgDefs::PRIVACY_STATE, VendorDefs::FARSIGHT,
                            PrivacyDefs::PRIVACY_STATE_SIG);
  codeRegtor->regCode(ClientMsgDefs::PRIVACY_REQUEST, this);
  resume();
  m_log->message(_T("Privacy mode handler created"));
}

PrivacyExchange::~PrivacyExchange()
{
  if (m_enabled) {
    terminate();
    wait();
  }
  AutoLock al(&m_sessionMutex);
  if (m_session.close()) {
    m_log->message(_T("Privacy mode of %s ended: the session ended"), m_peer.getString());
  }
}

void PrivacyExchange::onRequest(UINT32 reqCode, RfbInputGate *input)
{
  if (reqCode != ClientMsgDefs::PRIVACY_REQUEST) {
    StringStorage errMess;
    errMess.format(_T("Unknown %d protocol code received by the privacy mode handler"),
                   (int)reqCode);
    throw Exception(errMess.getString());
  }
  // The body is read first and in full, also for a refused request.
  bool on = input->readUInt8() != 0;
  AutoLock al(&m_sessionMutex);
  logOutcome(m_session.request(on, m_isViewOnly(), DateTime::now().getTime()));
}

void PrivacyExchange::logOutcome(PrivacySession::Outcome outcome)
{
  switch (outcome) {
  case PrivacySession::PRIVACY_TAKEN:
    m_log->message(_T("Privacy mode: %s blanked the screen and locked the local input"),
                   m_peer.getString());
    break;
  case PrivacySession::PRIVACY_RELEASED:
    m_log->message(_T("Privacy mode: %s showed the screen again"), m_peer.getString());
    break;
  case PrivacySession::PRIVACY_VIEW_ONLY:
    m_log->message(_T("Privacy mode refused: %s is a view-only session"), m_peer.getString());
    break;
  case PrivacySession::PRIVACY_REFUSED:
    m_log->message(_T("Privacy mode refused for %s (reason %d)"), m_peer.getString(),
                   (int)m_session.lastRefusal());
    break;
  case PrivacySession::PRIVACY_EXPIRED:
    m_log->message(_T("Privacy mode of %s ended: not renewed or view-only"), m_peer.getString());
    break;
  default:
    break;
  }
}

void PrivacyExchange::execute()
{
  while (!isTerminating()) {
    m_tickEvent.waitForEvent(TICK_MS);
    if (isTerminating()) {
      break;
    }
    try {
      AutoLock al(&m_sessionMutex);
      logOutcome(m_session.tick(m_isViewOnly(), DateTime::now().getTime()));
    } catch (Exception &e) {
      m_log->error(_T("Privacy mode tick failed: %s"), e.getMessage());
    }
  }
}

void PrivacyExchange::onTerminate()
{
  m_tickEvent.notify();
}

unsigned char PrivacyExchange::setPrivacyMode(bool acquire)
{
  return m_desktop->setPrivacyMode(acquire);
}

void PrivacyExchange::setLocalInputLock(bool acquire)
{
  m_desktop->setLocalInputLock(acquire);
}

void PrivacyExchange::sendPrivacyState(bool on, unsigned char reason)
{
  try {
    AutoLock al(m_output);
    m_output->writeUInt32(ServerMsgDefs::PRIVACY_STATE);
    m_output->writeUInt8(on ? 1 : 0);
    m_output->writeUInt8(reason);
    m_output->flush();
  } catch (Exception &e) {
    m_log->error(_T("Could not send the privacy mode state: %s"), e.getMessage());
  }
}
