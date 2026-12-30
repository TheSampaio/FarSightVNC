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
// Added for FarSightVNC on 2026-12-30: chat of one viewer session with the
// user of the server machine.
//

#ifndef __CHATSESSION_H__
#define __CHATSESSION_H__

#include "rfb/ChatText.h"
#include "rfb/MsgDefs.h"

#include <string>

// What the chat of a session needs from the server: the desktop (the chat
// window of the user) and the connection. ChatExchange implements it; the
// tests use a fake.
class ChatPort
{
public:
  // The session joins (or leaves) the chat of the desktop: it receives what
  // the user types (Desktop::addChatListener()).
  virtual void joinLocalChat() = 0;
  virtual void leaveLocalChat() = 0;
  // A message of the technician for the chat window (empty: only show it).
  virtual void showChatToLocalUser(const std::wstring &text) = 0;
  // A CHAT_MESSAGE of kind CHAT_TEXT with this UTF-8 text to the viewer.
  virtual void sendChatText(const std::string &utf8) = 0;

protected:
  ~ChatPort() {}
};

// The decisions of the chat of one session (wire format in rfb/MsgDefs.h,
// ChatDefs), with no thread, socket or window of its own so that they can be
// tested. The caller serializes the calls.
//
// Nothing goes to a viewer that did not send a CHAT_MESSAGE first (a stock
// TightVNC viewer never does): the session joins the chat of the desktop on
// the first message of a known kind and leaves it with close().
class ChatSession
{
public:
  enum Outcome
  {
    CHAT_ENABLED,  // CHAT_ENABLE: the session takes the messages of the user
    CHAT_OPENED,   // CHAT_OPEN: the chat window is shown
    CHAT_SHOWN,    // CHAT_TEXT: the message is shown in the chat window
    CHAT_DROPPED,  // CHAT_TEXT that is not valid UTF-8, or empty once cleaned
    CHAT_IGNORED   // a kind this server does not know
  };

  explicit ChatSession(ChatPort *port) : m_port(port), m_joined(false) {}

  bool isJoined() const { return m_joined; }

  // A CHAT_MESSAGE of the viewer, read in full (the caller checked the
  // length against ChatText::MAX_BYTES).
  Outcome onViewerMessage(unsigned char kind, const std::string &utf8)
  {
    if (kind != ChatDefs::CHAT_ENABLE && kind != ChatDefs::CHAT_OPEN &&
        kind != ChatDefs::CHAT_TEXT) {
      return CHAT_IGNORED;
    }
    if (!m_joined) {
      m_joined = true;
      m_port->joinLocalChat();
    }
    if (kind == ChatDefs::CHAT_ENABLE) {
      return CHAT_ENABLED;
    }
    if (kind == ChatDefs::CHAT_OPEN) {
      m_port->showChatToLocalUser(std::wstring());
      return CHAT_OPENED;
    }
    std::wstring text;
    if (!ChatText::fromUtf8(utf8, &text)) {
      return CHAT_DROPPED;
    }
    text = ChatText::clean(text);
    if (text.empty()) {
      return CHAT_DROPPED;
    }
    m_port->showChatToLocalUser(text);
    return CHAT_SHOWN;
  }

  // The user of the machine typed text (already cleaned). Returns true when
  // it went to the viewer.
  bool onLocalMessage(const std::wstring &text)
  {
    if (!m_joined) {
      return false;
    }
    std::wstring clean = ChatText::clean(text);
    if (clean.empty()) {
      return false;
    }
    m_port->sendChatText(ChatText::toUtf8(clean));
    return true;
  }

  // The session ends: it leaves the chat, nothing is sent.
  void close()
  {
    if (m_joined) {
      m_joined = false;
      m_port->leaveLocalChat();
    }
  }

private:
  ChatPort *m_port;
  bool m_joined;
};

#endif // __CHATSESSION_H__
