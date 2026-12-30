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

#include "AssistClient.h"

#include "AssistServer.h"
#include "rfb/MsgDefs.h"
#include "thread/AutoLock.h"
#include "util/Exception.h"

AssistClient::AssistClient(BlockingGate *forwGate, DesktopSrvDispatcher *dispatcher,
                           LocalChatListener *localChat, LogWriter *log)
: DesktopServerProto(forwGate),
  m_localChat(localChat),
  m_log(log)
{
  dispatcher->registerNewHandle(ASSIST_CHAT_LOCAL_MESSAGE, this);
}

AssistClient::~AssistClient()
{
}

void AssistClient::showChat(const StringStorage *text)
{
  try {
    AutoLock al(m_forwGate);
    m_forwGate->writeUInt8(ASSIST_CHAT_SHOW_REQ);
    m_forwGate->writeUTF8(text->getString());
  } catch (Exception &e) {
    m_log->error(_T("Cannot hand a chat message to the desktop server: %s"), e.getMessage());
  }
}

void AssistClient::resetChat()
{
  try {
    AutoLock al(m_forwGate);
    m_forwGate->writeUInt8(ASSIST_CHAT_RESET_REQ);
  } catch (Exception &e) {
    m_log->error(_T("Cannot reset the chat of the desktop server: %s"), e.getMessage());
  }
}

unsigned char AssistClient::setPrivacy(BlockingGate *gate, bool on)
{
  try {
    AutoLock al(gate);
    gate->writeUInt8(ASSIST_PRIVACY_REQ);
    gate->writeUInt8(on ? 1 : 0);
    return gate->readUInt8();
  } catch (Exception &e) {
    m_log->error(_T("Privacy request to the desktop server failed: %s"), e.getMessage());
  }
  return on ? PrivacyDefs::PRIVACY_FAILED : PrivacyDefs::PRIVACY_ANSWER;
}

void AssistClient::onRequest(UINT8 reqCode, BlockingGate *backGate)
{
  if (reqCode != ASSIST_CHAT_LOCAL_MESSAGE) {
    StringStorage errMess;
    errMess.format(_T("Unknown %d protocol code received by AssistClient"), (int)reqCode);
    throw Exception(errMess.getString());
  }
  StringStorage text;
  backGate->readUTF8(&text, AssistServer::MAX_CHAT_BYTES);
  m_localChat->onLocalChatMessage(&text);
}
