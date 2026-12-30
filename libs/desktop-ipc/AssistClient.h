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
// user in service mode, service side.
//

#ifndef __ASSISTCLIENT_H__
#define __ASSISTCLIENT_H__

#include "DesktopServerProto.h"
#include "DesktopSrvDispatcher.h"
#include "desktop/LocalChatListener.h"
#include "log-writer/LogWriter.h"

// In service mode the windows for the user of this machine (the chat window)
// live in the desktop server, which runs in the session of that user
// (AssistServer). This side sends the requests over the client -> server
// channel and receives what the user typed over the server -> client channel
// (ASSIST_CHAT_LOCAL_MESSAGE), which goes to localChat.
class AssistClient : public DesktopServerProto, public ClientListener
{
public:
  // forwGate: the client -> server gate; dispatcher: the dispatcher of the
  // server -> client channel.
  AssistClient(BlockingGate *forwGate, DesktopSrvDispatcher *dispatcher,
               LocalChatListener *localChat, LogWriter *log);
  virtual ~AssistClient();

  void showChat(const StringStorage *text);
  void resetChat();
  // Privacy mode in the desktop server, over gate (the client -> server gate,
  // or the gate of a new channel when the desktop server reconnects).
  // Returns PrivacyDefs::PRIVACY_ANSWER or the reason of a refusal.
  unsigned char setPrivacy(BlockingGate *gate, bool on);

protected:
  virtual void onRequest(UINT8 reqCode, BlockingGate *backGate);

private:
  LocalChatListener *m_localChat;
  LogWriter *m_log;
};

#endif // __ASSISTCLIENT_H__
