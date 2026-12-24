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

#ifndef _INPUT_CONTROL_CAPABILITY_H_
#define _INPUT_CONTROL_CAPABILITY_H_

#include "log-writer/LogWriter.h"
#include "network/RfbOutputGate.h"
#include "thread/LocalMutex.h"

#include "CapabilitiesManager.h"
#include "ServerMessageListener.h"

#include <vector>

// What the server says about the input of the session. Called in the thread
// of the viewer core: a window must post the change to its own thread.
class InputControlListener
{
public:
  // blocked: the user of the remote machine is using it and the input of
  // this viewer is ignored (local input priority); false when it passes
  // again.
  virtual void onLocalActivityChanged(bool blocked) = 0;
  // locked: the physical keyboard and mouse of the remote machine are locked
  // for this session. reason is one of InputControlDefs::LOCK_*.
  virtual void onInputLockChanged(bool locked, unsigned char reason) = 0;

protected:
  ~InputControlListener() {}
};

// Client side of the input control extension of the FarSight server (wire
// format in rfb/MsgDefs.h, InputControlDefs): the capabilities, the two
// client messages and the two server messages.
//
// Nothing is ever sent unless the server advertised the capability, so a
// TightVNC server sees exactly the traffic it saw before, and the server
// sends nothing before this viewer asked.
class InputControlCapability : public ServerMessageListener
{
public:
  InputControlCapability(Logger *logger = 0);
  virtual ~InputControlCapability();

  // Must be called before RemoteViewerCore::start().
  void addCapabilities(CapabilitiesManager *capabilitiesManager);

  // Must be called from CoreEventsAdapter::onConnected(), before
  // updateSupport().
  void setOutput(RfbOutputGate *output);

  // Takes the negotiated capabilities in both directions and, when the
  // server offers the local activity reports, asks for them.
  void updateSupport(const std::vector<UINT32> *enabledClientMsgCodes,
                     const std::vector<UINT32> *enabledServerMsgCodes);
  bool isLocalActivitySupported() const { return m_localActivitySupported; }
  bool isInputLockSupported() const { return m_inputLockSupported; }

  void setListener(InputControlListener *listener);

  // Asks the server to lock (or release) the physical input of the remote
  // machine. While locked, call it again with true at least every
  // InputControlDefs::INPUT_LOCK_RENEW_MS. The answer arrives through
  // InputControlListener::onInputLockChanged().
  void requestInputLock(bool lock);

  // Overrides ServerMessageListener::onServerMessage().
  virtual void onServerMessage(UINT32 code, DataInputStream *input);

private:
  LogWriter m_logWriter;

  RfbOutputGate *m_output;
  bool m_localActivitySupported;
  bool m_inputLockSupported;
  LocalMutex m_listenerMutex;
  InputControlListener *m_listener;
};

#endif // _INPUT_CONTROL_CAPABILITY_H_
