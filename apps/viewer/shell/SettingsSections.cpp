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
// Modified for FarSightVNC on 2026-11-12: Third-party notices (Lucide) in About.
// Modified for FarSightVNC on 2026-11-12: the Appearance theme is applied, not only stored.
// Modified for FarSightVNC on 2026-11-14: Local shortcuts (keys never sent to the server) in Input.
// Modified for FarSightVNC on 2026-11-14: the Local shortcuts note says that only the bare key is local and that Numpad keys depend on Num Lock.
// Modified for FarSightVNC on 2026-11-16: Add key... takes the key-down through a swallowing keyboard hook (a screenshot tool no longer fires during the capture).
// Modified for FarSightVNC on 2026-11-17: File transfer policy (ask, allow, never) in Input.
// Modified for FarSightVNC on 2026-12-05: "Show online status of saved computers" (Home page) in General.
// Modified for FarSightVNC on 2026-12-05: the connection option rows come from ConnectionOptionRows, shared with the in-window panels.
// Modified for FarSightVNC on 2026-12-24: Appearance follows the theme button of the title bar (refresh()).
// Modified for FarSightVNC on 2026-12-24: Customize in Appearance (show the theme button, show Connection options).
// Modified for FarSightVNC on 2026-12-28: Customize also shows or hides the parts of Home (ShellPreferences::HomePart).
// Modified for FarSightVNC on 2026-12-30: Windows 10 style: the sections in the order of importance with Lucide icons, an Advanced section (listening port, logging) out of General, short descriptions under the groups and the texts the search box of the page looks at (searchTexts()).
//

#include "SettingsSections.h"

#include "ConnectionOptionRows.h"
#include "Language.h"
#include "SettingsForm.h"
#include "ShellPreferences.h"
#include "gui/d2d/Theme.h"
#include "client-config/HostMetadata.h"
#include "client-config/ViewerConfig.h"
#include "client-config/ViewerSettingsManager.h"
#include "file/File.h"
#include "util/ResourceLoader.h"
#include "win-system/Environment.h"
#include "win-system/Process.h"
#include "win-system/Shell.h"
#include "win-system/WinHooks.h"
#include "../ConnectionOptionsForm.h"
#include "../DefaultConnectionConfig.h"
#include "../NamingDefs.h"
#include "../RenderSettings.h"
#include "../resource.h"

#include <shellapi.h>

#include <bitset>
#include <ctime>
#include <string>
#include <vector>
#include "UiText.h"

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

// The texts of the sections are in UiText.h, except the license notices,
// which stay in English as published.
const wchar_t kLicense[] =
  L"This program is free software; you can redistribute it and/or modify it under the "
  L"terms of the GNU General Public License, version 2 or (at your option) any later "
  L"version. It comes WITH ABSOLUTELY NO WARRANTY; see the license for details.";
// Notice of Lucide (third_party/lucide/LICENSE of lucide-static 0.468.0): ISC, with
// portions from Feather (MIT). The copyright line is kept as in that file and
// must stay in sync with docs/shipping/LEIAME.txt and README.txt.
const wchar_t kLucideSource[] =
  L"Icons: Lucide (https://lucide.dev), lucide-static 0.468.0, ISC License.";
const wchar_t kLucideCopyright[] =
  L"Copyright (c) for portions of Lucide are held by Cole Bemis 2013-2022 as part of "
  L"Feather (MIT). All other copyright (c) for Lucide are held by Lucide Contributors 2022.";
const wchar_t kLucidePermission[] =
  L"Permission to use, copy, modify, and/or distribute this software for any purpose with "
  L"or without fee is hereby granted, provided that the above copyright notice and this "
  L"permission notice appear in all copies.";
const wchar_t kLucideDisclaimer[] =
  L"THE SOFTWARE IS PROVIDED \"AS IS\" AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD "
  L"TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO "
  L"EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL "
  L"DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER "
  L"IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN "
  L"CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.";

struct SectionInfo
{
  T title;
  wchar_t glyph;
  int icon;
};

// In the order of SettingsSectionId: the Lucide icon, and the glyph of
// Segoe Fluent Icons / Segoe MDL2 Assets when the icon cannot be drawn.
const SectionInfo kSections[SETTINGS_SECTION_COUNT] = {
  { T::SetSectionGeneral, 0xE713, IDR_LUCIDE_SETTINGS },      // Setting
  { T::SetSectionAppearance, 0xE790, IDR_LUCIDE_PALETTE },    // Color
  { T::SetSectionConnection, 0xE703, IDR_LUCIDE_LOG_IN },     // Connect
  { T::SetSectionDisplay, 0xE7F4, IDR_LUCIDE_MONITOR },       // TVMonitor
  { T::SetSectionInput, 0xE765, IDR_LUCIDE_KEYBOARD },        // KeyboardClassic
  { T::SetSectionUpdates, 0xE895, IDR_LUCIDE_REFRESH_CW },    // Sync
  { T::SetSectionAdvanced, 0xE9E9, IDR_LUCIDE_SLIDERS },      // Equalizer
  { T::SetSectionAbout, 0xE946, IDR_LUCIDE_INFO },            // Info
};

// What the search box of the page looks at in each section, besides its
// title: the headers and the labels of its settings.
const T kGeneralTexts[] = { T::SetGeneralSubtitle, T::LanguageHeader, T::LanguageLabel, T::SetInterface,
                            T::SetShowToolbar, T::SetHomePage, T::SetOnlineStatus, T::SetHistory,
                            T::SetHistoryLimit, T::SetClearHistory };
const T kAppearanceTexts[] = { T::SetAppearanceSubtitle, T::SetTheme, T::SetThemeAuto, T::SetThemeLight,
                               T::SetThemeDark, T::SetCustomize, T::SetShowThemeButton,
                               T::SetShowConnectionOptions, T::HomeMenuShowFavorites, T::HomeMenuShowRecent,
                               T::HomeMenuShowStatusBar, T::HomeMenuShowSideFavorites,
                               T::HomeMenuShowSideRecent, T::HomeMenuShowSideListening };
const T kConnectionTexts[] = { T::SetConnectionSubtitle, T::OptEncoding, T::OptPreferredEncoding,
                               T::OptEightBit, T::OptCompression, T::OptJpeg, T::OptCopyRect, T::OptSession,
                               T::OptShared, T::OptFullScreen, T::OptDeiconify, T::OptRemoteCursor,
                               T::OptTrackCursor, T::OptRemoteDraws, T::OptNoRemoteCursor, T::OptLocalCursor,
                               T::OptNormalDot, T::OptSmallDot, T::OptArrow, T::OptNoLocalCursor };
const T kDisplayTexts[] = { T::SetDisplaySubtitle, T::SetRenderer, T::SetRendererGdi, T::SetRendererAuto,
                            T::SetRendererGpu, T::SetScaling };
const T kInputTexts[] = { T::SetInputSubtitle, T::OptRestrictions, T::OptViewOnly, T::OptNoClipboard,
                          T::SetFileTransfer, T::SetFtAsk, T::SetFtAllow, T::SetFtNever, T::OptMouse,
                          T::OptSwapMouse, T::SetLocalShortcuts, T::SetLocalKeys, T::SetAddKey,
                          T::SetClearKeys };
const T kUpdatesTexts[] = { T::SetUpdatesSubtitle, T::SetThisVersion, T::SetInstalledVersion, T::SetChannel,
                            T::SetLastCheck, T::SetCheckNow, T::SetOpenReleases, T::SetChecks,
                            T::SetAutoCheck, T::SetPrereleases };
const T kAdvancedTexts[] = { T::SetAdvancedSubtitle, T::SetListeningMode, T::SetListenPort, T::SetLogging,
                             T::SetLogLevel, T::SetLogFile, T::SetLocateLog };
const T kAboutTexts[] = { T::SetAboutSubtitle, T::SetVersion, T::SetBasedOn, T::SetLicense, T::SetProject,
                          T::SetWebSite, T::SetGplLicense, T::SetThirdParty };

// Controls of the sections that have no resource ID (0x5F00 and above are
// not used by the resources).
enum ControlId
{
  CTL_THEME_AUTO = 0x5F01,
  CTL_THEME_LIGHT,
  CTL_THEME_DARK,
  CTL_RENDERER_GDI,
  CTL_RENDERER_AUTO,
  CTL_RENDERER_GPU,
  CTL_SHOW_TOOLBAR,
  CTL_HISTORY_LIMIT,
  CTL_CLEAR_HISTORY,
  CTL_LISTEN_PORT,
  CTL_LOG_LEVEL,
  CTL_LOG_FILE,
  CTL_LOCATE_LOG,
  CTL_AUTO_CHECK,
  CTL_PRERELEASES,
  CTL_CHECK_NOW,
  CTL_WEB_SITE,
  CTL_LICENSE,
  CTL_LOCAL_KEYS,
  CTL_LOCAL_ADD,
  CTL_LOCAL_CLEAR,
  CTL_FT_ASK,
  CTL_FT_ALLOW,
  CTL_FT_NEVER,
  CTL_ONLINE_STATUS,
  CTL_LANGUAGE,
  CTL_RELEASES,
  CTL_SHOW_THEME_BUTTON,
  CTL_SHOW_CONNECTION_OPTIONS,
  // One per ShellPreferences::HomePart, in its order.
  CTL_SHOW_HOME_PART_FIRST
};

const size_t kHomePartCount = static_cast<size_t>(ShellPreferences::HomePart::Count);
// The check boxes of the parts of Home (Customize), in the order of HomePart.
const T kHomePartTexts[] = { T::HomeMenuShowFavorites, T::HomeMenuShowRecent, T::HomeMenuShowStatusBar,
                             T::HomeMenuShowSideFavorites, T::HomeMenuShowSideRecent,
                             T::HomeMenuShowSideListening };
static_assert(sizeof(kHomePartTexts) / sizeof(kHomePartTexts[0]) == kHomePartCount,
              "every part of Home has a check box");

std::wstring toWide(const TCHAR *text)
{
  if (text == 0) {
    return std::wstring();
  }
#ifdef UNICODE
  return std::wstring(text);
#else
  int length = MultiByteToWideChar(CP_ACP, 0, text, -1, 0, 0);
  if (length <= 1) {
    return std::wstring();
  }
  std::wstring result(length - 1, L'\0');
  MultiByteToWideChar(CP_ACP, 0, text, -1, &result[0], length);
  return result;
#endif
}

void check(HWND control, bool checked)
{
  SendMessage(control, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
}

bool isChecked(HWND control)
{
  return SendMessage(control, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void setNumber(HWND field, int value)
{
  SetWindowTextW(field, std::to_wstring(value).c_str());
}

// The number of a field, or false when it is empty or not a number.
bool getNumber(HWND field, int *value)
{
  wchar_t text[16] = L"";
  GetWindowTextW(field, text, 16);
  if (text[0] == 0) {
    return false;
  }
  long result = 0;
  for (const wchar_t *c = text; *c != 0; c++) {
    if (*c < L'0' || *c > L'9' || result > 1000000) {
      return false;
    }
    result = result * 10 + (*c - L'0');
  }
  *value = static_cast<int>(result);
  return true;
}

void saveViewerConfig()
{
  ViewerConfig::getInstance()->saveToStorage(ViewerSettingsManager::getInstance());
}

void openUrl(UINT stringId)
{
  try {
    Shell::open(StringTable::getString(stringId), 0, 0);
  } catch (...) {
    MessageBeep(MB_ICONWARNING);
  }
}

// ---------------------------------------------------------------- Appearance

class AppearanceSection : public SettingsSection
{
public:
  virtual void build(SettingsForm *form)
  {
    m_form = form;
    form->setHeading(SettingsSections::title(SETTINGS_APPEARANCE), tr(T::SetAppearanceSubtitle));
    form->header(tr(T::SetTheme));
    form->radio(CTL_THEME_AUTO, tr(T::SetThemeAuto), true);
    form->radio(CTL_THEME_LIGHT, tr(T::SetThemeLight), false);
    form->radio(CTL_THEME_DARK, tr(T::SetThemeDark), false);
    int theme = ViewerConfig::getInstance()->getTheme();
    check(form->control(CTL_THEME_AUTO + theme), true);
    // What the right click on the title bar and on the connect area of Home
    // hides can come back here.
    form->header(tr(T::SetCustomize));
    check(form->checkBox(CTL_SHOW_THEME_BUTTON, tr(T::SetShowThemeButton)),
          ShellPreferences::showThemeButton());
    check(form->checkBox(CTL_SHOW_CONNECTION_OPTIONS, tr(T::SetShowConnectionOptions)),
          ShellPreferences::showConnectionOptions());
    for (size_t i = 0; i < kHomePartCount; i++) {
      check(form->checkBox(CTL_SHOW_HOME_PART_FIRST + static_cast<UINT>(i), tr(kHomePartTexts[i])),
            ShellPreferences::showHomePart(static_cast<ShellPreferences::HomePart>(i)));
    }
    form->note(tr(T::SetCustomizeNote));
  }

  virtual void onCommand(UINT controlId, UINT notification)
  {
    if (notification == BN_CLICKED && controlId == CTL_SHOW_THEME_BUTTON) {
      ShellPreferences::setShowThemeButton(isChecked(m_form->control(controlId)));
      return;
    }
    if (notification == BN_CLICKED && controlId == CTL_SHOW_CONNECTION_OPTIONS) {
      ShellPreferences::setShowConnectionOptions(isChecked(m_form->control(controlId)));
      return;
    }
    if (notification == BN_CLICKED && controlId >= CTL_SHOW_HOME_PART_FIRST &&
        controlId < CTL_SHOW_HOME_PART_FIRST + kHomePartCount) {
      ShellPreferences::setShowHomePart(
        static_cast<ShellPreferences::HomePart>(controlId - CTL_SHOW_HOME_PART_FIRST),
        isChecked(m_form->control(controlId)));
      return;
    }
    if (notification != BN_CLICKED || controlId < CTL_THEME_AUTO || controlId > CTL_THEME_DARK ||
        !isChecked(m_form->control(controlId))) {
      return;
    }
    int theme = controlId - CTL_THEME_AUTO;
    ViewerConfig::getInstance()->setTheme(theme);
    saveViewerConfig();
    // Repaints every window of the viewer with the new palette.
    Theme::setMode(theme);
  }

  // The theme button of the title bar changed the stored theme, or a right
  // click showed or hid a part of the window.
  virtual void refresh()
  {
    int theme = ViewerConfig::getInstance()->getTheme();
    for (int id = CTL_THEME_AUTO; id <= CTL_THEME_DARK; id++) {
      check(m_form->control(id), id == CTL_THEME_AUTO + theme);
    }
    check(m_form->control(CTL_SHOW_THEME_BUTTON), ShellPreferences::showThemeButton());
    check(m_form->control(CTL_SHOW_CONNECTION_OPTIONS), ShellPreferences::showConnectionOptions());
    for (size_t i = 0; i < kHomePartCount; i++) {
      check(m_form->control(CTL_SHOW_HOME_PART_FIRST + static_cast<UINT>(i)),
            ShellPreferences::showHomePart(static_cast<ShellPreferences::HomePart>(i)));
    }
  }

private:
  SettingsForm *m_form;
};

// ------------------------------------------------------------- Local keys

// Name of a local key ("Num -", "Insert"), from the keyboard layout.
std::wstring localKeyName(unsigned index)
{
  unsigned vk = index & 0xff;
  bool extended = (index & 0x100) != 0;
  UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
  wchar_t name[64] = L"";
  wchar_t plain[64] = L"";
  LONG lParam = static_cast<LONG>(scan << 16);
  if (scan == 0 || GetKeyNameTextW(lParam | (extended ? 0x1000000 : 0), name, 64) <= 0) {
    swprintf_s(name, tr(T::SetKeyName), vk);
  }
  std::wstring result(name);
  // The same name for the extended and the plain key: tell them apart.
  if (extended && scan != 0 && GetKeyNameTextW(lParam, plain, 64) > 0 && result == plain) {
    result += L" (ext)";
  }
  return result;
}

// Keys that cannot be local: modifiers (shortcuts) and the keys that always
// stay with Windows (lock keys).
bool canBeLocalKey(unsigned vk)
{
  switch (vk) {
  case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
  case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
  case VK_MENU: case VK_LMENU: case VK_RMENU:
  case VK_LWIN: case VK_RWIN:
  case VK_CAPITAL: case VK_NUMLOCK: case VK_SCROLL:
  case VK_PROCESSKEY: case VK_PACKET: case 0: case 0xFF:
    return false;
  }
  return true;
}

// "Local shortcuts" rows of the Input section: the list of local keys,
// "Add key..." that takes the next key pressed and "Clear". The keys are
// app-wide (ViewerConfig), saved and applied to the keyboard hook at once.
//
// "Add key..." arms a WinHooks::KeyCapture: a low level keyboard hook that
// takes the next key-down and swallows it. The window messages cannot be used:
// a screenshot tool (Lightshot, the Snipping Tool) registers its key as a
// system hot key, so it fires, and its overlay takes the focus, before the
// key reaches any window. The hook posts the key to the "Add key..." button.
// It is removed when the key was taken (after the key-up), on Esc, when the
// button loses the focus (which also covers another application taking the
// foreground), when the button is destroyed and after kCaptureTimeoutMs.
class LocalKeysEditor
{
public:
  LocalKeysEditor()
  : m_form(0),
    m_addButton(0),
    m_capturing(false)
  {
  }

  ~LocalKeysEditor()
  {
    if (m_addButton != 0 && IsWindow(m_addButton)) {
      RemoveWindowSubclass(m_addButton, captureProc, kSubclassId);
    }
    // m_capture removes the hook if it is still armed.
  }

  void build(SettingsForm *form)
  {
    m_form = form;
    form->header(tr(T::SetLocalShortcuts));
    form->note(tr(T::SetLocalKeysNote));
    form->textField(CTL_LOCAL_KEYS, tr(T::SetLocalKeys));
    m_addButton = form->button(CTL_LOCAL_ADD, tr(T::SetAddKey));
    form->button(CTL_LOCAL_CLEAR, tr(T::SetClearKeys), true);
    if (m_addButton != 0) {
      SetWindowSubclass(m_addButton, captureProc, kSubclassId, reinterpret_cast<DWORD_PTR>(this));
    }
    StringStorage stored;
    ViewerConfig::getInstance()->getLocalKeys(&stored);
    m_keys = WinHooks::parseLocalKeys(stored.getString());
    showKeys();
  }

  // True when the command was one of these rows.
  bool onCommand(UINT controlId, UINT notification)
  {
    if (controlId != CTL_LOCAL_ADD && controlId != CTL_LOCAL_CLEAR && controlId != CTL_LOCAL_KEYS) {
      return false;
    }
    if (notification != BN_CLICKED) {
      return true;
    }
    if (controlId == CTL_LOCAL_ADD) {
      startCapture();
    } else if (controlId == CTL_LOCAL_CLEAR) {
      cancelCapture();
      m_keys.reset();
      apply();
    }
    return true;
  }

private:
  static const UINT_PTR kSubclassId = 0x4C4B;   // Not the form's own subclass ID.
  // Posted by the capture hook to the button: wParam is the virtual key
  // (0: the capture timed out), lParam bit 0 the extended flag.
  static const UINT kCaptureMessage = WM_APP + 0x4B;
  // A capture that is never answered ends by itself, so the global keyboard
  // hook cannot stay installed.
  static const DWORD kCaptureTimeoutMs = 10000;

  void startCapture()
  {
    // The Enter that pressed the button is already down: the hook ignores the
    // keys Windows has down, so no snapshot of them is needed.
    if (!m_capture.arm(m_addButton, kCaptureMessage, kCaptureTimeoutMs)) {
      MessageBeep(MB_ICONWARNING);
      return;
    }
    m_capturing = true;
    // The focus loss of the button ends the capture.
    SetFocus(m_addButton);
    SetWindowTextW(m_form->control(CTL_LOCAL_KEYS), tr(T::SetPressKey));
  }

  // Ends the capture from outside (focus lost, Clear, button destroyed):
  // removes the hook at once.
  void cancelCapture()
  {
    m_capture.disarm();
    endCapture();
  }

  // Back to the list of keys. The hook stays until the key-up of the key it
  // took, so that no other application sees that key-up alone.
  void endCapture()
  {
    if (m_capturing) {
      m_capturing = false;
      showKeys();
    }
  }

  // The message of the hook: the key taken (or 0 on timeout), already
  // swallowed. A message of a capture that already ended is ignored.
  void onCaptureMessage(unsigned vk, bool extended)
  {
    if (!m_capturing) {
      return;
    }
    m_capturing = false;
    if (vk == 0 || vk == VK_ESCAPE) {
      showKeys();
    } else if (canBeLocalKey(vk)) {
      m_keys.set(WinHooks::localKeyIndex(vk, extended));
      apply();
    } else {
      MessageBeep(MB_ICONWARNING);
      showKeys();
    }
  }

  void apply()
  {
    StringStorage text = WinHooks::formatLocalKeys(m_keys);
    ViewerConfig::getInstance()->setLocalKeys(text.getString());
    saveViewerConfig();
    WinHooks::setLocalKeys(m_keys);
    showKeys();
  }

  void showKeys()
  {
    std::wstring text;
    for (unsigned i = 0; i < m_keys.size(); i++) {
      if (!m_keys.test(i)) continue;
      if (!text.empty()) text += L", ";
      text += localKeyName(i);
    }
    if (text.empty()) {
      text = tr(T::SetNoKeys);
    }
    SetWindowTextW(m_form->control(CTL_LOCAL_KEYS), text.c_str());
  }

  static LRESULT CALLBACK captureProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                      UINT_PTR id, DWORD_PTR data)
  {
    LocalKeysEditor *editor = reinterpret_cast<LocalKeysEditor *>(data);
    switch (message) {
    case kCaptureMessage:
      editor->onCaptureMessage(static_cast<unsigned>(wParam), (lParam & 1) != 0);
      return 0;
    case WM_KILLFOCUS:
      editor->cancelCapture();
      break;
    case WM_NCDESTROY:
      // The form is going away: no row left to restore.
      editor->m_capture.disarm();
      editor->m_capturing = false;
      RemoveWindowSubclass(hwnd, captureProc, id);
      editor->m_addButton = 0;
      break;
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
  }

  SettingsForm *m_form;
  HWND m_addButton;
  bool m_capturing;
  WinHooks::LocalKeySet m_keys;
  WinHooks::KeyCapture m_capture;
};

// ------------------------------------------------- Connection and Input

// The connection options of one section, applied to the defaults of new
// connections and saved at every change.
class ConnectionOptionsSection : public SettingsSection
{
public:
  ConnectionOptionsSection(SettingsSectionId id, ConnectionConfig *defaults)
  : m_id(id),
    m_form(0),
    m_defaults(defaults)
  {
  }

  virtual void build(SettingsForm *form)
  {
    m_form = form;
    if (m_id == SETTINGS_CONNECTION) {
      buildConnection(form);
    } else {
      buildInput(form);
    }
    m_options.bind([form](UINT controlId) { return form->control(controlId); });
    m_options.load(m_defaults, false);
    if (m_id == SETTINGS_INPUT) {
      // Not part of ConnectionOptionsForm, which the Options dialog shares.
      check(form->control(CTL_FT_ASK + m_defaults->getFileTransferPolicy()), true);
    }
  }

  virtual void onCommand(UINT controlId, UINT notification)
  {
    if (m_localKeys.onCommand(controlId, notification)) {
      return;
    }
    if (controlId >= CTL_FT_ASK && controlId <= CTL_FT_NEVER) {
      if (notification == BN_CLICKED && isChecked(m_form->control(controlId))) {
        m_defaults->setFileTransferPolicy(controlId - CTL_FT_ASK);
        save();
      }
      return;
    }
    if (m_options.onCommand(controlId, notification)) {
      save();
    }
  }

  virtual void onHScroll(HWND control)
  {
    if (m_options.onHScroll(control)) {
      save();
    }
  }

private:
  void buildConnection(SettingsForm *form)
  {
    form->setHeading(SettingsSections::title(m_id), tr(T::SetConnectionSubtitle));
    ConnectionOptionRows::addEncoding(form);
    ConnectionOptionRows::addSession(form);
    ConnectionOptionRows::addCursors(form);
  }

  void buildInput(SettingsForm *form)
  {
    form->setHeading(SettingsSections::title(m_id), tr(T::SetInputSubtitle));
    ConnectionOptionRows::addRestrictions(form);
    form->header(tr(T::SetFileTransfer));
    form->radio(CTL_FT_ASK, tr(T::SetFtAsk), true);
    form->radio(CTL_FT_ALLOW, tr(T::SetFtAllow), false);
    form->radio(CTL_FT_NEVER, tr(T::SetFtNever), false);
    form->note(tr(T::SetFileTransferNote));
    ConnectionOptionRows::addMouse(form);
    m_localKeys.build(form);
  }

  void save()
  {
    m_options.save(m_defaults);
    DefaultConnectionConfig::save(m_defaults);
  }

  SettingsSectionId m_id;
  SettingsForm *m_form;
  ConnectionConfig *m_defaults;
  ConnectionOptionsForm m_options;
  // Input only.
  LocalKeysEditor m_localKeys;
};

// ------------------------------------------------------------------- Display

class DisplaySection : public SettingsSection
{
public:
  virtual void build(SettingsForm *form)
  {
    m_form = form;
    form->setHeading(SettingsSections::title(SETTINGS_DISPLAY), tr(T::SetDisplaySubtitle));
    form->header(tr(T::SetRenderer));
    form->radio(CTL_RENDERER_GDI, tr(T::SetRendererGdi), true);
    form->radio(CTL_RENDERER_AUTO, tr(T::SetRendererAuto), false);
    form->radio(CTL_RENDERER_GPU, tr(T::SetRendererGpu), false);
    form->note(tr(T::SetRendererNote));
    if (RenderSettings::isOverridden()) {
      form->note(tr(T::SetRendererOverride));
    }
    form->header(tr(T::SetScaling));
    form->note(tr(T::SetScalingNote));
    RenderSettings::Mode mode = RenderSettings::DEFAULT_MODE;
    RenderSettings::readStored(&mode);
    check(form->control(CTL_RENDERER_GDI + mode), true);
  }

  virtual void onCommand(UINT controlId, UINT notification)
  {
    if (notification != BN_CLICKED || controlId < CTL_RENDERER_GDI ||
        controlId > CTL_RENDERER_GPU || !isChecked(m_form->control(controlId))) {
      return;
    }
    RenderSettings::store(static_cast<RenderSettings::Mode>(controlId - CTL_RENDERER_GDI));
  }

private:
  SettingsForm *m_form;
};

// ------------------------------------------------------------------- General

// General, and Advanced (advanced: the listening port and logging). Both
// share the handling of their controls; a control a section does not have
// is never found (SettingsForm::control() returns 0).
class GeneralSection : public SettingsSection
{
public:
  GeneralSection(SettingsActions *actions, bool advanced)
  : m_form(0),
    m_actions(actions),
    m_advanced(advanced)
  {
  }

  virtual void build(SettingsForm *form)
  {
    m_form = form;
    ViewerConfig *config = ViewerConfig::getInstance();
    if (m_advanced) {
      form->setHeading(SettingsSections::title(SETTINGS_ADVANCED), tr(T::SetAdvancedSubtitle));
      form->header(tr(T::SetListeningMode));
      form->note(tr(T::SetListeningNote));
      setNumber(form->numberField(CTL_LISTEN_PORT, tr(T::SetListenPort), 1, 65535),
                config->getListenPort());
      form->header(tr(T::SetLogging));
      form->note(tr(T::SetLoggingNote));
      setNumber(form->numberField(CTL_LOG_LEVEL, tr(T::SetLogLevel), 0, 9),
                config->getLogLevel());
      SetWindowTextW(form->textField(CTL_LOG_FILE, tr(T::SetLogFile)), logFileName().c_str());
      form->button(CTL_LOCATE_LOG, tr(T::SetLocateLog), true);
      updateLocate();
      return;
    }
    form->setHeading(SettingsSections::title(SETTINGS_GENERAL), tr(T::SetGeneralSubtitle));
    // The language of the interface (FarSightVNC's own key).
    form->header(tr(T::LanguageHeader));
    HWND language = form->comboBox(CTL_LANGUAGE, tr(T::LanguageLabel), 260.0f);
    const T choices[3] = { T::LanguageAutomatic, T::LanguageEnglish, T::LanguagePortuguese };
    for (int i = 0; i < 3; i++) {
      SendMessage(language, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(tr(choices[i])));
    }
    SendMessage(language, CB_SETCURSEL, static_cast<WPARAM>(UiLanguage::loadSetting()), 0);
    form->note(tr(T::LanguageNote));
    form->header(tr(T::SetInterface));
    form->note(tr(T::SetInterfaceNote));
    check(form->checkBox(CTL_SHOW_TOOLBAR, tr(T::SetShowToolbar)),
          config->isToolbarShown());
    form->header(tr(T::SetHomePage));
    check(form->checkBox(CTL_ONLINE_STATUS, tr(T::SetOnlineStatus)),
          HostMetadata().isOnlineStatusShown());
    form->note(tr(T::SetOnlineStatusNote));
    form->header(tr(T::SetHistory));
    setNumber(form->numberField(CTL_HISTORY_LIMIT, tr(T::SetHistoryLimit), 0, 1024),
              config->getHistoryLimit());
    form->button(CTL_CLEAR_HISTORY, tr(T::SetClearHistory), true);
    form->note(tr(T::SetClearHistoryNote));
  }

  virtual void onCommand(UINT controlId, UINT notification)
  {
    ViewerConfig *config = ViewerConfig::getInstance();
    switch (controlId) {
    case CTL_LANGUAGE:
      if (notification == CBN_SELCHANGE) {
        LRESULT index = SendMessage(m_form->control(CTL_LANGUAGE), CB_GETCURSEL, 0, 0);
        if (index >= 0 && index <= 2) {
          // Saved at once; the windows change their texts when the posted
          // message arrives (this section is built again then).
          UiLanguage::change(static_cast<fsv::i18n::LanguageSetting>(index));
        }
      }
      break;
    case CTL_SHOW_TOOLBAR:
      if (notification == BN_CLICKED) {
        config->showToolbar(isChecked(m_form->control(CTL_SHOW_TOOLBAR)));
        changed();
      }
      break;
    case CTL_ONLINE_STATUS:
      // FarSightVNC's own key; the Home page reads it when it is shown again.
      if (notification == BN_CLICKED) {
        HostMetadata().setOnlineStatusShown(isChecked(m_form->control(CTL_ONLINE_STATUS)));
      }
      break;
    case CTL_HISTORY_LIMIT:
    case CTL_LISTEN_PORT:
    case CTL_LOG_LEVEL:
      // A number applies when the field loses the focus: typing "32" must
      // not cut the history to 3 entries on the way.
      if (notification == EN_KILLFOCUS) {
        commit();
      } else if (notification == EN_CHANGE && controlId == CTL_LOG_LEVEL) {
        updateLocate();
      }
      break;
    case CTL_CLEAR_HISTORY:
      if (notification == BN_CLICKED) {
        config->getConnectionHistory()->load();
        config->getConnectionHistory()->clear();
        m_actions->onViewerConfigChanged();
      }
      break;
    case CTL_LOCATE_LOG:
      if (notification == BN_CLICKED) {
        locateLog();
      }
      break;
    }
  }

  virtual void commit()
  {
    if (m_form == 0) {
      return;
    }
    ViewerConfig *config = ViewerConfig::getInstance();
    bool modified = false;
    int value;
    HWND field = m_form->control(CTL_HISTORY_LIMIT);
    if (field != 0) {
      if (getNumber(field, &value) && value != config->getHistoryLimit()) {
        int oldLimit = config->getHistoryLimit();
        config->setHistoryLimit(value);
        if (config->getHistoryLimit() < oldLimit) {
          config->getConnectionHistory()->truncate();
        }
        modified = true;
      }
      setNumber(field, config->getHistoryLimit());
    }
    field = m_form->control(CTL_LISTEN_PORT);
    if (field != 0) {
      if (getNumber(field, &value) && value >= 1 && value != config->getListenPort()) {
        config->setListenPort(value);
        modified = true;
      }
      setNumber(field, config->getListenPort());
    }
    field = m_form->control(CTL_LOG_LEVEL);
    if (field != 0) {
      if (getNumber(field, &value) && value != config->getLogLevel()) {
        config->setLogLevel(value);
        modified = true;
      }
      setNumber(field, config->getLogLevel());
    }
    if (modified) {
      changed();
    }
  }

private:
  void changed()
  {
    saveViewerConfig();
    m_actions->onViewerConfigChanged();
  }

  std::wstring logFileName() const
  {
    return toWide(ViewerConfig::getInstance()->getPathToLogFile()) + L"\\" +
           toWide(LogNames::VIEWER_LOG_FILE_STUB_NAME) + L".log";
  }

  // "Locate" works when logging is on and the file exists.
  void updateLocate()
  {
    int level = 0;
    bool logging = getNumber(m_form->control(CTL_LOG_LEVEL), &level) && level != 0;
    std::wstring name = logFileName();
    bool exists = GetFileAttributesW(name.c_str()) != INVALID_FILE_ATTRIBUTES;
    EnableWindow(m_form->control(CTL_LOG_FILE), logging);
    EnableWindow(m_form->control(CTL_LOCATE_LOG), logging && exists);
  }

  void locateLog()
  {
    StringStorage command;
    command.format(_T("explorer /select,%s\\%s.log"),
                   ViewerConfig::getInstance()->getPathToLogFile(),
                   LogNames::VIEWER_LOG_FILE_STUB_NAME);
    Process explorer(command.getString());
    try {
      explorer.start();
    } catch (...) {
      MessageBeep(MB_ICONWARNING);
    }
  }

  SettingsForm *m_form;
  SettingsActions *m_actions;
  bool m_advanced;
};

// ------------------------------------------------------------------- Updates

class UpdatesSection : public SettingsSection
{
public:
  explicit UpdatesSection(SettingsActions *actions)
  : m_form(0),
    m_actions(actions)
  {
  }

  virtual void build(SettingsForm *form)
  {
    m_form = form;
    UpdateController::Preferences preferences = m_actions->updatePreferences();
    form->setHeading(SettingsSections::title(SETTINGS_UPDATES), tr(T::SetUpdatesSubtitle));
    // This version: its number, channel and the last check, then the
    // buttons.
    form->header(tr(T::SetThisVersion));
    std::wstring version = preferences.available && !preferences.currentVersion.empty()
                             ? preferences.currentVersion
                             : SettingsSections::productVersion();
    form->value(tr(T::SetInstalledVersion), version.c_str());
    form->value(tr(T::SetChannel), channelOf(version));
    form->value(tr(T::SetLastCheck), lastCheckText(preferences.lastCheckUnix).c_str());
    HWND checkNow = form->button(CTL_CHECK_NOW, tr(T::SetCheckNow));
    form->button(CTL_RELEASES, tr(T::SetOpenReleases), true);
    if (preferences.disabledByPolicy) {
      form->note(tr(T::SetUpdatesPolicy));
    } else if (!preferences.available) {
      form->note(tr(T::SetUpdatesUnavailable));
    }
    form->header(tr(T::SetChecks));
    HWND autoCheck = form->checkBox(CTL_AUTO_CHECK, tr(T::SetAutoCheck));
    HWND prereleases = form->checkBox(CTL_PRERELEASES, tr(T::SetPrereleases));
    check(autoCheck, preferences.autoCheck);
    check(prereleases, preferences.includePrereleases);
    form->note(tr(T::SetUpdatesHow));
    bool enabled = preferences.available && !preferences.disabledByPolicy;
    EnableWindow(autoCheck, enabled);
    EnableWindow(prereleases, enabled);
    EnableWindow(checkNow, !preferences.disabledByPolicy);
  }

  virtual void onCommand(UINT controlId, UINT notification)
  {
    if (notification != BN_CLICKED) {
      return;
    }
    switch (controlId) {
    case CTL_AUTO_CHECK:
      m_actions->setUpdateAutoCheck(isChecked(m_form->control(CTL_AUTO_CHECK)));
      break;
    case CTL_PRERELEASES:
      m_actions->setUpdatePrereleases(isChecked(m_form->control(CTL_PRERELEASES)));
      break;
    case CTL_CHECK_NOW:
      m_actions->checkForUpdates();
      break;
    case CTL_RELEASES:
      ShellExecuteW(m_form->getHWnd(), L"open", UpdateController::releasesPageUrl().c_str(), 0, 0,
                    SW_SHOWNORMAL);
      break;
    }
  }

private:
  // The channel of a version: "1.10.0a" is alpha, "1.10.0b" beta, else
  // stable.
  static const wchar_t *channelOf(const std::wstring &version)
  {
    wchar_t last = version.empty() ? 0 : version[version.size() - 1];
    if (last == L'a') {
      return tr(T::UpdChannelAlpha);
    }
    if (last == L'b') {
      return tr(T::UpdChannelBeta);
    }
    return tr(T::UpdChannelStable);
  }

  // The time of the last check in the user's locale (short date and time).
  static std::wstring lastCheckText(std::uint64_t unixTime)
  {
    if (unixTime == 0) {
      return tr(T::SetNever);
    }
    time_t time = static_cast<time_t>(unixTime);
    struct tm local;
    if (localtime_s(&local, &time) != 0) {
      return tr(T::SetNever);
    }
    SYSTEMTIME st;
    ZeroMemory(&st, sizeof(st));
    st.wYear = static_cast<WORD>(local.tm_year + 1900);
    st.wMonth = static_cast<WORD>(local.tm_mon + 1);
    st.wDay = static_cast<WORD>(local.tm_mday);
    st.wHour = static_cast<WORD>(local.tm_hour);
    st.wMinute = static_cast<WORD>(local.tm_min);
    wchar_t date[64];
    wchar_t clock[64];
    if (GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, 0, date, 64) > 0 &&
        GetTimeFormatW(LOCALE_USER_DEFAULT, TIME_NOSECONDS, &st, 0, clock, 64) > 0) {
      return std::wstring(date) + L" " + clock;
    }
    wchar_t text[64];
    wcsftime(text, 64, L"%Y-%m-%d %H:%M", &local);
    return text;
  }

  SettingsForm *m_form;
  SettingsActions *m_actions;
};

// --------------------------------------------------------------------- About

class AboutSection : public SettingsSection
{
public:
  virtual void build(SettingsForm *form)
  {
    form->setHeading(SettingsSections::title(SETTINGS_ABOUT), tr(T::SetAboutSubtitle));
    form->value(tr(T::SetVersion), SettingsSections::productVersion().c_str());
    form->value(tr(T::SetBasedOn), L"TightVNC Viewer 2.8.90");
    form->header(tr(T::SetLicense));
    form->note(L"Copyright (C) 2026 FarSightVNC contributors.");
    form->note(L"Copyright (C) 2026 GlavSoft LLC. All Rights Reserved.");
    form->note(kLicense);
    form->header(tr(T::SetProject));
    form->note(tr(T::SetSourceCode));
    form->button(CTL_WEB_SITE, tr(T::SetWebSite));
    form->button(CTL_LICENSE, tr(T::SetGplLicense), true);
    form->header(tr(T::SetThirdParty));
    form->note(kLucideSource);
    form->note(kLucideCopyright);
    form->note(kLucidePermission);
    form->note(kLucideDisclaimer);
  }

  virtual void onCommand(UINT controlId, UINT notification)
  {
    if (notification != BN_CLICKED) {
      return;
    }
    if (controlId == CTL_WEB_SITE) {
      openUrl(IDS_URL_PRODUCT_FVA);
    } else if (controlId == CTL_LICENSE) {
      openUrl(IDS_URL_LICENSING_FVA);
    }
  }
};

}

std::wstring SettingsSections::productVersion()
{
  StringStorage path;
  Environment::getCurrentModulePath(&path);
  DWORD handle = 0;
  DWORD size = GetFileVersionInfoSize(path.getString(), &handle);
  if (size == 0) {
    return L"unknown";
  }
  std::vector<char> data(size);
  TCHAR *text = 0;
  UINT length = 0;
  if (GetFileVersionInfo(path.getString(), handle, size, &data[0]) &&
      VerQueryValue(&data[0], _T("\\StringFileInfo\\040904b0\\ProductVersion"),
                    reinterpret_cast<void **>(&text), &length) && length > 0) {
    return toWide(text);
  }
  return L"unknown";
}

const wchar_t *SettingsSections::title(SettingsSectionId section)
{
  return section < SETTINGS_SECTION_COUNT ? tr(kSections[section].title) : L"";
}

wchar_t SettingsSections::glyph(SettingsSectionId section)
{
  return section < SETTINGS_SECTION_COUNT ? kSections[section].glyph : 0;
}

int SettingsSections::icon(SettingsSectionId section)
{
  return section < SETTINGS_SECTION_COUNT ? kSections[section].icon : 0;
}

std::vector<std::wstring> SettingsSections::searchTexts(SettingsSectionId section)
{
  std::vector<std::wstring> texts;
  if (section >= SETTINGS_SECTION_COUNT) {
    return texts;
  }
  texts.push_back(tr(kSections[section].title));
  auto add = [&texts](const T *list, size_t count) {
    for (size_t i = 0; i < count; i++) {
      texts.push_back(tr(list[i]));
    }
  };
  switch (section) {
  case SETTINGS_GENERAL:
    add(kGeneralTexts, sizeof(kGeneralTexts) / sizeof(kGeneralTexts[0]));
    break;
  case SETTINGS_APPEARANCE:
    add(kAppearanceTexts, sizeof(kAppearanceTexts) / sizeof(kAppearanceTexts[0]));
    break;
  case SETTINGS_CONNECTION:
    add(kConnectionTexts, sizeof(kConnectionTexts) / sizeof(kConnectionTexts[0]));
    break;
  case SETTINGS_DISPLAY:
    add(kDisplayTexts, sizeof(kDisplayTexts) / sizeof(kDisplayTexts[0]));
    break;
  case SETTINGS_INPUT:
    add(kInputTexts, sizeof(kInputTexts) / sizeof(kInputTexts[0]));
    break;
  case SETTINGS_UPDATES:
    add(kUpdatesTexts, sizeof(kUpdatesTexts) / sizeof(kUpdatesTexts[0]));
    break;
  case SETTINGS_ADVANCED:
    add(kAdvancedTexts, sizeof(kAdvancedTexts) / sizeof(kAdvancedTexts[0]));
    break;
  default:
    add(kAboutTexts, sizeof(kAboutTexts) / sizeof(kAboutTexts[0]));
    break;
  }
  return texts;
}

std::unique_ptr<SettingsSection> SettingsSections::create(SettingsSectionId section,
                                                          ConnectionConfig *defaults,
                                                          SettingsActions *actions)
{
  switch (section) {
  case SETTINGS_APPEARANCE:
    return std::unique_ptr<SettingsSection>(new AppearanceSection());
  case SETTINGS_CONNECTION:
  case SETTINGS_INPUT:
    return std::unique_ptr<SettingsSection>(new ConnectionOptionsSection(section, defaults));
  case SETTINGS_DISPLAY:
    return std::unique_ptr<SettingsSection>(new DisplaySection());
  case SETTINGS_GENERAL:
    return std::unique_ptr<SettingsSection>(new GeneralSection(actions, false));
  case SETTINGS_ADVANCED:
    return std::unique_ptr<SettingsSection>(new GeneralSection(actions, true));
  case SETTINGS_UPDATES:
    return std::unique_ptr<SettingsSection>(new UpdatesSection(actions));
  default:
    return std::unique_ptr<SettingsSection>(new AboutSection());
  }
}
