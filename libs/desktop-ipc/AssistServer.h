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
// Added for FarSightVNC on 2026-12-30: the chat window of the interactive
// user in service mode, desktop server side.
//

#ifndef __ASSISTSERVER_H__
#define __ASSISTSERVER_H__

#include "DesktopServerProto.h"
#include "DesktopSrvDispatcher.h"
#include "desktop/RemoteAssistUi.h"
#include "log-writer/LogWriter.h"

#include <functional>

// Runs in the desktop server (the session of the interactive user) and owns
// the windows for that user (RemoteAssistUi). It takes the requests of the
// service (AssistClient) and sends what the user typed in the chat window
// back over the server -> client channel.
class AssistServer : public DesktopServerProto,
                     public ClientListener,
                     private LocalChatListener
{
public:
  // Largest chat text over the pipe, in bytes of UTF-8 plus the terminator
  // (rfb/ChatText.h limits a message to 4096 bytes).
  static const UINT32 MAX_CHAT_BYTES = 4097;

  // forwGate: the server -> client gate; dispatcher: the dispatcher of the
  // client -> server channel.
  // honoursCaptureExclusion tells whether the screen capture of this
  // desktop server leaves out the black screen of privacy mode.
  AssistServer(BlockingGate *forwGate, DesktopSrvDispatcher *dispatcher,
               std::function<bool()> honoursCaptureExclusion, LogWriter *log);
  virtual ~AssistServer();

protected:
  virtual void onRequest(UINT8 reqCode, BlockingGate *backGate);

private:
  // LocalChatListener (thread of the windows).
  virtual void onLocalChatMessage(const StringStorage *text);

  std::function<bool()> m_honoursCaptureExclusion;
  LogWriter *m_log;
  RemoteAssistUi *m_ui;
};

#endif // __ASSISTSERVER_H__
