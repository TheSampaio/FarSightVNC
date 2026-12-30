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
// Added for FarSightVNC on 2026-12-30: chat with the user of a FarSight
// server.
//

#ifndef _CHAT_CAPABILITY_H_
#define _CHAT_CAPABILITY_H_

#include "log-writer/LogWriter.h"
#include "network/RfbOutputGate.h"
#include "thread/LocalMutex.h"

#include "CapabilitiesManager.h"
#include "ServerMessageListener.h"

#include <string>
#include <vector>

// What the user of the remote machine typed in the chat window of the
// server. Called in the thread of the viewer core: a window must post it to
// its own thread.
class ChatListener
{
public:
  // text is plain text, already cleaned (rfb/ChatText.h), never empty.
  virtual void onChatMessage(const std::wstring &text) = 0;

protected:
  ~ChatListener() {}
};

// Client side of the chat of the FarSight server (wire format in
// rfb/MsgDefs.h, ChatDefs).
//
// Nothing is ever sent unless the server advertised both chat messages, so a
// TightVNC server sees exactly the traffic it saw before. With a FarSight
// server the viewer enables the chat right after the connection (CHAT_ENABLE,
// which shows nothing on the remote machine), so that it receives what the
// user types in the chat window of the server.
class ChatCapability : public ServerMessageListener
{
public:
  ChatCapability(Logger *logger = 0);
  virtual ~ChatCapability();

  // Must be called before RemoteViewerCore::start().
  void addCapabilities(CapabilitiesManager *capabilitiesManager);

  // Must be called from CoreEventsAdapter::onConnected(), before
  // updateSupport().
  void setOutput(RfbOutputGate *output);

  // Takes the negotiated capabilities in both directions and, when the
  // server offers the chat, enables it.
  void updateSupport(const std::vector<UINT32> *enabledClientMsgCodes,
                     const std::vector<UINT32> *enabledServerMsgCodes);
  bool isSupported() const { return m_supported; }

  void setListener(ChatListener *listener);

  // The technician opened the chat panel: the server shows its chat window.
  void openChat();
  // Sends a message. Returns the text as sent (cleaned and cut to the
  // protocol limit), or an empty string when nothing was sent (no support,
  // or nothing left once cleaned).
  std::wstring sendText(const std::wstring &text);

  // Overrides ServerMessageListener::onServerMessage().
  virtual void onServerMessage(UINT32 code, DataInputStream *input);

private:
  void send(unsigned char kind, const std::string &utf8);

  LogWriter m_logWriter;

  RfbOutputGate *m_output;
  bool m_supported;
  LocalMutex m_listenerMutex;
  ChatListener *m_listener;
};

#endif // _CHAT_CAPABILITY_H_
