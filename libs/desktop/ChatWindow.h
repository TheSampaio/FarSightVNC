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
// Added for FarSightVNC on 2026-12-30: the chat window the FarSight server
// shows to the user of its machine.
//

#ifndef __CHATWINDOW_H__
#define __CHATWINDOW_H__

#include "RemoteAssistLook.h"

#include <functional>
#include <string>

// A small always-on-top window on the desktop of the interactive user, in
// the style AnyDesk uses: a line that says a technician is connected, the
// messages (sender, time, text) in a read-only plain text box, a box to type
// in and a Send button (Enter sends). It follows the Windows display
// language and app theme (RemoteAssistLook).
//
// The window appears without taking the focus, so that what the user is
// typing elsewhere does not land in it, and flashes on the taskbar when it
// is not the foreground window. Closing it only hides it: the next message
// of the technician shows it again with the same messages. Nothing is kept
// on disk; reset() clears the messages (the last chat session ended).
//
// Every call is made in the thread that created it, which runs a message
// loop (RemoteAssistUi).
class ChatWindow
{
public:
  // onSend gets what the user typed, cleaned (rfb/ChatText.h), never empty.
  ChatWindow(std::function<void(const std::wstring &)> onSend, LogWriter *log);
  ~ChatWindow();

  // A message of the technician; empty text only shows the window (the
  // technician opened the chat).
  void showTechnicianMessage(const std::wstring &text);
  // Clears the messages and hides the window.
  void reset();
  // Puts the window at the top of the topmost windows again (above the
  // privacy screen) when it is shown.
  void raise();
  bool isShown() const;

private:
  ChatWindow(const ChatWindow &);
  ChatWindow &operator=(const ChatWindow &);

  bool create();
  void applyLook();
  void createFonts();
  void layout();
  void paintBoxes(HDC dc);
  int scale(int value) const;
  void appendMessage(const wchar_t *sender, const std::wstring &text);
  void send();
  void drawSendButton(const DRAWITEMSTRUCT *item);

  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK inputProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);

  std::function<void(const std::wstring &)> m_onSend;
  LogWriter *m_log;
  RemoteAssistLook m_look;

  HWND m_hwnd;
  HWND m_notice;
  HWND m_history;
  HWND m_input;
  HWND m_sendButton;
  WNDPROC m_inputBaseProc;
  HFONT m_font;
  HFONT m_noticeFont;
  HBRUSH m_backgroundBrush;
  HBRUSH m_fieldBrush;
  HICON m_iconLarge;
  HICON m_iconSmall;
  RECT m_historyBox;
  RECT m_inputBox;
  UINT m_dpi;
  bool m_everShown;
};

#endif // __CHATWINDOW_H__
