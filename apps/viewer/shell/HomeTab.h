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

#ifndef _HOME_TAB_H_
#define _HOME_TAB_H_

#include "ShellTab.h"
#include "HomePage.h"
#include "../resource.h"

// Start tab of a shell: owns the Home page. The commands of the menus that
// make sense without a session (new connection) go to the application; the
// shell handles the settings button itself.
// Modified for FarSightVNC on 2026-12-28: pinned is the one Home of the
// window (first tab, never closed); otherwise it is a new-tab Home ("+",
// Ctrl+T), which the session replaces when the user connects from it.
class HomeTab : public ShellTab
{
public:
  HomeTab(HWND shell, HomeActions *actions, bool pinned)
  : m_actions(actions),
    m_pinnedHome(pinned),
    m_page(shell, actions)
  {
  }

  virtual bool isHome() const { return true; }
  virtual bool isPinnedHome() const { return m_pinnedHome; }
  // "+" or Ctrl+T on a Home tab: the address field of Home, its text selected.
  void focusAddress() { m_page.focusAddress(); }
  virtual HWND viewHwnd() const { return m_page.getHWnd(); }
  virtual HWND focusHwnd() const { return m_page.focusHwnd(); }

  virtual bool onCommand(WPARAM wParam, LPARAM lParam)
  {
    if (LOWORD(wParam) == IDS_TB_NEWCONNECTION) {
      m_actions->openHome();
      return true;
    }
    return false;
  }

  virtual void onActivate(WPARAM wParam)
  {
    // Another window may have changed the favorites or the history.
    if (LOWORD(wParam) != WA_INACTIVE) {
      m_page.refresh();
    }
  }
  virtual void onFrameSizing() {}
  virtual void onDisplayChange() {}
  virtual void onDpiChanged(UINT dpi, bool) { m_page.setDpi(dpi); }
  virtual void onAppStateChanged() { m_page.refresh(); }
  // The settings may have changed the history (its size).
  virtual void onUncovered() { m_page.refresh(); }

private:
  HomeActions *m_actions;
  bool m_pinnedHome;
  HomePage m_page;
};

#endif
