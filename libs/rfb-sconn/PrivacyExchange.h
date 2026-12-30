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

#ifndef __PRIVACYEXCHANGE_H__
#define __PRIVACYEXCHANGE_H__

#include "PrivacySession.h"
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

// Per-client handler of the privacy mode messages (wire format in
// rfb/MsgDefs.h, PrivacyDefs; decisions in PrivacySession). Advertised only
// to a session that is not view-only. A thread of its own follows the lease;
// the destructor ends the privacy mode the session still holds, so the
// screen of this machine is never left black (nor its input locked) by a
// session that went away.
class PrivacyExchange : public RfbDispatcherListener,
                        private PrivacyPort,
                        private Thread
{
public:
  PrivacyExchange(RfbCodeRegistrator *codeRegtor, Desktop *desktop, RfbOutputGate *output,
                  bool enabled, std::function<bool()> isViewOnly, const StringStorage *peer,
                  LogWriter *log);
  virtual ~PrivacyExchange();

protected:
  // RfbDispatcherListener.
  virtual void onRequest(UINT32 reqCode, RfbInputGate *input);

private:
  // Thread.
  virtual void execute();
  virtual void onTerminate();

  // PrivacyPort.
  virtual unsigned char setPrivacyMode(bool acquire);
  virtual void setLocalInputLock(bool acquire);
  virtual void sendPrivacyState(bool on, unsigned char reason);

  void logOutcome(PrivacySession::Outcome outcome);

  static const unsigned int TICK_MS = 500;

  Desktop *m_desktop;
  RfbOutputGate *m_output;
  bool m_enabled;
  std::function<bool()> m_isViewOnly;
  StringStorage m_peer;
  LogWriter *m_log;

  LocalMutex m_sessionMutex;
  PrivacySession m_session;
  WindowsEvent m_tickEvent;
};

#endif // __PRIVACYEXCHANGE_H__
