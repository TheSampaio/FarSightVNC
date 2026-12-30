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

#ifndef _PRIVACY_CAPABILITY_H_
#define _PRIVACY_CAPABILITY_H_

#include "log-writer/LogWriter.h"
#include "network/RfbOutputGate.h"
#include "thread/LocalMutex.h"

#include "CapabilitiesManager.h"
#include "ServerMessageListener.h"

#include <vector>

// What the server says about privacy mode. Called in the thread of the
// viewer core: a window must post the change to its own thread.
class PrivacyListener
{
public:
  // on: the monitors of the remote machine are black for this session.
  // reason is one of PrivacyDefs::PRIVACY_* (or a value this viewer does not
  // know, shown as a refusal).
  virtual void onPrivacyChanged(bool on, unsigned char reason) = 0;

protected:
  ~PrivacyListener() {}
};

// Client side of the privacy mode of the FarSight server (wire format in
// rfb/MsgDefs.h, PrivacyDefs). Nothing is ever sent unless the server
// advertised both messages, so a TightVNC server sees exactly the traffic it
// saw before.
class PrivacyCapability : public ServerMessageListener
{
public:
  PrivacyCapability(Logger *logger = 0);
  virtual ~PrivacyCapability();

  // Must be called before RemoteViewerCore::start().
  void addCapabilities(CapabilitiesManager *capabilitiesManager);
  // Must be called from CoreEventsAdapter::onConnected(), before
  // updateSupport().
  void setOutput(RfbOutputGate *output);
  void updateSupport(const std::vector<UINT32> *enabledClientMsgCodes,
                     const std::vector<UINT32> *enabledServerMsgCodes);
  bool isSupported() const { return m_supported; }

  void setListener(PrivacyListener *listener);

  // Asks the server to blank (or show again) its monitors. While on, call it
  // again with true at least every PrivacyDefs::PRIVACY_RENEW_MS. The answer
  // arrives through PrivacyListener::onPrivacyChanged().
  void requestPrivacy(bool on);

  // Overrides ServerMessageListener::onServerMessage().
  virtual void onServerMessage(UINT32 code, DataInputStream *input);

private:
  LogWriter m_logWriter;

  RfbOutputGate *m_output;
  bool m_supported;
  LocalMutex m_listenerMutex;
  PrivacyListener *m_listener;
};

#endif // _PRIVACY_CAPABILITY_H_
