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
// Added for FarSightVNC on 2026-12-24: messages to every window of the
// viewer process (language change, favorites change).
//

#ifndef _PROCESS_WINDOWS_H_
#define _PROCESS_WINDOWS_H_

#include "util/winhdr.h"

// Posts message (no parameters) to every top-level window of this process
// and to every child window of them. Posted, so a control may send it from
// its own notification.
void postToProcessWindows(UINT message);

namespace FavoritesSync {

// Message posted to every window of the process when the favorites changed
// (the star of Home or of a session toolbar), registered once (not a
// constant: compare with an if before a switch). The Home pages and the
// session toolbars read the favorites again.
UINT changedMessage();

// Tells every window of the process that the favorites changed.
void notifyChanged();

} // namespace FavoritesSync

#endif // _PROCESS_WINDOWS_H_
