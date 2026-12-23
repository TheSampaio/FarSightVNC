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

#ifndef _LANGUAGE_H_
#define _LANGUAGE_H_

#include "UiText.h"

#include <windows.h>

#include <string>

// The Language setting of the viewer (Settings > General) and the language
// of the interface (UiText.h).
//
// The setting is FarSightVNC's own: REG_SZ "Language" ("auto", "en" or
// "pt-BR") under HKCU\Software\FarSightVNC\Viewer, never in the TightVNC key.
// Absent or unknown, it is Automatic, which follows the Windows display
// language.
namespace UiLanguage {

fsv::i18n::LanguageSetting loadSetting();
void saveSetting(fsv::i18n::LanguageSetting setting);

// The language code of the Windows display language ("pt", "en").
std::wstring windowsUiLocale();

// Reads the setting and makes its language the one of the interface; at
// start up, before any window exists.
void applyStored();

// Saves the setting and, when the language changes, tells every window of
// the process with changedMessage() (posted, so a control may change it from
// its own notification). The windows refresh their texts.
void change(fsv::i18n::LanguageSetting setting);

// Message posted to every window of the process when the language changed,
// registered once (not a constant: compare with an if before a switch).
UINT changedMessage();

} // namespace UiLanguage

#endif
