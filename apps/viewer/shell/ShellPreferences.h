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
//

#ifndef _SHELL_PREFERENCES_H_
#define _SHELL_PREFERENCES_H_

#include "util/winhdr.h"

// Parts of the window the user can hide (right click on the title bar or on
// the connect area of Home, or Settings > Appearance), stored as REG_DWORD
// values (1 shown, 0 hidden; absent: shown) under
// HKCU\Software\FarSightVNC\Viewer, never in the TightVNC key:
//  - ShowThemeButton: the sun/moon button of the title bar;
//  - ShowConnectionOptions: the "Connection options" row of Home.
namespace ShellPreferences {

bool showThemeButton();
void setShowThemeButton(bool show);
bool showConnectionOptions();
void setShowConnectionOptions(bool show);

// Message posted to every window of the process when a value changed,
// registered once (not a constant: compare with an if before a switch).
UINT changedMessage();

} // namespace ShellPreferences

#endif // _SHELL_PREFERENCES_H_
