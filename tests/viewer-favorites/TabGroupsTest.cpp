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

// Deterministic test of the order of the tabs with groups, pinned tabs and
// the pinned Home (viewer/shell/TabGroups.h), as the shell applies it to a
// TabModel: joining and leaving a group, dropping a dragged tab, collapsing
// a group, moving tabs between windows and merging a whole window back
// (normalizePinnedHome()), and the contrast of the group colors. No window
// is created.

#include "viewer/shell/TabGroups.h"
#include "viewer/shell/TabModel.h"
#include "viewer/shell/TabPlacement.h"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using fsv::shell::TabKind;
using fsv::shell::TabSlot;

namespace {

// A tab of a window: its name, kind, group and the id its window gave it.
struct GroupTab
{
  GroupTab(char name, TabKind kind, unsigned group, unsigned id) : name(name), kind(kind), group(group), id(id) {}
  char name;
  TabKind kind;
  unsigned group;
  unsigned id;
};

typedef fsv::shell::TabModel<GroupTab> Window;

void add(Window *window, char name, TabKind kind, unsigned group, unsigned id)
{
  window->insert(window->size(), std::unique_ptr<GroupTab>(new GroupTab(name, kind, group, id)));
}

std::vector<TabSlot> slots(const Window &window)
{
  std::vector<TabSlot> result;
  for (size_t i = 0; i < window.size(); i++) {
    result.push_back(TabSlot{ window.at(i)->kind, window.at(i)->group });
  }
  return result;
}

// "H 1a 2a [3]": the names, with the letter of their group, the active one
// in brackets.
std::string names(const Window &window)
{
  std::string text;
  for (size_t i = 0; i < window.size(); i++) {
    const GroupTab *tab = window.at(i);
    bool active = i == window.activeIndex();
    if (i != 0) {
      text += ' ';
    }
    if (active) {
      text += '[';
    }
    text += tab->name;
    if (tab->group != 0) {
      text += static_cast<char>('a' + tab->group - 1);
    }
    if (active) {
      text += ']';
    }
  }
  return text;
}

bool valid(const Window &window)
{
  std::vector<TabSlot> tabs = slots(window);
  size_t homes = 0;
  for (size_t i = 0; i < tabs.size(); i++) {
    homes += tabs[i].kind == TabKind::PinnedHome ? 1 : 0;
  }
  bool homeFirst = homes == 0 || tabs[0].kind == TabKind::PinnedHome;
  return homes <= 1 && homeFirst && fsv::shell::groupsContiguous(tabs) && fsv::shell::pinnedUngrouped(tabs);
}

// The shell's "Add to group": the tab moves to the end of the group.
void joinGroup(Window *window, size_t index, unsigned group)
{
  size_t to = fsv::shell::joinGroupIndex(slots(*window), index, group);
  if (fsv::shell::canGroup(window->at(index)->kind)) {
    window->at(index)->group = group;
    window->move(index, to);
  }
}

// The shell's "Remove from group".
void leaveGroup(Window *window, size_t index)
{
  size_t to = fsv::shell::leaveGroupIndex(slots(*window), index);
  window->at(index)->group = 0;
  window->move(index, to);
}

// The shell's drop of a dragged tab of the same window: drop and hovered are
// counted without the dragged tab.
void dropTab(Window *window, size_t from, size_t drop, size_t hovered)
{
  std::vector<TabSlot> tabs = slots(*window);
  TabKind kind = tabs[from].kind;
  size_t at = fsv::shell::clampDropIndex(tabs, from, kind, drop);
  std::vector<TabSlot> others = tabs;
  others.erase(others.begin() + from);
  window->at(from)->group = fsv::shell::dropGroup(others, at, hovered, kind);
  window->move(from, at);
}

// Moves the tab at from into another window at the insertion point drop (its
// new id from that window), as the shell does when a tab is dropped on the
// tab strip of another window.
void moveTab(Window *source, size_t from, Window *target, size_t drop, unsigned id, size_t hovered)
{
  TabKind kind = source->at(from)->kind;
  std::vector<TabSlot> tabs = slots(*target);
  size_t at = fsv::shell::clampDropIndex(tabs, static_cast<size_t>(-1), kind, drop);
  unsigned group = fsv::shell::dropGroup(tabs, at, hovered, kind);
  std::unique_ptr<GroupTab> tab = source->remove(from);
  tab->id = id;
  tab->group = group;
  target->insert(at, std::move(tab));
}

double channel(unsigned int value)
{
  double c = value / 255.0;
  return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double contrast(ThemeColor a, ThemeColor b)
{
  double la = 0.2126 * channel((a >> 16) & 0xFF) + 0.7152 * channel((a >> 8) & 0xFF) + 0.0722 * channel(a & 0xFF);
  double lb = 0.2126 * channel((b >> 16) & 0xFF) + 0.7152 * channel((b >> 8) & 0xFF) + 0.0722 * channel(b & 0xFF);
  if (la < lb) {
    double t = la;
    la = lb;
    lb = t;
  }
  return (la + 0.05) / (lb + 0.05);
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabGroups(void (*check)(bool, const char *))
{
  using fsv::shell::canGroup;
  check(!canGroup(TabKind::PinnedHome) && !canGroup(TabKind::PinnedSession), "Home and pinned tabs are never grouped");
  check(canGroup(TabKind::Session) && canGroup(TabKind::NewTabHome), "sessions and new-tab Home pages can be grouped");

  // H P | 1 2 3 4: a new group starts on 2, then 4 joins it (moves to its end).
  Window w;
  add(&w, 'H', TabKind::PinnedHome, 0, 1);
  add(&w, 'P', TabKind::PinnedSession, 0, 2);
  add(&w, '1', TabKind::Session, 0, 3);
  add(&w, '2', TabKind::Session, 0, 4);
  add(&w, '3', TabKind::Session, 0, 5);
  add(&w, '4', TabKind::Session, 0, 6);
  w.activate(3);
  joinGroup(&w, 3, 1);
  check(names(w) == "H P 1 [2a] 3 4", "a new group starts where the tab is");
  joinGroup(&w, 5, 1);
  check(names(w) == "H P 1 [2a] 4a 3", "a tab that joins a group goes to its end, the active tab stays");
  check(valid(w), "groups stay contiguous after a join");
  joinGroup(&w, 2, 1);
  check(names(w) == "H P [2a] 4a 1a 3", "a tab before the group joins at its end");
  joinGroup(&w, 0, 1);
  joinGroup(&w, 1, 1);
  check(names(w) == "H P [2a] 4a 1a 3" && valid(w), "Home and pinned tabs cannot join a group");

  // Leaving from the middle keeps the group in one piece.
  leaveGroup(&w, 3);
  check(names(w) == "H P [2a] 1a 4 3" && valid(w), "a tab that leaves goes right after the group");
  leaveGroup(&w, 4);
  check(names(w) == "H P [2a] 1a 4 3", "a tab that is in no group stays");

  // A second group, then dragging.
  joinGroup(&w, 5, 2);
  check(names(w) == "H P [2a] 1a 4 3b" && valid(w), "a second group");
  // Drop 4 between 2 and 1 (both in group a): it joins a.
  dropTab(&w, 4, 3, static_cast<size_t>(-1));
  check(names(w) == "H P [2a] 4a 1a 3b" && valid(w), "a tab dropped inside a group joins it");
  // Drop 1 onto 3 (hovered, group b), after it.
  dropTab(&w, 4, 5, 4);
  check(names(w) == "H P [2a] 4a 3b 1b" && valid(w), "a tab dropped on a tab of a group joins that group");
  // Drop 4 into a gap right after the pinned tab: it leaves its group.
  dropTab(&w, 3, 2, static_cast<size_t>(-1));
  check(names(w) == "H P 4 [2a] 3b 1b" && valid(w), "a tab dropped in a gap leaves its group");
  // A session cannot go before the pinned tabs or before Home.
  dropTab(&w, 2, 0, static_cast<size_t>(-1));
  check(names(w) == "H P 4 [2a] 3b 1b", "a dragged session stays after the pinned tabs");
  // A pinned tab stays among the pinned tabs and after Home.
  dropTab(&w, 1, 5, static_cast<size_t>(-1));
  check(names(w) == "H P 4 [2a] 3b 1b", "a dragged pinned tab stays among the pinned tabs");
  check(fsv::shell::clampDropIndex(slots(w), 1, TabKind::PinnedSession, 0) == 1,
        "a pinned tab never goes before the pinned Home");

  // Collapsing the group of the active tab activates the tab after it.
  std::vector<TabSlot> tabs = slots(w);
  check(fsv::shell::activeAfterCollapse(tabs, 3, 1) == 4, "collapse: the tab after the group takes over");
  check(fsv::shell::activeAfterCollapse(tabs, 2, 1) == 2, "collapse of another group: the active tab stays");
  check(fsv::shell::activeAfterCollapse(tabs, 5, 2) == 3, "collapse of the last group: the tab before it");

  // Detaching 3 (group b) to a new window: its own pinned Home first.
  Window detached;
  add(&detached, 'J', TabKind::PinnedHome, 0, 1);
  moveTab(&w, 4, &detached, 1, 2, static_cast<size_t>(-1));
  check(names(w) == "H P 4 [2a] 1b" && valid(w), "the source keeps its tabs in order");
  check(detached.size() == 2 && detached.at(0)->kind == TabKind::PinnedHome && valid(detached),
        "a detached tab gets a window with one pinned Home at index 0");
  // Re-attaching it onto the strip of the first window, inside group a.
  moveTab(&detached, 1, &w, 4, 7, 3);
  check(names(w) == "H P 4 2a [3a] 1b" && valid(w), "a tab dropped on another window joins the group under it");
  check(detached.size() == 1 && valid(detached), "the window it left keeps its pinned Home");

  // Merging a whole window back: its pinned Home comes too, gets a newer id
  // than the native Home, and normalizePinnedHome() keeps the native one.
  Window other;
  add(&other, 'K', TabKind::PinnedHome, 0, 1);
  add(&other, '5', TabKind::Session, 3, 2);
  add(&other, '6', TabKind::Session, 3, 3);
  other.activate(2);
  unsigned id = 20;
  while (!other.empty()) {
    std::unique_ptr<GroupTab> tab = other.remove(0);
    tab->id = id++;
    // As the shell merges: every tab after the sessions there are (the
    // merged Home too, until normalizePinnedHome()).
    std::vector<TabKind> kinds;
    for (const TabSlot &slot : slots(w)) {
      kinds.push_back(slot.kind);
    }
    TabKind kind = tab->kind == TabKind::PinnedHome ? TabKind::Session : tab->kind;
    w.insert(fsv::shell::newTabIndex(kinds, kind, w.activeIndex()), std::move(tab));
  }
  size_t homesBefore = 0;
  for (size_t i = 0; i < w.size(); i++) {
    homesBefore += w.at(i)->kind == TabKind::PinnedHome ? 1 : 0;
  }
  check(homesBefore == 2, "after the merge the window counts two pinned Home tabs");
  std::vector<std::unique_ptr<GroupTab>> removed = fsv::shell::normalizePinnedHome(
    w, [](const GroupTab &tab) { return tab.kind == TabKind::PinnedHome; },
    [](const GroupTab &tab) { return tab.id; });
  check(removed.size() == 1 && removed[0]->name == 'K', "the most recent pinned Home (the merged one) is removed");
  check(w.at(0)->name == 'H' && valid(w), "the native pinned Home stays at index 0, groups stay contiguous");
  check(names(w) == "H P 4 2a 3a 1b 5c [6c]", "the merged tabs follow the sessions in their order, with their group");

  // Pinning a grouped tab takes it out of its group first (the shell does
  // leaveGroup, then pinTargetIndex()).
  leaveGroup(&w, 4);
  check(w.at(4)->name == '3' && w.at(4)->group == 0 && valid(w), "a tab leaves its group before it is pinned");

  // The colors: every label readable on its chip, every chip visible on the
  // title bar, in both themes.
  bool readable = true;
  bool visible = true;
  for (int c = 0; c < static_cast<int>(fsv::shell::GroupColor::Count); c++) {
    for (int dark = 0; dark < 2; dark++) {
      fsv::shell::GroupPaint paint = fsv::shell::groupPaint(static_cast<fsv::shell::GroupColor>(c), dark != 0);
      const ThemeTokens &theme = dark != 0 ? kDarkTheme : kLightTheme;
      readable = readable && contrast(paint.text, paint.fill) >= 4.5;
      visible = visible && contrast(paint.fill, theme.titleBar) >= 3.0 && contrast(paint.fill, theme.background) >= 3.0;
    }
  }
  check(readable, "group labels: 4.5:1 on their color in both themes");
  check(visible, "group colors: 3:1 on the title bar and the page in both themes");
  std::vector<fsv::shell::GroupColor> used;
  used.push_back(fsv::shell::GroupColor::Blue);
  check(fsv::shell::nextGroupColor(used) == fsv::shell::GroupColor::Red, "a new group takes a color no group uses");
}
