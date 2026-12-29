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
// Added for FarSightVNC on 2026-12-29: tab groups (Chrome and Edge style) and
// the order of the tabs when they are dragged, grouped or move between
// windows.
//

#ifndef _TAB_GROUPS_H_
#define _TAB_GROUPS_H_

#include "TabPlacement.h"

#include "gui/d2d/ThemeTokens.h"

#include <cstddef>
#include <vector>

// The rules of the tab groups, without any window so that they can be tested
// (TabGroupsTest.cpp). A tab is described by its kind (TabPlacement.h) and
// the id of its group, 0 when it has none. The rules:
//  - the pinned Home is never in a group, nor is a pinned tab (pinning a tab
//    takes it out of its group, as in Chrome);
//  - the tabs of a group are always next to each other: a tab that joins a
//    group goes to its end, a tab that leaves it goes right after it;
//  - the pinned Home stays first and the pinned tabs stay right after it,
//    whatever is dragged where.
namespace fsv::shell {

// What the rules need to know of a tab.
struct TabSlot
{
  TabKind kind;
  unsigned group;
};

// A tab of this kind can be in a group: a session (or one that waits to
// reconnect) and a new-tab Home. The Settings page stays out, so that a new
// session, which goes after the last session, never lands inside a group.
inline bool canGroup(TabKind kind)
{
  return kind == TabKind::Session || kind == TabKind::NewTabHome;
}

namespace tab_groups_detail {

inline bool pinnedKind(TabKind kind)
{
  return kind == TabKind::PinnedHome || kind == TabKind::PinnedSession;
}

// Index right after the pinned Home and the pinned tabs (skip: a tab that
// does not count).
inline size_t afterPinned(const std::vector<TabSlot> &tabs, size_t skip)
{
  size_t index = 0;
  for (size_t i = 0; i < tabs.size(); i++) {
    if (i != skip && pinnedKind(tabs[i].kind)) {
      index = i + 1;
    }
  }
  return index;
}

} // namespace tab_groups_detail

// First and last index of the tabs of group; false when it has none.
inline bool groupRange(const std::vector<TabSlot> &tabs, unsigned group, size_t *first, size_t *last)
{
  bool found = false;
  for (size_t i = 0; i < tabs.size() && group != 0; i++) {
    if (tabs[i].group == group) {
      if (!found) {
        *first = i;
      }
      *last = i;
      found = true;
    }
  }
  return found;
}

// Where the tab at from goes (TabModel::move()) when it joins group: right
// after the last tab of the group. When the group has no tab yet, the tab
// stays where it is (a new group starts with it). Returns from when the tab
// cannot be grouped.
inline size_t joinGroupIndex(const std::vector<TabSlot> &tabs, size_t from, unsigned group)
{
  if (from >= tabs.size() || !canGroup(tabs[from].kind)) {
    return from;
  }
  size_t first = 0;
  size_t last = 0;
  // The tab does not count: it leaves its place first.
  std::vector<TabSlot> others = tabs;
  others[from].group = 0;
  if (!groupRange(others, group, &first, &last)) {
    return from;
  }
  return last >= from ? last : last + 1;
}

// Where the tab at from goes when it leaves its group: right after the last
// tab of the group, so that the group stays in one piece. A tab that is not
// in a group stays.
inline size_t leaveGroupIndex(const std::vector<TabSlot> &tabs, size_t from)
{
  if (from >= tabs.size() || tabs[from].group == 0) {
    return from;
  }
  size_t first = 0;
  size_t last = 0;
  groupRange(tabs, tabs[from].group, &first, &last);
  return last;
}

// Where a dragged tab may land among the tabs, given where it was dropped
// (an insertion point: 0 is before the first tab, tabs.size() after the
// last one, counted without the dragged tab) and the index it comes from
// (npos: it comes from another window). The pinned Home is never passed; a
// pinned tab stays among the pinned tabs, any other tab stays after them.
// Returns the insertion point, counted without the dragged tab.
inline size_t clampDropIndex(const std::vector<TabSlot> &tabs, size_t from, TabKind kind, size_t drop)
{
  std::vector<TabSlot> others;
  for (size_t i = 0; i < tabs.size(); i++) {
    if (i != from) {
      others.push_back(tabs[i]);
    }
  }
  size_t pinnedEnd = tab_groups_detail::afterPinned(others, static_cast<size_t>(-1));
  size_t homeEnd = !others.empty() && others[0].kind == TabKind::PinnedHome ? 1 : 0;
  if (drop > others.size()) {
    drop = others.size();
  }
  if (kind == TabKind::PinnedSession) {
    if (drop < homeEnd) {
      drop = homeEnd;
    }
    if (drop > pinnedEnd) {
      drop = pinnedEnd;
    }
    return drop;
  }
  return drop < pinnedEnd ? pinnedEnd : drop;
}

// The group a tab dropped at an insertion point (counted without it) joins:
// the group of the tabs on both sides when they share one, else the group of
// the tab under the pointer (hovered: its index among the others, npos for a
// gap), else none. A tab that cannot be grouped joins none.
inline unsigned dropGroup(const std::vector<TabSlot> &others, size_t drop, size_t hovered, TabKind kind)
{
  if (!canGroup(kind)) {
    return 0;
  }
  if (drop > 0 && drop < others.size() && others[drop - 1].group != 0 &&
      others[drop - 1].group == others[drop].group) {
    return others[drop].group;
  }
  if (hovered < others.size()) {
    return others[hovered].group;
  }
  return 0;
}

// The tabs of every group are next to each other (the invariant above).
inline bool groupsContiguous(const std::vector<TabSlot> &tabs)
{
  for (size_t i = 0; i < tabs.size(); i++) {
    if (tabs[i].group == 0) {
      continue;
    }
    for (size_t j = i + 1; j < tabs.size(); j++) {
      if (tabs[j].group == tabs[i].group && tabs[j - 1].group != tabs[i].group) {
        return false;
      }
    }
  }
  return true;
}

// No pinned Home and no pinned tab is in a group.
inline bool pinnedUngrouped(const std::vector<TabSlot> &tabs)
{
  for (const TabSlot &tab : tabs) {
    if (tab.group != 0 && !canGroup(tab.kind)) {
      return false;
    }
  }
  return true;
}

// The tab to activate when group is collapsed while the active tab is in
// it: the first tab after the group, else the last one before it (the
// pinned Home at worst). Returns active when the active tab is not in the
// group.
inline size_t activeAfterCollapse(const std::vector<TabSlot> &tabs, size_t active, unsigned group)
{
  if (active >= tabs.size() || tabs[active].group != group || group == 0) {
    return active;
  }
  size_t first = 0;
  size_t last = 0;
  groupRange(tabs, group, &first, &last);
  if (last + 1 < tabs.size()) {
    return last + 1;
  }
  return first > 0 ? first - 1 : active;
}

// Colors of the groups: a small palette, the same names as Chrome, each with
// a light and a dark version. fill is the label chip and the line under the
// tabs of the group (at least 3:1 on the title bar), text the label on it
// (at least 4.5:1). TabGroupsTest.cpp checks both themes.
enum class GroupColor
{
  Grey,
  Blue,
  Red,
  Yellow,
  Green,
  Pink,
  Purple,
  Cyan,
  Count
};

struct GroupPaint
{
  ThemeColor fill;
  ThemeColor text;
};

inline GroupPaint groupPaint(GroupColor color, bool dark)
{
  static const GroupPaint light[] = {
    { 0x5F6368, 0xFFFFFF },  // Grey
    { 0x1967D2, 0xFFFFFF },  // Blue
    { 0xC5221F, 0xFFFFFF },  // Red
    { 0x8A4B00, 0xFFFFFF },  // Yellow (amber, for contrast)
    { 0x137333, 0xFFFFFF },  // Green
    { 0xB80672, 0xFFFFFF },  // Pink
    { 0x7627BB, 0xFFFFFF },  // Purple
    { 0x00707A, 0xFFFFFF },  // Cyan
  };
  static const GroupPaint darkPaint[] = {
    { 0xBDC1C6, 0x1B1E24 },  // Grey
    { 0x8AB4F8, 0x0B1A33 },  // Blue
    { 0xF28B82, 0x2B0F0C },  // Red
    { 0xFDD663, 0x2A2000 },  // Yellow
    { 0x81C995, 0x0C2414 },  // Green
    { 0xFF8BCB, 0x330A22 },  // Pink
    { 0xC58AF9, 0x220B38 },  // Purple
    { 0x78D9EC, 0x062A31 },  // Cyan
  };
  size_t index = static_cast<size_t>(color);
  if (index >= static_cast<size_t>(GroupColor::Count)) {
    index = 0;
  }
  return dark ? darkPaint[index] : light[index];
}

// The color of the next new group: the first one no group of the window
// uses, in palette order (Grey last, as in Chrome), else they repeat.
inline GroupColor nextGroupColor(const std::vector<GroupColor> &used)
{
  static const GroupColor order[] = { GroupColor::Blue, GroupColor::Red, GroupColor::Yellow,
                                      GroupColor::Green, GroupColor::Pink, GroupColor::Purple,
                                      GroupColor::Cyan, GroupColor::Grey };
  for (GroupColor color : order) {
    bool taken = false;
    for (GroupColor other : used) {
      taken = taken || other == color;
    }
    if (!taken) {
      return color;
    }
  }
  return order[used.size() % (sizeof(order) / sizeof(order[0]))];
}

} // namespace fsv::shell

#endif // _TAB_GROUPS_H_
