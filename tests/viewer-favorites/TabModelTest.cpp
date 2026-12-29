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
// Modified for FarSightVNC on 2026-12-24: pinned tabs (Home, the pinned
// sessions, the other sessions) and the stored list of pinned tabs
// (viewer/shell/PinnedTabs.h).
// Modified for FarSightVNC on 2026-12-28: the pinned Home and new-tab Home pages
// (TabKind::PinnedHome, TabKind::NewTabHome) and normalizePinnedHome().

#include "viewer/shell/TabModel.h"
#include "viewer/shell/TabPlacement.h"
#include "viewer/shell/PinnedTabs.h"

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

bool isHomeKind(TabKind kind)
{
  return kind == TabKind::PinnedHome || kind == TabKind::NewTabHome;
}

// What ShellWindow::newTab() (Ctrl+T, "+") does: nothing more on a Home tab
// (its address field takes the focus); else a new-tab Home 'N' after the
// sessions, or the pinned Home when the window has none.
void newTab(Shell *shell)
{
  ShellTabStub *active = shell->active();
  if (active != 0 && isHomeKind(active->kind)) {
    return;
  }
  if (indexOf(*shell, 'H') == Shell::npos) {
    open(shell, 'H', TabKind::PinnedHome);
  } else {
    open(shell, 'N', TabKind::NewTabHome);
  }
}

// A connection from the pinned Home: the Home tab is the active one and the
// session opens in a tab of its own.
void connectFromHome(Shell *shell, char name)
{
  shell->activate(indexOf(*shell, 'H'));
  open(shell, name, TabKind::Session);
}

// A connection from the active new-tab Home (ShellWindow::homeConnectTabId()):
// the session takes its place.
void connectInPlace(Shell *shell, char name)
{
  size_t index = shell->activeIndex();
  shell->replace(index, std::unique_ptr<ShellTabStub>(new ShellTabStub(name, TabKind::Session)));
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
    count += shell.at(i)->kind == TabKind::PinnedHome ? 1 : 0;
  }
  return count;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabOrder(void (*check)(bool, const char *))
{
  std::vector<TabKind> none;
  check(fsv::shell::newTabIndex(none, TabKind::PinnedHome, 0) == 0, "Home in an empty shell is the first tab");
  check(fsv::shell::newTabIndex(none, TabKind::Session, 0) == 0, "a session in an empty shell is the first tab");
  check(fsv::shell::newTabIndex(none, TabKind::Page, 0) == 0, "a page in an empty shell is the first tab");

  // The report: Home + client + Home + client. Each connection from Home (the
  // address field, a card, a recent row) opens a tab after the sessions.
  Shell shell;
  open(&shell, 'H', TabKind::PinnedHome);
  connectFromHome(&shell, '1');
  check(names(shell) == " H [1]", "first connection after Home");
  connectFromHome(&shell, '2');
  connectFromHome(&shell, '3');
  check(names(shell) == " H  1  2 [3]", "connections from Home open in order after the sessions");
  // Ctrl+T or "+" on a session: a new-tab Home after the sessions, never a
  // second pinned Home.
  newTab(&shell);
  check(names(shell) == " H  1  2  3 [N]" && homeCount(shell) == 1, "Ctrl+T on a session opens a new-tab Home last");
  newTab(&shell);
  check(names(shell) == " H  1  2  3 [N]", "Ctrl+T on a new-tab Home only focuses its field");
  // Connecting from the new-tab Home: the tab becomes the session.
  connectInPlace(&shell, '4');
  check(names(shell) == " H  1  2  3 [4]" && homeCount(shell) == 1, "a new-tab Home becomes its session");
  // Ctrl+T on the pinned Home changes nothing; a connection from it goes last.
  shell.activate(0);
  newTab(&shell);
  check(names(shell) == "[H] 1  2  3  4 ", "Ctrl+T on the pinned Home only focuses its field");
  connectFromHome(&shell, '5');
  check(names(shell) == " H  1  2  3  4 [5]", "a connection from the pinned Home goes after the last session");
  // A connection that arrives while a session in the middle is active (an
  // incoming connection, a .vnc opened in this window) also goes last.
  shell.activate(1);
  open(&shell, '6', TabKind::Session);
  check(names(shell) == " H  1  2  3  4  5 [6]", "a session opened from another session goes last");

  // Settings stays where it opens (after the active tab); sessions keep their
  // order and never go after Home a second time.
  shell.activate(2);
  open(&shell, 'S', TabKind::Page);
  check(names(shell) == " H  1  2 [S] 3  4  5  6 ", "Settings opens after the active tab");
  connectFromHome(&shell, '7');
  check(names(shell) == " H  1  2  S  3  4  5  6 [7]", "a connection with Settings open goes after the last session");
  // A new-tab Home opened from Settings also goes after the sessions.
  shell.activate(indexOf(shell, 'S'));
  newTab(&shell);
  check(names(shell) == " H  1  2  S  3  4  5  6  7 [N]", "a new-tab Home from Settings goes after the sessions");
  shell.remove(shell.activeIndex());
  check(homeCount(shell) == 1 && shell.at(0)->kind == TabKind::PinnedHome, "one pinned Home, first");

  // A session that ends while Home is there leaves its tab (TabClosePolicy):
  // the order of the others does not change.
  shell.activate(indexOf(shell, '7'));
  shell.remove(indexOf(shell, '3'));
  check(names(shell) == " H  1  2  S  4  5  6 [7]", "an ended session leaves its place");
  // A reconnection keeps the place of the session (TabModel::replace).
  shell.replace(indexOf(shell, '1'), std::unique_ptr<ShellTabStub>(new ShellTabStub('8', TabKind::Session)));
  check(names(shell) == " H  8  2  S  4  5  6 [7]", "a reconnected session keeps its place");

  // A session opened from the command line or a .vnc file: its window adds
  // the pinned Home in front of it (ShellWindow::addMissingPinnedHome()).
  Shell commandLine;
  open(&commandLine, '1', TabKind::Session);
  check(names(commandLine) == "[1]", "a command line session alone");
  commandLine.insert(0, std::unique_ptr<ShellTabStub>(new ShellTabStub('H', TabKind::PinnedHome)));
  commandLine.activate(1);
  check(names(commandLine) == " H [1]", "the pinned Home goes first, the session stays active");
  connectFromHome(&commandLine, '2');
  check(names(commandLine) == " H  1 [2]", "then sessions follow in order");

  // The last session ends by itself in a shell without Home: the tab becomes
  // the pinned Home (ShellWindow::frameSessionEnded()) and moves to the front.
  Shell lone;
  open(&lone, '1', TabKind::Session);
  open(&lone, 'S', TabKind::Page);
  lone.move(1, 0);
  check(names(lone) == "[S] 1 ", "Settings before the only session");
  lone.replace(1, std::unique_ptr<ShellTabStub>(new ShellTabStub('H', TabKind::PinnedHome)));
  lone.move(1, 0);
  check(names(lone) == " H [S]" && homeCount(lone) == 1, "an ended session turns into the one Home tab, first");
}

namespace {

// A tab for normalizePinnedHome(): its kind and its age (the id its window
// gave it; the smaller, the older).
struct AgedTab
{
  AgedTab(char name, TabKind kind, unsigned age) : name(name), kind(kind), age(age) {}
  char name;
  TabKind kind;
  unsigned age;
};

typedef fsv::shell::TabModel<AgedTab> AgedShell;

std::string agedNames(const AgedShell &shell)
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

std::vector<std::unique_ptr<AgedTab>> normalize(AgedShell *shell)
{
  return fsv::shell::normalizePinnedHome(
    *shell, [](const AgedTab &tab) { return tab.kind == TabKind::PinnedHome; },
    [](const AgedTab &tab) { return tab.age; });
}

void addAged(AgedShell *shell, char name, TabKind kind, unsigned age)
{
  shell->insert(shell->size(), std::unique_ptr<AgedTab>(new AgedTab(name, kind, age)));
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testPinnedHomeInvariant(void (*check)(bool, const char *))
{
  // Nothing to do: one pinned Home, first.
  AgedShell one;
  addAged(&one, 'H', TabKind::PinnedHome, 1);
  addAged(&one, '1', TabKind::Session, 2);
  check(normalize(&one).empty() && agedNames(one) == " H [1]", "one pinned Home first: unchanged");

  // No pinned Home: unchanged (the window adds one itself).
  AgedShell none;
  addAged(&none, '1', TabKind::Session, 1);
  addAged(&none, 'N', TabKind::NewTabHome, 2);
  check(normalize(&none).empty() && agedNames(none) == " 1 [N]", "no pinned Home: unchanged");

  // One pinned Home that is not first moves to the front; the active tab stays.
  AgedShell moved;
  addAged(&moved, '1', TabKind::Session, 2);
  addAged(&moved, 'H', TabKind::PinnedHome, 1);
  addAged(&moved, '2', TabKind::Session, 3);
  check(normalize(&moved).empty() && agedNames(moved) == " H  1 [2]", "the pinned Home moves to index 0");

  // Two windows joined (part 2: a detached window coming back): the native,
  // oldest Home stays first, the newer one goes; sessions keep their order.
  AgedShell joined;
  addAged(&joined, 'H', TabKind::PinnedHome, 1);
  addAged(&joined, '1', TabKind::Session, 2);
  addAged(&joined, 'J', TabKind::PinnedHome, 7);
  addAged(&joined, '2', TabKind::Session, 8);
  std::vector<std::unique_ptr<AgedTab>> gone = normalize(&joined);
  check(gone.size() == 1 && gone[0]->name == 'J', "the newer pinned Home is removed and returned");
  check(agedNames(joined) == " H  1 [2]", "the oldest pinned Home stays first, the active tab stays");

  // The older Home came in second: it is the one kept, moved to the front.
  AgedShell older;
  addAged(&older, 'J', TabKind::PinnedHome, 9);
  addAged(&older, '1', TabKind::Session, 10);
  addAged(&older, 'H', TabKind::PinnedHome, 3);
  addAged(&older, '2', TabKind::Session, 4);
  older.activate(0);
  gone = normalize(&older);
  check(gone.size() == 1 && gone[0]->name == 'J', "the most recent Home goes even when it is first");
  check(agedNames(older) == "[H] 1  2 ", "the removed Home was active: the kept Home becomes active");

  // Three pinned Home pages: the two newer ones go, most recent first.
  AgedShell three;
  addAged(&three, 'A', TabKind::PinnedHome, 5);
  addAged(&three, 'B', TabKind::PinnedHome, 2);
  addAged(&three, 'N', TabKind::NewTabHome, 6);
  addAged(&three, 'C', TabKind::PinnedHome, 8);
  three.activate(1);
  gone = normalize(&three);
  check(gone.size() == 2 && gone[0]->name == 'C' && gone[1]->name == 'A',
        "every extra pinned Home goes, the most recent first");
  check(agedNames(three) == "[B] N " && three.at(0)->kind == TabKind::PinnedHome,
        "exactly one pinned Home is left, first and active; a new-tab Home stays");
}
namespace {

// What ShellWindow::togglePin() does: the kind changes, then the tab moves.
void togglePin(Shell *shell, char name)
{
  size_t from = indexOf(*shell, name);
  std::vector<TabKind> kinds;
  for (size_t i = 0; i < shell->size(); i++) {
    kinds.push_back(shell->at(i)->kind);
  }
  size_t to = fsv::shell::pinTargetIndex(kinds, from);
  ShellTabStub *tab = shell->at(from);
  tab->kind = tab->kind == TabKind::PinnedSession ? TabKind::Session : TabKind::PinnedSession;
  shell->move(from, to);
}

bool pinnedFirst(const Shell &shell)
{
  // Home, then the pinned sessions, then the rest.
  bool unpinnedSeen = false;
  for (size_t i = 0; i < shell.size(); i++) {
    TabKind kind = shell.at(i)->kind;
    if (kind == TabKind::PinnedHome && i != 0) {
      return false;
    }
    if (kind == TabKind::PinnedSession && unpinnedSeen) {
      return false;
    }
    if (kind == TabKind::Session) {
      unpinnedSeen = true;
    }
  }
  return true;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabPins(void (*check)(bool, const char *))
{
  std::vector<TabKind> empty;
  check(fsv::shell::pinTargetIndex(empty, 0) == 0, "pinning nothing changes nothing");

  Shell shell;
  open(&shell, 'H', TabKind::PinnedHome);
  connectFromHome(&shell, '1');
  connectFromHome(&shell, '2');
  connectFromHome(&shell, '3');
  check(names(shell) == " H  1  2 [3]", "three sessions after Home");
  // Pinning the last session moves it right after Home; it stays active.
  togglePin(&shell, '3');
  check(names(shell) == " H [3] 1  2 " && pinnedFirst(shell), "a pinned tab goes right after Home");
  // A second pin joins the end of the pinned tabs.
  togglePin(&shell, '2');
  check(names(shell) == " H [3] 2  1 " && pinnedFirst(shell), "the next pinned tab goes after the pinned ones");
  // Pinning a tab that is already in place does not move it.
  togglePin(&shell, '1');
  check(names(shell) == " H [3] 2  1 " && shell.at(3)->kind == TabKind::PinnedSession,
        "pinning the first unpinned tab keeps its place");
  togglePin(&shell, '1');
  check(names(shell) == " H [3] 2  1 " && shell.at(3)->kind == TabKind::Session,
        "unpinning the last pinned tab keeps its place");
  // A new session goes after the last session, never among the pinned ones.
  connectFromHome(&shell, '4');
  check(names(shell) == " H  3  2  1 [4]" && pinnedFirst(shell), "a new session goes after the unpinned ones");
  shell.activate(indexOf(shell, '3'));
  open(&shell, '5', TabKind::Session);
  check(names(shell) == " H  3  2  1  4 [5]", "a session opened from a pinned tab goes last");
  // Unpinning the first pinned tab makes it the first unpinned one.
  togglePin(&shell, '3');
  check(names(shell) == " H  2  3  1  4 [5]" && pinnedFirst(shell),
        "an unpinned tab becomes the first after the pinned ones");
  // Settings never opens between Home and the pinned tabs.
  shell.activate(0);
  open(&shell, 'S', TabKind::Page);
  check(names(shell) == " H  2 [S] 3  1  4  5 " && pinnedFirst(shell),
        "Settings opened from Home goes after the pinned tabs");
  // Pinned tabs restored at start up go after Home and the pinned ones.
  open(&shell, 'P', TabKind::PinnedSession);
  check(names(shell) == " H  2 [P] S  3  1  4  5 " && pinnedFirst(shell),
        "a restored pinned tab goes after the pinned ones");
  // A pinned session that reconnects keeps its place (TabModel::replace).
  shell.replace(indexOf(shell, '2'), std::unique_ptr<ShellTabStub>(new ShellTabStub('7', TabKind::PinnedSession)));
  check(names(shell) == " H  7 [P] S  3  1  4  5 ", "a reconnected pinned session keeps its place");
  // Closing a pinned tab (its menu) leaves the order of the others.
  shell.remove(indexOf(shell, '7'));
  check(names(shell) == " H [P] S  3  1  4  5 " && pinnedFirst(shell), "a closed pinned tab leaves its place");
  // Without Home (a command line window) pinned tabs come first.
  Shell commandLine;
  open(&commandLine, '1', TabKind::Session);
  open(&commandLine, '2', TabKind::Session);
  togglePin(&commandLine, '2');
  check(names(commandLine) == "[2] 1 " && pinnedFirst(commandLine), "without Home the pinned tab is first");
  newTab(&commandLine);
  check(names(commandLine) == "[H] 2  1 " && pinnedFirst(commandLine), "Home still goes first, before the pinned tab");

  // The stored list (REG_MULTI_SZ "host<TAB>title").
  using fsv::shell::PinnedTab;
  std::vector<PinnedTab> tabs;
  tabs.push_back(PinnedTab{ L"127.0.0.1::5921", L"Kellvyn (DT1)" });
  tabs.push_back(PinnedTab{ L"nds-004", L"NDS-004" });
  std::wstring value = fsv::shell::formatPinnedTabs(tabs);
  check(value == std::wstring(L"127.0.0.1::5921\tKellvyn (DT1)\0nds-004\tNDS-004\0\0", 47),
        "the stored value is host, tab, title, NUL per tab, and a final NUL");
  std::vector<PinnedTab> back = fsv::shell::parsePinnedTabs(value.c_str(), value.size());
  check(back.size() == 2 && back[0].host == L"127.0.0.1::5921" && back[0].title == L"Kellvyn (DT1)" &&
        back[1].host == L"nds-004" && back[1].title == L"NDS-004", "the stored value reads back");
  check(fsv::shell::formatPinnedTabs(std::vector<PinnedTab>()) == std::wstring(L"\0", 1),
        "no pinned tab: an empty list");
  check(fsv::shell::parsePinnedTabs(L"", 0).empty(), "an empty value has no tab");
  check(fsv::shell::parsePinnedTabs(0, 0).empty(), "no value has no tab");
  const wchar_t noTitle[] = L"host-a\0";
  std::vector<PinnedTab> bare = fsv::shell::parsePinnedTabs(noTitle, 7);
  check(bare.size() == 1 && bare[0].host == L"host-a" && bare[0].title.empty(), "an entry without a title");
  const wchar_t noFinal[] = L"host-a\tA";
  check(fsv::shell::parsePinnedTabs(noFinal, 8).size() == 1, "a value without its final NUL still reads");
  std::vector<PinnedTab> messy;
  messy.push_back(PinnedTab{ L"  pc1  ", L" One\x0001two " });
  messy.push_back(PinnedTab{ L"PC1", L"again" });
  messy.push_back(PinnedTab{ L"", L"no host" });
  messy.push_back(PinnedTab{ L"two words", L"bad host" });
  messy.push_back(PinnedTab{ std::wstring(300, L'h'), L"too long" });
  messy.push_back(PinnedTab{ L"pc2", std::wstring(200, L't') });
  std::vector<PinnedTab> clean = fsv::shell::normalizePinnedTabs(messy);
  check(clean.size() == 2 && clean[0].host == L"pc1" && clean[0].title == L"One two" &&
        clean[1].host == L"pc2" && clean[1].title.size() == fsv::shell::kMaxPinnedTitle,
        "hosts cleaned, repeated, empty, spaced and long hosts dropped, titles cleaned and cut");
  std::vector<PinnedTab> many;
  for (int i = 0; i < 40; i++) {
    many.push_back(PinnedTab{ L"host" + std::to_wstring(i), L"" });
  }
  check(fsv::shell::normalizePinnedTabs(many).size() == fsv::shell::kMaxPinnedTabs,
        "at most kMaxPinnedTabs are kept");
}
