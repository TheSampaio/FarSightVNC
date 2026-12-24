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
//

#ifndef _TAB_PLACEMENT_H_
#define _TAB_PLACEMENT_H_

#include <cstddef>
#include <vector>

namespace fsv::shell {

// What a tab of a shell window shows, for the order of the tabs.
enum class TabKind
{
  Home,
  Session,
  // Any other page (Settings).
  Page
};

// Index at which a new tab of kind goes, given the kinds of the tabs there
// are and the index of the active one:
//  - Home is always the first tab;
//  - a session goes after the last session, or right after Home when there
//    is no session yet, or first when there is neither (a session opened
//    from the command line has no Home), so sessions keep the order in which
//    they were opened whatever tab is active;
//  - any other page goes right after the active tab, as before.
inline size_t newTabIndex(const std::vector<TabKind> &tabs, TabKind kind, size_t active)
{
  if (kind == TabKind::Home) {
    return 0;
  }
  if (kind == TabKind::Session) {
    size_t index = 0;
    for (size_t i = 0; i < tabs.size(); i++) {
      if (tabs[i] == TabKind::Session || tabs[i] == TabKind::Home) {
        index = i + 1;
      }
    }
    return index;
  }
  return tabs.empty() ? 0 : (active < tabs.size() ? active + 1 : tabs.size());
}

} // namespace fsv::shell

#endif // _TAB_PLACEMENT_H_
