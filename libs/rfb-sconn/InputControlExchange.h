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

#ifndef __INPUTCONTROLEXCHANGE_H__
#define __INPUTCONTROLEXCHANGE_H__

#include "InputControlSession.h"
#include "RfbCodeRegistrator.h"
#include "RfbDispatcherListener.h"
#include "desktop/Desktop.h"
#include "log-writer/LogWriter.h"
#include "network/RfbOutputGate.h"
#include "thread/LocalMutex.h"
#include "thread/Thread.h"
#include "util/StringStorage.h"
#include "win-system/WindowsEvent.h"

#include <functional>

// Per-client handler of the input control messages (wire format next to the
// codes in rfb/MsgDefs.h, InputControlDefs; decisions in
// InputControlSession). Advertised only to a session that is not view-only.
// A thread of its own follows the local activity and the lease of the lock;
// the destructor releases the lock the session still holds, so the physical
// input of this machine is never left locked by a session that went away.
class InputControlExchange : public RfbDispatcherListener,
                             private InputControlPort,
                             private Thread
{
public:
  // isViewOnly tells whether the session is view-only now (it may change
  // during the session); peer names the client in the log.
  InputControlExchange(RfbCodeRegistrator *codeRegtor, Desktop *desktop,
                       RfbOutputGate *output, bool enabled,
                       std::function<bool()> isViewOnly,
                       const StringStorage *peer, LogWriter *log);
  virtual ~InputControlExchange();

protected:
  // RfbDispatcherListener.
  virtual void onRequest(UINT32 reqCode, RfbInputGate *input);

private:
  // Thread.
  virtual void execute();
  virtual void onTerminate();

  // InputControlPort.
  virtual bool isRemoteInputBlockedByLocalUser();
  virtual void setLocalInputLock(bool acquire);
  virtual void sendLocalActivityState(bool blocked);
  virtual void sendInputLockState(bool locked, unsigned char reason);

  void logLockOutcome(InputControlSession::LockOutcome outcome);

  static const unsigned int TICK_MS = 500;

  Desktop *m_desktop;
  RfbOutputGate *m_output;
  bool m_enabled;
  std::function<bool()> m_isViewOnly;
  StringStorage m_peer;
  LogWriter *m_log;

  LocalMutex m_sessionMutex;
  InputControlSession m_session;
  WindowsEvent m_tickEvent;
};

#endif // __INPUTCONTROLEXCHANGE_H__
