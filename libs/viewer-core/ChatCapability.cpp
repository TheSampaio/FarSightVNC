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

#include "ChatCapability.h"

#include "rfb/ChatText.h"
#include "rfb/MsgDefs.h"
#include "rfb/VendorDefs.h"
#include "thread/AutoLock.h"
#include "util/Exception.h"

namespace {

bool contains(const std::vector<UINT32> *codes, UINT32 code)
{
  for (size_t i = 0; i < codes->size(); i++) {
    if ((*codes)[i] == code) {
      return true;
    }
  }
  return false;
}

}

ChatCapability::ChatCapability(Logger *logger)
: m_logWriter(logger),
  m_output(0),
  m_supported(false),
  m_listener(0)
{
}

ChatCapability::~ChatCapability()
{
}

void ChatCapability::addCapabilities(CapabilitiesManager *capabilities)
{
  capabilities->addClientMsgCapability(ClientMsgDefs::CHAT_MESSAGE, VendorDefs::FARSIGHT,
                                       ChatDefs::CHAT_MESSAGE_CLIENT_SIG,
                                       _T("Chat message to the server"));
  capabilities->addServerMsgCapability(this, ServerMsgDefs::CHAT_MESSAGE, VendorDefs::FARSIGHT,
                                       ChatDefs::CHAT_MESSAGE_SERVER_SIG,
                                       _T("Chat message from the server"));
}

void ChatCapability::setOutput(RfbOutputGate *output)
{
  m_output = output;
}

void ChatCapability::updateSupport(const std::vector<UINT32> *enabledClientMsgCodes,
                                   const std::vector<UINT32> *enabledServerMsgCodes)
{
  m_supported = contains(enabledClientMsgCodes, ClientMsgDefs::CHAT_MESSAGE) &&
                contains(enabledServerMsgCodes, ServerMsgDefs::CHAT_MESSAGE);
  m_logWriter.info(_T("Chat is %s by the server"),
                   m_supported ? _T("supported") : _T("not supported"));
  if (m_supported) {
    send(ChatDefs::CHAT_ENABLE, std::string());
  }
}

void ChatCapability::setListener(ChatListener *listener)
{
  AutoLock al(&m_listenerMutex);
  m_listener = listener;
}

void ChatCapability::openChat()
{
  send(ChatDefs::CHAT_OPEN, std::string());
}

std::wstring ChatCapability::sendText(const std::wstring &text)
{
  if (!m_supported || m_output == 0) {
    return std::wstring();
  }
  std::wstring clean = ChatText::clean(text);
  if (clean.empty()) {
    return std::wstring();
  }
  std::string utf8 = ChatText::toUtf8(clean);
  send(ChatDefs::CHAT_TEXT, utf8);
  // What was sent, after the cut at the protocol limit.
  std::wstring sent;
  ChatText::fromUtf8(utf8, &sent);
  return sent;
}

void ChatCapability::send(unsigned char kind, const std::string &utf8)
{
  if (!m_supported || m_output == 0) {
    return;
  }
  AutoLock al(m_output);
  m_output->writeUInt32(ClientMsgDefs::CHAT_MESSAGE);
  m_output->writeUInt8(kind);
  m_output->writeUInt32(static_cast<UINT32>(utf8.size()));
  if (!utf8.empty()) {
    m_output->writeFully(utf8.data(), utf8.size());
  }
  m_output->flush();
}

void ChatCapability::onServerMessage(UINT32 code, DataInputStream *input)
{
  if (code != ServerMsgDefs::CHAT_MESSAGE) {
    return;
  }
  // The body is read in full before anything else, so the stream stays in
  // step even without a listener or for a message that is dropped.
  unsigned char kind = input->readUInt8();
  UINT32 length = input->readUInt32();
  if (length > ChatText::MAX_BYTES) {
    throw Exception(_T("The server sent a chat message longer than the protocol allows"));
  }
  std::string utf8;
  if (length > 0) {
    std::vector<char> buffer(length);
    input->readFully(&buffer.front(), length);
    utf8.assign(&buffer.front(), length);
  }
  if (kind != ChatDefs::CHAT_TEXT) {
    return;
  }
  std::wstring text;
  if (!ChatText::fromUtf8(utf8, &text)) {
    m_logWriter.info(_T("A chat message of the server is not valid UTF-8: dropped"));
    return;
  }
  text = ChatText::clean(text);
  if (text.empty()) {
    return;
  }

  // Unregistering waits until a callback has returned before destroying it.
  AutoLock al(&m_listenerMutex);
  if (m_listener != 0) {
    m_listener->onChatMessage(text);
  }
}
