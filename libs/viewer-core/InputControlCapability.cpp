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
// and "Block user input") with a FarSight server.
//

#include "InputControlCapability.h"

#include "rfb/MsgDefs.h"
#include "rfb/VendorDefs.h"
#include "thread/AutoLock.h"

namespace {

bool contains(const std::vector<UINT32> *codes, UINT32 code)
{
  for (size_t i = 0; i < codes->size(); i++) {
    if ((*codes)[i] == code) {
      return true;
    }
  }
  return false;
}

}

InputControlCapability::InputControlCapability(Logger *logger)
: m_logWriter(logger),
  m_output(0),
  m_localActivitySupported(false),
  m_inputLockSupported(false),
  m_listener(0)
{
}

InputControlCapability::~InputControlCapability()
{
}

void InputControlCapability::addCapabilities(CapabilitiesManager *capabilities)
{
  capabilities->addClientMsgCapability(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE,
                                       VendorDefs::FARSIGHT,
                                       InputControlDefs::LOCAL_ACTIVITY_ENABLE_SIG,
                                       _T("Local activity reports"));
  capabilities->addServerMsgCapability(this,
                                       ServerMsgDefs::LOCAL_ACTIVITY_STATE,
                                       VendorDefs::FARSIGHT,
                                       InputControlDefs::LOCAL_ACTIVITY_STATE_SIG,
                                       _T("Local activity state"));
  capabilities->addClientMsgCapability(ClientMsgDefs::INPUT_LOCK_REQUEST,
                                       VendorDefs::FARSIGHT,
                                       InputControlDefs::INPUT_LOCK_REQUEST_SIG,
                                       _T("Block user input request"));
  capabilities->addServerMsgCapability(this,
                                       ServerMsgDefs::INPUT_LOCK_STATE,
                                       VendorDefs::FARSIGHT,
                                       InputControlDefs::INPUT_LOCK_STATE_SIG,
                                       _T("Block user input state"));
}

void InputControlCapability::setOutput(RfbOutputGate *output)
{
  m_output = output;
}

void InputControlCapability::updateSupport(const std::vector<UINT32> *enabledClientMsgCodes,
                                           const std::vector<UINT32> *enabledServerMsgCodes)
{
  m_localActivitySupported =
    contains(enabledClientMsgCodes, ClientMsgDefs::LOCAL_ACTIVITY_ENABLE) &&
    contains(enabledServerMsgCodes, ServerMsgDefs::LOCAL_ACTIVITY_STATE);
  m_inputLockSupported =
    contains(enabledClientMsgCodes, ClientMsgDefs::INPUT_LOCK_REQUEST) &&
    contains(enabledServerMsgCodes, ServerMsgDefs::INPUT_LOCK_STATE);
  m_logWriter.info(_T("Local activity reports are %s, block user input is %s by the server"),
                   m_localActivitySupported ? _T("supported") : _T("not supported"),
                   m_inputLockSupported ? _T("supported") : _T("not supported"));

  if (m_localActivitySupported && m_output != 0) {
    AutoLock al(m_output);
    m_output->writeUInt32(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE);
    m_output->flush();
  }
}

void InputControlCapability::requestInputLock(bool lock)
{
  if (!m_inputLockSupported || m_output == 0) {
    return;
  }
  AutoLock al(m_output);
  m_output->writeUInt32(ClientMsgDefs::INPUT_LOCK_REQUEST);
  m_output->writeUInt8(lock ? 1 : 0);
  m_output->flush();
}

void InputControlCapability::setListener(InputControlListener *listener)
{
  AutoLock al(&m_listenerMutex);
  m_listener = listener;
}

void InputControlCapability::onServerMessage(UINT32 code, DataInputStream *input)
{
  bool localActivity = code == ServerMsgDefs::LOCAL_ACTIVITY_STATE;
  if (!localActivity && code != ServerMsgDefs::INPUT_LOCK_STATE) {
    return;
  }
  // The body is read in full before anything else, so the stream stays in
  // step even without a listener.
  bool on = input->readUInt8() != 0;
  unsigned char reason = 0;
  if (!localActivity) {
    reason = input->readUInt8();
  }

  // Unregistering waits until a callback has returned before destroying it.
  AutoLock al(&m_listenerMutex);
  if (m_listener == 0) {
    return;
  }
  if (localActivity) {
    m_listener->onLocalActivityChanged(on);
  } else {
    m_listener->onInputLockChanged(on, reason);
  }
}
