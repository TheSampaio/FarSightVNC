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
// Added for FarSightVNC on 2026-12-24: what the user chose to show in the
// title bar and on the Home page.
// Modified for FarSightVNC on 2026-12-28: the parts of Home that can be hidden (HomePart).
// Modified for FarSightVNC on 2026-12-30: the sections of Home, its status bar and the
// Connection options row are hidden until the user shows them (showByDefault()).
//

#ifndef _SHELL_PREFERENCES_H_
#define _SHELL_PREFERENCES_H_

#include "util/winhdr.h"

#include "FavoriteOrder.h"
#include "PinnedTabs.h"

#include <string>

#include <vector>

// Parts of the window the user can hide (right click on the title bar or on
// the connect area of Home, or Settings > Appearance), stored as REG_DWORD
// values (1 shown, 0 hidden; absent: the default of showByDefault()) under
// HKCU\Software\FarSightVNC\Viewer, never in the TightVNC key:
//  - ShowThemeButton: the sun/moon button of the title bar;
//  - ShowConnectionOptions: the "Connection options" row of Home;
//  - the parts of the Home page of HomePart (right click on a section of
//    Home): ShowHomeFavorites and ShowHomeRecent (the Favorites section and
//    the Recent Connections table of the Home view; the Favorites and Recent
//    pages stay), ShowStatusBar (the bar along the bottom of Home),
//    ShowSideFavorites, ShowSideRecent and ShowSideListening (the Favorites
//    and Recent entries and Listening Mode of the side panel).
// The favorites keep a custom order of their own (FavoriteOrder, FavoriteSort).
// The same key keeps the pinned tabs for the next start (REG_MULTI_SZ
// PinnedTabs, PinnedTabs.h); no value when there is none.
namespace ShellPreferences {

bool showThemeButton();
void setShowThemeButton(bool show);
bool showConnectionOptions();
void setShowConnectionOptions(bool show);

// Parts of the Home page that can be hidden.
enum class HomePart
{
  Favorites,
  Recent,
  StatusBar,
  SideFavorites,
  SideRecent,
  SideListening,
  Count
};

// What a user who never chose sees: a clean Home, the address field alone
// (its search still shows the favorites and the recent computers), so the
// Favorites and Recent sections, the status bar and the Connection options
// row are hidden; the side panel entries and the theme button are shown. A
// stored value always wins.
inline bool showByDefault(HomePart part)
{
  return part != HomePart::Favorites && part != HomePart::Recent && part != HomePart::StatusBar;
}
const bool kShowConnectionOptionsByDefault = false;
const bool kShowThemeButtonByDefault = true;

bool showHomePart(HomePart part);
void setShowHomePart(HomePart part, bool show);

// The custom order of the favorites (FavoriteOrder.h): the REG_MULTI_SZ
// FavoriteOrder of computer keys (fsv::hostKey()), no value until the user
// moves a card. The favorites themselves (the Favorites key) are unchanged.
std::vector<std::wstring> loadFavoriteOrder();
void saveFavoriteOrder(const std::vector<std::wstring> &keys);
// How the favorites are sorted: REG_DWORD FavoriteSort, 0 the custom order
// (also when absent), 1 by name, 2 by the last connection.
fsv::shell::FavoriteSort favoriteSort();
void setFavoriteSort(fsv::shell::FavoriteSort sort);// The pinned tabs kept for the next start, in their order (at most
// fsv::shell::kMaxPinnedTabs).
std::vector<fsv::shell::PinnedTab> loadPinnedTabs();
void savePinnedTabs(const std::vector<fsv::shell::PinnedTab> &tabs);

// Message posted to every window of the process when a value changed,
// registered once (not a constant: compare with an if before a switch).
UINT changedMessage();

} // namespace ShellPreferences

#endif // _SHELL_PREFERENCES_H_
