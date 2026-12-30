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
// Added for FarSightVNC on 2026-12-30: privacy mode, the black screen on the
// monitors of the server machine.
//

#ifndef __PRIVACYCURTAIN_H__
#define __PRIVACYCURTAIN_H__

#include "RemoteAssistLook.h"

#include <vector>

// A black topmost window on every monitor of the interactive desktop, with a
// short message for the user in front of it, that the screen capture of the
// server does not see: SetWindowDisplayAffinity(WDA_EXCLUDEFROMCAPTURE)
// (Windows 10 version 2004 or later) removes it from every capture (GDI,
// desktop duplication), so the technician keeps seeing the desktop below.
//
// The windows let the pointer through (layered and transparent to hit
// tests), never take the focus, stay off the taskbar and are put back at the
// top of the topmost windows every second (raise()). They follow monitor
// changes. They go away with hide(), with the object, and with the process.
//
// Every call is made in the thread that created it, which runs a message
// loop (RemoteAssistUi).
class PrivacyCurtain
{
public:
  // notifyWindow gets notifyMessage when the monitors change; the owner then
  // calls onDisplayChange() (never from inside a window of the curtain).
  PrivacyCurtain(HWND notifyWindow, UINT notifyMessage, LogWriter *log);
  ~PrivacyCurtain();

  // Covers every monitor. Returns PrivacyDefs::PRIVACY_ANSWER, or the reason
  // of a refusal (PRIVACY_UNSUPPORTED_OS, PRIVACY_FAILED); nothing is left on
  // the screen after a refusal.
  unsigned char show();
  void hide();
  bool isShown() const { return !m_windows.empty(); }
  // Back at the top of the topmost windows.
  void raise();
  // The monitors changed: one window per monitor again.
  void onDisplayChange();

  // True when this Windows can exclude a window from capture (build 19041).
  static bool isSupportedOs();

private:
  PrivacyCurtain(const PrivacyCurtain &);
  PrivacyCurtain &operator=(const PrivacyCurtain &);

  unsigned char createWindows();
  void destroyWindows();
  void paint(HWND hwnd);

  static BOOL CALLBACK monitorProc(HMONITOR monitor, HDC dc, LPRECT rect, LPARAM data);
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

  HWND m_notifyWindow;
  UINT m_notifyMessage;
  LogWriter *m_log;
  RemoteAssistLook m_look;
  std::vector<RECT> m_monitors;
  std::vector<HWND> m_windows;
};

#endif // __PRIVACYCURTAIN_H__
