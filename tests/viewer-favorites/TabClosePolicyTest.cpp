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

// Deterministic test of what the tabs do when one of them goes away
// (viewer/shell/TabClosePolicy.h), as the shell applies it to a TabModel.
// No window is created.
// Modified for FarSightVNC on 2026-12-30: the browser model (afterTabClosed()).

#include "viewer/shell/TabClosePolicy.h"
#include "viewer/shell/TabModel.h"

#include <memory>
#include <string>

using fsv::shell::afterTabClosed;
using fsv::shell::AfterTabClosed;

namespace {

// A tab: its name and whether it is a Home page (H and digits for sessions,
// S for Settings).
struct CloseTab
{
  CloseTab(char name, bool home) : name(name), home(home) {}
  char name;
  bool home;
};

typedef fsv::shell::TabModel<CloseTab> Window;

void add(Window *window, char name, bool home = false)
{
  window->insert(window->size(), std::unique_ptr<CloseTab>(new CloseTab(name, home)));
}

std::string names(const Window &window)
{
  std::string text;
  for (size_t i = 0; i < window.size(); i++) {
    bool active = i == window.activeIndex();
    text += active ? '[' : ' ';
    text += window.at(i)->name;
    text += active ? ']' : ' ';
  }
  return text;
}

// What ShellWindow::removeTab() does: returns what happened to the window
// (false: it closed).
bool closeTab(Window *window, size_t index, bool closingWindow)
{
  AfterTabClosed next = afterTabClosed(closingWindow, window->size() == 1, window->at(index)->home);
  window->remove(index);
  if (next == AfterTabClosed::ShowHome) {
    add(window, 'H', true);
  }
  return next != AfterTabClosed::CloseWindow;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabClosePolicy(void (*check)(bool, const char *))
{
  // The rule itself.
  check(afterTabClosed(false, false, false) == AfterTabClosed::ActivateNeighbour,
        "a session with other tabs: the neighbour takes over");
  check(afterTabClosed(false, false, true) == AfterTabClosed::ActivateNeighbour,
        "a Home tab with other tabs: the neighbour takes over");
  check(afterTabClosed(false, true, false) == AfterTabClosed::ShowHome,
        "the only tab, a session: the window turns into Home");
  check(afterTabClosed(false, true, true) == AfterTabClosed::CloseWindow,
        "the only tab, a Home tab: the window closes");
  check(afterTabClosed(true, true, false) == AfterTabClosed::CloseWindow,
        "closing the window never brings Home back");
  check(afterTabClosed(true, false, false) == AfterTabClosed::ActivateNeighbour,
        "closing the window: the tabs go one after the other");

  // A window with one session: closing it gives Home, closing Home closes the
  // window (the application ends with its last window).
  Window one;
  add(&one, '1');
  check(closeTab(&one, 0, false) && names(one) == "[H]", "the last session tab turns into Home");
  check(!closeTab(&one, 0, false) && one.empty(), "the last Home tab closes the window");

  // Two sessions: the first one closes normally, the second one gives Home.
  Window two;
  add(&two, '1');
  add(&two, '2');
  check(closeTab(&two, 1, false) && names(two) == "[1]", "with another tab a session just closes");
  check(closeTab(&two, 0, false) && names(two) == "[H]", "then the last one turns into Home");

  // A Home tab next to a session closes like any tab.
  Window mixed;
  add(&mixed, '1');
  add(&mixed, 'H', true);
  check(closeTab(&mixed, 1, false) && names(mixed) == "[1]", "a Home tab with a session just closes");

  // Settings alone: Home comes back (its Back button never closes a window).
  Window settings;
  add(&settings, 'S');
  check(closeTab(&settings, 0, false) && names(settings) == "[H]", "the only Settings tab turns into Home");

  // The window is closed (X, Alt+F4, the taskbar): every tab goes, the last
  // one takes the window, no Home is brought back.
  Window closing;
  add(&closing, 'H', true);
  add(&closing, '1');
  add(&closing, '2');
  bool open = true;
  while (open && !closing.empty()) {
    open = closeTab(&closing, closing.size() - 1, true);
  }
  check(!open && closing.empty(), "closing the window closes every tab and the window");
}
