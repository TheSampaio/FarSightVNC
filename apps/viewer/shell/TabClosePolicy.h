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

#ifndef _TAB_CLOSE_POLICY_H_
#define _TAB_CLOSE_POLICY_H_

#include <cstddef>

// What the tabs of a shell window do when a session goes away, without any
// window so that it can be tested. A session opened from Home sits in a tab
// of its own to the right of the Home tab, which stays.
namespace fsv::shell {

enum class AfterSessionClosed
{
  // The neighbour of the closed tab takes over (TabModel::remove()).
  ActivateNeighbour,
  // The Home tab is activated.
  ActivateHome,
  // There is no Home tab: a new one is shown.
  ShowHome
};

// What follows the removal of a session tab. sessionCount counts the sessions
// before the removal (this one included).
inline AfterSessionClosed afterSessionClosed(bool closingFrame, bool wasActive,
                                             size_t sessionCount, bool homeExists)
{
  if (closingFrame) {
    return AfterSessionClosed::ActivateNeighbour;
  }
  if (homeExists && (wasActive || sessionCount == 1)) {
    return AfterSessionClosed::ActivateHome;
  }
  if (!homeExists && sessionCount == 1) {
    return AfterSessionClosed::ShowHome;
  }
  return AfterSessionClosed::ActivateNeighbour;
}

// A session that ended by itself (the server closed it, an error, a cancelled
// reconnection) leaves its tab when the tab was being closed, when it was the
// last session or when there is a Home tab to go back to; otherwise (several
// sessions and no Home) the tab turns into a Home tab. A session that is
// reconnecting always keeps its tab.
inline bool endedSessionLeavesTab(bool reconnecting, bool closing, size_t sessionCount, bool homeExists)
{
  return !reconnecting && (closing || sessionCount == 1 || homeExists);
}

} // namespace fsv::shell

#endif // _TAB_CLOSE_POLICY_H_
