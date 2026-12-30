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
// Modified for FarSightVNC on 2026-12-29: tabs are dragged in the strip, out of it into a new window and onto another window; the tab menu moves them and merges windows.
// Modified for FarSightVNC on 2026-12-29: tab groups (tab menu, label chip, collapse, rename in place, colors).
// Modified for FarSightVNC on 2026-12-29: closing the window (X, Alt+F4, the taskbar) closes the pinned Home too, so the window and the process go.
//

#include "ShellWindow.h"

#include "gui/d2d/Theme.h"
#include "HomeTab.h"
#include "ReconnectTab.h"
#include "PinnedPlaceholderTab.h"
#include "FrameGeometry.h"
#include "TabClosePolicy.h"
#include "TabGroups.h"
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
const UINT kTabMenuNewWindow = 3;
// "Move to window" and "Merge this window into": the base plus the index of
// the window in otherWindows().
const UINT kTabMenuMoveBase = 100;
const UINT kTabMenuMergeBase = 200;
const UINT kTabMenuWindowMax = 90;
// Groups in the menu of a tab, and the menu of a group chip.
const UINT kTabMenuNewGroup = 4;
const UINT kTabMenuLeaveGroup = 5;
const UINT kTabMenuGroupBase = 300;
const UINT kGroupMenuRename = 1;
const UINT kGroupMenuCollapse = 2;
const UINT kGroupMenuNewWindow = 3;
const UINT kGroupMenuUngroup = 4;
const UINT kGroupMenuClose = 5;
const UINT kGroupMenuColorBase = 10;
const UINT_PTR kGroupEditSubclass = 1;
// Group ids are unique in the process: a group keeps its id when it moves
// to another window.
unsigned s_nextGroupId = 1;

// Posted by the field that renames a group when it is done (wParam: 1 to
// keep the new name).
UINT groupRenameDoneMessage()
{
  static UINT message = RegisterWindowMessage(_T("FarSightVNC.GroupRenameDone"));
  return message;
}

COLORREF gdiColor(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

// A round dot of color for a menu item (32-bit, premultiplied alpha).
HBITMAP colorDot(ThemeColor color, int size)
{
  BITMAPINFO info;
  ZeroMemory(&info, sizeof(info));
  info.bmiHeader.biSize = sizeof(info.bmiHeader);
  info.bmiHeader.biWidth = size;
  info.bmiHeader.biHeight = -size;
  info.bmiHeader.biPlanes = 1;
  info.bmiHeader.biBitCount = 32;
  info.bmiHeader.biCompression = BI_RGB;
  void *bits = 0;
  HBITMAP bitmap = CreateDIBSection(0, &info, DIB_RGB_COLORS, &bits, 0, 0);
  if (bitmap == 0 || bits == 0) {
    return bitmap;
  }
  UINT32 *pixels = static_cast<UINT32 *>(bits);
  float center = (size - 1) / 2.0f;
  float radius = size * 0.38f;
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      float dx = x - center;
      float dy = y - center;
      float d = sqrtf(dx * dx + dy * dy);
      float alpha = d <= radius - 0.5f ? 1.0f : (d >= radius + 0.5f ? 0.0f : radius + 0.5f - d);
      UINT32 a = static_cast<UINT32>(alpha * 255.0f + 0.5f);
      UINT32 r = ((color >> 16) & 0xFF) * a / 255;
      UINT32 g = ((color >> 8) & 0xFF) * a / 255;
      UINT32 b = (color & 0xFF) * a / 255;
      pixels[y * size + x] = (a << 24) | (r << 16) | (g << 8) | b;
    }
  }
  return bitmap;
}

const fsv::i18n::T kGroupColorNames[] = {
  T::GroupColorGrey, T::GroupColorBlue, T::GroupColorRed, T::GroupColorYellow,
  T::GroupColorGreen, T::GroupColorPink, T::GroupColorPurple, T::GroupColorCyan
};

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
         part == TITLE_BAR_TAB_CLOSE || part == TITLE_BAR_THEME || part == TITLE_BAR_GROUP;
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
                         SettingsActions *settings, ShellWindows *windows)
: m_logWriter(logger),
  m_home(home),
  m_windows(windows),
  m_dragTabId(0),
  m_dragStart{},
  m_tabDragging(false),
  m_dragTarget(0),
  m_dragInsertion(TabModel::npos),
  m_dragHovered(TabModel::npos),
  m_releasingAll(false),
  m_groupEdit(0),
  m_groupEditId(0),
  m_groupEditFont(0),
  m_groupEditBrush(0),
  m_settingsActions(settings),
  m_stagedReplaceId(0),
  m_nextTabId(1),
  m_settings(0),
  m_middleTabId(0),
  m_lastFocus(0),
  m_destroyed(false),
  m_closingFrame(false),
  m_closeRequested(false),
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
  if (m_groupEditFont != 0) {
    DeleteObject(m_groupEditFont);
  }
  if (m_groupEditBrush != 0) {
    DeleteObject(m_groupEditBrush);
  }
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
  if (message == groupRenameDoneMessage()) {
    endGroupRename(wParam != 0);
    *result = 0;
    return true;
  }
  if (message == WM_CTLCOLOREDIT && m_groupEdit != 0 && reinterpret_cast<HWND>(lParam) == m_groupEdit) {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, gdiColor(currentTheme().text));
    SetBkColor(dc, gdiColor(currentTheme().field));
    if (m_groupEditBrush == 0) {
      m_groupEditBrush = CreateSolidBrush(gdiColor(currentTheme().field));
    }
    *result = reinterpret_cast<LRESULT>(m_groupEditBrush);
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
    // A tab pressed and moved past the drag threshold is being dragged.
    if (m_dragTabId != 0 && (wParam & MK_LBUTTON) != 0) {
      POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
      int dx = point.x - m_dragStart.x;
      int dy = point.y - m_dragStart.y;
      UINT dpi = m_chrome.getDpi();
      if (m_tabDragging || abs(dx) > DpiUtils::getSystemMetrics(SM_CXDRAG, dpi) ||
          abs(dy) > DpiUtils::getSystemMetrics(SM_CYDRAG, dpi)) {
        m_tabDragging = true;
        POINT screen = point;
        ClientToScreen(m_hWnd, &screen);
        updateTabDrag(screen);
        *result = 0;
        return true;
      }
    }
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
    // A tab can be dragged from here (in the strip, out of the window).
    m_dragTabId = 0;
    m_tabDragging = false;
    if (message == WM_LBUTTONDOWN && part == TITLE_BAR_TAB && canDragTab(tab)) {
      m_dragTabId = m_tabs.at(tab)->id();
      m_dragStart.x = static_cast<short>(LOWORD(lParam));
      m_dragStart.y = static_cast<short>(HIWORD(lParam));
    }
    SetCapture(m_hWnd);
    invalidateTitleBar();
    *result = 0;
    return true;
  }
  case WM_LBUTTONUP:
  {
    if (m_tabDragging) {
      POINT screen = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
      ClientToScreen(m_hWnd, &screen);
      endTabDrag(true, screen);
      *result = 0;
      return true;
    }
    m_dragTabId = 0;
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
    if (part != TITLE_BAR_THEME && part != TITLE_BAR_TAB && part != TITLE_BAR_TAB_CLOSE &&
        part != TITLE_BAR_GROUP) {
      return false;
    }
    POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    ClientToScreen(m_hWnd, &point);
    if (part == TITLE_BAR_THEME) {
      showThemeButtonMenu(point);
    } else if (part == TITLE_BAR_GROUP) {
      if (tab < m_barGroups.size()) {
        showGroupMenu(m_barGroups[tab], point);
      }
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
    if (m_tabDragging && reinterpret_cast<HWND>(lParam) != m_hWnd) {
      POINT none = { 0, 0 };
      endTabDrag(false, none);
    }
    if (isClientButton(m_titleBar.pressed())) {
      m_titleBar.setPressed(TITLE_BAR_NONE);
      invalidateTitleBar();
    }
    return false;
  case WM_SETCURSOR:
    // A dragged tab sets its own cursor (updateTabDrag()).
    if (m_tabDragging) {
      *result = TRUE;
      return true;
    }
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
  case TITLE_BAR_GROUP:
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
  case TITLE_BAR_GROUP:
    // A click on the chip of a group collapses or expands it.
    if (tab < m_barGroups.size()) {
      toggleGroupCollapsed(m_barGroups[tab]);
    }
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
  std::vector<ShellWindow *> others = otherWindows();
  if (others.size() > kTabMenuWindowMax) {
    others.resize(kTabMenuWindowMax);
  }
  // The other windows, numbered, each named after its active tab.
  auto windowsMenu = [&others](UINT base) {
    HMENU submenu = CreatePopupMenu();
    for (size_t i = 0; submenu != 0 && i < others.size(); i++) {
      wchar_t label[300];
      swprintf_s(label, tr(T::TabMenuWindowItem), static_cast<unsigned>(i + 1),
                 others[i]->windowLabel().c_str());
      AppendMenuW(submenu, MF_STRING, base + static_cast<UINT>(i), label);
    }
    return submenu;
  };
  if (tab->isPinnedHome()) {
    // The Home of the window is pinned for good: its state, nothing to do.
    AppendMenuW(menu, MF_STRING | MF_GRAYED, kTabMenuPin, tr(T::TabMenuPinnedHome));
  } else {
    if (canPin) {
      AppendMenuW(menu, MF_STRING, kTabMenuPin, tr(pinned ? T::TabMenuUnpin : T::TabMenuPin));
      AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    }
    // Groups: never the pinned tabs (as in Chrome) nor Settings.
    if (fsv::shell::canGroup(tabKind(tab))) {
      AppendMenuW(menu, MF_STRING, kTabMenuNewGroup, tr(T::TabMenuAddToNewGroup));
      HMENU groups = CreatePopupMenu();
      size_t listed = 0;
      for (size_t i = 0; groups != 0 && i < m_groups.size(); i++) {
        if (m_groups[i].id == tab->group()) {
          continue;
        }
        std::wstring name = m_groups[i].name.empty() ? std::wstring(tr(T::GroupUnnamed)) : m_groups[i].name;
        AppendMenuW(groups, MF_STRING, kTabMenuGroupBase + static_cast<UINT>(i), name.c_str());
        listed++;
      }
      if (listed != 0) {
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(groups), tr(T::TabMenuAddToGroup));
      } else if (groups != 0) {
        DestroyMenu(groups);
      }
      if (tab->group() != 0) {
        AppendMenuW(menu, MF_STRING, kTabMenuLeaveGroup, tr(T::TabMenuRemoveFromGroup));
      }
      AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    }
    bool movable = canMoveTab(index);
    AppendMenuW(menu, MF_STRING | (movable ? 0 : MF_GRAYED), kTabMenuNewWindow, tr(T::TabMenuMoveToNewWindow));
    if (!others.empty()) {
      HMENU move = windowsMenu(kTabMenuMoveBase);
      AppendMenuW(menu, MF_POPUP | (movable ? 0 : MF_GRAYED), reinterpret_cast<UINT_PTR>(move),
                  tr(T::TabMenuMoveToWindow));
    }
  }
  if (!others.empty()) {
    HMENU merge = windowsMenu(kTabMenuMergeBase);
    AppendMenuW(menu, MF_POPUP | (canMergeInto() ? 0 : MF_GRAYED), reinterpret_cast<UINT_PTR>(merge),
                tr(T::TabMenuMergeWindow));
  }
  if (!tab->isPinnedHome()) {
    AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    AppendMenuW(menu, MF_STRING, kTabMenuClose, tr(T::TabMenuClose));
  }
  MenuIcons icons(m_chrome.getDpi());
  // The pinned Home is never isPinned() (only sessions are): it shows the pin.
  icons.set(menu, kTabMenuPin, pinned ? IDR_LUCIDE_PIN_OFF : IDR_LUCIDE_PIN);
  icons.set(menu, kTabMenuClose, IDR_LUCIDE_X);
  icons.set(menu, kTabMenuNewWindow, IDR_LUCIDE_APP_WINDOW);
  icons.set(menu, kTabMenuNewGroup, IDR_LUCIDE_GROUP);
  icons.set(menu, kTabMenuLeaveGroup, IDR_LUCIDE_UNGROUP);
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
  // A window may have closed while the menu was open, too.
  std::vector<ShellWindow *> open = otherWindows();
  auto stillOpen = [&open](ShellWindow *window) {
    return std::find(open.begin(), open.end(), window) != open.end();
  };
  if (command == kTabMenuPin) {
    togglePin(now);
  } else if (command == kTabMenuClose) {
    closeTab(now);
  } else if (command == kTabMenuNewWindow) {
    moveTabToNewWindow(now, 0);
  } else if (command == kTabMenuNewGroup) {
    addToNewGroup(now);
  } else if (command == kTabMenuLeaveGroup) {
    removeFromGroup(now);
  } else if (command >= kTabMenuGroupBase && command < kTabMenuGroupBase + m_groups.size()) {
    addToGroup(now, m_groups[command - kTabMenuGroupBase].id);
  } else if (command >= kTabMenuMoveBase && command < kTabMenuMoveBase + others.size()) {
    ShellWindow *target = others[command - kTabMenuMoveBase];
    if (stillOpen(target)) {
      moveTabToWindow(now, target, TabModel::npos);
    }
  } else if (command >= kTabMenuMergeBase && command < kTabMenuMergeBase + others.size()) {
    ShellWindow *target = others[command - kTabMenuMergeBase];
    if (stillOpen(target)) {
      mergeInto(target);
    }
  }
}

std::vector<ShellWindow *> ShellWindow::otherWindows() const
{
  std::vector<ShellWindow *> result;
  if (m_windows == 0) {
    return result;
  }
  for (ShellWindow *window : m_windows->openShellWindows()) {
    if (window != this && !window->isDestroyed() && window->getHWnd() != 0 &&
        IsWindowVisible(window->getHWnd())) {
      result.push_back(window);
    }
  }
  return result;
}

std::wstring ShellWindow::windowLabel() const
{
  const ShellTab *tab = m_tabs.active();
  if (tab == 0) {
    return toWide(kHomeTitle);
  }
  if (tab->isHome() && !tab->isPinnedHome()) {
    return tr(T::TabNewTab);
  }
  return tab->tabTitle().empty() ? toWide(tab->windowTitle().getString()) : tab->tabTitle();
}

bool ShellWindow::canMoveTab(size_t index) const
{
  const ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || tab->isClosing() || tab->isPinnedHome() || tab == m_settings) {
    return false;
  }
  // A session, the place of a pinned one, or a new-tab Home. A session that
  // waits to reconnect (ReconnectTab) is none of them: its reconnection goes
  // to this window.
  return const_cast<ShellTab *>(tab)->asSession() != 0 || tab->isPlaceholder() || tab->isHome();
}

bool ShellWindow::canDragTab(size_t index) const
{
  const ShellTab *tab = m_tabs.at(index);
  // Settings only moves inside the strip.
  return tab != 0 && (canMoveTab(index) || (tab == m_settings && !tab->isClosing()));
}

bool ShellWindow::canMergeInto() const
{
  for (size_t i = 0; i < m_tabs.size(); i++) {
    const ShellTab *tab = m_tabs.at(i);
    if (tab->isClosing()) {
      return false;
    }
    if (!tab->isPinnedHome() && tab != m_settings && !canMoveTab(i)) {
      return false;
    }
  }
  return !m_tabs.empty();
}

std::unique_ptr<ShellTab> ShellWindow::releaseTab(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0) {
    return std::unique_ptr<ShellTab>();
  }
  bool active = index == m_tabs.activeIndex();
  if (active) {
    // As when another tab is opened: a full screen session leaves full
    // screen and gives the keyboard back.
    tab->onCovered();
    if (m_isFullscreen) {
      exitFullscreen();
    }
    m_lastFocus = 0;
  }
  HWND view = tab->viewHwnd();
  std::unique_ptr<ShellTab> taken = m_tabs.remove(index);
  if (view != 0) {
    ShowWindow(view, SW_HIDE);
  }
  if (m_tabs.empty() || m_releasingAll) {
    return taken;
  }
  if (active) {
    presentActive(0, false);
  } else {
    refreshTabBar();
  }
  return taken;
}

void ShellWindow::adoptTab(std::unique_ptr<ShellTab> tab, size_t insertion, bool activate,
                           size_t hovered, const TabGroup *keepGroup)
{
  if (!tab || m_hWnd == 0) {
    return;
  }
  if (tab->isHome() && !tab->isPinnedHome()) {
    // A new-tab Home starts again here: its page belongs to the window that
    // created it.
    bool wasPinned = tab->isPinned();
    tab = makeHome(false);
    tab->setPinned(wasPinned);
  }
  ShellTab *old = m_tabs.active();
  if (activate && old != 0) {
    old->onCovered();
    if (m_isFullscreen) {
      exitFullscreen();
    }
  }
  // An id of this window, newer than every tab here (normalizePinnedHome()
  // keeps the oldest pinned Home).
  tab->setId(m_nextTabId++);
  HWND view = tab->viewHwnd();
  if (view != 0 && GetParent(view) != m_hWnd) {
    SetParent(view, m_hWnd);
  }
  SessionTab *session = tab->asSession();
  if (session != 0) {
    session->moveTo(this);
  }
  std::vector<fsv::shell::TabSlot> slots = tabSlots();
  std::vector<fsv::shell::TabKind> kinds;
  for (const fsv::shell::TabSlot &slot : slots) {
    kinds.push_back(slot.kind);
  }
  fsv::shell::TabKind kind = tabKind(tab.get());
  size_t at;
  unsigned group = 0;
  size_t first = 0;
  size_t last = 0;
  if (kind == fsv::shell::TabKind::PinnedHome) {
    // The Home of a merged window: it joins after the sessions until
    // normalizePinnedHome() below removes it.
    at = fsv::shell::newTabIndex(kinds, fsv::shell::TabKind::Session, m_tabs.activeIndex());
  } else if (keepGroup != 0 && fsv::shell::canGroup(kind)) {
    // A tab of a group that moves as a whole: the group comes along, and the
    // tab goes to its end.
    if (findGroup(keepGroup->id) == 0) {
      m_groups.push_back(*keepGroup);
    }
    group = keepGroup->id;
    at = fsv::shell::groupRange(slots, group, &first, &last) ? last + 1
         : fsv::shell::newTabIndex(kinds, kind, m_tabs.activeIndex());
  } else if (insertion == TabModel::npos) {
    at = fsv::shell::newTabIndex(kinds, kind, m_tabs.activeIndex());
  } else {
    at = fsv::shell::clampDropIndex(slots, TabModel::npos, kind, insertion);
    group = fsv::shell::dropGroup(slots, at, hovered, kind);
  }
  tab->setGroup(group);
  ShellTab *shown = tab.get();
  m_tabs.insert(at, std::move(tab));
  if (!activate && old != 0) {
    m_tabs.activate(m_tabs.indexOf(old));
    if (view != 0) {
      ShowWindow(view, SW_HIDE);
    }
  }
  // One pinned Home per window, at index 0: when a merged window brought its
  // own, there are two now and the most recent one goes.
  std::vector<std::unique_ptr<ShellTab>> extra = fsv::shell::normalizePinnedHome(
    m_tabs, [](const ShellTab &t) { return t.isPinnedHome(); }, [](const ShellTab &t) { return t.id(); });
  bool removedShown = false;
  for (const std::unique_ptr<ShellTab> &gone : extra) {
    removedShown = removedShown || gone.get() == shown;
  }
  extra.clear();
  addMissingPinnedHome();
  if (session != 0 && !removedShown) {
    shown->onDpiChanged(m_chrome.getDpi(), false);
  }
  if (activate && !removedShown) {
    presentActive(old, false);
  } else {
    if (shown != m_tabs.active() && !removedShown && shown->viewHwnd() != 0) {
      ShowWindow(shown->viewHwnd(), SW_HIDE);
    }
    refreshTabBar();
  }
}

void ShellWindow::showAsDetached(POINT point, SIZE size)
{
  if (homeIndex() == TabModel::npos) {
    insertTab(makeHome(true), 0);
  }
  // Windowed, under the point where the tab was dropped (its tab strip under
  // the pointer), inside the work area of that monitor.
  m_sessionWasShown = true;
  m_chromeFullscreen = false;
  MONITORINFO info = { sizeof(info) };
  RECT work = { point.x - size.cx / 2, point.y, point.x + size.cx / 2, point.y + size.cy };
  if (GetMonitorInfo(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST), &info)) {
    work = info.rcWork;
  }
  int width = (std::min)(static_cast<int>(size.cx), static_cast<int>(work.right - work.left));
  int height = (std::min)(static_cast<int>(size.cy), static_cast<int>(work.bottom - work.top));
  int x = point.x - m_chrome.dipsToPixels(120.0f);
  int y = point.y - m_chrome.dipsToPixels(m_titleBar.height() / 2.0f);
  x = (std::max)(static_cast<int>(work.left), (std::min)(x, static_cast<int>(work.right) - width));
  y = (std::max)(static_cast<int>(work.top), (std::min)(y, static_cast<int>(work.bottom) - height));
  SetWindowPos(m_hWnd, HWND_TOP, x, y, width, height, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
  GetWindowPlacement(m_hWnd, &m_windowedPlacement);
  m_rcNormal.fromWindowsRect(&work);
  SetForegroundWindow(m_hWnd);
}

void ShellWindow::moveTabToNewWindow(size_t index, const POINT *screenPoint)
{
  if (!canMoveTab(index) || m_windows == 0) {
    return;
  }
  ShellWindow *target = m_windows->newShellWindow();
  if (target == 0 || target->getHWnd() == 0) {
    return;
  }
  // As large as this window when it is windowed, else three quarters of the
  // work area.
  RECT frame;
  GetWindowRect(m_hWnd, &frame);
  SIZE size = { frame.right - frame.left, frame.bottom - frame.top };
  MONITORINFO info = { sizeof(info) };
  if ((m_chromeFullscreen || IsZoomed(m_hWnd) || m_isFullscreen) &&
      GetMonitorInfo(MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST), &info)) {
    size.cx = (info.rcWork.right - info.rcWork.left) * 3 / 4;
    size.cy = (info.rcWork.bottom - info.rcWork.top) * 3 / 4;
  }
  POINT point = { frame.left + m_chrome.dipsToPixels(160.0f), frame.top + m_chrome.dipsToPixels(60.0f) };
  if (screenPoint != 0) {
    point = *screenPoint;
  }
  target->showAsDetached(point, size);
  std::unique_ptr<ShellTab> tab = releaseTab(index);
  target->adoptTab(std::move(tab), TabModel::npos, true);
  SetForegroundWindow(target->getHWnd());
  closeIfOnlyHome();
  m_home->pinnedTabsChanged();
}

void ShellWindow::moveTabToWindow(size_t index, ShellWindow *target, size_t insertion, size_t hovered)
{
  if (!canMoveTab(index) || target == 0 || target == this || target->isDestroyed()) {
    return;
  }
  std::unique_ptr<ShellTab> tab = releaseTab(index);
  target->adoptTab(std::move(tab), insertion, true, hovered);
  HWND hwnd = target->getHWnd();
  if (IsIconic(hwnd)) {
    ShowWindow(hwnd, SW_RESTORE);
  }
  SetForegroundWindow(hwnd);
  closeIfOnlyHome();
  m_home->pinnedTabsChanged();
}

void ShellWindow::closeIfOnlyHome()
{
  // The last tab left (dragged or moved away, as the last tab of a browser
  // window): the window goes with its pinned Home, as in a merge, unless it
  // is the only window.
  if (m_tabs.size() == 1 && m_tabs.at(0)->isPinnedHome() && !otherWindows().empty()) {
    destroyWindow();
  }
}

void ShellWindow::mergeInto(ShellWindow *target)
{
  if (!canMergeInto() || target == 0 || target == this || target->isDestroyed()) {
    return;
  }
  // Settings is a page of this window: it closes (its changes are saved as
  // they are made).
  if (m_settings != 0) {
    removeTab(m_tabs.indexOf(m_settings));
  }
  unsigned activeId = m_tabs.active() != 0 ? m_tabs.active()->id() : 0;
  bool activeIsSession = m_tabs.active() != 0 && !m_tabs.active()->isHome();
  // The groups come along with their tabs.
  std::vector<TabGroup> groups = m_groups;
  m_releasingAll = true;
  ShellTab *activeTab = 0;
  // In order: the pinned Home (removed by the target, which keeps its own),
  // the pinned tabs, then the others after the sessions of the target.
  while (!m_tabs.empty()) {
    bool wasActive = m_tabs.at(0)->id() == activeId;
    std::unique_ptr<ShellTab> tab = releaseTab(0);
    ShellTab *moved = tab.get();
    const TabGroup *keep = 0;
    for (const TabGroup &group : groups) {
      if (group.id == moved->group()) {
        keep = &group;
      }
    }
    target->adoptTab(std::move(tab), TabModel::npos, false, TabModel::npos, keep);
    if (wasActive && activeIsSession) {
      activeTab = moved;
    }
  }
  m_releasingAll = false;
  // The tab that was open here stays open there.
  if (activeTab != 0) {
    target->activateTabObject(activeTab);
  }
  HWND hwnd = target->getHWnd();
  if (IsIconic(hwnd)) {
    ShowWindow(hwnd, SW_RESTORE);
  }
  SetForegroundWindow(hwnd);
  // This window has no tab left.
  destroyWindow();
  m_home->pinnedTabsChanged();
}

bool ShellWindow::stripHit(POINT screen, size_t *insertion, size_t *hovered) const
{
  if (m_destroyed || m_hWnd == 0 || m_isFullscreen || !IsWindowVisible(m_hWnd)) {
    return false;
  }
  POINT client = screen;
  ScreenToClient(m_hWnd, &client);
  RECT rect;
  GetClientRect(m_hWnd, &rect);
  // The bar and a little below it, so that a drop does not need precision.
  int bottom = titleBarHeight() + m_chrome.dipsToPixels(12.0f);
  if (client.x < 0 || client.x >= rect.right || client.y < -m_chrome.dipsToPixels(12.0f) || client.y >= bottom) {
    return false;
  }
  float x = m_chrome.pixelsToDips(client.x);
  if (x > m_titleBar.stripRight()) {
    return false;
  }
  size_t over = TabModel::npos;
  size_t at = m_titleBar.insertionIndex(x, &over);
  if (insertion != 0) {
    *insertion = at;
  }
  if (hovered != 0) {
    *hovered = over;
  }
  return true;
}

void ShellWindow::showDropIndicator(size_t insertion)
{
  if (m_titleBar.setDropIndicator(insertion)) {
    invalidateTitleBar();
  }
}

void ShellWindow::clearDragTarget()
{
  if (m_dragTarget != 0) {
    m_dragTarget->showDropIndicator(TabModel::npos);
    m_dragTarget = 0;
  }
}

void ShellWindow::updateTabDrag(POINT screen)
{
  size_t from = indexOfId(m_dragTabId);
  if (from == TabModel::npos) {
    POINT none = { 0, 0 };
    endTabDrag(false, none);
    return;
  }
  ShellWindow *target = 0;
  size_t insertion = TabModel::npos;
  size_t hovered = TabModel::npos;
  if (stripHit(screen, &insertion, &hovered)) {
    target = this;
  } else if (canMoveTab(from)) {
    // The strip of another window under the pointer.
    HWND under = GetAncestor(WindowFromPoint(screen), GA_ROOT);
    for (ShellWindow *window : otherWindows()) {
      if (window->getHWnd() == under && window->stripHit(screen, &insertion, &hovered)) {
        target = window;
        break;
      }
    }
  }
  if (target != m_dragTarget) {
    clearDragTarget();
    m_dragTarget = target;
  }
  m_dragInsertion = insertion;
  m_dragHovered = hovered;
  if (target != 0) {
    target->showDropIndicator(insertion);
  }
  // Out of every strip: the tab opens a window of its own where it is
  // dropped (a session or a new-tab Home only).
  LPCTSTR cursor = target != 0 ? IDC_ARROW : (canMoveTab(from) ? IDC_SIZEALL : IDC_NO);
  SetCursor(LoadCursor(0, cursor));
}

void ShellWindow::endTabDrag(bool drop, POINT screen)
{
  unsigned id = m_dragTabId;
  ShellWindow *target = m_dragTarget;
  size_t insertion = m_dragInsertion;
  size_t dragHovered = m_dragHovered;
  m_dragTabId = 0;
  m_tabDragging = false;
  clearDragTarget();
  m_titleBar.setPressed(TITLE_BAR_NONE);
  if (GetCapture() == m_hWnd) {
    ReleaseCapture();
  }
  invalidateTitleBar();
  SetCursor(LoadCursor(0, IDC_ARROW));
  size_t from = indexOfId(id);
  if (!drop || from == TabModel::npos) {
    return;
  }
  if (target == this) {
    // A new place in this strip; insertion counts the dragged tab.
    size_t at = insertion != TabModel::npos && insertion > from ? insertion - 1 : insertion;
    std::vector<fsv::shell::TabSlot> slots = tabSlots();
    fsv::shell::TabKind kind = tabKind(m_tabs.at(from));
    at = fsv::shell::clampDropIndex(slots, from, kind, at == TabModel::npos ? m_tabs.size() : at);
    // The group it joins (or leaves), from its neighbours and the tab under
    // the pointer, counted without it.
    std::vector<fsv::shell::TabSlot> others = slots;
    others.erase(others.begin() + from);
    size_t hovered = dragHovered;
    if (hovered == from) {
      hovered = TabModel::npos;
    } else if (hovered != TabModel::npos && hovered > from) {
      hovered--;
    }
    m_tabs.at(from)->setGroup(fsv::shell::dropGroup(others, at, hovered, kind));
    m_tabs.move(from, at);
    refreshTabBar();
    if (m_tabs.at(at)->isPinned()) {
      m_home->pinnedTabsChanged();
    }
    return;
  }
  if (target != 0) {
    moveTabToWindow(from, target, insertion, dragHovered);
    return;
  }
  // Dropped out of every tab strip: a window of its own.
  if (canMoveTab(from)) {
    moveTabToNewWindow(from, &screen);
  }
}

void ShellWindow::togglePin(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || tab->isHome() || tab == m_settings) {
    return;
  }
  // A pinned tab is in no group (as in Chrome): it leaves its group first.
  if (!tab->isPinned() && tab->group() != 0) {
    size_t out = fsv::shell::leaveGroupIndex(tabSlots(), index);
    tab->setGroup(0);
    m_tabs.move(index, out);
    index = out;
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

std::vector<fsv::shell::TabSlot> ShellWindow::tabSlots() const
{
  std::vector<fsv::shell::TabSlot> slots;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    slots.push_back(fsv::shell::TabSlot{ tabKind(m_tabs.at(i)), m_tabs.at(i)->group() });
  }
  return slots;
}

ShellWindow::TabGroup *ShellWindow::findGroup(unsigned id)
{
  for (TabGroup &group : m_groups) {
    if (id != 0 && group.id == id) {
      return &group;
    }
  }
  return 0;
}

void ShellWindow::pruneGroups()
{
  std::vector<TabGroup> kept;
  for (const TabGroup &group : m_groups) {
    bool used = false;
    for (size_t i = 0; i < m_tabs.size() && !used; i++) {
      used = m_tabs.at(i)->group() == group.id;
    }
    if (used) {
      kept.push_back(group);
    }
  }
  m_groups.swap(kept);
}

bool ShellWindow::hiddenByCollapse(size_t index) const
{
  const ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || tab->group() == 0) {
    return false;
  }
  for (const TabGroup &group : m_groups) {
    if (group.id == tab->group()) {
      return group.collapsed;
    }
  }
  return false;
}

void ShellWindow::addToNewGroup(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || !fsv::shell::canGroup(tabKind(tab))) {
    return;
  }
  if (tab->group() != 0) {
    size_t out = fsv::shell::leaveGroupIndex(tabSlots(), index);
    tab->setGroup(0);
    m_tabs.move(index, out);
  }
  std::vector<fsv::shell::GroupColor> used;
  for (const TabGroup &group : m_groups) {
    used.push_back(group.color);
  }
  wchar_t name[64];
  swprintf_s(name, tr(T::GroupDefaultName), static_cast<unsigned>(m_groups.size() + 1));
  TabGroup group = { s_nextGroupId++, name, fsv::shell::nextGroupColor(used), false };
  m_groups.push_back(group);
  tab->setGroup(group.id);
  refreshTabBar();
  // As in Chrome, the name of a new group is ready to be typed.
  beginGroupRename(group.id);
}

void ShellWindow::addToGroup(size_t index, unsigned group)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || !fsv::shell::canGroup(tabKind(tab)) || findGroup(group) == 0 || tab->group() == group) {
    return;
  }
  size_t to = fsv::shell::joinGroupIndex(tabSlots(), index, group);
  tab->setGroup(group);
  m_tabs.move(index, to);
  // Joining a collapsed group shows it.
  findGroup(group)->collapsed = false;
  refreshTabBar();
}

void ShellWindow::removeFromGroup(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0 || tab->group() == 0) {
    return;
  }
  size_t to = fsv::shell::leaveGroupIndex(tabSlots(), index);
  tab->setGroup(0);
  m_tabs.move(index, to);
  refreshTabBar();
}

void ShellWindow::toggleGroupCollapsed(unsigned id)
{
  TabGroup *group = findGroup(id);
  if (group == 0) {
    return;
  }
  group->collapsed = !group->collapsed;
  if (group->collapsed) {
    // The active tab is never hidden: the tab after the group takes over.
    size_t active = m_tabs.activeIndex();
    size_t next = fsv::shell::activeAfterCollapse(tabSlots(), active, id);
    if (next != active && next < m_tabs.size()) {
      activateTab(next);
    } else if (active < m_tabs.size() && m_tabs.at(active)->group() == id) {
      // No other tab: it stays open.
      group->collapsed = false;
    }
  }
  refreshTabBar();
}

void ShellWindow::ungroup(unsigned id)
{
  for (size_t i = 0; i < m_tabs.size(); i++) {
    if (m_tabs.at(i)->group() == id) {
      m_tabs.at(i)->setGroup(0);
    }
  }
  refreshTabBar();
}

void ShellWindow::closeGroup(unsigned id)
{
  std::vector<unsigned> tabs;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    if (m_tabs.at(i)->group() == id) {
      tabs.push_back(m_tabs.at(i)->id());
    }
  }
  // Each tab closes as from its menu (a session may refuse).
  for (unsigned tabId : tabs) {
    size_t index = indexOfId(tabId);
    if (!m_destroyed && index != TabModel::npos) {
      closeTab(index);
    }
  }
}

void ShellWindow::moveGroupToNewWindow(unsigned id)
{
  TabGroup *found = findGroup(id);
  if (found == 0 || m_windows == 0) {
    return;
  }
  TabGroup group = *found;
  group.collapsed = false;
  std::vector<unsigned> tabs;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    if (m_tabs.at(i)->group() == id && canMoveTab(i)) {
      tabs.push_back(m_tabs.at(i)->id());
    }
  }
  if (tabs.empty()) {
    return;
  }
  ShellWindow *target = m_windows->newShellWindow();
  if (target == 0 || target->getHWnd() == 0) {
    return;
  }
  RECT frame;
  GetWindowRect(m_hWnd, &frame);
  SIZE size = { frame.right - frame.left, frame.bottom - frame.top };
  MONITORINFO info = { sizeof(info) };
  if ((m_chromeFullscreen || IsZoomed(m_hWnd) || m_isFullscreen) &&
      GetMonitorInfo(MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST), &info)) {
    size.cx = (info.rcWork.right - info.rcWork.left) * 3 / 4;
    size.cy = (info.rcWork.bottom - info.rcWork.top) * 3 / 4;
  }
  POINT point = { frame.left + m_chrome.dipsToPixels(160.0f), frame.top + m_chrome.dipsToPixels(60.0f) };
  target->showAsDetached(point, size);
  for (size_t i = 0; i < tabs.size(); i++) {
    std::unique_ptr<ShellTab> tab = releaseTab(indexOfId(tabs[i]));
    target->adoptTab(std::move(tab), TabModel::npos, i == 0, TabModel::npos, &group);
  }
  SetForegroundWindow(target->getHWnd());
  closeIfOnlyHome();
  m_home->pinnedTabsChanged();
}

void ShellWindow::showGroupMenu(unsigned id, POINT screenPoint)
{
  TabGroup *group = findGroup(id);
  if (group == 0) {
    return;
  }
  HMENU menu = CreatePopupMenu();
  HMENU colors = CreatePopupMenu();
  if (menu == 0 || colors == 0) {
    if (menu != 0) {
      DestroyMenu(menu);
    }
    if (colors != 0) {
      DestroyMenu(colors);
    }
    return;
  }
  bool movable = false;
  for (size_t i = 0; i < m_tabs.size(); i++) {
    movable = movable || (m_tabs.at(i)->group() == id && canMoveTab(i));
  }
  AppendMenuW(menu, MF_STRING, kGroupMenuRename, tr(T::GroupMenuRename));
  std::vector<HBITMAP> dots;
  MenuIcons icons(m_chrome.getDpi());
  int dotSize = icons.size() > 0 ? icons.size() : DpiUtils::scale(16, m_chrome.getDpi());
  for (int c = 0; c < static_cast<int>(fsv::shell::GroupColor::Count); c++) {
    fsv::shell::GroupColor color = static_cast<fsv::shell::GroupColor>(c);
    AppendMenuW(colors, MF_STRING | (group->color == color ? MF_CHECKED : 0), kGroupMenuColorBase + c,
                tr(kGroupColorNames[c]));
    HBITMAP dot = colorDot(fsv::shell::groupPaint(color, Theme::isDark()).fill, dotSize);
    if (dot != 0) {
      dots.push_back(dot);
      MENUITEMINFOW item;
      ZeroMemory(&item, sizeof(item));
      item.cbSize = sizeof(item);
      item.fMask = MIIM_BITMAP;
      item.hbmpItem = dot;
      SetMenuItemInfoW(colors, kGroupMenuColorBase + c, FALSE, &item);
    }
  }
  AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(colors), tr(T::GroupMenuColor));
  AppendMenuW(menu, MF_STRING, kGroupMenuCollapse, tr(group->collapsed ? T::GroupMenuExpand : T::GroupMenuCollapse));
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  AppendMenuW(menu, MF_STRING | (movable ? 0 : MF_GRAYED), kGroupMenuNewWindow, tr(T::GroupMenuMoveToNewWindow));
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  AppendMenuW(menu, MF_STRING, kGroupMenuUngroup, tr(T::GroupMenuUngroup));
  AppendMenuW(menu, MF_STRING, kGroupMenuClose, tr(T::GroupMenuClose));
  icons.set(menu, kGroupMenuRename, IDR_LUCIDE_PENCIL);
  icons.set(menu, kGroupMenuCollapse, group->collapsed ? IDR_LUCIDE_CHEVRON_DOWN : IDR_LUCIDE_CHEVRON_UP);
  icons.set(menu, kGroupMenuNewWindow, IDR_LUCIDE_APP_WINDOW);
  icons.set(menu, kGroupMenuUngroup, IDR_LUCIDE_UNGROUP);
  icons.set(menu, kGroupMenuClose, IDR_LUCIDE_X);
  // The submenu of the colors carries the palette icon.
  {
    MENUITEMINFOW item;
    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_ID;
    item.wID = kGroupMenuColorBase - 1;
    SetMenuItemInfoW(menu, 1, TRUE, &item);
    icons.set(menu, kGroupMenuColorBase - 1, IDR_LUCIDE_PALETTE);
  }
  m_titleBar.setHover(TITLE_BAR_NONE);
  invalidateTitleBar();
  UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                                screenPoint.x, screenPoint.y, 0, m_hWnd, 0);
  DestroyMenu(menu);
  for (HBITMAP dot : dots) {
    DeleteObject(dot);
  }
  if (m_destroyed || findGroup(id) == 0) {
    return;
  }
  switch (command) {
  case kGroupMenuRename:
    beginGroupRename(id);
    break;
  case kGroupMenuCollapse:
    toggleGroupCollapsed(id);
    break;
  case kGroupMenuNewWindow:
    moveGroupToNewWindow(id);
    break;
  case kGroupMenuUngroup:
    ungroup(id);
    break;
  case kGroupMenuClose:
    closeGroup(id);
    break;
  default:
    if (command >= kGroupMenuColorBase &&
        command < kGroupMenuColorBase + static_cast<UINT>(fsv::shell::GroupColor::Count)) {
      findGroup(id)->color = static_cast<fsv::shell::GroupColor>(command - kGroupMenuColorBase);
      refreshTabBar();
    }
    break;
  }
}

void ShellWindow::beginGroupRename(unsigned id)
{
  TabGroup *group = findGroup(id);
  if (group == 0 || m_hWnd == 0 || m_isFullscreen) {
    return;
  }
  if (m_groupEdit != 0) {
    endGroupRename(true);
  }
  size_t index = std::find(m_barGroups.begin(), m_barGroups.end(), id) - m_barGroups.begin();
  D2D1_RECT_F chip = m_titleBar.groupChipRect(index);
  if (chip.right <= chip.left) {
    return;
  }
  int left = m_chrome.dipsToPixels(chip.left);
  int top = m_chrome.dipsToPixels(chip.top + 2.0f);
  int width = (std::max)(m_chrome.dipsToPixels(chip.right - chip.left), m_chrome.dipsToPixels(160.0f));
  int height = m_chrome.dipsToPixels(chip.bottom - chip.top - 4.0f);
  if (m_groupEditFont == 0) {
    m_groupEditFont = CreateFontW(-m_chrome.dipsToPixels(currentTheme().fontSizeSmall + 1.0f), 0, 0, 0,
                                  FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                  CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
  }
  if (m_groupEditBrush != 0) {
    DeleteObject(m_groupEditBrush);
    m_groupEditBrush = 0;
  }
  m_groupEdit = CreateWindowExW(0, L"EDIT", group->name.c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                left, top, width, height, m_hWnd, 0, GetModuleHandle(0), 0);
  if (m_groupEdit == 0) {
    return;
  }
  m_groupEditId = id;
  Theme::applyControlTheme(m_groupEdit);
  SendMessage(m_groupEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_groupEditFont), TRUE);
  SendMessage(m_groupEdit, EM_LIMITTEXT, 40, 0);
  SetWindowSubclass(m_groupEdit, groupEditProc, kGroupEditSubclass, reinterpret_cast<DWORD_PTR>(this));
  SetFocus(m_groupEdit);
  SendMessage(m_groupEdit, EM_SETSEL, 0, -1);
}

void ShellWindow::endGroupRename(bool apply)
{
  if (m_groupEdit == 0) {
    return;
  }
  HWND edit = m_groupEdit;
  m_groupEdit = 0;
  wchar_t text[64] = { 0 };
  GetWindowTextW(edit, text, 64);
  DestroyWindow(edit);
  TabGroup *group = findGroup(m_groupEditId);
  m_groupEditId = 0;
  if (apply && group != 0) {
    std::wstring name(text);
    while (!name.empty() && name.back() == L' ') {
      name.pop_back();
    }
    while (!name.empty() && name.front() == L' ') {
      name.erase(name.begin());
    }
    group->name = name;
  }
  refreshTabBar();
  focusActiveTab();
}

LRESULT CALLBACK ShellWindow::groupEditProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                            UINT_PTR, DWORD_PTR data)
{
  ShellWindow *shell = reinterpret_cast<ShellWindow *>(data);
  switch (message) {
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS | DefSubclassProc(hwnd, message, wParam, lParam);
  case WM_KEYDOWN:
    if (wParam == VK_RETURN || wParam == VK_ESCAPE) {
      // Done once the key is handled: the field is destroyed by the shell.
      PostMessage(shell->m_hWnd, groupRenameDoneMessage(), wParam == VK_RETURN ? 1 : 0, 0);
      return 0;
    }
    break;
  case WM_CHAR:
    if (wParam == L'\r' || wParam == 0x1B) {
      return 0;
    }
    break;
  case WM_KILLFOCUS:
    PostMessage(shell->m_hWnd, groupRenameDoneMessage(), 1, 0);
    break;
  case WM_NCDESTROY:
    RemoveWindowSubclass(hwnd, groupEditProc, kGroupEditSubclass);
    break;
  }
  return DefSubclassProc(hwnd, message, wParam, lParam);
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
  // pinned; a session in a group stays in it.
  tab->setPinned(m_tabs.at(index)->isPinned());
  if (!tab->isPinnedHome()) {
    tab->setGroup(m_tabs.at(index)->group());
  }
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
  // The tab shown is never hidden in a collapsed group.
  TabGroup *group = findGroup(tab->group());
  if (group != 0) {
    group->collapsed = false;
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
    next = fsv::shell::afterSessionClosed(m_closingFrame || m_closeRequested, active, sessionCount(),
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

void ShellWindow::activateTabObject(const ShellTab *tab)
{
  size_t index = m_tabs.indexOf(tab);
  if (index != TabModel::npos) {
    activateTab(index);
  }
}

void ShellWindow::activateNextTab()
{
  // The tabs of a collapsed group are skipped.
  size_t count = m_tabs.size();
  for (size_t step = 1; step < count; step++) {
    size_t index = (m_tabs.activeIndex() + step) % count;
    if (!hiddenByCollapse(index)) {
      activateTab(index);
      return;
    }
  }
}

void ShellWindow::activatePreviousTab()
{
  size_t count = m_tabs.size();
  for (size_t step = 1; step < count; step++) {
    size_t index = (m_tabs.activeIndex() + count - step) % count;
    if (!hiddenByCollapse(index)) {
      activateTab(index);
      return;
    }
  }
}

void ShellWindow::closeTab(size_t index)
{
  ShellTab *tab = m_tabs.at(index);
  if (tab == 0) {
    return;
  }
  // The pinned Home of the window never closes on its own (Ctrl+W, the
  // middle button); it goes when the window closes.
  if (tab->isClosing() || (tab->isPinnedHome() && !m_closingFrame)) {
    return;
  }
  if (!m_closingFrame) {
    // A tab closed by itself after the window refused to close (a file
    // transfer in progress): the window no longer goes with its last tab.
    m_closeRequested = false;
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
  // The groups, in the order of the strip: the chip of each and the group of
  // each tab.
  pruneGroups();
  m_barGroups.clear();
  std::vector<int> groupOf;
  std::vector<TitleBarGroup> bar;
  bool dark = Theme::isDark();
  for (size_t i = 0; i < m_tabs.size(); i++) {
    TabGroup *group = findGroup(m_tabs.at(i)->group());
    if (group == 0) {
      groupOf.push_back(-1);
      continue;
    }
    size_t at = std::find(m_barGroups.begin(), m_barGroups.end(), group->id) - m_barGroups.begin();
    if (at == m_barGroups.size()) {
      m_barGroups.push_back(group->id);
      fsv::shell::GroupPaint paint = fsv::shell::groupPaint(group->color, dark);
      float width = group->name.empty() ? 26.0f
                    : m_chrome.measureText(group->name.c_str(), currentTheme().fontSizeSmall,
                                           DWRITE_FONT_WEIGHT_SEMI_BOLD) + 20.0f;
      bar.push_back(TitleBarGroup{ group->name, paint.fill, paint.text, (std::min)(width, 150.0f),
                                   group->collapsed });
    }
    groupOf.push_back(static_cast<int>(at));
  }
  m_titleBar.setGroups(groupOf, bar);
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
  if (!reconnecting && !ended->isClosing() && !m_closingFrame && !m_closeRequested &&
      !pinnedHost.empty()) {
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
  if (fsv::shell::endedSessionLeavesTab(reconnecting, ended->isClosing() || m_closeRequested,
                                        sessionCount(),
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
    pending->setGroup(ended->group());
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
    // The sessions close asynchronously: until the last one is gone, a tab
    // that ends takes no Home back and the empty window is destroyed.
    m_closeRequested = true;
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
