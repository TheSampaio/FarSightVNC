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
// Added for FarSightVNC on 2026-12-30: the text rules of the chat
// Added for FarSightVNC on 2026-12-30: the decisions of the chat of a server
// session (rfb-sconn/ChatSession.h) against a fake desktop and connection.
//

#include "rfb-sconn/ChatSession.h"

#include <string>
#include <vector>

namespace {

class FakePort : public ChatPort
{
public:
  FakePort() : joins(0), leaves(0) {}

  virtual void joinLocalChat() { joins++; }
  virtual void leaveLocalChat() { leaves++; }
  virtual void showChatToLocalUser(const std::wstring &text) { shown.push_back(text); }
  virtual void sendChatText(const std::string &utf8) { sent.push_back(utf8); }

  int joins;
  int leaves;
  std::vector<std::wstring> shown;
  std::vector<std::string> sent;
};

}

void testChatSession(void (*check)(bool, const char *))
{
  {
    // A viewer that never sends CHAT_MESSAGE (a stock TightVNC viewer).
    FakePort port;
    ChatSession session(&port);
    check(!session.onLocalMessage(L"hello"), "no chat message: nothing goes to the viewer");
    session.close();
    check(port.sent.empty() && port.joins == 0 && port.leaves == 0,
          "no chat message: the session never joins the chat");
  }
  {
    FakePort port;
    ChatSession session(&port);
    check(session.onViewerMessage(ChatDefs::CHAT_ENABLE, "") == ChatSession::CHAT_ENABLED,
          "CHAT_ENABLE is taken");
    check(port.joins == 1 && port.shown.empty(), "CHAT_ENABLE joins the chat and shows nothing");
    check(session.onLocalMessage(L" Ol\x00E1 \n"), "after CHAT_ENABLE the user's message goes out");
    check(port.sent.size() == 1 && port.sent[0] == "Ol\xC3\xA1",
          "the user's message is cleaned UTF-8");
    check(session.onViewerMessage(ChatDefs::CHAT_OPEN, "") == ChatSession::CHAT_OPENED &&
          port.shown.size() == 1 && port.shown[0].empty(), "CHAT_OPEN shows the window, no text");
    check(session.onViewerMessage(ChatDefs::CHAT_TEXT, "hi \x1B[2J<b>x</b>") ==
          ChatSession::CHAT_SHOWN && port.shown.back() == L"hi [2J<b>x</b>",
          "CHAT_TEXT is shown cleaned, markup as plain text");
    check(session.onViewerMessage(ChatDefs::CHAT_TEXT, "\xC0\xAF") == ChatSession::CHAT_DROPPED,
          "invalid UTF-8 is dropped");
    check(session.onViewerMessage(ChatDefs::CHAT_TEXT, " \r\n\t") == ChatSession::CHAT_DROPPED,
          "a blank message is dropped");
    check(session.onViewerMessage(77, "x") == ChatSession::CHAT_IGNORED && port.shown.size() == 2,
          "an unknown kind is ignored");
    check(port.joins == 1, "the session joins once");
    check(!session.onLocalMessage(L" \n "), "a blank message of the user is not sent");
    session.close();
    check(port.leaves == 1 && !session.isJoined(), "close() leaves the chat");
    check(!session.onLocalMessage(L"late"), "nothing goes out after close()");
    session.close();
    check(port.leaves == 1, "a second close() does nothing");
  }
  {
    // The first message may be a text: it also joins.
    FakePort port;
    ChatSession session(&port);
    check(session.onViewerMessage(ChatDefs::CHAT_TEXT, "ok") == ChatSession::CHAT_SHOWN &&
          port.joins == 1, "a first CHAT_TEXT joins and is shown");
    check(session.onViewerMessage(9, "") == ChatSession::CHAT_IGNORED, "unknown kind");
  }
  {
    // An unknown kind first does not join.
    FakePort port;
    ChatSession session(&port);
    session.onViewerMessage(200, "");
    check(port.joins == 0 && !session.onLocalMessage(L"x"), "an unknown first kind does not join");
  }
}
