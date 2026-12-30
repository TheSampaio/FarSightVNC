// Copyright (C) 2026 FarSightVNC contributors.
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
// Added for FarSightVNC on 2026-12-30: language, theme and texts of the
// windows the FarSight server shows to the user of its machine.
//

#include "RemoteAssistLook.h"

#include "util/Exception.h"
#include "win-system/WTS.h"

#include <string>

namespace {

struct TextPair
{
  const wchar_t *english;
  const wchar_t *portuguese;
};

const TextPair kTexts[RA_TEXT_COUNT] = {
  { L"Remote support chat", L"Chat do suporte remoto" },
  { L"A technician is connected to this computer.",
    L"Um t\x00E9" L"cnico est\x00E1 conectado a este computador." },
  { L"Technician", L"T\x00E9" L"cnico" },
  { L"You", L"Voc\x00EA" },
  { L"Type a message", L"Digite uma mensagem" },
  { L"Send", L"Enviar" },
  { L"This computer is being serviced remotely",
    L"Este computador est\x00E1 em atendimento remoto" },
  { L"The screen comes back when the technician finishes.",
    L"A tela volta quando o t\x00E9" L"cnico terminar." },
};

COLORREF rgb(unsigned int color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

// The registry values of the look, read under root (the user's hive).
void readFrom(HKEY root, RemoteAssistLook *look, bool *languageFound)
{
  HKEY key;
  if (RegOpenKeyExW(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                    0, KEY_READ, &key) == ERROR_SUCCESS) {
    DWORD value = 1;
    DWORD size = sizeof(value);
    DWORD type = 0;
    if (RegQueryValueExW(key, L"AppsUseLightTheme", 0, &type,
                         reinterpret_cast<LPBYTE>(&value), &size) == ERROR_SUCCESS &&
        type == REG_DWORD) {
      look->dark = value == 0;
    }
    RegCloseKey(key);
  }
  if (RegOpenKeyExW(root, L"Control Panel\\Desktop", 0, KEY_READ, &key) == ERROR_SUCCESS) {
    wchar_t languages[256];
    DWORD size = sizeof(languages) - sizeof(wchar_t);
    DWORD type = 0;
    ZeroMemory(languages, sizeof(languages));
    if (RegQueryValueExW(key, L"PreferredUILanguages", 0, &type,
                         reinterpret_cast<LPBYTE>(languages), &size) == ERROR_SUCCESS &&
        type == REG_MULTI_SZ && languages[0] != 0) {
      // The first entry is the display language ("pt-BR", "en-US", ...).
      look->portuguese = (languages[0] == L'p' || languages[0] == L'P') &&
                         (languages[1] == L't' || languages[1] == L'T');
      *languageFound = true;
    }
    RegCloseKey(key);
  }
}

}

RemoteAssistLook RemoteAssistLook::read(LogWriter *log)
{
  RemoteAssistLook look;
  look.dark = false;
  look.portuguese = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PORTUGUESE;
  bool languageFound = false;

  HANDLE token = 0;
  try {
    token = WTS::sessionUserToken(WTS::getProcessSessionId(log), log);
  } catch (Exception &) {
    token = 0;
  }
  bool done = false;
  if (token != 0) {
    if (ImpersonateLoggedOnUser(token)) {
      HKEY root;
      if (RegOpenCurrentUser(KEY_READ, &root) == ERROR_SUCCESS) {
        readFrom(root, &look, &languageFound);
        RegCloseKey(root);
        done = true;
      }
      RevertToSelf();
    }
    CloseHandle(token);
  }
  if (!done) {
    readFrom(HKEY_CURRENT_USER, &look, &languageFound);
  }
  // FARSIGHT_ASSIST_LOOK forces the look of the windows ("dark", "light",
  // "pt", "en", comma separated) for the screenshot tests of the windows.
  wchar_t forced[64];
  DWORD forcedLength = GetEnvironmentVariableW(L"FARSIGHT_ASSIST_LOOK", forced, 64);
  if (forcedLength > 0 && forcedLength < 64) {
    std::wstring value(forced);
    if (value.find(L"dark") != std::wstring::npos) look.dark = true;
    if (value.find(L"light") != std::wstring::npos) look.dark = false;
    if (value.find(L"pt") != std::wstring::npos) look.portuguese = true;
    if (value.find(L"en") != std::wstring::npos) look.portuguese = false;
  }
  log->info(_T("Remote assist windows: %s theme, %s"), look.dark ? _T("dark") : _T("light"),
            look.portuguese ? _T("Portuguese") : _T("English"));
  return look;
}

const wchar_t *RemoteAssistLook::text(RemoteAssistTextId id) const
{
  if (id < 0 || id >= RA_TEXT_COUNT) {
    return L"";
  }
  return portuguese ? kTexts[id].portuguese : kTexts[id].english;
}

COLORREF RemoteAssistLook::background() const { return rgb(dark ? 0x161B23 : 0xF6F8FB); }
COLORREF RemoteAssistLook::field() const { return rgb(dark ? 0x1B202A : 0xFBFCFE); }
COLORREF RemoteAssistLook::border() const { return rgb(dark ? 0x313844 : 0xDCE2EA); }
COLORREF RemoteAssistLook::textColor() const { return rgb(dark ? 0xE9ECF1 : 0x111827); }
COLORREF RemoteAssistLook::mutedText() const { return rgb(dark ? 0x9BA5B4 : 0x5B6472); }
COLORREF RemoteAssistLook::accent() const { return rgb(dark ? 0x1F6FEB : 0x015BE5); }
COLORREF RemoteAssistLook::accentText() const { return rgb(0xFFFFFF); }
