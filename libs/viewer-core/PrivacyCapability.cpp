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
// Added for FarSightVNC on 2026-12-30: privacy mode with a FarSight server.
//

#include "PrivacyCapability.h"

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

PrivacyCapability::PrivacyCapability(Logger *logger)
: m_logWriter(logger),
  m_output(0),
  m_supported(false),
  m_listener(0)
{
}

PrivacyCapability::~PrivacyCapability()
{
}

void PrivacyCapability::addCapabilities(CapabilitiesManager *capabilities)
{
  capabilities->addClientMsgCapability(ClientMsgDefs::PRIVACY_REQUEST, VendorDefs::FARSIGHT,
                                       PrivacyDefs::PRIVACY_REQUEST_SIG,
                                       _T("Privacy mode request"));
  capabilities->addServerMsgCapability(this, ServerMsgDefs::PRIVACY_STATE, VendorDefs::FARSIGHT,
                                       PrivacyDefs::PRIVACY_STATE_SIG,
                                       _T("Privacy mode state"));
}

void PrivacyCapability::setOutput(RfbOutputGate *output)
{
  m_output = output;
}

void PrivacyCapability::updateSupport(const std::vector<UINT32> *enabledClientMsgCodes,
                                      const std::vector<UINT32> *enabledServerMsgCodes)
{
  m_supported = contains(enabledClientMsgCodes, ClientMsgDefs::PRIVACY_REQUEST) &&
                contains(enabledServerMsgCodes, ServerMsgDefs::PRIVACY_STATE);
  m_logWriter.info(_T("Privacy mode is %s by the server"),
                   m_supported ? _T("supported") : _T("not supported"));
}

void PrivacyCapability::setListener(PrivacyListener *listener)
{
  AutoLock al(&m_listenerMutex);
  m_listener = listener;
}

void PrivacyCapability::requestPrivacy(bool on)
{
  if (!m_supported || m_output == 0) {
    return;
  }
  AutoLock al(m_output);
  m_output->writeUInt32(ClientMsgDefs::PRIVACY_REQUEST);
  m_output->writeUInt8(on ? 1 : 0);
  m_output->flush();
}

void PrivacyCapability::onServerMessage(UINT32 code, DataInputStream *input)
{
  if (code != ServerMsgDefs::PRIVACY_STATE) {
    return;
  }
  // The body is read in full before anything else, so the stream stays in
  // step even without a listener.
  bool on = input->readUInt8() != 0;
  unsigned char reason = input->readUInt8();
  AutoLock al(&m_listenerMutex);
  if (m_listener != 0) {
    m_listener->onPrivacyChanged(on, reason);
  }
}
