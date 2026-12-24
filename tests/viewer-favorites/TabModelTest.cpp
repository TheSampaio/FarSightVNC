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

// Deterministic test for the tabs of a shell window (viewer/shell/
// TabModel.h): insertion after the active tab, removal and the choice of the
// next active tab, replacement, activation and cycling. No window is created.
// Modified for FarSightVNC on 2026-12-24: also the order of the tabs
// (viewer/shell/TabPlacement.h): one Home tab, always first, and sessions in
// the order in which they were opened.

#include "viewer/shell/TabModel.h"
#include "viewer/shell/TabPlacement.h"

#include <memory>
#include <string>

namespace {

struct FakeTab
{
  explicit FakeTab(int number) : id(number) {}
  int id;
};

typedef fsv::shell::TabModel<FakeTab> Model;

std::unique_ptr<FakeTab> tab(int id)
{
  return std::unique_ptr<FakeTab>(new FakeTab(id));
}

// Ids of the tabs in order, the active one in brackets: " 1 [2] 3 ".
std::string order(const Model &model)
{
  std::string text;
  for (size_t i = 0; i < model.size(); i++) {
    bool active = i == model.activeIndex();
    text += active ? '[' : ' ';
    text += static_cast<char>('0' + model.at(i)->id);
    text += active ? ']' : ' ';
  }
  return text;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabModel(void (*check)(bool, const char *))
{
  Model model;
  check(model.empty() && model.size() == 0, "new model is empty");
  check(model.active() == 0 && model.activeIndex() == Model::npos, "empty model has no active tab");
  check(!model.activate(0), "cannot activate in an empty model");
  check(model.remove(0) == nullptr, "remove from an empty model returns null");
  model.activateNext();
  check(model.active() == 0, "cycling an empty model does nothing");

  // Add: the first tab, then each new one right after the active tab.
  check(model.add(tab(1)) == 0, "first tab has index 0");
  check(order(model) == "[1]", "first tab is active");
  check(model.add(tab(2)) == 1, "second tab goes after the first");
  check(order(model) == " 1 [2]", "new tab is activated");
  check(model.activate(0), "activate the first tab");
  check(model.add(tab(3)) == 1, "new tab goes right after the active tab, not at the end");
  check(order(model) == " 1 [3] 2 ", "tab inserted in the middle is active");
  check(model.indexOf(model.at(2)) == 2 && model.indexOf(model.at(0)) == 0, "indexOf finds a tab");
  FakeTab stranger(9);
  check(model.indexOf(&stranger) == Model::npos, "indexOf of a foreign tab is npos");

  // Activate.
  check(!model.activate(3), "activate out of range fails");
  check(order(model) == " 1 [3] 2 ", "a failed activation keeps the active tab");
  check(model.activate(2) && model.active()->id == 2, "activate by index");

  // Cycling wraps around.
  model.activateNext();
  check(model.activeIndex() == 0, "next wraps to the first tab");
  model.activatePrevious();
  check(model.activeIndex() == 2, "previous wraps to the last tab");
  model.activatePrevious();
  check(model.activeIndex() == 1, "previous moves left");
  Model single;
  single.add(tab(1));
  single.activateNext();
  single.activatePrevious();
  check(single.activeIndex() == 0, "cycling one tab keeps it");

  // Remove: a tab before the active one keeps the same tab active.
  model.clear();
  for (int i = 1; i <= 4; i++) {
    model.add(tab(i));
  }
  model.activate(2);
  check(order(model) == " 1  2 [3] 4 ", "four tabs, third active");
  std::unique_ptr<FakeTab> removed = model.remove(0);
  check(removed != nullptr && removed->id == 1, "remove returns the tab");
  check(order(model) == " 2 [3] 4 ", "removing a tab before the active one keeps the active tab");
  // A tab after the active one.
  model.remove(2);
  check(order(model) == " 2 [3]", "removing a tab after the active one keeps the active tab");
  // The active tab: the right neighbour, else the left one.
  model.add(tab(5));
  model.activate(1);
  check(order(model) == " 2 [3] 5 ", "tabs 2, 3, 5 with 3 active");
  model.remove(1);
  check(order(model) == " 2 [5]", "removing the active tab activates the right neighbour");
  model.remove(1);
  check(order(model) == "[2]", "removing the active last tab activates the left neighbour");
  model.remove(0);
  check(model.empty() && model.active() == 0, "removing the only tab empties the model");
  check(model.remove(0) == nullptr, "nothing left to remove");

  // Remove out of range changes nothing.
  model.add(tab(1));
  model.add(tab(2));
  check(model.remove(5) == nullptr && model.size() == 2, "remove out of range does nothing");
  check(order(model) == " 1 [2]", "out of range remove keeps the active tab");

  // Replace keeps the position and the active index.
  std::unique_ptr<FakeTab> old = model.replace(0, tab(7));
  check(old != nullptr && old->id == 1, "replace returns the old tab");
  check(order(model) == " 7 [2]", "replace keeps the order and the active tab");
  old = model.replace(1, tab(8));
  check(order(model) == " 7 [8]", "replace of the active tab keeps it active");
  check(model.replace(4, tab(6)) == nullptr && model.size() == 2, "replace out of range does nothing");

  model.clear();
  check(model.empty() && model.activeIndex() == Model::npos, "clear empties the model");

  // Insert at an index, and move.
  model.add(tab(1));
  model.add(tab(2));
  check(model.insert(0, tab(3)) == 0 && order(model) == "[3] 1  2 ", "insert at the start activates the tab");
  check(model.insert(9, tab(4)) == 3 && order(model) == " 3  1  2 [4]", "insert past the end appends");
  check(model.move(3, 0) && order(model) == "[4] 3  1  2 ", "move keeps the moved tab active");
  model.activate(2);
  check(model.move(0, 3) && order(model) == " 3 [1] 2  4 ", "move keeps another active tab active");
  check(!model.move(4, 0) && !model.move(0, 4) && order(model) == " 3 [1] 2  4 ",
        "move out of range does nothing");
}

namespace {

using fsv::shell::TabKind;

// A tab of a shell for the order checks: H is Home, S Settings, digits are
// sessions in the order they were opened.
struct ShellTabStub
{
  ShellTabStub(char name, TabKind kind) : name(name), kind(kind) {}
  char name;
  TabKind kind;
};

typedef fsv::shell::TabModel<ShellTabStub> Shell;

// What ShellWindow::insertTab() does with a new tab.
void open(Shell *shell, char name, TabKind kind)
{
  std::vector<TabKind> kinds;
  for (size_t i = 0; i < shell->size(); i++) {
    kinds.push_back(shell->at(i)->kind);
  }
  shell->insert(fsv::shell::newTabIndex(kinds, kind, shell->activeIndex()),
                std::unique_ptr<ShellTabStub>(new ShellTabStub(name, kind)));
}

size_t indexOf(const Shell &shell, char name)
{
  for (size_t i = 0; i < shell.size(); i++) {
    if (shell.at(i)->name == name) {
      return i;
    }
  }
  return Shell::npos;
}

// What ShellWindow::newTab() (Ctrl+T, "+") does.
void newTab(Shell *shell)
{
  size_t home = indexOf(*shell, 'H');
  if (home == Shell::npos) {
    open(shell, 'H', TabKind::Home);
  } else {
    shell->activate(home);
  }
}

// A connection from the Home page: the Home tab is the active one.
void connectFromHome(Shell *shell, char name)
{
  shell->activate(indexOf(*shell, 'H'));
  open(shell, name, TabKind::Session);
}

std::string names(const Shell &shell)
{
  std::string text;
  for (size_t i = 0; i < shell.size(); i++) {
    bool active = i == shell.activeIndex();
    text += active ? '[' : ' ';
    text += shell.at(i)->name;
    text += active ? ']' : ' ';
  }
  return text;
}

size_t homeCount(const Shell &shell)
{
  size_t count = 0;
  for (size_t i = 0; i < shell.size(); i++) {
    count += shell.at(i)->kind == TabKind::Home ? 1 : 0;
  }
  return count;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabOrder(void (*check)(bool, const char *))
{
  std::vector<TabKind> none;
  check(fsv::shell::newTabIndex(none, TabKind::Home, 0) == 0, "Home in an empty shell is the first tab");
  check(fsv::shell::newTabIndex(none, TabKind::Session, 0) == 0, "a session in an empty shell is the first tab");
  check(fsv::shell::newTabIndex(none, TabKind::Page, 0) == 0, "a page in an empty shell is the first tab");

  // The report: Home + client + Home + client. Each connection from Home (the
  // address field, a card, a recent row) opens a tab after the sessions.
  Shell shell;
  open(&shell, 'H', TabKind::Home);
  connectFromHome(&shell, '1');
  check(names(shell) == " H [1]", "first connection after Home");
  connectFromHome(&shell, '2');
  connectFromHome(&shell, '3');
  check(names(shell) == " H  1  2 [3]", "connections from Home open in order after the sessions");
  // Ctrl+T or "+" on a session: the one Home tab, never a second one.
  newTab(&shell);
  check(names(shell) == "[H] 1  2  3 " && homeCount(shell) == 1, "Ctrl+T shows the existing Home tab");
  connectFromHome(&shell, '4');
  check(names(shell) == " H  1  2  3 [4]", "a connection after Ctrl+T goes after the last session");
  // A connection that arrives while a session in the middle is active (an
  // incoming connection, a .vnc opened in this window) also goes last.
  shell.activate(1);
  open(&shell, '5', TabKind::Session);
  check(names(shell) == " H  1  2  3  4 [5]", "a session opened from another session goes last");

  // Settings stays where it opens (after the active tab); sessions keep their
  // order and never go after Home a second time.
  shell.activate(2);
  open(&shell, 'S', TabKind::Page);
  check(names(shell) == " H  1  2 [S] 3  4  5 ", "Settings opens after the active tab");
  connectFromHome(&shell, '6');
  check(names(shell) == " H  1  2  S  3  4  5 [6]", "a connection with Settings open goes after the last session");
  check(homeCount(shell) == 1 && shell.at(0)->kind == TabKind::Home, "one Home tab, first");

  // A session that ends while Home is there leaves its tab (TabClosePolicy):
  // the order of the others does not change.
  shell.remove(indexOf(shell, '3'));
  check(names(shell) == " H  1  2  S  4  5 [6]", "an ended session leaves its place");
  // A reconnection keeps the place of the session (TabModel::replace).
  shell.replace(indexOf(shell, '1'), std::unique_ptr<ShellTabStub>(new ShellTabStub('7', TabKind::Session)));
  check(names(shell) == " H  7  2  S  4  5 [6]", "a reconnected session keeps its place");

  // The user closed the Home tab: Ctrl+T brings it back first.
  shell.remove(0);
  check(homeCount(shell) == 0, "Home closed");
  newTab(&shell);
  check(names(shell) == "[H] 7  2  S  4  5  6 " && homeCount(shell) == 1, "Ctrl+T adds Home back as the first tab");

  // A session opened from the command line or a .vnc file has a shell of its
  // own without Home; Home comes first when the user asks for it.
  Shell commandLine;
  open(&commandLine, '1', TabKind::Session);
  check(names(commandLine) == "[1]", "a command line session alone");
  newTab(&commandLine);
  check(names(commandLine) == "[H] 1 ", "Ctrl+T in a command line shell puts Home first");
  connectFromHome(&commandLine, '2');
  check(names(commandLine) == " H  1 [2]", "then sessions follow in order");

  // The last session ends by itself in a shell without Home: the tab becomes
  // the Home tab (ShellWindow::frameSessionEnded()) and moves to the front.
  Shell lone;
  open(&lone, '1', TabKind::Session);
  open(&lone, 'S', TabKind::Page);
  lone.move(1, 0);
  check(names(lone) == "[S] 1 ", "Settings before the only session");
  lone.replace(1, std::unique_ptr<ShellTabStub>(new ShellTabStub('H', TabKind::Home)));
  lone.move(1, 0);
  check(names(lone) == " H [S]" && homeCount(lone) == 1, "an ended session turns into the one Home tab, first");
}
