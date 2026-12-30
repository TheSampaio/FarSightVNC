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
// Modified for FarSightVNC on 2026-12-28: the parts of Home that can be hidden (HomePart).
// Modified for FarSightVNC on 2026-12-28: the custom order of the favorites (FavoriteOrder, FavoriteSort).
// Modified for FarSightVNC on 2026-12-30: an absent value takes the default of its part (showByDefault()).
//

#include "ShellPreferences.h"
#include "ProcessWindows.h"

namespace {

const wchar_t kKeyPath[] = L"Software\\FarSightVNC\\Viewer";
const wchar_t kShowThemeButton[] = L"ShowThemeButton";
const wchar_t kShowConnectionOptions[] = L"ShowConnectionOptions";
const wchar_t kPinnedTabs[] = L"PinnedTabs";
const wchar_t kFavoriteOrder[] = L"FavoriteOrder";
const wchar_t kFavoriteSort[] = L"FavoriteSort";
// The values of ShellPreferences::HomePart, in its order.
const wchar_t *const kHomePartValues[] = {
  L"ShowHomeFavorites",
  L"ShowHomeRecent",
  L"ShowStatusBar",
  L"ShowSideFavorites",
  L"ShowSideRecent",
  L"ShowSideListening"
};
static_assert(sizeof(kHomePartValues) / sizeof(kHomePartValues[0]) ==
                static_cast<size_t>(ShellPreferences::HomePart::Count),
              "every part of Home has a value");// More than any list of kMaxPinnedTabs entries: a larger value is not read.
const DWORD kMaxPinnedBytes = 64 * 1024;

// The stored value: false when it is absent or not a DWORD.
bool readStored(const wchar_t *name, bool *shown)
{
  HKEY key = 0;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
    return false;
  }
  DWORD value = 1;
  DWORD size = sizeof(value);
  DWORD type = 0;
  LONG status = RegQueryValueExW(key, name, 0, &type, reinterpret_cast<BYTE *>(&value), &size);
  RegCloseKey(key);
  if (status != ERROR_SUCCESS || type != REG_DWORD) {
    return false;
  }
  *shown = value != 0;
  return true;
}

// The stored value, or byDefault when there is none.
bool readShown(const wchar_t *name, bool byDefault)
{
  bool shown = byDefault;
  readStored(name, &shown);
  return shown;
}

// Stores the choice of the user, also when it is the default, so that it
// stays whatever the default becomes; the windows are told when what they
// show changes.
void writeShown(const wchar_t *name, bool show, bool byDefault)
{
  bool stored = false;
  bool present = readStored(name, &stored);
  if (present && stored == show) {
    return;
  }
  bool changed = (present ? stored : byDefault) != show;
  HKEY key = 0;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, 0, 0, KEY_SET_VALUE, 0, &key, 0) !=
      ERROR_SUCCESS) {
    return;
  }
  DWORD value = show ? 1 : 0;
  RegSetValueExW(key, name, 0, REG_DWORD, reinterpret_cast<const BYTE *>(&value), sizeof(value));
  RegCloseKey(key);
  if (changed) {
    postToProcessWindows(ShellPreferences::changedMessage());
  }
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
  return readShown(kShowThemeButton, kShowThemeButtonByDefault);
}

void setShowThemeButton(bool show)
{
  writeShown(kShowThemeButton, show, kShowThemeButtonByDefault);
}

bool showConnectionOptions()
{
  return readShown(kShowConnectionOptions, kShowConnectionOptionsByDefault);
}

void setShowConnectionOptions(bool show)
{
  writeShown(kShowConnectionOptions, show, kShowConnectionOptionsByDefault);
}

bool showHomePart(HomePart part)
{
  size_t index = static_cast<size_t>(part);
  return index >= static_cast<size_t>(HomePart::Count) ||
         readShown(kHomePartValues[index], showByDefault(part));
}

void setShowHomePart(HomePart part, bool show)
{
  size_t index = static_cast<size_t>(part);
  if (index < static_cast<size_t>(HomePart::Count)) {
    writeShown(kHomePartValues[index], show, showByDefault(part));
  }
}
std::vector<std::wstring> loadFavoriteOrder()
{
  std::vector<std::wstring> keys;
  HKEY key = 0;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
    return keys;
  }
  DWORD type = 0;
  DWORD size = 0;
  if (RegQueryValueExW(key, kFavoriteOrder, 0, &type, 0, &size) == ERROR_SUCCESS &&
      type == REG_MULTI_SZ && size > 0 && size <= kMaxPinnedBytes) {
    std::vector<wchar_t> buffer(size / sizeof(wchar_t) + 1, L'\0');
    DWORD read = size;
    if (RegQueryValueExW(key, kFavoriteOrder, 0, &type, reinterpret_cast<BYTE *>(&buffer[0]),
                         &read) == ERROR_SUCCESS && type == REG_MULTI_SZ) {
      keys = fsv::shell::parseKeyList(&buffer[0], read / sizeof(wchar_t));
    }
  }
  RegCloseKey(key);
  return keys;
}

void saveFavoriteOrder(const std::vector<std::wstring> &keys)
{
  HKEY key = 0;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, 0, 0, KEY_SET_VALUE, 0, &key, 0) !=
      ERROR_SUCCESS) {
    return;
  }
  std::wstring value = fsv::shell::formatKeyList(keys);
  RegSetValueExW(key, kFavoriteOrder, 0, REG_MULTI_SZ, reinterpret_cast<const BYTE *>(value.c_str()),
                 static_cast<DWORD>(value.size() * sizeof(wchar_t)));
  RegCloseKey(key);
  postToProcessWindows(ShellPreferences::changedMessage());
}

fsv::shell::FavoriteSort favoriteSort()
{
  HKEY key = 0;
  DWORD value = 0;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
    DWORD size = sizeof(value);
    DWORD type = 0;
    if (RegQueryValueExW(key, kFavoriteSort, 0, &type, reinterpret_cast<BYTE *>(&value), &size) !=
          ERROR_SUCCESS || type != REG_DWORD) {
      value = 0;
    }
    RegCloseKey(key);
  }
  switch (value) {
  case 1:
    return fsv::shell::FavoriteSort::Name;
  case 2:
    return fsv::shell::FavoriteSort::LastConnected;
  default:
    return fsv::shell::FavoriteSort::Custom;
  }
}

void setFavoriteSort(fsv::shell::FavoriteSort sort)
{
  if (favoriteSort() == sort) {
    return;
  }
  HKEY key = 0;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, 0, 0, KEY_SET_VALUE, 0, &key, 0) !=
      ERROR_SUCCESS) {
    return;
  }
  DWORD value = sort == fsv::shell::FavoriteSort::Name ? 1
                : sort == fsv::shell::FavoriteSort::LastConnected ? 2 : 0;
  RegSetValueExW(key, kFavoriteSort, 0, REG_DWORD, reinterpret_cast<const BYTE *>(&value), sizeof(value));
  RegCloseKey(key);
  postToProcessWindows(ShellPreferences::changedMessage());
}
std::vector<fsv::shell::PinnedTab> loadPinnedTabs()
{
  std::vector<fsv::shell::PinnedTab> tabs;
  HKEY key = 0;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
    return tabs;
  }
  DWORD type = 0;
  DWORD size = 0;
  if (RegQueryValueExW(key, kPinnedTabs, 0, &type, 0, &size) == ERROR_SUCCESS &&
      type == REG_MULTI_SZ && size > 0 && size <= kMaxPinnedBytes) {
    std::vector<wchar_t> buffer(size / sizeof(wchar_t) + 1, L'\0');
    DWORD read = size;
    if (RegQueryValueExW(key, kPinnedTabs, 0, &type, reinterpret_cast<BYTE *>(&buffer[0]),
                         &read) == ERROR_SUCCESS && type == REG_MULTI_SZ) {
      tabs = fsv::shell::parsePinnedTabs(&buffer[0], read / sizeof(wchar_t));
    }
  }
  RegCloseKey(key);
  return tabs;
}

void savePinnedTabs(const std::vector<fsv::shell::PinnedTab> &tabs)
{
  std::vector<fsv::shell::PinnedTab> kept = fsv::shell::normalizePinnedTabs(tabs);
  HKEY key = 0;
  if (kept.empty()) {
    // No pinned tab: no value (nothing is created for it).
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_SET_VALUE, &key) == ERROR_SUCCESS) {
      RegDeleteValueW(key, kPinnedTabs);
      RegCloseKey(key);
    }
    return;
  }
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, 0, 0, KEY_SET_VALUE, 0, &key, 0) !=
      ERROR_SUCCESS) {
    return;
  }
  std::wstring value = fsv::shell::formatPinnedTabs(kept);
  RegSetValueExW(key, kPinnedTabs, 0, REG_MULTI_SZ, reinterpret_cast<const BYTE *>(value.c_str()),
                 static_cast<DWORD>(value.size() * sizeof(wchar_t)));
  RegCloseKey(key);
}

} // namespace ShellPreferences
