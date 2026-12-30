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
// Modified for FarSightVNC on 2026-12-30: the browser model (afterTabClosed()):
// the last session tab turns into Home, the last Home tab closes the window.
//

#ifndef _TAB_CLOSE_POLICY_H_
#define _TAB_CLOSE_POLICY_H_

// What a shell window does when one of its tabs goes away, without any
// window so that it can be tested. As in a browser, there is no permanent
// Home tab: a window ends with its last tab when that tab is a Home page;
// closing the only tab of a connection (or Settings) brings Home back in its
// place instead.
namespace fsv::shell {

enum class AfterTabClosed
{
  // The neighbour of the closed tab takes over (TabModel::remove()).
  ActivateNeighbour,
  // The window keeps going with a Home tab in the place of the closed one.
  ShowHome,
  // The window has nothing left and closes (the application ends with its
  // last window).
  CloseWindow
};

// What follows the removal of a tab. closingWindow: the user closed the
// window (X, Alt+F4, the taskbar, WM_CLOSE), so every tab goes. lastTab: the
// tab was the only one of the window. homePage: the tab was a Home page (not
// a session, connected, connecting, reconnecting or the place of a pinned
// one, nor Settings).
inline AfterTabClosed afterTabClosed(bool closingWindow, bool lastTab, bool homePage)
{
  if (!lastTab) {
    return AfterTabClosed::ActivateNeighbour;
  }
  return homePage || closingWindow ? AfterTabClosed::CloseWindow : AfterTabClosed::ShowHome;
}

} // namespace fsv::shell

#endif // _TAB_CLOSE_POLICY_H_
