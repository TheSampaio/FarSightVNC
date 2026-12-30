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

#include "ChatExchange.h"

#include "network/RfbInputGate.h"
#include "rfb/VendorDefs.h"
#include "thread/AutoLock.h"
#include "util/Exception.h"

#include <vector>

ChatExchange::ChatExchange(RfbCodeRegistrator *codeRegtor, Desktop *desktop,
                           RfbOutputGate *output, const StringStorage *peer, LogWriter *log)
: m_desktop(desktop),
  m_output(output),
  m_peer(*peer),
  m_log(log),
  m_session(this)
{
  codeRegtor->addClToSrvCap(ClientMsgDefs::CHAT_MESSAGE, VendorDefs::FARSIGHT,
                            ChatDefs::CHAT_MESSAGE_CLIENT_SIG);
  codeRegtor->addSrvToClCap(ServerMsgDefs::CHAT_MESSAGE, VendorDefs::FARSIGHT,
                            ChatDefs::CHAT_MESSAGE_SERVER_SIG);
  codeRegtor->regCode(ClientMsgDefs::CHAT_MESSAGE, this);
  m_log->message(_T("Chat handler created"));
}

ChatExchange::~ChatExchange()
{
  AutoLock al(&m_sessionMutex);
  m_session.close();
}

void ChatExchange::onRequest(UINT32 reqCode, RfbInputGate *input)
{
  if (reqCode != ClientMsgDefs::CHAT_MESSAGE) {
    StringStorage errMess;
    errMess.format(_T("Unknown %d protocol code received by the chat handler"), (int)reqCode);
    throw Exception(errMess.getString());
  }
  // The body is read in full first, also for a message that is dropped.
  unsigned char kind = input->readUInt8();
  UINT32 length = input->readUInt32();
  if (length > ChatText::MAX_BYTES) {
    throw Exception(_T("A chat message is longer than the protocol allows"));
  }
  std::string utf8;
  if (length > 0) {
    std::vector<char> buffer(length);
    input->readFully(&buffer.front(), length);
    utf8.assign(&buffer.front(), length);
  }

  AutoLock al(&m_sessionMutex);
  switch (m_session.onViewerMessage(kind, utf8)) {
  case ChatSession::CHAT_ENABLED:
    m_log->info(_T("Chat enabled by %s"), m_peer.getString());
    break;
  case ChatSession::CHAT_OPENED:
    m_log->message(_T("Chat: %s opened the chat"), m_peer.getString());
    break;
  case ChatSession::CHAT_SHOWN:
    m_log->message(_T("Chat: a message of %s is shown to the local user"), m_peer.getString());
    break;
  case ChatSession::CHAT_DROPPED:
    m_log->info(_T("Chat: a message of %s was dropped (not valid UTF-8 or empty)"),
                m_peer.getString());
    break;
  default:
    m_log->info(_T("Chat: %s sent an unknown kind %d, ignored"), m_peer.getString(), (int)kind);
    break;
  }
}

void ChatExchange::joinLocalChat()
{
  m_desktop->addChatListener(this);
}

void ChatExchange::leaveLocalChat()
{
  m_desktop->removeChatListener(this);
}

void ChatExchange::showChatToLocalUser(const std::wstring &text)
{
  StringStorage message(text.c_str());
  m_desktop->showChatToLocalUser(&message);
}

void ChatExchange::sendChatText(const std::string &utf8)
{
  try {
    AutoLock al(m_output);
    m_output->writeUInt32(ServerMsgDefs::CHAT_MESSAGE);
    m_output->writeUInt8(ChatDefs::CHAT_TEXT);
    m_output->writeUInt32(static_cast<UINT32>(utf8.size()));
    if (!utf8.empty()) {
      m_output->writeFully(utf8.data(), utf8.size());
    }
    m_output->flush();
  } catch (Exception &e) {
    m_log->error(_T("Could not send a chat message to %s: %s"), m_peer.getString(), e.getMessage());
  }
}

void ChatExchange::onLocalChatMessage(const StringStorage *text)
{
  // Registered with the desktop only while the session is in the chat: the
  // text goes out without the lock of the session (see the header).
  std::wstring clean = ChatText::clean(text->getString());
  if (!clean.empty()) {
    sendChatText(ChatText::toUtf8(clean));
  }
}
