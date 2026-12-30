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

#ifndef _SETTINGS_SECTIONS_H_
#define _SETTINGS_SECTIONS_H_

#include "SettingsActions.h"
#include "SettingsSection.h"

#include <memory>
#include <string>
#include <vector>

class ConnectionConfig;

// The sections of the Settings page.
namespace SettingsSections
{
  // Name of a section (navigation and heading) and the codepoint of its
  // placeholder glyph in the system icon font (Segoe Fluent Icons / Segoe
  // MDL2 Assets) until the Lucide icons.
  const wchar_t *title(SettingsSectionId section);
  wchar_t glyph(SettingsSectionId section);
  // Modified for FarSightVNC on 2026-12-30: the Lucide icon of a section
  // (RCDATA resource) and the texts the search box of the page looks at in
  // it (its title, its headers and the labels of its settings).
  int icon(SettingsSectionId section);
  std::vector<std::wstring> searchTexts(SettingsSectionId section);

  // Product version of the executable ("1.6.0a"), from its version
  // resource; "unknown" when it cannot be read.
  std::wstring productVersion();

  // The section of an ID. Connection and Input edit defaults, the options of
  // new connections (saved in History\.default at every change).
  std::unique_ptr<SettingsSection> create(SettingsSectionId section,
                                          ConnectionConfig *defaults,
                                          SettingsActions *actions);
}

#endif
