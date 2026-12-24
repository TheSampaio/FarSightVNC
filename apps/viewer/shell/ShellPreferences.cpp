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
// Added for FarSightVNC on 2026-12-24.
//

#include "ShellPreferences.h"
#include "ProcessWindows.h"

namespace {

const wchar_t kKeyPath[] = L"Software\\FarSightVNC\\Viewer";
const wchar_t kShowThemeButton[] = L"ShowThemeButton";
const wchar_t kShowConnectionOptions[] = L"ShowConnectionOptions";

// The value, or true when it is absent or not a DWORD.
bool readShown(const wchar_t *name)
{
  HKEY key = 0;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
    return true;
  }
  DWORD value = 1;
  DWORD size = sizeof(value);
  DWORD type = 0;
  LONG status = RegQueryValueExW(key, name, 0, &type, reinterpret_cast<BYTE *>(&value), &size);
  RegCloseKey(key);
  return status != ERROR_SUCCESS || type != REG_DWORD || value != 0;
}

void writeShown(const wchar_t *name, bool show)
{
  if (readShown(name) == show) {
    return;
  }
  HKEY key = 0;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, 0, 0, KEY_SET_VALUE, 0, &key, 0) !=
      ERROR_SUCCESS) {
    return;
  }
  DWORD value = show ? 1 : 0;
  RegSetValueExW(key, name, 0, REG_DWORD, reinterpret_cast<const BYTE *>(&value), sizeof(value));
  RegCloseKey(key);
  postToProcessWindows(ShellPreferences::changedMessage());
}

} // namespace

namespace ShellPreferences {

UINT changedMessage()
{
  static UINT message = RegisterWindowMessageW(L"FarSightVNCShellPreferencesChanged");
  return message;
}

bool showThemeButton()
{
  return readShown(kShowThemeButton);
}

void setShowThemeButton(bool show)
{
  writeShown(kShowThemeButton, show);
}

bool showConnectionOptions()
{
  return readShown(kShowConnectionOptions);
}

void setShowConnectionOptions(bool show)
{
  writeShown(kShowConnectionOptions, show);
}

} // namespace ShellPreferences
