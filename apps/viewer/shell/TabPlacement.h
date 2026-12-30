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
// Added for FarSightVNC on 2026-12-24: the order of the tabs of a shell
// window (Home first, sessions in the order they were opened).
// Modified for FarSightVNC on 2026-12-24: pinned sessions, right after Home
// (pinTargetIndex()).
// Modified for FarSightVNC on 2026-12-28: one pinned Home per window and new-tab Home pages
// (TabKind::PinnedHome, TabKind::NewTabHome, normalizePinnedHome()).
// Modified for FarSightVNC on 2026-12-30: the browser model: no pinned Home, any
// number of Home tabs (TabKind::Home), new tabs at the end.
//

#ifndef _TAB_PLACEMENT_H_
#define _TAB_PLACEMENT_H_

#include <cstddef>
#include <vector>

namespace fsv::shell {

// What a tab of a shell window shows, for the order of the tabs.
enum class TabKind
{
  // A Home page ("+", Ctrl+T, a new window): an ordinary tab that becomes
  // the session when the user connects from it.
  Home,
  Session,
  // Any other page (Settings).
  Page,
  // A pinned session, or the pinned place of one that is not connected.
  PinnedSession
};

namespace tab_placement_detail {

// Index right after the last pinned session, 0 without any; skip is a tab
// that does not count (npos: none).
inline size_t afterPinned(const std::vector<TabKind> &tabs, size_t skip)
{
  size_t index = 0;
  for (size_t i = 0; i < tabs.size(); i++) {
    if (i != skip && tabs[i] == TabKind::PinnedSession) {
      index = i + 1;
    }
  }
  return index;
}

} // namespace tab_placement_detail

// Index at which a new tab of kind goes, given the kinds of the tabs there
// are and the index of the active one, as in a browser:
//  - a pinned session (restored at start up) goes after the pinned ones;
//  - a Home tab ("+", Ctrl+T) and a session (an incoming connection, a
//    session opened in this window) go at the end, so the tabs keep the
//    order in which they were opened whatever tab is active;
//  - any other page goes right after the active tab, but never among the
//    pinned sessions.
inline size_t newTabIndex(const std::vector<TabKind> &tabs, TabKind kind, size_t active)
{
  if (kind == TabKind::PinnedSession) {
    return tab_placement_detail::afterPinned(tabs, static_cast<size_t>(-1));
  }
  if (kind == TabKind::Session || kind == TabKind::Home) {
    return tabs.size();
  }
  size_t index = tabs.empty() ? 0 : (active < tabs.size() ? active + 1 : tabs.size());
  size_t pinned = tab_placement_detail::afterPinned(tabs, static_cast<size_t>(-1));
  return index < pinned ? pinned : index;
}

// Where the tab at from goes (TabModel::move()) when it is pinned or
// unpinned, given the kinds of the tabs before the change: right after the
// other pinned sessions. A tab that is pinned joins the end of the pinned
// ones; a tab that is unpinned becomes the first one after them, as in a
// browser. Returns from when from is out of range.
inline size_t pinTargetIndex(const std::vector<TabKind> &tabs, size_t from)
{
  if (from >= tabs.size()) {
    return from;
  }
  size_t after = tab_placement_detail::afterPinned(tabs, from);
  // The tab leaves its place first: the tabs after it move one to the left.
  return after > from ? after - 1 : after;
}

} // namespace fsv::shell

#endif // _TAB_PLACEMENT_H_
