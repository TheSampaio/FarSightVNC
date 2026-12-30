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
// Added for FarSightVNC on 2026-12-30: chat of a viewer session with the user
// of the server machine.
//

#ifndef __CHATEXCHANGE_H__
#define __CHATEXCHANGE_H__

#include "ChatSession.h"
#include "RfbCodeRegistrator.h"
#include "RfbDispatcherListener.h"
#include "desktop/Desktop.h"
#include "log-writer/LogWriter.h"
#include "network/RfbOutputGate.h"
#include "thread/LocalMutex.h"
#include "util/StringStorage.h"

// Per-client handler of CHAT_MESSAGE (wire format in rfb/MsgDefs.h,
// ChatDefs; decisions in ChatSession). Advertised to every session,
// view-only ones included: talking to the user is not controlling the
// machine. The destructor leaves the chat of the desktop, so the chat window
// is cleared when the last chat session ends.
class ChatExchange : public RfbDispatcherListener,
                     private ChatPort,
                     private LocalChatListener
{
public:
  ChatExchange(RfbCodeRegistrator *codeRegtor, Desktop *desktop, RfbOutputGate *output,
               const StringStorage *peer, LogWriter *log);
  virtual ~ChatExchange();

protected:
  // RfbDispatcherListener.
  virtual void onRequest(UINT32 reqCode, RfbInputGate *input);

private:
  // ChatPort.
  virtual void joinLocalChat();
  virtual void leaveLocalChat();
  virtual void showChatToLocalUser(const std::wstring &text);
  virtual void sendChatText(const std::string &utf8);

  // LocalChatListener: called by the desktop only while the session has
  // joined the chat. It takes no lock of this object (the desktop holds its
  // own while it calls).
  virtual void onLocalChatMessage(const StringStorage *text);

  Desktop *m_desktop;
  RfbOutputGate *m_output;
  StringStorage m_peer;
  LogWriter *m_log;

  LocalMutex m_sessionMutex;
  ChatSession m_session;
};

#endif // __CHATEXCHANGE_H__
