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

#include "AssistServer.h"

#include "rfb/MsgDefs.h"
#include "thread/AutoLock.h"
#include "util/Exception.h"

AssistServer::AssistServer(BlockingGate *forwGate, DesktopSrvDispatcher *dispatcher,
                           std::function<bool()> honoursCaptureExclusion, LogWriter *log)
: DesktopServerProto(forwGate),
  m_honoursCaptureExclusion(honoursCaptureExclusion),
  m_log(log),
  m_ui(0)
{
  m_ui = new RemoteAssistUi(this, m_log);
  dispatcher->registerNewHandle(ASSIST_CHAT_SHOW_REQ, this);
  dispatcher->registerNewHandle(ASSIST_CHAT_RESET_REQ, this);
  dispatcher->registerNewHandle(ASSIST_PRIVACY_REQ, this);
}

AssistServer::~AssistServer()
{
  delete m_ui;
}

void AssistServer::onRequest(UINT8 reqCode, BlockingGate *backGate)
{
  switch (reqCode) {
  case ASSIST_CHAT_SHOW_REQ:
  {
    StringStorage text;
    backGate->readUTF8(&text, MAX_CHAT_BYTES);
    m_ui->showChat(&text);
    break;
  }
  case ASSIST_CHAT_RESET_REQ:
    m_ui->resetChat();
    break;
  case ASSIST_PRIVACY_REQ:
  {
    bool on = backGate->readUInt8() != 0;
    unsigned char result = PrivacyDefs::PRIVACY_ANSWER;
    if (on && m_honoursCaptureExclusion && !m_honoursCaptureExclusion()) {
      m_log->message(_T("Privacy mode refused: the mirror driver captures the black screen"));
      result = PrivacyDefs::PRIVACY_UNSUPPORTED_CAPTURE;
    } else {
      result = m_ui->setPrivacy(on);
    }
    backGate->writeUInt8(result);
    break;
  }
  default:
    StringStorage errMess;
    errMess.format(_T("Unknown %d protocol code received by AssistServer"), (int)reqCode);
    throw Exception(errMess.getString());
  }
}

void AssistServer::onLocalChatMessage(const StringStorage *text)
{
  try {
    AutoLock al(m_forwGate);
    m_forwGate->writeUInt8(ASSIST_CHAT_LOCAL_MESSAGE);
    m_forwGate->writeUTF8(text->getString());
  } catch (Exception &e) {
    m_log->error(_T("Cannot send a chat message of the local user to the service: %s"),
                 e.getMessage());
  }
}
