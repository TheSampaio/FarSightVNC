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

#include "Language.h"

#include <string>

namespace {

const wchar_t kKeyPath[] = L"Software\\FarSightVNC\\Viewer";
const wchar_t kValueName[] = L"Language";

BOOL CALLBACK postToChild(HWND hwnd, LPARAM message)
{
  PostMessageW(hwnd, static_cast<UINT>(message), 0, 0);
  return TRUE;
}

BOOL CALLBACK postToTopLevel(HWND hwnd, LPARAM message)
{
  DWORD processId = 0;
  GetWindowThreadProcessId(hwnd, &processId);
  if (processId != GetCurrentProcessId()) {
    return TRUE;
  }
  PostMessageW(hwnd, static_cast<UINT>(message), 0, 0);
  EnumChildWindows(hwnd, postToChild, message);
  return TRUE;
}

} // namespace

namespace UiLanguage {

UINT changedMessage()
{
  static UINT message = RegisterWindowMessageW(L"FarSightVNCLanguageChanged");
  return message;
}

fsv::i18n::LanguageSetting loadSetting()
{
  HKEY key = 0;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
    return fsv::i18n::LanguageSetting::Automatic;
  }
  wchar_t value[32] = L"";
  DWORD size = sizeof(value) - sizeof(wchar_t);
  DWORD type = 0;
  LONG status = RegQueryValueExW(key, kValueName, 0, &type, reinterpret_cast<BYTE *>(value), &size);
  RegCloseKey(key);
  if (status != ERROR_SUCCESS || type != REG_SZ) {
    return fsv::i18n::LanguageSetting::Automatic;
  }
  return fsv::i18n::parseSetting(value);
}

void saveSetting(fsv::i18n::LanguageSetting setting)
{
  HKEY key = 0;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, kKeyPath, 0, 0, 0, KEY_SET_VALUE, 0, &key, 0) !=
      ERROR_SUCCESS) {
    return;
  }
  const wchar_t *name = fsv::i18n::settingName(setting);
  RegSetValueExW(key, kValueName, 0, REG_SZ, reinterpret_cast<const BYTE *>(name),
                 static_cast<DWORD>((wcslen(name) + 1) * sizeof(wchar_t)));
  RegCloseKey(key);
}

std::wstring windowsUiLocale()
{
  // The ISO 639 code of the language ("pt", "en") is enough for
  // fsv::i18n::resolveLanguage().
  wchar_t name[16] = L"";
  if (GetLocaleInfoW(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), LOCALE_SISO639LANGNAME,
                     name, 16) > 0) {
    return name;
  }
  return std::wstring();
}

void applyStored()
{
  fsv::i18n::setLanguage(fsv::i18n::resolveLanguage(loadSetting(), windowsUiLocale().c_str()));
}

void change(fsv::i18n::LanguageSetting setting)
{
  saveSetting(setting);
  fsv::i18n::Language language = fsv::i18n::resolveLanguage(setting, windowsUiLocale().c_str());
  if (language == fsv::i18n::language()) {
    return;
  }
  fsv::i18n::setLanguage(language);
  EnumWindows(postToTopLevel, static_cast<LPARAM>(changedMessage()));
}

} // namespace UiLanguage
