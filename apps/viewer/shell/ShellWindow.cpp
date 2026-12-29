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
// Modified for FarSightVNC on 2026-11-12: "+" new connection button of the title bar (client button, tooltip).
// Modified for FarSightVNC on 2026-11-22: the tabs are an fsv::shell::TabModel (any number of tabs, active index).
// Modified for FarSightVNC on 2026-11-23: browser-style tabs (title bar tab strip, per-tab activation, closing and reconnection).
// Modified for FarSightVNC on 2026-11-23: tab keyboard shortcuts (onShortcutKey()).
// Modified for FarSightVNC on 2026-12-05: the tab shortcuts also work on a session tab whose password panel is up.
// Modified for FarSightVNC on 2026-12-22: the framed window fills the work area of the monitor, not the whole monitor (taskbar stays visible).
// Modified for FarSightVNC on 2026-12-23: the Home tab is titled "FarSightVNC"; each tab gets its icon in the title bar.
// Modified for FarSightVNC on 2026-12-24: one Home tab, always first; sessions open after the last session (TabPlacement.h).
// Modified for FarSightVNC on 2026-12-24: theme button of the title bar (toggleTheme()).
// Modified for FarSightVNC on 2026-12-24: the theme button can be hidden (right click on it, the system menu, Settings).
// Modified for FarSightVNC on 2026-12-24: pinned tabs (tab menu, compact tabs after Home, kept for the next start as placeholders).
// Modified for FarSightVNC on 2026-12-28: one pinned Home per window (pin icon, never closed); "+" and Ctrl+T open a new-tab Home that the session replaces.
//

#include "ShellWindow.h"

#include "gui/d2d/Theme.h"
#include "HomeTab.h"
#include "ReconnectTab.h"
#include "PinnedPlaceholderTab.h"
#include "FrameGeometry.h"
#include "TabClosePolicy.h"
#include "ShellShortcuts.h"
#include "../ViewerInstance.h"

#include "gui/DpiUtils.h"
#include "../NamingDefs.h"
#include "../resource.h"

#include "Language.h"
#include "ShellPreferences.h"
#include "UiText.h"
#include "client-config/ViewerConfig.h"
#include "client-config/ViewerSettingsManager.h"
#include "gui/d2d/MenuIcons.h"

#include <CommCtrl.h>

#ifndef SM_CXPADDEDBORDER
#define SM_CXPADDEDBORDER 92
#endif
#ifndef WM_NCMOUSELEAVE
#define WM_NCMOUSELEAVE 0x02A2
#endif

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

// Window property that holds the ShellWindow of frameProc().
const TCHAR kShellProperty[] = _T("FarSightVNC.ShellWindow");
// Height of the top resize edge inside the title bar, in DIPs.
const int kTopResizeEdge = 5;
// Title of the Home tab and size of the content of a new Home window, in
// DIPs.
const TCHAR kHomeTitle[] = _T("FarSightVNC");
// Mark of the items the shell copies into its system menu (dwItemData).
const ULONG_PTR kSessionMenuTag = 0x46535643;
// Section of the Settings page shown last in this process: the settings
// button opens it again.
SettingsSectionId s_lastSection = SETTINGS_APPEARANCE;
const float kHomeWidth = 900.0f;
const float kHomeHeight = 640.0f;

// Tooltips: the "+" button, and the title of the tab under the pointer when
// it is cut.
const UINT_PTR kNewTabToolId = 1;
const UINT_PTR kTabToolId = 2;
const UINT_PTR kThemeToolId = 3;
// "Show theme button" of the system menu and of the menu of the theme
// button (a multiple of 16, as system menu commands must be).
const UINT kShowThemeButtonCommand = 0xA8C0;
// Commands of the menu of a tab.
const UINT kTabMenuPin = 1;
const UINT kTabMenuClose = 2;

// Tooltip of the theme button: what a click does.
const wchar_t *themeTooltip()
{
  return tr(Theme::isDark() ? T::ShellThemeToLight : T::ShellThemeToDark);
}

// MARGINS of uxtheme.h, declared here because util/winhdr.h hides the DWM
// API (WINVER 0x0501); DwmExtendFrameIntoClientArea is loaded at run time.
struct FrameMargins
{
  int leftWidth;
  int rightWidth;
  int topHeight;
  int bottomHeight;
};
typedef HRESULT (WINAPI *DwmExtendFrameIntoClientAreaFunc)(HWND, const FrameMargins *);

DwmExtendFrameIntoClientAreaFunc dwmExtendFrameIntoClientArea()
{
  static bool loaded = false;
  static DwmExtendFrameIntoClientAreaFunc function = 0;
  if (!loaded) {
    loaded = true;
    HMODULE dwmapi = LoadLibrary(_T("dwmapi.dll"));
    if (dwmapi != 0) {
      function = reinterpret_cast<DwmExtendFrameIntoClientAreaFunc>(
        GetProcAddress(dwmapi, "DwmExtendFrameIntoClientArea"));
    }
  }
  return function;
}

// ABM_GETAUTOHIDEBAREX (shellapi.h, Vista and later) is only declared for
// newer targets than WINVER 0x0501.
#ifndef ABM_GETAUTOHIDEBAREX
#define ABM_GETAUTOHIDEBAREX 0x0000000b
#endif

// Pixels of the framed window left uncovered at the edge of an auto-hide
// taskbar so that the taskbar can still pop up.
const int kAutoHideRevealPixels = 2;

// Edges of the monitor that hold an auto-hide taskbar.
unsigned autoHideEdges(const RECT &monitor)
{
  const struct { UINT edge; unsigned bit; } edges[] = {
    { ABE_LEFT, fsv::shell::FRAME_EDGE_LEFT },
    { ABE_TOP, fsv::shell::FRAME_EDGE_TOP },
    { ABE_RIGHT, fsv::shell::FRAME_EDGE_RIGHT },
    { ABE_BOTTOM, fsv::shell::FRAME_EDGE_BOTTOM }
  };
  unsigned result = 0;
  for (const auto &entry : edges) {
    APPBARDATA data = { sizeof(data) };
    data.uEdge = entry.edge;
    data.rc = monitor;
    if (SHAppBarMessage(ABM_GETAUTOHIDEBAREX, &data) != 0) {
      result |= entry.bit;
    }
  }
  return result;
}

// Rectangle of the framed window on the monitor: its work area, so that the
// taskbar is never covered.
RECT framedMonitorRect(const MONITORINFO &info)
{
  return fsv::shell::framedRect(info.rcMonitor, info.rcWork, autoHideEdges(info.rcMonitor),
                                kAutoHideRevealPixels);
}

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

bool isWindowButton(TitleBarPart part)
{
  return part == TITLE_BAR_MINIMIZE || part == TITLE_BAR_MAXIMIZE || part == TITLE_BAR_CLOSE;
}

// Parts in the client area of the shell (the others are non-client).
bool isClientButton(TitleBarPart part)
{
  return part == TITLE_BAR_NEW_TAB || part == TITLE_BAR_TAB ||
         part == TITLE_BAR_TAB_CLOSE || part == TITLE_BAR_THEME;
}

// Appends the items of source to target (position -1) or inserts them from
// position; submenus are copied. The items of the top level carry
// kSessionMenuTag.
void copyMenuItems(HMENU source, HMENU target, int position, bool tag)
{
  int count = GetMenuItemCount(source);
  for (int i = 0; i < count; i++) {
    TCHAR text[256];
    text[0] = 0;
    MENUITEMINFO info;
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    info.fMask = MIIM_ID | MIIM_STATE | MIIM_FTYPE | MIIM_SUBMENU | MIIM_STRING;
    info.dwTypeData = text;
    info.cch = sizeof(text) / sizeof(text[0]) - 1;
    if (!GetMenuItemInfo(source, i, TRUE, &info)) {
      continue;
    }
    MENUITEMINFO copy;
    ZeroMemory(&copy, sizeof(copy));
    copy.cbSize = sizeof(copy);
    copy.fMask = MIIM_FTYPE | MIIM_DATA;
    copy.fType = info.fType & MFT_SEPARATOR;
    copy.dwItemData = tag ? kSessionMenuTag : 0;
    if (!(info.fType & MFT_SEPARATOR)) {
      copy.fMask |= MIIM_ID | MIIM_STATE | MIIM_STRING;
      copy.wID = info.wID;
      copy.fState = info.fState;
      copy.dwTypeData = text;
      if (info.hSubMenu != 0) {
        HMENU submenu = CreatePopupMenu();
        copyMenuItems(info.hSubMenu, submenu, -1, false);
        copy.fMask |= MIIM_SUBMENU;
        copy.hSubMenu = submenu;
      }
    }
    int where = position < 0 ? GetMenuItemCount(target) : position++;
    InsertMenuItem(target, where, TRUE, &copy);
  }
}

}

ShellWindow::ShellWindow(const TCHAR *windowClassName, Logger *logger, HomeActions *home,
                         SettingsActions *settings)
: m_logWriter(logger),
  m_home(home),
  m_settingsActions(settings),
  m_stagedReplaceId(0),
  m_nextTabId(1),
  m_settings(0),
  m_middleTabId(0),
  m_lastFocus(0),
  m_destroyed(false),
  m_closingFrame(false),
  m_sessionWasShown(false),
  m_isFullscreen(false),
  m_chromeFullscreen(false),
  m_chromeFullscreenRect{},
  m_baseProc(0),
  m_tooltip(0),
  m_frameActive(false),
  m_trackingMouse(false),
  m_trackingNcMouse(false)
{
  ZeroMemory(&m_windowedPlacement, sizeof(m_windowedPlacement));
  m_windowedPlacement.length = sizeof(m_windowedPlacement);

  StringStorage windowClass(windowClassName);
  StringStorage title(WindowNames::TVN_WINDOW_TITLE_NAME);
  setClass(&windowClass);
  createWindow(&title, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
  loadIcon(IDI_APPICON);
  if (m_hWnd == 0) {
    return;
  }
  SetProp(m_hWnd, kShellProperty, static_cast<HANDLE>(this));
  m_baseProc = reinterpret_cast<WNDPROC>(
    SetWindowLongPtr(m_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(frameProc)));
  m_chrome.attach(m_hWnd, DpiUtils::getDpiForWindow(m_hWnd));
  // The border of the frame follows the theme (the caption is ours).
  Theme::applyWindowDarkMode(m_hWnd);
  m_titleBar.setThemeButton(ShellPreferences::showThemeButton(), Theme::isDark());
  createTooltip();
  updateDwmFrame();
  // Recalculates the frame without the caption (WM_NCCALCSIZE).
  SetWindowPos(m_hWnd, 0, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

ShellWindow::~ShellWindow()
{
  // The tabs reference sessions owned elsewhere: never call them from here.
  m_staged.reset();
  m_tabs.clear();
  // ~BaseWindow destroys a window that still exists: its messages must not
  // reach this object any more.
  restoreBaseProc();
}

void ShellWindow::restoreBaseProc()
{
  if (m_hWnd != 0 && m_baseProc != 0) {
    SetWindowLongPtr(m_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(m_baseProc));
    RemoveProp(m_hWnd, kShellProperty);
  }
}

LRESULT CALLBACK ShellWindow::frameProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  ShellWindow *shell = static_cast<ShellWindow *>(GetProp(hwnd, kShellProperty));
  if (shell == 0 || shell->m_baseProc == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  LRESULT result = 0;
  if (shell->onFrameMessage(message, wParam, lParam, &result)) {
    return result;
  }
  WNDPROC baseProc = shell->m_baseProc;
  if (message == WM_NCDESTROY) {
    // The last message of the window: the class procedure handles it (and
    // marks the shell as destroyed) without this procedure.
    SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(baseProc));
    RemoveProp(hwnd, kShellProperty);
  }
  return CallWindowProc(baseProc, hwnd, message, wParam, lParam);
}

LRESULT ShellWindow::callBaseProc(UINT message, WPARAM wParam, LPARAM lParam)
{
  return CallWindowProc(m_baseProc, m_hWnd, message, wParam, lParam);
}

bool ShellWindow::onFrameMessage(UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result)
{
  if (message == SettingsPage::closeMessage()) {
    // Back or Esc on the Settings page (posted by the page).
    if (m_settings != 0 && reinterpret_cast<HWND>(wParam) == m_settings->viewHwnd()) {
      closeTab(m_tabs.indexOf(m_settings));
    }
    *result = 0;
    return true;
  }
  if (message == UiLanguage::changedMessage()) {
    // The title of the Settings tab and the tooltip of "+"; the pages
    // change their own texts.
    if (m_settings != 0) {
      m_settings->setTitles(StringStorage(WindowNames::TVN_WINDOW_TITLE_NAME),
                            tr(T::ShellSettingsTab));
    }
    if (m_tooltip != 0) {
      TOOLINFOW tool;
      ZeroMemory(&tool, sizeof(tool));
      tool.cbSize = sizeof(tool);
      tool.hwnd = m_hWnd;
      tool.uId = kNewTabToolId;
      tool.lpszText = const_cast<wchar_t *>(tr(T::ShellNewTabTooltip));
      SendMessage(m_tooltip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tool));
    }
    updateThemeTooltip();
    refreshTabBar();
    applyWindowTitle();
    *result = 0;
    return true;
  }
  if (message == ShellPreferences::changedMessage()) {
    // The theme button was shown or hidden (here or in another window).
    m_titleBar.setThemeButton(ShellPreferences::showThemeButton(), Theme::isDark());
    refreshTabBar();
    *result = 0;
    return true;
  }
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == Theme::changedMessage()) {
    Theme::applyWindowDarkMode(m_hWnd);
    // The theme button shows the other theme.
    m_titleBar.setThemeButton(m_titleBar.themeButtonVisible(), Theme::isDark());
    updateThemeTooltip();
    InvalidateRect(m_hWnd, 0, TRUE);
    *result = 0;
    return true;
  }
  if (m_tooltip != 0 && message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) {
    MSG relay = { m_hWnd, message, wParam, lParam, 0, { 0, 0 } };
    SendMessage(m_tooltip, TTM_RELAYEVENT, 0, reinterpret_cast<LPARAM>(&relay));
  }
  switch (message) {
  case WM_NCCALCSIZE:
    if (wParam == TRUE && !m_isFullscreen && !m_chromeFullscreen) {
      // The default frame minus the caption: the title bar is part of the
      // client area, the resize borders stay. A maximized window extends
      // past its monitor by the frame on every side, so the top of its
      // client area moves down by that much to stay on screen.
      NCCALCSIZE_PARAMS *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(lParam);
      LONG windowTop = params->rgrc[0].top;
      *result = callBaseProc(message, wParam, lParam);
      params->rgrc[0].top = windowTop;
      if (IsZoomed(m_hWnd)) {
        params->rgrc[0].top += maximizedFrameThickness();
      }
      return true;
    }
    return false;
  case WM_NCHITTEST:
    if (m_isFullscreen) {
      return false;
    }
    *result = hitTest(wParam, lParam);
    return true;
  case WM_NCMOUSEMOVE:
  {
    // DefWindowProc would track and paint the classic caption buttons: the
    // title bar handles them.
    TitleBarPart part = windowButtonFromHitCode(wParam);
    trackMouseLeave(true);
    if (m_titleBar.setHover(part)) {
      invalidateTitleBar();
    }
    if (part != TITLE_BAR_NONE) {
      *result = 0;
      return true;
    }
    return false;
  }
  case WM_NCMOUSELEAVE:
    m_trackingNcMouse = false;
    if (isWindowButton(m_titleBar.pressed())) {
      m_titleBar.setPressed(TITLE_BAR_NONE);
      invalidateTitleBar();
    }
    if (isWindowButton(m_titleBar.hover()) && m_titleBar.setHover(TITLE_BAR_NONE)) {
      invalidateTitleBar();
    }
    *result = 0;
    return true;
  case WM_NCLBUTTONDOWN:
  case WM_NCLBUTTONDBLCLK:
  {
    TitleBarPart part = windowButtonFromHitCode(wParam);
    if (part == TITLE_BAR_NONE) {
      return false;
    }
    m_titleBar.setPressed(part);
    m_titleBar.setHover(part);
    invalidateTitleBar();
    *result = 0;
    return true;
  }
  case WM_NCLBUTTONUP:
  {
    TitleBarPart pressed = m_titleBar.pressed();
    if (!isWindowButton(pressed)) {
      return false;
    }
    m_titleBar.setPressed(TITLE_BAR_NONE);
    invalidateTitleBar();
    if (windowButtonFromHitCode(wParam) == pressed) {
      executeTitleBarPart(pressed, TitleBar::kNoTab);
    }
    *result = 0;
    return true;
  }
  case WM_INITMENUPOPUP:
    // The system menu shows the session menu of the active tab.
    if (HIWORD(lParam) != 0) {
      refreshSystemMenu();
    }
    return false;
  case WM_MOUSEMOVE:
  {
    // The tab strip and its "+" button use client mouse messages.
    size_t tab;
    TitleBarPart part = partAtClientPoint(lParam, &tab);
    if (isClientButton(part)) {
      trackMouseLeave(false);
    }
    if (m_titleBar.setHover(isClientButton(part) ? part : TITLE_BAR_NONE, tab)) {
      invalidateTitleBar();
      updateTabTooltip();
    }
    return false;
  }
  case WM_MOUSELEAVE:
    m_trackingMouse = false;
    if (isClientButton(m_titleBar.hover()) && m_titleBar.pressed() == TITLE_BAR_NONE) {
      m_titleBar.setHover(TITLE_BAR_NONE);
      invalidateTitleBar();
      updateTabTooltip();
    }
    *result = 0;
    return true;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
  {
    size_t tab;
    TitleBarPart part = partAtClientPoint(lParam, &tab);
    if (!isClientButton(part)) {
      return false;
    }
    m_titleBar.setPressed(part, tab);
    m_titleBar.setHover(part, tab);
    SetCapture(m_hWnd);
    invalidateTitleBar();
    *result = 0;
    return true;
  }
  case WM_LBUTTONUP:
  {
    TitleBarPart pressed = m_titleBar.pressed();
    size_t pressedTab = m_titleBar.pressedTab();
    if (!isClientButton(pressed)) {
      return false;
    }
    m_titleBar.setPressed(TITLE_BAR_NONE);
    ReleaseCapture();
    invalidateTitleBar();
    size_t tab;
    if (partAtClientPoint(lParam, &tab) == pressed && tab == pressedTab) {
      executeTitleBarPart(pressed, tab);
    }
    *result = 0;
    return true;
  }
  case WM_RBUTTONUP:
  {
    // The menu of the theme button: it can be hidden from here. The empty
    // part of the bar is the caption: its right click opens the system menu,
    // which has the same item (refreshSystemMenu()).
    size_t tab;
    TitleBarPart part = partAtClientPoint(lParam, &tab);
    if (part != TITLE_BAR_THEME && part != TITLE_BAR_TAB && part != TITLE_BAR_TAB_CLOSE) {
      return false;
    }
    POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    ClientToScreen(m_hWnd, &point);
    if (part == TITLE_BAR_THEME) {
      showThemeButtonMenu(point);
    } else {
      showTabMenu(tab, point);
    }
    *result = 0;
    return true;
  }
  case WM_MBUTTONDOWN:
  {
    // The middle button closes the tab it was pressed and released on.
    size_t tab;
    TitleBarPart part = partAtClientPoint(lParam, &tab);
    if (part != TITLE_BAR_TAB && part != TITLE_BAR_TAB_CLOSE) {
      return false;
    }
    m_middleTabId = m_tabs.at(tab) != 0 ? m_tabs.at(tab)->id() : 0;
    *result = 0;
    return true;
  }
  case WM_MBUTTONUP:
  {
    unsigned id = m_middleTabId;
    m_middleTabId = 0;
    size_t tab;
    TitleBarPart part = partAtClientPoint(lParam, &tab);
    if (id == 0 || (part != TITLE_BAR_TAB && part != TITLE_BAR_TAB_CLOSE)) {
      return false;
    }
    // Like a browser, the middle button does not close a pinned tab: its
    // menu (Close tab) and Ctrl+W do.
    if (m_tabs.at(tab) != 0 && m_tabs.at(tab)->id() == id && !m_tabs.at(tab)->isPinned()) {
      m_titleBar.setHover(TITLE_BAR_NONE);
      closeTab(tab);
    }
    *result = 0;
    return true;
  }
  case WM_CAPTURECHANGED:
    if (isClientButton(m_titleBar.pressed())) {
      m_titleBar.setPressed(TITLE_BAR_NONE);
      invalidateTitleBar();
    }
    return false;
  case WM_SETCURSOR:
    // The remote cursor is set on the window class, shared with the remote
    // desktop: the title bar keeps the arrow.
    if (reinterpret_cast<HWND>(wParam) == m_hWnd && LOWORD(lParam) == HTCLIENT) {
      SetCursor(LoadCursor(0, IDC_ARROW));
      *result = TRUE;
      return true;
    }
    return false;
  case WM_PAINT:
    paint();
    *result = 0;
    return true;
  case WM_ERASEBKGND:
    // WM_PAINT covers the bar and, without a session view, the content.
    *result = 1;
    return true;
  case WM_SIZE:
    m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
    layoutTitleBar();
    return false;
  case WM_ACTIVATE:
    m_frameActive = LOWORD(wParam) != WA_INACTIVE;
    invalidateTitleBar();
    return false;
  case WM_DPICHANGED:
    m_chrome.setDpi(LOWORD(wParam));
    *result = callBaseProc(message, wParam, lParam);
    // A full screen frame keeps its size (no WM_SIZE): lay it out again.
    layoutTitleBar();
    layoutActiveTab();
    InvalidateRect(m_hWnd, 0, FALSE);
    return true;
  }
  return false;
}

int ShellWindow::titleBarHeight() const
{
  return m_isFullscreen ? 0 : m_chrome.dipsToPixels(m_titleBar.height());
}

int ShellWindow::maximizedFrameThickness() const
{
  UINT dpi = m_chrome.getDpi();
  return DpiUtils::getSystemMetrics(SM_CYFRAME, dpi) +
         DpiUtils::getSystemMetrics(SM_CXPADDEDBORDER, dpi);
}

LRESULT ShellWindow::hitTest(WPARAM wParam, LPARAM lParam)
{
  // The default hit test keeps the left, right and bottom resize borders.
  LRESULT hit = callBaseProc(WM_NCHITTEST, wParam, lParam);
  if (hit != HTCLIENT) {
    return hit;
  }
  POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
  ScreenToClient(m_hWnd, &point);
  if (point.y >= titleBarHeight()) {
    return HTCLIENT;
  }
  // Without a caption the top resize edge lies inside the title bar.
  if (!IsZoomed(m_hWnd) && !m_chromeFullscreen) {
    int edge = DpiUtils::scale(kTopResizeEdge, m_chrome.getDpi());
    if (point.y < edge) {
      RECT client;
      GetClientRect(m_hWnd, &client);
      int corner = 4 * edge;
      if (point.x < corner) {
        return HTTOPLEFT;
      }
      if (point.x >= client.right - corner) {
        return HTTOPRIGHT;
      }
      return HTTOP;
    }
  }
  switch (m_titleBar.hitTest(m_chrome.pixelsToDips(point.x), m_chrome.pixelsToDips(point.y))) {
  case TITLE_BAR_MINIMIZE:
    return HTMINBUTTON;
  case TITLE_BAR_MAXIMIZE:
    // Shows the Snap Layouts of Windows 11 on hover.
    return HTMAXBUTTON;
  case TITLE_BAR_CLOSE:
    return HTCLOSE;
  case TITLE_BAR_NEW_TAB:
  case TITLE_BAR_TAB:
  case TITLE_BAR_TAB_CLOSE:
  case TITLE_BAR_THEME:
    return HTCLIENT;
  default:
    // Logo and empty space drag the window; a double click maximizes and a
    // right click opens the system menu (DefWindowProc).
    return HTCAPTION;
  }
}

TitleBarPart ShellWindow::windowButtonFromHitCode(WPARAM hitCode)
{
  switch (hitCode) {
  case HTMINBUTTON:
    return TITLE_BAR_MINIMIZE;
  case HTMAXBUTTON:
    return TITLE_BAR_MAXIMIZE;
  case HTCLOSE:
    return TITLE_BAR_CLOSE;
  default:
    return TITLE_BAR_NONE;
  }
}

TitleBarPart ShellWindow::partAtClientPoint(LPARAM lParam, size_t *tab) const
{
  if (tab != 0) {
    *tab = TitleBar::kNoTab;
  }
  if (m_isFullscreen) {
    return TITLE_BAR_NONE;
  }
  int x = static_cast<short>(LOWORD(lParam));
  int y = static_cast<short>(HIWORD(lParam));
  return m_titleBar.hitTest(m_chrome.pixelsToDips(x), m_chrome.pixelsToDips(y), tab);
}

void ShellWindow::trackMouseLeave(bool nonClient)
{
  bool &tracking = nonClient ? m_trackingNcMouse : m_trackingMouse;
  if (tracking) {
    return;
  }
  TRACKMOUSEEVENT track;
  track.cbSize = sizeof(track);
  track.dwFlags = TME_LEAVE | (nonClient ? TME_NONCLIENT : 0);
  track.hwndTrack = m_hWnd;
  track.dwHoverTime = 0;
  tracking = !!TrackMouseEvent(&track);
}

void ShellWindow::executeTitleBarPart(TitleBarPart part, size_t tab)
{
  m_titleBar.setHover(TITLE_BAR_NONE);
  switch (part) {
  case TITLE_BAR_MINIMIZE:
    SendMessage(m_hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
    break;
  case TITLE_BAR_MAXIMIZE:
    SendMessage(m_hWnd, WM_SYSCOMMAND, (m_chromeFullscreen || IsZoomed(m_hWnd)) ?
                SC_RESTORE : SC_MAXIMIZE, 0);
    break;
  case TITLE_BAR_CLOSE:
    SendMessage(m_hWnd, WM_SYSCOMMAND, SC_CLOSE, 0);
    break;
  case TITLE_BAR_NEW_TAB:
    newTab();
    break;
  case TITLE_BAR_TAB:
    if (tab == m_tabs.activeIndex()) {
      // The tab is already open: a pinned tab that is not connected
      // connects now.
      connectPlaceholder(tab);
    } else {
      activateTab(tab);
    }
    break;
  case TITLE_BAR_TAB_CLOSE:
    closeTab(tab);
    break;
  case TITLE_BAR_THEME:
    toggleTheme();
    break;
  default:
    break;
  }
}

void ShellWindow::showTabMenu(size_t index, POINT screenPoint)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0) {
    return;
  }
  unsigned id = tab->id();
  // Home is always the first tab and Settings is a page: only a session (or
  // the place of one) can be pinned.
  bool canPin = !tab->isHome() && tab != m_settings;
  bool pinned = tab->isPinned();
  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  if (tab->isPinnedHome()) {
    // The Home of the window is pinned for good: its state, nothing to do.
    AppendMenuW(menu, MF_STRING | MF_GRAYED, kTabMenuPin, tr(T::TabMenuPinnedHome));
  } else {
    if (canPin) {
      AppendMenuW(menu, MF_STRING, kTabMenuPin, tr(pinned ? T::TabMenuUnpin : T::TabMenuPin));
      AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    }
    AppendMenuW(menu, MF_STRING, kTabMenuClose, tr(T::TabMenuClose));
  }
  MenuIcons icons(m_chrome.getDpi());
  // The pinned Home is never isPinned() (only sessions are): it shows the pin.
  icons.set(menu, kTabMenuPin, pinned ? IDR_LUCIDE_PIN_OFF : IDR_LUCIDE_PIN);
  icons.set(menu, kTabMenuClose, IDR_LUCIDE_X);
  m_titleBar.setHover(TITLE_BAR_NONE);
  invalidateTitleBar();
  UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                                screenPoint.x, screenPoint.y, 0, m_hWnd, 0);
  DestroyMenu(menu);
  // The tab may have gone while the menu was open (its session ended).
  size_t now = indexOfId(id);
  if (m_destroyed || now == TabModel::npos) {
    return;
  }
  if (command == kTabMenuPin) {
    togglePin(now);
  } else if (command == kTabMenuClose) {
    closeTab(now);
  }
}

void ShellWindow::togglePin(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || tab->isHome() || tab == m_settings) {
    return;
  }
  std::vector<fsv::shell::TabKind> kinds;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    kinds.push_back(tabKind(m_tabs.at(i)));
  }
  size_t to = fsv::shell::pinTargetIndex(kinds, index);
  tab->setPinned(!tab->isPinned());
  m_tabs.move(index, to);
  refreshTabBar();
  m_home->pinnedTabsChanged();
}

void ShellWindow::connectPlaceholder(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || !tab->isPlaceholder()) {
    return;
  }
  PinnedPlaceholderTab *placeholder = static_cast<PinnedPlaceholderTab *>(tab);
  if (!placeholder->takeConnectRequest()) {
    return;
  }
  // The session takes the place (and the pin) of this tab.
  StringStorage host(placeholder->connectionHost().c_str());
  m_home->connectPinned(m_hWnd, &host, placeholder->id());
  InvalidateRect(m_hWnd, 0, FALSE);
}

void ShellWindow::restorePinnedTabs(const std::vector<fsv::shell::PinnedTab> &tabs)
{
  ShellTab *active = m_tabs.active();
  for (const fsv::shell::PinnedTab &entry : tabs) {
    std::unique_ptr<ShellTab> tab(new PinnedPlaceholderTab(entry.host));
    tab->setTitles(StringStorage(WindowNames::TVN_WINDOW_TITLE_NAME),
                   entry.title.empty() ? entry.host : entry.title);
    tab->setId(m_nextTabId++);
    std::vector<fsv::shell::TabKind> kinds;
    for (size_t i = 0; i < m_tabs.size(); i++) {
      kinds.push_back(tabKind(m_tabs.at(i)));
    }
    size_t at = fsv::shell::newTabIndex(kinds, fsv::shell::TabKind::PinnedSession,
                                        m_tabs.activeIndex());
    // Restored tabs wait: the tab that was open stays open.
    m_tabs.insert(at, std::move(tab));
    if (active != 0) {
      m_tabs.activate(m_tabs.indexOf(active));
    }
  }
  refreshTabBar();
}

std::vector<fsv::shell::PinnedTab> ShellWindow::pinnedTabs() const
{
  std::vector<fsv::shell::PinnedTab> result;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    const ShellTab *tab = m_tabs.at(i);
    std::wstring host = tab->isPinned() && !tab->isClosing() ? tab->connectionHost()
                                                              : std::wstring();
    if (!host.empty()) {
      result.push_back(fsv::shell::PinnedTab{ host, tab->tabTitle() });
    }
  }
  return result;
}

void ShellWindow::showThemeButtonMenu(POINT screenPoint)
{
  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  AppendMenuW(menu, MF_STRING | (ShellPreferences::showThemeButton() ? MF_CHECKED : 0),
              kShowThemeButtonCommand, tr(T::ShellShowThemeButton));
  m_titleBar.setHover(TITLE_BAR_NONE);
  invalidateTitleBar();
  UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                                screenPoint.x, screenPoint.y, 0, m_hWnd, 0);
  DestroyMenu(menu);
  if (command == kShowThemeButtonCommand) {
    ShellPreferences::setShowThemeButton(!ShellPreferences::showThemeButton());
  }
}

void ShellWindow::toggleTheme()
{
  // Light and dark swap; Auto becomes the opposite of the theme it shows
  // now. Saved like the choice of Settings > Appearance, which follows
  // (Theme::changedMessage()).
  int mode = Theme::isDark() ? Theme::MODE_LIGHT : Theme::MODE_DARK;
  ViewerConfig::getInstance()->setTheme(mode);
  ViewerConfig::getInstance()->saveToStorage(ViewerSettingsManager::getInstance());
  Theme::setMode(mode);
}

void ShellWindow::layoutTitleBar()
{
  RECT client;
  GetClientRect(m_hWnd, &client);
  m_titleBar.layout(m_chrome.pixelsToDips(client.right - client.left));
  updateTooltipRect();
  updateTabTooltip();
}

void ShellWindow::createTooltip()
{
  // The mouse messages of the window are relayed to it (onFrameMessage()).
  m_tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, 0,
                              WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                              CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                              m_hWnd, 0, GetModuleHandle(0), 0);
  if (m_tooltip == 0) {
    return;
  }
  TOOLINFOW tool;
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hWnd;
  tool.uId = kNewTabToolId;
  tool.lpszText = const_cast<wchar_t *>(tr(T::ShellNewTabTooltip));
  SendMessage(m_tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
  // The tooltip of the tabs has no area until a tab with a cut title is
  // under the pointer (updateTabTooltip()).
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hWnd;
  tool.uId = kTabToolId;
  tool.lpszText = const_cast<wchar_t *>(L"");
  SendMessage(m_tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hWnd;
  tool.uId = kThemeToolId;
  tool.lpszText = const_cast<wchar_t *>(themeTooltip());
  SendMessage(m_tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
}

void ShellWindow::updateThemeTooltip()
{
  if (m_tooltip == 0) {
    return;
  }
  TOOLINFOW tool;
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hWnd;
  tool.uId = kThemeToolId;
  tool.lpszText = const_cast<wchar_t *>(themeTooltip());
  SendMessage(m_tooltip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tool));
}

void ShellWindow::updateTabTooltip()
{
  if (m_tooltip == 0) {
    return;
  }
  TOOLINFOW tool;
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hWnd;
  tool.uId = kTabToolId;
  std::wstring text;
  size_t index = m_titleBar.hoverTab();
  if (index != TitleBar::kNoTab && index < m_titleBar.tabCount()) {
    const std::wstring &title = m_titleBar.tabTitle(index);
    float width = m_chrome.measureText(title.c_str(), currentTheme().fontSizeSmall + 1.0f);
    if (width > m_titleBar.tabLabelWidth(index)) {
      const D2D1_RECT_F &rect = m_titleBar.tabRect(index);
      tool.rect.left = m_chrome.dipsToPixels(rect.left);
      tool.rect.top = m_chrome.dipsToPixels(rect.top);
      tool.rect.right = m_chrome.dipsToPixels(rect.right);
      tool.rect.bottom = m_chrome.dipsToPixels(rect.bottom);
      text = title;
    }
  }
  SendMessage(m_tooltip, TTM_NEWTOOLRECTW, 0, reinterpret_cast<LPARAM>(&tool));
  tool.lpszText = const_cast<wchar_t *>(text.c_str());
  SendMessage(m_tooltip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tool));
}

void ShellWindow::updateTooltipRect()
{
  if (m_tooltip == 0) {
    return;
  }
  const D2D1_RECT_F &button = m_titleBar.newTabRect();
  TOOLINFOW tool;
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hWnd;
  tool.uId = kNewTabToolId;
  tool.rect.left = m_chrome.dipsToPixels(button.left);
  tool.rect.top = m_chrome.dipsToPixels(button.top);
  tool.rect.right = m_chrome.dipsToPixels(button.right);
  tool.rect.bottom = m_chrome.dipsToPixels(button.bottom);
  SendMessage(m_tooltip, TTM_NEWTOOLRECTW, 0, reinterpret_cast<LPARAM>(&tool));
  // The theme button (an empty rectangle while it is hidden).
  const D2D1_RECT_F &theme = m_titleBar.themeRect();
  tool.uId = kThemeToolId;
  tool.rect.left = m_chrome.dipsToPixels(theme.left);
  tool.rect.top = m_chrome.dipsToPixels(theme.top);
  tool.rect.right = m_chrome.dipsToPixels(theme.right);
  tool.rect.bottom = m_chrome.dipsToPixels(theme.bottom);
  SendMessage(m_tooltip, TTM_NEWTOOLRECTW, 0, reinterpret_cast<LPARAM>(&tool));
}

void ShellWindow::invalidateTitleBar()
{
  int height = titleBarHeight();
  if (height <= 0) {
    return;
  }
  RECT bar;
  GetClientRect(m_hWnd, &bar);
  bar.bottom = height;
  InvalidateRect(m_hWnd, &bar, FALSE);
}

void ShellWindow::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hWnd, &ps);
  if (dc != 0 && !m_isFullscreen) {
    ShellTab *tab = m_tabs.active();
    bool hasView = tab != 0 && tab->viewHwnd() != 0;
    if (m_chrome.beginDraw()) {
      // The session view (WS_CLIPCHILDREN) covers the rest of the client
      // area; between two sessions of a reconnection it is empty.
      if (!hasView) {
        m_chrome.clear(currentTheme().background);
        if (tab != 0 && tab->isPlaceholder()) {
          paintPlaceholder(tab);
        }
      }
      m_titleBar.paint(&m_chrome, m_frameActive, m_chromeFullscreen || IsZoomed(m_hWnd));
      m_chrome.endDraw();
    } else {
      // No Direct2D: a plain bar.
      RECT area;
      GetClientRect(m_hWnd, &area);
      if (hasView) {
        area.bottom = titleBarHeight();
      }
      FillRect(dc, &area, GetSysColorBrush(COLOR_BTNFACE));
    }
  }
  EndPaint(m_hWnd, &ps);
}

void ShellWindow::paintPlaceholder(const ShellTab *tab)
{
  const ThemeTokens &theme = currentTheme();
  RECT client;
  GetClientRect(m_hWnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  float height = m_chrome.pixelsToDips(client.bottom - client.top);
  float top = m_titleBar.height();
  float cy = top + (height - top) / 2.0f;
  float half = 16.0f;
  D2D1_RECT_F icon = D2D1::RectF(width / 2.0f - half, cy - 56.0f, width / 2.0f + half, cy - 24.0f);
  m_chrome.drawSvgIcon(IDR_LUCIDE_PIN, icon, theme.mutedText);
  m_chrome.drawText(tab->tabTitle().c_str(), D2D1::RectF(0.0f, cy - 14.0f, width, cy + 10.0f),
                    theme.text, theme.fontSizeTitle, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                    DWRITE_TEXT_ALIGNMENT_CENTER);
  m_chrome.drawText(tr(T::ShellPinnedNotice), D2D1::RectF(0.0f, cy + 14.0f, width, cy + 36.0f),
                    theme.mutedText, theme.fontSizeBody, DWRITE_FONT_WEIGHT_NORMAL,
                    DWRITE_TEXT_ALIGNMENT_CENTER);
}

void ShellWindow::updateDwmFrame()
{
  // One pixel of frame in the client area keeps the top border of Windows
  // 10 without a caption; full screen has no frame at all.
  DwmExtendFrameIntoClientAreaFunc extend = dwmExtendFrameIntoClientArea();
  if (extend != 0) {
    FrameMargins margins = { 0, 0, (m_isFullscreen || m_chromeFullscreen) ? 0 : 1, 0 };
    extend(m_hWnd, &margins);
  }
}

SessionTab *ShellWindow::beginSessionTab(unsigned replaceId)
{
  // A tab that never got its session (its construction failed) goes away.
  m_staged.reset(new SessionTab(this));
  m_stagedReplaceId = replaceId;
  return m_staged.get();
}

void ShellWindow::attachSession(SessionTab *tab, ViewerInstance *instance)
{
  if (tab == 0 || m_staged.get() != tab) {
    return;
  }
  tab->bind(instance);
  unsigned replaceId = m_stagedReplaceId;
  m_stagedReplaceId = 0;
  insertTab(std::move(m_staged), replaceId);
}

size_t ShellWindow::indexOfId(unsigned id) const
{
  for (size_t i = 0; i < m_tabs.size(); i++) {
    if (m_tabs.at(i)->id() == id) {
      return i;
    }
  }
  return TabModel::npos;
}

void ShellWindow::insertTab(std::unique_ptr<ShellTab> tab, unsigned replaceId)
{
  if (tab->windowTitle().isEmpty()) {
    tab->setTitles(StringStorage(WindowNames::TVN_WINDOW_TITLE_NAME), tab->tabTitle());
  }
  size_t index = replaceId != 0 ? indexOfId(replaceId) : TabModel::npos;
  if (index == TabModel::npos) {
    // A new tab in its place (Home first, a session after the last session,
    // a page after the active tab); the active tab is shown no more.
    ShellTab *old = m_tabs.active();
    if (old != 0) {
      // A full screen session leaves full screen here.
      old->onCovered();
      if (m_isFullscreen) {
        exitFullscreen();
      }
    }
    tab->setId(m_nextTabId++);
    std::vector<fsv::shell::TabKind> kinds;
    for (size_t i = 0; i < m_tabs.size(); i++) {
      kinds.push_back(tabKind(m_tabs.at(i)));
    }
    // The index first: the tab is moved into insert().
    size_t at = fsv::shell::newTabIndex(kinds, tabKind(tab.get()), m_tabs.activeIndex());
    m_tabs.insert(at, std::move(tab));
    addMissingPinnedHome();
    presentActive(old, true);
    return;
  }
  // The tab takes the place of another one (a session that ended to
  // reconnect, a Home page that connects) with its id and, for a session,
  // its titles.
  bool active = index == m_tabs.activeIndex();
  ShellTab *shown = tab.get();
  tab->setId(replaceId);
  if (!m_tabs.at(index)->isHome()) {
    tab->setTitles(m_tabs.at(index)->windowTitle(), m_tabs.at(index)->tabTitle());
  }
  // A pinned session that reconnects, or connects in its placeholder, stays
  // pinned.
  tab->setPinned(m_tabs.at(index)->isPinned());
  // The Home page goes away with the tab that held it.
  m_tabs.replace(index, std::move(tab)).reset();
  if (active) {
    presentActive(0, true);
  } else {
    // Not the active tab: its session keeps running covered and hidden.
    if (shown->viewHwnd() != 0) {
      ShowWindow(shown->viewHwnd(), SW_HIDE);
    }
    shown->onCovered();
    refreshTabBar();
  }
}

void ShellWindow::presentActive(ShellTab *old, bool fresh)
{
  ShellTab *tab = m_tabs.active();
  if (tab == 0) {
    return;
  }
  m_lastFocus = 0;
  layoutActiveTab();
  if (tab->viewHwnd() != 0) {
    ShowWindow(tab->viewHwnd(), SW_SHOW);
  }
  if (!fresh) {
    tab->onUncovered();
  }
  // A reconnected session arrives in an active frame (no WM_ACTIVATE).
  if (GetActiveWindow() == m_hWnd) {
    focusActiveTab();
    // The keyboard hook of a session follows the activation of the frame.
    if (!fresh) {
      tab->onActivate(MAKEWPARAM(WA_ACTIVE, 0));
    }
  }
  if (old != 0 && old != tab && old->viewHwnd() != 0) {
    ShowWindow(old->viewHwnd(), SW_HIDE);
  }
  applyWindowTitle();
  refreshTabBar();
  InvalidateRect(m_hWnd, 0, FALSE);
}

void ShellWindow::removeTab(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0) {
    return;
  }
  bool active = index == m_tabs.activeIndex();
  bool session = tab->asSession() != 0;
  // A session leaves its tab: back to Home (the Home tab that is there or a
  // new one when it was the last session).
  size_t homeTab = homeIndex();
  fsv::shell::AfterSessionClosed next = fsv::shell::AfterSessionClosed::ActivateNeighbour;
  // A pinned tab that is not connected is no session: its neighbour takes
  // over, as for a page.
  if (!tab->isHome() && tab != m_settings && !tab->isPlaceholder()) {
    next = fsv::shell::afterSessionClosed(m_closingFrame, active, sessionCount(),
                                          homeTab != TabModel::npos);
  }
  if (tab == m_settings) {
    s_lastSection = m_settings->section();
    m_settings = 0;
  }
  HWND view = tab->viewHwnd();
  if (active) {
    if (m_isFullscreen) {
      exitFullscreen();
    }
    m_lastFocus = 0;
  }
  retireTab(m_tabs.remove(index));
  // The view of a session is destroyed here; a Home page went with its tab.
  if (session && view != 0) {
    DestroyWindow(view);
  }
  if (next == fsv::shell::AfterSessionClosed::ActivateHome) {
    size_t home = homeIndex();
    if (active) {
      m_tabs.activate(home);
      presentActive(0, false);
    } else {
      activateTab(home);
      refreshTabBar();
    }
    return;
  }
  if (next == fsv::shell::AfterSessionClosed::ShowHome) {
    showHome();
    return;
  }
  if (m_tabs.empty()) {
    destroyWindow();
    return;
  }
  if (active) {
    presentActive(0, false);
  } else {
    refreshTabBar();
  }
}

void ShellWindow::retireTab(std::unique_ptr<ShellTab> tab)
{
  SessionTab *session = tab ? tab->asSession() : 0;
  if (session != 0) {
    session->detach();
    m_retired.push_back(std::move(tab));
  }
}

void ShellWindow::retireAllTabs()
{
  while (!m_tabs.empty()) {
    retireTab(m_tabs.remove(m_tabs.size() - 1));
  }
}

bool ShellWindow::isCurrent(const ShellTab *tab) const
{
  return tab != 0 && m_tabs.active() == tab;
}

bool ShellWindow::isFrameOwner(const ShellTab *tab) const
{
  return m_tabs.indexOf(tab) != TabModel::npos &&
         (m_tabs.size() == 1 || !IsWindowVisible(m_hWnd));
}

std::unique_ptr<HomeTab> ShellWindow::makeHome(bool pinned)
{
  std::unique_ptr<HomeTab> home(new HomeTab(m_hWnd, m_home, pinned));
  home->setTitles(StringStorage(WindowNames::TVN_WINDOW_TITLE_NAME),
                  pinned ? toWide(kHomeTitle) : std::wstring(tr(T::TabNewTab)));
  return home;
}

void ShellWindow::showHome()
{
  if (m_hWnd == 0) {
    return;
  }
  // One pinned Home per window: shown again when it is there.
  size_t home = homeIndex();
  if (home != TabModel::npos) {
    activateTab(home);
  } else {
    insertTab(makeHome(true), 0);
  }
  showFrame();
  InvalidateRect(m_hWnd, 0, FALSE);
}

void ShellWindow::addMissingPinnedHome()
{
  // A window that starts with a session (command line, .vnc file, incoming
  // connection) gets its pinned Home too, behind the active tab.
  if (m_hWnd == 0 || homeIndex() != TabModel::npos || m_tabs.empty()) {
    return;
  }
  ShellTab *active = m_tabs.active();
  std::unique_ptr<HomeTab> home = makeHome(true);
  home->setId(m_nextTabId++);
  HWND view = home->viewHwnd();
  m_tabs.insert(0, std::move(home));
  m_tabs.activate(m_tabs.indexOf(active));
  if (view != 0) {
    ShowWindow(view, SW_HIDE);
  }
}

unsigned ShellWindow::homeConnectTabId() const
{
  // A new-tab Home becomes the session it connects to; the pinned Home stays.
  const ShellTab *tab = m_tabs.active();
  return tab != 0 && tab->isHome() && !tab->isPinnedHome() ? tab->id() : 0;
}

bool ShellWindow::hasTab(unsigned id) const
{
  return id != 0 && indexOfId(id) != TabModel::npos;
}

size_t ShellWindow::homeIndex() const
{
  for (size_t i = 0; i < m_tabs.size(); i++) {
    if (m_tabs.at(i)->isPinnedHome()) {
      return i;
    }
  }
  return TabModel::npos;
}

fsv::shell::TabKind ShellWindow::tabKind(const ShellTab *tab) const
{
  if (tab->isHome()) {
    return tab->isPinnedHome() ? fsv::shell::TabKind::PinnedHome : fsv::shell::TabKind::NewTabHome;
  }
  // Like sessionCount(): every tab but Home and Settings holds a session
  // (a session tab, or a session waiting for its reconnection), or the place
  // of a pinned one.
  if (tab == m_settings) {
    return fsv::shell::TabKind::Page;
  }
  return tab->isPinned() ? fsv::shell::TabKind::PinnedSession : fsv::shell::TabKind::Session;
}

size_t ShellWindow::sessionCount() const
{
  size_t count = 0;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    // A pinned tab that is not connected has no session.
    if (!m_tabs.at(i)->isHome() && m_tabs.at(i) != m_settings && !m_tabs.at(i)->isPlaceholder()) {
      count++;
    }
  }
  return count;
}

void ShellWindow::onAppStateChanged()
{
  for (size_t i = 0; i < m_tabs.size(); i++) {
    m_tabs.at(i)->onAppStateChanged();
  }
}

void ShellWindow::newTab()
{
  // "+" and Ctrl+T: on a Home tab (the pinned one or a new-tab Home) the
  // address field takes the focus; elsewhere a new-tab Home opens after the
  // sessions, ready for an address.
  ShellTab *active = m_tabs.active();
  if (active == 0 || m_hWnd == 0) {
    return;
  }
  if (!active->isHome()) {
    std::unique_ptr<HomeTab> home = makeHome(homeIndex() == TabModel::npos);
    insertTab(std::move(home), 0);
    showFrame();
    active = m_tabs.active();
  }
  if (active != 0 && active->isHome()) {
    static_cast<HomeTab *>(active)->focusAddress();
  }
}

void ShellWindow::activateTab(size_t index)
{
  if (index >= m_tabs.size() || index == m_tabs.activeIndex()) {
    return;
  }
  ShellTab *old = m_tabs.active();
  // A full screen session leaves full screen here, while it is the current
  // tab.
  old->onCovered();
  if (m_isFullscreen) {
    exitFullscreen();
  }
  m_tabs.activate(index);
  presentActive(old, false);
  // A pinned tab that is not connected connects when the user opens it.
  connectPlaceholder(m_tabs.activeIndex());
}

void ShellWindow::activateNextTab()
{
  if (m_tabs.size() > 1) {
    activateTab((m_tabs.activeIndex() + 1) % m_tabs.size());
  }
}

void ShellWindow::activatePreviousTab()
{
  if (m_tabs.size() > 1) {
    activateTab((m_tabs.activeIndex() + m_tabs.size() - 1) % m_tabs.size());
  }
}

void ShellWindow::closeTab(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0) {
    return;
  }
  // The pinned Home of the window never closes (Ctrl+W, the middle button).
  if (tab->isClosing() || tab->isPinnedHome()) {
    return;
  }
  tab->setClosing(true);
  if (tab->isPinned() && !m_closingFrame) {
    // Closed on purpose (its menu, Ctrl+W, like a browser): it is not
    // reopened at the next start (pinnedTabs() skips a closing tab).
    // Closing the window keeps the pinned tabs.
    m_home->pinnedTabsChanged();
  }
  if (tab->requestClose()) {
    size_t now = m_tabs.indexOf(tab);
    if (now != TabModel::npos) {
      removeTab(now);
    }
    return;
  }
  // The session was asked to close: its end removes the tab
  // (frameSessionEnded()), unless it refuses (file transfer in progress).
  if (m_tabs.indexOf(tab) != TabModel::npos) {
    tab->setClosing(false);
  }
}

void ShellWindow::closeActiveTab()
{
  closeTab(m_tabs.activeIndex());
}

bool ShellWindow::onShortcutKey(WPARAM key)
{
  ShellTab *tab = m_tabs.active();
  if (tab == 0 || !tab->takesTabShortcuts()) {
    return false;
  }
  fsv::shell::TabShortcut shortcut = fsv::shell::tabShortcutFromKey(
    static_cast<unsigned>(key), GetKeyState(VK_CONTROL) < 0, GetKeyState(VK_SHIFT) < 0,
    GetKeyState(VK_MENU) < 0);
  switch (shortcut) {
  case fsv::shell::TabShortcut::NewTab:
    newTab();
    return true;
  case fsv::shell::TabShortcut::CloseTab:
    closeActiveTab();
    return true;
  case fsv::shell::TabShortcut::NextTab:
    activateNextTab();
    return true;
  case fsv::shell::TabShortcut::PreviousTab:
    activatePreviousTab();
    return true;
  default:
    return false;
  }
}

bool ShellWindow::canTakeIncomingTab() const
{
  return !m_destroyed && m_hWnd != 0 && IsWindowVisible(m_hWnd) && !m_isFullscreen &&
         !m_tabs.empty();
}

void ShellWindow::openSettings(SettingsSectionId section)
{
  if (m_hWnd == 0) {
    return;
  }
  if (m_settings != 0) {
    m_settings->showSection(section);
    activateTab(m_tabs.indexOf(m_settings));
    return;
  }
  std::unique_ptr<SettingsTab> settings(new SettingsTab(m_hWnd, m_settingsActions, section));
  if (settings->viewHwnd() == 0) {
    return;
  }
  settings->setTitles(StringStorage(WindowNames::TVN_WINDOW_TITLE_NAME), tr(T::ShellSettingsTab));
  m_settings = settings.get();
  insertTab(std::move(settings), 0);
  showFrame();
}

void ShellWindow::refreshTabBar()
{
  std::vector<std::wstring> titles;
  std::vector<int> icons;
  std::vector<bool> pinned;
  std::vector<bool> locked;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    const ShellTab *tab = m_tabs.at(i);
    std::wstring title = tab->tabTitle();
    if (title.empty()) {
      title = toWide(tab->windowTitle().getString());
    }
    // A new-tab Home follows the language of the interface.
    if (tab->isHome() && !tab->isPinnedHome()) {
      title = tr(T::TabNewTab);
    }
    titles.push_back(title);
    icons.push_back(tab->isHome() ? TAB_ICON_APP
                    : tab == m_settings ? TAB_ICON_SETTINGS
                    : tab->isPlaceholder() ? TAB_ICON_IDLE : TAB_ICON_SESSION);
    pinned.push_back(tab->isPinned());
    // The pinned Home: its pin instead of the close button.
    locked.push_back(tab->isPinnedHome());
  }
  m_titleBar.setTabs(titles, icons, pinned, locked, m_tabs.empty() ? 0 : m_tabs.activeIndex());
  updateTooltipRect();
  updateTabTooltip();
  invalidateTitleBar();
}

void ShellWindow::applyWindowTitle()
{
  // The window keeps the full title (taskbar, Alt+Tab) of the active tab.
  ShellTab *tab = m_tabs.active();
  if (tab != 0 && !tab->windowTitle().isEmpty()) {
    setWindowText(&tab->windowTitle());
  }
}

void ShellWindow::refreshSystemMenu()
{
  HMENU menu = GetSystemMenu(m_hWnd, FALSE);
  if (menu == 0) {
    return;
  }
  for (int i = GetMenuItemCount(menu) - 1; i >= 0; i--) {
    MENUITEMINFO info;
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    info.fMask = MIIM_DATA;
    if (GetMenuItemInfo(menu, i, TRUE, &info) && info.dwItemData == kSessionMenuTag) {
      DeleteMenu(menu, i, MF_BYPOSITION);
    }
  }
  // "Show theme button" first: the right click on the empty part of the
  // title bar opens this menu.
  MENUITEMINFOW item;
  ZeroMemory(&item, sizeof(item));
  item.cbSize = sizeof(item);
  item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STATE | MIIM_STRING | MIIM_DATA;
  item.fType = MFT_STRING;
  item.wID = kShowThemeButtonCommand;
  item.fState = ShellPreferences::showThemeButton() ? MFS_CHECKED : MFS_UNCHECKED;
  item.dwTypeData = const_cast<wchar_t *>(tr(T::ShellShowThemeButton));
  item.dwItemData = kSessionMenuTag;
  InsertMenuItemW(menu, 0, TRUE, &item);
  MENUITEMINFOW separator;
  ZeroMemory(&separator, sizeof(separator));
  separator.cbSize = sizeof(separator);
  separator.fMask = MIIM_FTYPE | MIIM_DATA;
  separator.fType = MFT_SEPARATOR;
  separator.dwItemData = kSessionMenuTag;
  InsertMenuItemW(menu, 1, TRUE, &separator);
  ShellTab *tab = m_tabs.active();
  HMENU source = tab != 0 ? tab->sessionMenu() : 0;
  if (source == 0) {
    return;
  }
  // Before the separator that precedes Close.
  int position = GetMenuItemCount(menu);
  for (int i = 0; i < position; i++) {
    if (GetMenuItemID(menu, i) == SC_CLOSE) {
      position = i > 0 ? i - 1 : i;
      break;
    }
  }
  copyMenuItems(source, menu, position, true);
}

bool ShellWindow::isDestroyed() const
{
  return m_destroyed;
}

void ShellWindow::frameShow(const ShellTab *tab)
{
  if (isFrameOwner(tab)) {
    showFrame();
  }
}

void ShellWindow::frameSetTitle(const ShellTab *tab, const StringStorage *windowTitle,
                                const StringStorage *tabTitle)
{
  size_t index = m_tabs.indexOf(tab);
  if (index == TabModel::npos) {
    return;
  }
  // The tab shows only the session name (the window title while there is
  // none); the window keeps the full title while the tab is the active one.
  const StringStorage *label = tabTitle->isEmpty() ? windowTitle : tabTitle;
  std::wstring before = m_tabs.at(index)->tabTitle();
  m_tabs.at(index)->setTitles(*windowTitle, toWide(label->getString()));
  if (index == m_tabs.activeIndex()) {
    applyWindowTitle();
  }
  refreshTabBar();
  if (m_tabs.at(index)->isPinned() && !m_closingFrame && before != m_tabs.at(index)->tabTitle()) {
    m_home->pinnedTabsChanged();
  }
}

void ShellWindow::frameEnterFullscreen(const ShellTab *tab, const RECT &monitorRect)
{
  if (isCurrent(tab)) {
    enterFullscreen(monitorRect);
  }
}

void ShellWindow::frameExitFullscreen(const ShellTab *tab)
{
  if (isCurrent(tab)) {
    exitFullscreen();
  }
}

bool ShellWindow::frameIsFullscreen(const ShellTab *tab) const
{
  return isCurrent(tab) && m_isFullscreen;
}

void ShellWindow::frameRequestClientSize(const ShellTab *tab, int width, int height)
{
  if (isFrameOwner(tab)) {
    requestClientSize(width, height);
  }
}

void ShellWindow::frameOpenMaximized(const ShellTab *tab)
{
  if (isFrameOwner(tab)) {
    openMaximized();
  }
}

void ShellWindow::enterFullscreen(const RECT &monitorRect)
{
  if (!m_isFullscreen && !m_chromeFullscreen) {
    GetWindowPlacement(m_hWnd, &m_windowedPlacement);
  }
  m_isFullscreen = true;
  fitFullscreenFrame(monitorRect, HWND_TOPMOST);
}

void ShellWindow::fitFullscreenFrame(const RECT &rect, HWND zOrder)
{
  DWORD style = getStyle() & ~(WS_CAPTION | WS_BORDER | WS_THICKFRAME);
  if (m_isFullscreen) {
    style = (style | WS_MAXIMIZE) & ~WS_MAXIMIZEBOX;
  } else {
    style = (style | WS_MAXIMIZEBOX) & ~WS_MAXIMIZE;
  }
  setStyle(style);
  updateDwmFrame();
  SetWindowPos(m_hWnd, zOrder, rect.left, rect.top, rect.right - rect.left,
               rect.bottom - rect.top, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
}

void ShellWindow::exitFullscreen()
{
  if (!m_isFullscreen) {
    return;
  }
  m_isFullscreen = false;
  if (m_chromeFullscreen) {
    fitFullscreenFrame(m_chromeFullscreenRect, HWND_NOTOPMOST);
  } else {
    restoreWindowedFrame();
  }
}

void ShellWindow::refitFramedRect()
{
  if (!m_chromeFullscreen) {
    return;
  }
  MONITORINFO info = { sizeof(info) };
  if (!GetMonitorInfo(MonitorFromRect(&m_chromeFullscreenRect, MONITOR_DEFAULTTONEAREST), &info)) {
    return;
  }
  m_chromeFullscreenRect = framedMonitorRect(info);
  if (!m_isFullscreen && !IsIconic(m_hWnd)) {
    fitFullscreenFrame(m_chromeFullscreenRect, HWND_NOTOPMOST);
  }
}

void ShellWindow::restoreWindowedFrame()
{
  setStyle((getStyle() | WS_CAPTION | WS_BORDER | WS_THICKFRAME | WS_MAXIMIZEBOX) & ~WS_MAXIMIZE);
  updateDwmFrame();
  SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  SetWindowPlacement(m_hWnd, &m_windowedPlacement);
}

bool ShellWindow::isFullscreen() const
{
  return m_isFullscreen;
}

Rect ShellWindow::calculateDefaultSize(int width, int height)
{
  // Get work area.
  Rect defaultRect;

  HMONITOR hmon = MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFO mi;
  mi.cbSize = sizeof(mi);

  if (!!GetMonitorInfo(hmon, &mi)) {
    defaultRect.fromWindowsRect(&mi.rcWork);
  } else {
    m_logWriter.debug(_T("Get monitor info is failed. Use second method (no multi-screen)."));
    RECT desktopRc;
    if (!m_sysinf.getDesktopArea(&desktopRc)) {
       m_sysinf.getDesktopAllArea(&desktopRc);
    }
    defaultRect.fromWindowsRect(&desktopRc);
  }

  int widthDesktop  = defaultRect.getWidth();
  int heightDesktop = defaultRect.getHeight();

  // The frame around the session: resize borders on the left, right and
  // bottom (WM_NCCALCSIZE removes the caption) and the title bar.
  int borderWidth, borderHeight;
  RECT frame = { 0, 0, 0, 0 };
  if (DpiUtils::adjustWindowRect(&frame, getStyle(), getExStyle(), m_chrome.getDpi())) {
    borderWidth = frame.right - frame.left;
    borderHeight = frame.bottom;
  } else {
    getBorderSize(&borderWidth, &borderHeight);
  }
  borderHeight += titleBarHeight();
  int totalWidth  = width + borderWidth;
  int totalHeight = height + borderHeight;
  // The whole window (frame and toolbar included) must fit in the work area,
  // otherwise tall desktops would be placed partly outside of the screen.
  if (totalWidth <= widthDesktop && totalHeight <= heightDesktop) {
    defaultRect.setHeight(totalHeight);
    defaultRect.setWidth(totalWidth);
    defaultRect.move((widthDesktop - totalWidth) / 2,
                     (heightDesktop - totalHeight) / 2);
  }
  return defaultRect;
}

void ShellWindow::requestClientSize(int width, int height)
{
  if (m_isFullscreen || m_chromeFullscreen) {
    return;
  }
  Rect defaultSize = calculateDefaultSize(width, height);
  bool defaultSizeIsChanged = defaultSize.getWidth() != m_rcNormal.getWidth() ||
                              defaultSize.getHeight() != m_rcNormal.getHeight();
  if (defaultSizeIsChanged) {
    m_rcNormal = defaultSize;
    setPosition(m_rcNormal.left, m_rcNormal.top);
    setSize(m_rcNormal.getWidth(), m_rcNormal.getHeight());
  }
}

void ShellWindow::openMaximized()
{
  // Like AnyDesk and RustDesk, a new frame opens maximized. A reconnected
  // session keeps the frame of the previous one.
  if (!m_sessionWasShown) {
    m_sessionWasShown = true;
    if (!m_chromeFullscreen) {
      ShowWindow(m_hWnd, SW_MAXIMIZE);
    }
  }
}

void ShellWindow::showFrame()
{
  if (IsWindowVisible(m_hWnd)) {
    return;
  }
  MONITORINFO info = { sizeof(info) };
  if (!GetMonitorInfo(MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST), &info)) {
    ShowWindow(m_hWnd, SW_MAXIMIZE);
    return;
  }
  requestClientSize(m_chrome.dipsToPixels(kHomeWidth), m_chrome.dipsToPixels(kHomeHeight));
  GetWindowPlacement(m_hWnd, &m_windowedPlacement);
  m_windowedPlacement.showCmd = SW_SHOWNORMAL;
  m_chromeFullscreenRect = framedMonitorRect(info);
  m_chromeFullscreen = true;
  m_sessionWasShown = true;
  fitFullscreenFrame(m_chromeFullscreenRect, HWND_NOTOPMOST);
  SetForegroundWindow(m_hWnd);
}

void ShellWindow::frameSessionEnded(const ShellTab *tab, bool reconnecting)
{
  size_t index = m_tabs.indexOf(tab);
  if (index == TabModel::npos) {
    return;
  }
  ShellTab *ended = m_tabs.at(index);
  std::wstring pinnedHost = ended->isPinned() ? ended->connectionHost() : std::wstring();
  if (!reconnecting && !ended->isClosing() && !m_closingFrame && !pinnedHost.empty()) {
    // A pinned session ended by itself (the server closed it, the user
    // closed its end panel): the tab stays pinned and connects again when
    // the user opens it.
    bool wasActive = index == m_tabs.activeIndex();
    HWND endedView = ended->viewHwnd();
    if (wasActive && m_isFullscreen) {
      exitFullscreen();
    }
    std::unique_ptr<ShellTab> placeholder(new PinnedPlaceholderTab(pinnedHost));
    placeholder->setId(ended->id());
    placeholder->setTitles(ended->windowTitle(), ended->tabTitle());
    if (wasActive) {
      m_lastFocus = 0;
    }
    retireTab(m_tabs.replace(index, std::move(placeholder)));
    if (endedView != 0) {
      DestroyWindow(endedView);
    }
    refreshTabBar();
    InvalidateRect(m_hWnd, 0, FALSE);
    return;
  }
  if (fsv::shell::endedSessionLeavesTab(reconnecting, ended->isClosing(), sessionCount(),
                                        homeIndex() != TabModel::npos)) {
    removeTab(index);
    return;
  }
  bool active = index == m_tabs.activeIndex();
  HWND view = ended->viewHwnd();
  if (active) {
    m_lastFocus = 0;
  }
  if (reconnecting) {
    // The tab keeps its place and its titles until the next session is shown
    // in it (TvnViewer::runInstance()); the frame stays as it is, full
    // screen included.
    std::unique_ptr<ShellTab> pending(new ReconnectTab);
    pending->setId(ended->id());
    pending->setTitles(ended->windowTitle(), ended->tabTitle());
    pending->setPinned(ended->isPinned());
    retireTab(m_tabs.replace(index, std::move(pending)));
    if (view != 0) {
      DestroyWindow(view);
    }
    refreshTabBar();
    return;
  }
  // The session ended by itself (the server closed it, an error, the
  // reconnection was cancelled): the tab turns into a Home tab, in a
  // windowed frame.
  if (active && m_isFullscreen) {
    exitFullscreen();
  }
  // Only without a pinned Home (a session leaves its tab when there is one):
  // this tab becomes it.
  std::unique_ptr<HomeTab> home = makeHome(true);
  home->setId(ended->id());
  ShellTab *shown = home.get();
  retireTab(m_tabs.replace(index, std::move(home)));
  // It is the only Home tab (a session leaves its tab when there is one), and
  // Home is always the first tab.
  m_tabs.move(index, 0);
  if (view != 0) {
    DestroyWindow(view);
  }
  if (active) {
    presentActive(0, true);
  } else {
    if (shown->viewHwnd() != 0) {
      ShowWindow(shown->viewHwnd(), SW_HIDE);
    }
    refreshTabBar();
  }
  showFrame();
}

bool ShellWindow::onCommand(WPARAM wParam, LPARAM lParam)
{
  if (LOWORD(wParam) == IDS_TB_CONFIGURATION) {
    // lParam 0: the section shown last; else 1 + the section to open (the
    // version of the Home page opens Updates).
    bool section = lParam > 0 && lParam <= static_cast<LPARAM>(SETTINGS_SECTION_COUNT);
    openSettings(section ? static_cast<SettingsSectionId>(lParam - 1) : s_lastSection);
    return true;
  }
  ShellTab *tab = m_tabs.active();
  return tab != 0 && tab->onCommand(wParam, lParam);
}

bool ShellWindow::onSysCommand(WPARAM wParam, LPARAM lParam)
{
  // The session menu lives in the system menu of the shell. Commands the tab
  // does not know (move, size, close...) go to DefWindowProc.
  if (LOWORD(wParam) == IDS_TB_CONFIGURATION) {
    return onCommand(wParam, lParam);
  }
  if ((wParam & 0xFFF0) == kShowThemeButtonCommand) {
    ShellPreferences::setShowThemeButton(!ShellPreferences::showThemeButton());
    return true;
  }
  if (m_chromeFullscreen && !m_isFullscreen) {
    switch (wParam & 0xFFF0) {
    case SC_RESTORE:
      if (IsIconic(m_hWnd)) {
        break;
      }
      [[fallthrough]];
    case SC_MAXIMIZE:
      m_chromeFullscreen = false;
      restoreWindowedFrame();
      return true;
    case SC_MOVE:
    case SC_SIZE:
      return true;
    }
  }
  ShellTab *tab = m_tabs.active();
  return tab != 0 && tab->onCommand(wParam, lParam);
}

bool ShellWindow::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  switch (message) {
  case WM_SIZE:
    if (wParam != SIZE_MINIMIZED) {
      layoutActiveTab();
    }
    return true;
  case WM_SIZING:
    for (size_t i = 0; i < m_tabs.size(); i++) {
      m_tabs.at(i)->onFrameSizing();
    }
    return false;
  case WM_ACTIVATE:
    onActivate(wParam);
    return true;
  case WM_SETFOCUS:
    focusActiveTab();
    return true;
  case WM_CLOSE:
  {
    // Closes every tab, which ends their sessions; the last one takes the
    // window with it (removeTab()). A session may refuse to close (file
    // transfer in progress): the window stays with the tabs that remain.
    if (m_closingFrame) {
      return true;
    }
    m_closingFrame = true;
    std::vector<ShellTab *> tabs;
    for (size_t i = 0; i < m_tabs.size(); i++) {
      tabs.push_back(m_tabs.at(i));
    }
    for (size_t i = tabs.size(); i > 0 && !m_destroyed; i--) {
      size_t index = m_tabs.indexOf(tabs[i - 1]);
      if (index != TabModel::npos) {
        closeTab(index);
      }
    }
    if (tabs.empty() && !m_destroyed) {
      destroyWindow();
    }
    m_closingFrame = false;
    return true;
  }
  case WM_DPICHANGED:
    onDpiChanged(wParam, lParam);
    return true;
  case WM_DISPLAYCHANGE:
    refitFramedRect();
    for (size_t i = 0; i < m_tabs.size(); i++) {
      m_tabs.at(i)->onDisplayChange();
    }
    return false;
  case WM_SETTINGCHANGE:
    // The user switched the Windows app theme: it only matters in Auto, and
    // refreshSystem() says whether the effective theme really changed.
    if (lParam != 0 &&
        wcscmp(reinterpret_cast<const wchar_t *>(lParam), L"ImmersiveColorSet") == 0 &&
        Theme::refreshSystem()) {
      Theme::broadcast();
    }
    // The taskbar was moved, resized or set to auto-hide (or not): the work
    // area changed.
    if (wParam == SPI_SETWORKAREA) {
      refitFramedRect();
    }
    return false;
  case WM_NCDESTROY:
    m_destroyed = true;
    m_settings = 0;
    retireAllTabs();
    // The handle is no longer valid (~BaseWindow must not destroy it).
    m_hWnd = 0;
    return false;
  }
  return false;
}

void ShellWindow::onActivate(WPARAM wParam)
{
  ShellTab *tab = m_tabs.active();
  bool active = LOWORD(wParam) != WA_INACTIVE;
  if (!active) {
    HWND focus = GetFocus();
    if (focus != 0 && IsChild(m_hWnd, focus)) {
      m_lastFocus = focus;
    }
  }
  if (tab != 0) {
    tab->onActivate(wParam);
  }
  // HIWORD is the minimized state: a minimized window keeps no focus.
  if (active && HIWORD(wParam) == 0) {
    focusActiveTab();
  }
}

void ShellWindow::onDpiChanged(WPARAM wParam, LPARAM lParam)
{
  const RECT *suggested = reinterpret_cast<const RECT *>(lParam);
  // A windowed frame moved between monitors takes the rectangle suggested by
  // the system; a full screen frame keeps covering its monitor(s).
  bool frameMoved = !m_isFullscreen && !m_chromeFullscreen && suggested != 0;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    m_tabs.at(i)->onDpiChanged(LOWORD(wParam), frameMoved);
  }
  if (frameMoved) {
    SetWindowPos(m_hWnd, 0, suggested->left, suggested->top,
                 suggested->right - suggested->left,
                 suggested->bottom - suggested->top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    // The default size follows the new DPI as well.
    m_rcNormal.fromWindowsRect(suggested);
  }
}

void ShellWindow::layoutActiveTab()
{
  ShellTab *tab = m_tabs.active();
  if (tab != 0 && tab->viewHwnd() != 0) {
    RECT rc;
    GetClientRect(m_hWnd, &rc);
    int top = titleBarHeight();
    SetWindowPos(tab->viewHwnd(), 0, 0, top, rc.right - rc.left,
                 (std::max)(0L, rc.bottom - top), SWP_NOZORDER | SWP_NOACTIVATE);
  }
}

void ShellWindow::focusActiveTab()
{
  if (m_lastFocus != 0 && IsWindow(m_lastFocus) && IsChild(m_hWnd, m_lastFocus) &&
      IsWindowVisible(m_lastFocus)) {
    SetFocus(m_lastFocus);
    return;
  }
  ShellTab *tab = m_tabs.active();
  if (tab != 0 && tab->focusHwnd() != 0) {
    SetFocus(tab->focusHwnd());
  } else if (tab != 0 && tab->isPlaceholder()) {
    // No view: the frame keeps the keyboard (the tab shortcuts work).
    SetFocus(m_hWnd);
  }
}
