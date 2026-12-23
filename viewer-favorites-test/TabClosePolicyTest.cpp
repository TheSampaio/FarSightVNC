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

// Deterministic test of what the tabs do when a session goes away
// (tvnviewer/shell/TabClosePolicy.h). No window is created.

#include "tvnviewer/shell/TabClosePolicy.h"

using fsv::shell::afterSessionClosed;
using fsv::shell::AfterSessionClosed;
using fsv::shell::endedSessionLeavesTab;

// Called by main() of FavoritesTest.cpp with its check().
void testTabClosePolicy(void (*check)(bool, const char *))
{
  // Home, A, B with B active: closing the active session goes back to Home.
  check(afterSessionClosed(false, true, 2, true) == AfterSessionClosed::ActivateHome,
        "closing the active session with a Home tab activates Home");
  check(afterSessionClosed(false, true, 1, true) == AfterSessionClosed::ActivateHome,
        "closing the only session with a Home tab activates Home");
  // Closing a session in the background changes nothing for the active tab.
  check(afterSessionClosed(false, false, 2, true) == AfterSessionClosed::ActivateNeighbour,
        "closing a background session keeps the active tab");
  // The last session, closed in the background, still brings Home forward.
  check(afterSessionClosed(false, false, 1, true) == AfterSessionClosed::ActivateHome,
        "the last session closed in the background activates Home");
  // No Home tab: a Home is shown only when no session is left.
  check(afterSessionClosed(false, true, 1, false) == AfterSessionClosed::ShowHome,
        "the last session without a Home tab shows Home");
  check(afterSessionClosed(false, true, 2, false) == AfterSessionClosed::ActivateNeighbour,
        "another session takes over when there is no Home tab");
  // Closing the frame closes every tab and must not open Home.
  check(afterSessionClosed(true, true, 1, true) == AfterSessionClosed::ActivateNeighbour,
        "closing the frame never goes Home");
  check(afterSessionClosed(true, true, 1, false) == AfterSessionClosed::ActivateNeighbour,
        "closing the frame never shows Home");

  // A session that ends by itself.
  check(endedSessionLeavesTab(false, false, 1, false), "the last session that ends leaves its tab");
  check(endedSessionLeavesTab(false, false, 3, true), "a session that ends leaves its tab for Home");
  check(!endedSessionLeavesTab(false, false, 3, false), "several sessions and no Home: the tab turns into Home");
  check(endedSessionLeavesTab(false, true, 3, false), "a tab being closed leaves");
  check(!endedSessionLeavesTab(true, false, 1, true), "a reconnecting session keeps its tab");
  check(!endedSessionLeavesTab(true, true, 1, true), "reconnecting wins over the rest");
}
