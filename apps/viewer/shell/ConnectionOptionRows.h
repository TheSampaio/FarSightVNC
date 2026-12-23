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

#ifndef _CONNECTION_OPTION_ROWS_H_
#define _CONNECTION_OPTION_ROWS_H_

class SettingsForm;

// The rows of the connection options (the controls of ConnectionOptionsForm,
// by their resource IDs) as groups of a SettingsForm, with the same labels
// wherever they are shown: the Connection and Input sections of the Settings
// page, the inline options of the Home page and the options drawer of a
// session.
namespace ConnectionOptionRows {

// "Encoding": preferred encoding, 256 colors, compression level, JPEG
// quality and CopyRect.
void addEncoding(SettingsForm *form);
// "Session": shared session, full screen, restore on a remote bell.
void addSession(SettingsForm *form);
// "Remote cursor" and "Local cursor shape" radio groups.
void addCursors(SettingsForm *form);
// "Restrictions": view only, clipboard transfer.
void addRestrictions(SettingsForm *form);
// "Mouse": swap the right and middle buttons.
void addMouse(SettingsForm *form);

}

#endif
