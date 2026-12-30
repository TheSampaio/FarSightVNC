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
// Added for FarSightVNC on 2026-12-30: the windows the FarSight server shows
// to the user of its machine for the FarSight viewers.
//

#ifndef __REMOTEASSISTUI_H__
#define __REMOTEASSISTUI_H__

#include "LocalChatListener.h"
#include "log-writer/LogWriter.h"
#include "thread/Thread.h"
#include "win-system/WindowsEvent.h"

class ChatWindow;
class PrivacyCurtain;

// The thread that owns the chat window (ChatWindow) and the black screen of
// privacy mode (PrivacyCurtain) on the desktop of the interactive user. It runs in the process that is in that user's session:
// the server itself in application mode (DesktopWinImpl), the desktop
// server of the service otherwise (desktop-ipc/AssistServer). The windows go
// away with the process.
//
// The public calls are thread safe; they hand the work to the thread of the
// windows.
class RemoteAssistUi : private Thread
{
public:
  // localChat gets what the user of this machine types in the chat window,
  // in the thread of the windows.
  RemoteAssistUi(LocalChatListener *localChat, LogWriter *log);
  virtual ~RemoteAssistUi();

  // A message of a technician (empty: a technician opened the chat): shows
  // the chat window.
  void showChat(const StringStorage *text);
  // The last chat session ended: the messages are cleared, the window hidden.
  void resetChat();
  // Privacy mode: shows (on) or removes the black screen. Returns
  // PrivacyDefs::PRIVACY_ANSWER or the reason of a refusal. Waits for the
  // thread of the windows (at most a few seconds).
  unsigned char setPrivacy(bool on);

private:
  virtual void execute();
  virtual void onTerminate();

  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

  static const UINT WM_ASSIST_SHOW_CHAT = WM_APP + 1;
  static const UINT WM_ASSIST_RESET_CHAT = WM_APP + 2;
  static const UINT WM_ASSIST_PRIVACY = WM_APP + 3;
  static const UINT WM_ASSIST_DISPLAY_CHANGE = WM_APP + 4;
  static const UINT_PTR TIMER_RAISE = 1;
  static const UINT RAISE_MS = 1000;

  LocalChatListener *m_localChat;
  LogWriter *m_log;
  // The message-only window of the thread; 0 until it runs.
  HWND volatile m_window;
  WindowsEvent m_started;
  ChatWindow *m_chat;
  PrivacyCurtain *m_curtain;
};

#endif // __REMOTEASSISTUI_H__
