// Copyright (C) 2026 FarSightVNC contributors. GPL-2.0-or-later.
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
// Added for FarSightVNC on 2026-12-24: the place of a pinned session that is
// not connected.
//

#ifndef _PINNED_PLACEHOLDER_TAB_H_
#define _PINNED_PLACEHOLDER_TAB_H_

#include "ShellTab.h"

#include <string>

// A pinned tab without a session: restored at start up, or left by a pinned
// session that ended. Nothing connects by itself; when the user opens the
// tab (a click, Ctrl+Tab), the shell asks the application to connect to the
// host, and the session takes the place of this tab. It has no view: the
// shell paints a short notice in the content area.
class PinnedPlaceholderTab : public ShellTab
{
public:
  explicit PinnedPlaceholderTab(const std::wstring &host)
  : m_host(host),
    m_requested(false)
  {
    setPinned(true);
  }

  virtual bool isPlaceholder() const { return true; }
  virtual std::wstring connectionHost() const { return m_host; }

  // The connection was asked for once: a second click does not start a
  // second session while the first one is being created.
  bool takeConnectRequest()
  {
    if (m_requested) {
      return false;
    }
    m_requested = true;
    return true;
  }

  virtual HWND viewHwnd() const { return 0; }
  virtual HWND focusHwnd() const { return 0; }
  virtual bool onCommand(WPARAM, LPARAM) { return false; }
  virtual void onActivate(WPARAM) {}
  virtual void onFrameSizing() {}
  virtual void onDisplayChange() {}
  virtual void onDpiChanged(UINT, bool) {}

private:
  std::wstring m_host;
  bool m_requested;
};

#endif // _PINNED_PLACEHOLDER_TAB_H_
