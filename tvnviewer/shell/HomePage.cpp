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

#include "HomePage.h"
#include "HomeLayout.h"
#include "HostAddress.h"
#include "SettingsSections.h"

#include "gui/d2d/Theme.h"

#include "client-config-lib/ConnectionConfigSM.h"
#include "client-config-lib/ViewerConfig.h"
#include "gui/DpiUtils.h"
#include "../ConnectionData.h"
#include "../DefaultConnectionConfig.h"
#include "../NamingDefs.h"
#include "../OptionsDialog.h"
#include "../resource.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

namespace {

const wchar_t kWindowClassName[] = L"FsvHomePage";

// Texts of the page (the viewer UI is in English).
const wchar_t kHeading[] = L"Connect to a remote computer";
const wchar_t kSubtitle[] = L"Enter the address of a computer that runs a VNC server.";
const wchar_t kPlaceholder[] = L"Host address (e.g. 192.168.0.10 or host:5901)";
const wchar_t kConnect[] = L"Connect";
const wchar_t kOptions[] = L"Connection options\x2026";
const wchar_t kAppName[] = L"FarSightVNC";
const wchar_t kAppSubtitle[] = L"Remote desktop viewer";
const wchar_t kListen[] = L"Listening mode";
const wchar_t kListenOff[] = L"Off";
const wchar_t kListenOnFormat[] = L"On \x00B7 port %d";
const wchar_t kSettings[] = L"Settings";
const wchar_t kNavHome[] = L"Home";
const wchar_t kVersionFormat[] = L"Version %s";
const wchar_t kFavorites[] = L"Favorites";
const wchar_t kRecents[] = L"Recent";
const wchar_t kEmptyFavoritesTitle[] = L"No favorites yet";
const wchar_t kEmptyFavoritesLine[] = L"Click the star of a computer under Recent to keep it here.";
const wchar_t kEmptyRecentTitle[] = L"No recent connections";
const wchar_t kEmptyRecentLine[] = L"The computers you connect to appear here.";
const wchar_t kMenuConnect[] = L"Connect";
const wchar_t kMenuAddFavorite[] = L"Add to favorites";
const wchar_t kMenuRemoveFavorite[] = L"Remove from favorites";
const wchar_t kMenuRemoveRecent[] = L"Remove from history";

// System icon font glyphs: the fallback of the Lucide icons (no SVG before
// Windows 10 1703).
const wchar_t kGlyphHost = 0xE7F4;        // TVMonitor
const wchar_t kGlyphOptions = 0xE9E9;     // Equalizer
const wchar_t kGlyphListen = 0xE701;      // Wifi
const wchar_t kGlyphSettings = 0xE713;    // Setting
const wchar_t kGlyphFavorite = 0xE735;    // FavoriteStarFill
const wchar_t kGlyphNotFavorite = 0xE734; // FavoriteStar
const wchar_t kGlyphHistory = 0xE81C;     // History
const wchar_t kGlyphHome = 0xE80F;        // Home
const wchar_t kGlyphInfo = 0xE946;        // Info

// Layout in DIPs.
// Brand panel on the left (hidden in a window narrower than
// kSidebarMinWindow, where the content needs the room): a decorative curve
// in its top right corner, the logo, the name, the Home entry, listening
// mode, and at the bottom Settings and the version under a divider.
const float kSidebarWidth = 248.0f;
const float kSidebarMinWindow = 560.0f;
const float kSidebarPadding = 24.0f;
const float kSidebarTop = 32.0f;
const float kLogoSize = 60.0f;
const float kAppNameSize = 22.0f;
const float kAppNameHeight = 30.0f;
const float kAppSubtitleHeight = 20.0f;
const float kSidebarItemInset = 12.0f;
const float kNavTop = 188.0f;
const float kNavHeight = 44.0f;
const float kNavRadius = 10.0f;
// Fill of the selected entry: white over the gradient.
const float kNavSelectedOpacity = 0.16f;
const float kListenGap = 16.0f;
const float kListenHeight = 68.0f;
const float kListenRadius = 12.0f;
const float kListenFillOpacity = 0.08f;
const float kListenBorderOpacity = 0.20f;
const float kSwitchWidth = 36.0f;
const float kSwitchHeight = 20.0f;
const float kSwitchKnob = 14.0f;
const float kSwitchOffOpacity = 0.30f;
const float kSidebarButtonHeight = 40.0f;
const float kSidebarBottom = 12.0f;
const float kVersionHeight = 36.0f;
const float kDividerGap = 12.0f;
const float kDividerOpacity = 0.18f;
const float kSidebarGlyph = 18.0f;
// Decorative curve: translucent white shapes in the top right corner.
const float kSwooshOpacity = 0.07f;
const float kSwooshLineOpacity = 0.22f;
/// Content column right of the panel.
const float kContentMaxWidth = 1000.0f;
const float kSideMargin = 48.0f;
// Header band: a light brand wash with the heading and the subtitle
// vertically centered, and the illustration at the right when it fits.
const float kHeaderHeight = 188.0f;
const float kHeaderHeightCompact = 148.0f;
const float kHeadingSize = 28.0f;
const float kHeadingHeight = 38.0f;
const float kSubtitleSize = 15.0f;
const float kSubtitleHeight = 22.0f;
const float kHeroWidth = 300.0f;
const float kHeroHeight = 148.0f;
const float kHeroGap = 32.0f;
// Address field (with a monitor icon inside) and the Connect button.
const float kFieldTopGap = 8.0f;
const float kFieldHeight = 48.0f;
const float kFieldRadius = 10.0f;
const float kFieldPadding = 16.0f;
const float kFieldIcon = 20.0f;
const float kFieldFontSize = 15.0f;
const float kConnectWidth = 140.0f;
const float kConnectIcon = 18.0f;
const float kRowGap = 16.0f;
// Connection options row.
const float kOptionsHeight = 48.0f;
const float kOptionsIcon = 18.0f;
const float kSectionGap = 28.0f;
// Favorites | Recent tabs: icon, label and a count badge each.
const float kTabsHeight = 40.0f;
const float kTabPadding = 14.0f;
const float kTabIcon = 16.0f;
const float kTabIconGap = 8.0f;
const float kTabGap = 6.0f;
const float kTabRadius = 10.0f;
const float kBadgeHeight = 20.0f;
const float kBadgePadding = 7.0f;
const float kBadgeGap = 8.0f;
const float kDividerInset = 16.0f;
// Card grid.
const float kCardMinWidth = 180.0f;
const float kCardHeight = 128.0f;
const float kCardGap = 16.0f;
const float kCardRadius = 10.0f;
const float kCardPadding = 16.0f;
const float kCardIcon = 40.0f;
const float kCardGlyph = 20.0f;
const float kCardHoverOpacity = 0.5f;
const float kStarBox = 28.0f;
const float kStarInset = 10.0f;
const float kStarGlyph = 16.0f;
const float kGridTopGap = 20.0f;
const float kBottomMargin = 24.0f;
const float kWheelStep = 48.0f;
// The grid keeps at least one card row; a shorter window clips it instead of
// moving the fixed part.
const float kListMinHeight = kCardHeight;
// Room right of the cards for the scrollbar thumb.
const float kScrollbarGutter = 12.0f;
const float kScrollbarWidth = 4.0f;
const float kScrollbarInset = 2.0f;
const float kScrollbarMinThumb = 24.0f;
// Empty state of a segment.
const float kEmptyCircle = 56.0f;
const float kEmptyGlyph = 24.0f;
const float kEmptyTop = 24.0f;

enum MenuCommand
{
  MENU_CONNECT = 1,
  MENU_FAVORITE,
  MENU_REMOVE_RECENT
};

COLORREF toColorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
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

StringStorage toStorage(const std::wstring &text)
{
#ifdef UNICODE
  return StringStorage(text.c_str());
#else
  int length = WideCharToMultiByte(CP_ACP, 0, text.c_str(), -1, 0, 0, 0, 0);
  std::vector<char> buffer(length > 0 ? length : 1, '\0');
  if (length > 0) {
    WideCharToMultiByte(CP_ACP, 0, text.c_str(), -1, &buffer[0], length, 0, 0);
  }
  return StringStorage(&buffer[0]);
#endif
}

// Options saved for host (by the history), over the options of new
// connections (Settings).
ConnectionConfig savedConfig(const std::wstring &host)
{
  ConnectionConfig config;
  DefaultConnectionConfig::load(&config);
  if (!host.empty()) {
    StringStorage key = toStorage(host);
    ConnectionConfigSM ccsm(RegistryPaths::VIEWER_PATH, key.getString());
    config.loadFromStorage(&ccsm);
  }
  return config;
}

D2D1_RECT_F inflate(const D2D1_RECT_F &rect, float amount)
{
  return D2D1::RectF(rect.left - amount, rect.top - amount,
                     rect.right + amount, rect.bottom + amount);
}

bool contains(const D2D1_RECT_F &rect, float x, float y)
{
  return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

fsv::shell::HomeListGeometry listSpan(const D2D1_RECT_F &list)
{
  fsv::shell::HomeListGeometry span = { list.top, list.bottom };
  return span;
}

}

HomePage::HomePage(HWND shell, HomeActions *actions)
: m_hwnd(0),
  m_shell(shell),
  m_edit(0),
  m_editBaseProc(0),
  m_editFont(0),
  m_fieldBrush(CreateSolidBrush(toColorRef(currentTheme().field))),
  m_actions(actions),
  m_segment(SEGMENT_FAVORITES),
  m_segmentChosen(false),
  m_favoriteCount(0),
  m_recentCount(0),
  m_optionsEdited(false),
  m_columns(1),
  m_cardWidth(0.0f),
  m_listContent(0.0f),
  m_scroll(0.0f),
  m_hover(ITEM_NONE),
  m_hoverStar(false),
  m_pressed(ITEM_NONE),
  m_pressedStar(false),
  m_focus(ITEM_ADDRESS),
  m_hostFocus(0),
  m_trackingMouse(false),
  m_connecting(false),
  m_alive(new bool(true))
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_header = m_hero = m_heading = m_subtitle = m_field = m_connect = m_options = m_listen = empty;
  m_segments = m_segmentFavorites = m_segmentRecent = m_list = empty;
  m_sidebar = m_logo = m_appName = m_appSubtitle = m_navHome = m_version = m_settings = empty;
  wchar_t version[64];
  swprintf_s(version, kVersionFormat, SettingsSections::productVersion().c_str());
  m_versionText = version;

  if (!registerClass()) {
    return;
  }
  CreateWindowExW(0, kWindowClassName, L"Home",
                  WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                  0, 0, 0, 0, shell, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return;
  }
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  createEdit();
  loadHosts();
  layout();
}

HomePage::~HomePage()
{
  *m_alive = false;
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
  if (m_editFont != 0) {
    DeleteObject(m_editFont);
  }
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
}

bool HomePage::registerClass()
{
  WNDCLASSEXW wc;
  if (GetClassInfoExW(GetModuleHandle(0), kWindowClassName, &wc)) {
    return true;
  }
  ZeroMemory(&wc, sizeof(wc));
  wc.cbSize = sizeof(wc);
  wc.style = CS_DBLCLKS;
  wc.lpfnWndProc = windowProc;
  wc.hInstance = GetModuleHandle(0);
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.lpszClassName = kWindowClassName;
  return RegisterClassExW(&wc) != 0;
}

void HomePage::createEdit()
{
  m_edit = CreateWindowExW(0, L"EDIT", L"",
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                           0, 0, 0, 0, m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_edit == 0) {
    return;
  }
  SetWindowLongPtr(m_edit, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  m_editBaseProc = reinterpret_cast<WNDPROC>(
    SetWindowLongPtr(m_edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(editProc)));
  // Shown while the field is empty, focused or not (Common Controls 6).
  SendMessage(m_edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(kPlaceholder));
  Theme::applyControlTheme(m_edit);
  updateEditFont();
}

void HomePage::updateEditFont()
{
  if (m_edit == 0) {
    return;
  }
  HFONT font = CreateFontW(-m_chrome.dipsToPixels(kFieldFontSize), 0, 0, 0, FW_NORMAL,
                           FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                           currentTheme().fontFamily);
  SendMessage(m_edit, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  SendMessage(m_edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
  if (m_editFont != 0) {
    DeleteObject(m_editFont);
  }
  m_editFont = font;
}

LRESULT CALLBACK HomePage::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  HomePage *page;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    page = static_cast<HomePage *>(create->lpCreateParams);
    page->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(page));
  } else {
    page = reinterpret_cast<HomePage *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (page == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    page->m_hwnd = 0;
    page->m_edit = 0;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return page->onMessage(message, wParam, lParam);
}

LRESULT CALLBACK HomePage::editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  HomePage *page = reinterpret_cast<HomePage *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  switch (message) {
  case WM_KEYDOWN:
    if (page->onKey(wParam, true)) {
      return 0;
    }
    break;
  case WM_CHAR:
    // Tab, Enter and Ctrl+N are handled on WM_KEYDOWN: no beep.
    if (wParam == L'\t' || wParam == L'\r' || wParam == L'\n' || wParam == 0x0E) {
      return 0;
    }
    break;
  }
  return CallWindowProc(page->m_editBaseProc, hwnd, message, wParam, lParam);
}

LRESULT HomePage::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == Theme::changedMessage()) {
    onThemeChanged();
    return 0;
  }
  switch (message) {
  case WM_SIZE:
    m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
    layout();
    return 0;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT:
    paint();
    return 0;
  case WM_CTLCOLOREDIT:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, toColorRef(currentTheme().text));
    SetBkColor(dc, toColorRef(currentTheme().field));
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_COMMAND:
    if (reinterpret_cast<HWND>(lParam) == m_edit && m_edit != 0) {
      switch (HIWORD(wParam)) {
      case EN_CHANGE:
        // The Connect button follows the field (enabled when not empty).
        invalidate();
        break;
      case EN_SETFOCUS:
        m_focus = ITEM_ADDRESS;
        invalidate();
        break;
      case EN_KILLFOCUS:
        invalidate();
        break;
      }
      return 0;
    }
    break;
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS;
  case WM_SETFOCUS:
    // The field takes the focus unless a drawn part has it.
    if (m_focus == ITEM_ADDRESS || !isFocusable(m_focus)) {
      m_focus = ITEM_ADDRESS;
      if (m_edit != 0) {
        SetFocus(m_edit);
      }
    }
    invalidate();
    return 0;
  case WM_KILLFOCUS:
    invalidate();
    return 0;
  case WM_KEYDOWN:
    if (onKey(wParam, false)) {
      return 0;
    }
    break;
  case WM_SETCURSOR:
    if (reinterpret_cast<HWND>(wParam) == m_hwnd && LOWORD(lParam) == HTCLIENT) {
      POINT point;
      GetCursorPos(&point);
      ScreenToClient(m_hwnd, &point);
      int item = hitTest(MAKELPARAM(point.x, point.y));
      LPCTSTR cursor = IDC_ARROW;
      if (item == ITEM_ADDRESS) {
        cursor = IDC_IBEAM;
      } else if (item != ITEM_NONE) {
        cursor = IDC_HAND;
      }
      SetCursor(LoadCursor(0, cursor));
      return TRUE;
    }
    break;
  case WM_MOUSEMOVE:
  {
    if (!m_trackingMouse) {
      TRACKMOUSEEVENT track;
      track.cbSize = sizeof(track);
      track.dwFlags = TME_LEAVE;
      track.hwndTrack = m_hwnd;
      track.dwHoverTime = 0;
      m_trackingMouse = !!TrackMouseEvent(&track);
    }
    bool onStar = false;
    int item = hitTest(lParam, &onStar);
    setHover(item, onStar);
    return 0;
  }
  case WM_MOUSELEAVE:
    m_trackingMouse = false;
    setHover(ITEM_NONE, false);
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
  {
    bool onStar = false;
    int item = hitTest(lParam, &onStar);
    if (item == ITEM_ADDRESS) {
      // The box around the field.
      if (m_edit != 0) {
        SetFocus(m_edit);
      }
      return 0;
    }
    if (message == WM_LBUTTONDBLCLK && item >= ITEM_FIRST_HOST && !onStar) {
      // A double click on a card connects.
      m_hostFocus = item - ITEM_FIRST_HOST;
      activate(item);
      return 0;
    }
    if (item != ITEM_NONE) {
      m_pressed = item;
      m_pressedStar = onStar;
      SetCapture(m_hwnd);
      invalidate();
    }
    return 0;
  }
  case WM_LBUTTONUP:
  {
    int pressed = m_pressed;
    bool pressedStar = m_pressedStar;
    if (pressed == ITEM_NONE) {
      return 0;
    }
    m_pressed = ITEM_NONE;
    m_pressedStar = false;
    ReleaseCapture();
    invalidate();
    bool onStar = false;
    if (hitTest(lParam, &onStar) != pressed || onStar != pressedStar) {
      return 0;
    }
    if (pressed >= ITEM_FIRST_HOST) {
      // A click selects the card (a double click connects); on the star it
      // adds or removes the favorite.
      if (pressedStar) {
        toggleFavorite(pressed - ITEM_FIRST_HOST);
      } else {
        setFocusItem(pressed);
      }
      return 0;
    }
    activate(pressed);
    return 0;
  }
  case WM_CAPTURECHANGED:
    if (m_pressed != ITEM_NONE) {
      m_pressed = ITEM_NONE;
      m_pressedStar = false;
      invalidate();
    }
    return 0;
  case WM_MOUSEWHEEL:
  {
    // Only the card grid scrolls, with the pointer over it (screen point).
    POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    ScreenToClient(m_hwnd, &point);
    if (!contains(m_list, m_chrome.pixelsToDips(point.x), m_chrome.pixelsToDips(point.y))) {
      return 0;
    }
    float notches = static_cast<short>(HIWORD(wParam)) / static_cast<float>(WHEEL_DELTA);
    scrollTo(m_scroll - notches * kWheelStep);
    return 0;
  }
  case WM_CONTEXTMENU:
  {
    if (reinterpret_cast<HWND>(wParam) != m_hwnd) {
      break;
    }
    if (lParam == -1) {
      // Menu key or Shift+F10.
      if (m_focus >= ITEM_FIRST_HOST) {
        showHostMenu(m_focus - ITEM_FIRST_HOST, 0);
      }
      return 0;
    }
    POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    POINT client = point;
    ScreenToClient(m_hwnd, &client);
    int item = hitTest(MAKELPARAM(client.x, client.y));
    if (item >= ITEM_FIRST_HOST) {
      m_hostFocus = item - ITEM_FIRST_HOST;
      showHostMenu(item - ITEM_FIRST_HOST, &point);
    }
    return 0;
  }
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

bool HomePage::onKey(WPARAM key, bool fromEdit)
{
  bool shift = GetKeyState(VK_SHIFT) < 0;
  bool control = GetKeyState(VK_CONTROL) < 0;
  bool alt = GetKeyState(VK_MENU) < 0;
  bool onHost = !fromEdit && m_focus >= ITEM_FIRST_HOST;
  bool onSegment = !fromEdit &&
                   (m_focus == ITEM_SEGMENT_FAVORITES || m_focus == ITEM_SEGMENT_RECENT);
  switch (key) {
  case VK_TAB:
    if (control || alt) {
      return false;
    }
    moveFocus(!shift);
    return true;
  case VK_RETURN:
    activate(fromEdit ? static_cast<int>(ITEM_ADDRESS) : m_focus);
    return true;
  case VK_SPACE:
    if (fromEdit) {
      return false;
    }
    activate(m_focus);
    return true;
  case VK_LEFT:
  case VK_RIGHT:
    if (onSegment) {
      selectSegment(key == VK_LEFT ? SEGMENT_FAVORITES : SEGMENT_RECENT, true);
      return true;
    }
    if (onHost) {
      moveInGrid(key == VK_LEFT ? -1 : 1, 0);
      return true;
    }
    return false;
  case VK_DOWN:
    if (fromEdit || onSegment) {
      // From the field or the segments into the grid.
      if (m_hosts.empty()) {
        return onSegment;
      }
      setFocusItem(ITEM_FIRST_HOST + static_cast<int>(m_hostFocus));
      return true;
    }
    if (onHost) {
      moveInGrid(0, 1);
      return true;
    }
    return false;
  case VK_UP:
    if (onSegment) {
      setFocusItem(ITEM_ADDRESS);
      return true;
    }
    if (onHost) {
      moveInGrid(0, -1);
      return true;
    }
    return false;
  case VK_HOME:
  case VK_END:
    if (onSegment) {
      selectSegment(key == VK_HOME ? SEGMENT_FAVORITES : SEGMENT_RECENT, true);
      return true;
    }
    if (!onHost) {
      return false;
    }
    setFocusItem(key == VK_HOME ? static_cast<int>(ITEM_FIRST_HOST)
                                : ITEM_FIRST_HOST + static_cast<int>(m_hosts.size()) - 1);
    return true;
  case VK_PRIOR:
  case VK_NEXT:
    // A page of the grid.
    if (fromEdit) {
      return false;
    }
    scrollTo(m_scroll + (key == VK_NEXT ? 1.0f : -1.0f) * (m_list.bottom - m_list.top));
    return true;
  case 'N':
    if (control && !shift && !alt) {
      m_actions->openHome();
      return true;
    }
    return false;
  }
  return false;
}

void HomePage::loadHosts()
{
  ConnectionHistory *history = ViewerConfig::getInstance()->getConnectionHistory();
  history->load();
  m_favorites.load();
  m_favoriteCount = m_favorites.getCount();
  m_recentCount = history->getHostCount();
  if (!m_segmentChosen) {
    // The favorites when there are some, the recent hosts otherwise; kept
    // once a list was shown with hosts or the user picked a segment.
    m_segment = m_favoriteCount > 0 ? SEGMENT_FAVORITES : SEGMENT_RECENT;
    m_segmentChosen = m_favoriteCount > 0 || m_recentCount > 0;
  }

  std::vector<StringStorage> hosts;
  if (m_segment == SEGMENT_FAVORITES) {
    for (size_t i = 0; i < m_favoriteCount; i++) {
      hosts.push_back(StringStorage(m_favorites.getHost(i)));
    }
  } else {
    for (size_t i = 0; i < m_recentCount; i++) {
      hosts.push_back(StringStorage(history->getHost(i)));
    }
  }

  m_hosts.clear();
  for (size_t i = 0; i < hosts.size(); i++) {
    HostRow row;
    row.host = toWide(hosts[i].getString());
    row.favorite = m_segment == SEGMENT_FAVORITES || m_favorites.contains(hosts[i].getString());
    row.inHistory = m_segment == SEGMENT_RECENT;
    for (size_t j = 0; j < history->getHostCount() && !row.inHistory; j++) {
      row.inHistory = ConnectionFavorites::isSameHost(history->getHost(j), hosts[i].getString());
    }
    ConnectionData data;
    data.setHost(&hosts[i]);
    StringStorage reduced;
    data.getReducedHost(&reduced);
    row.name = toWide(reduced.getString());
    if (row.name.empty()) {
      row.name = row.host;
    }
    row.address = row.name + L":" + std::to_wstring(data.getPort());
    m_hosts.push_back(row);
  }
  if (m_hostFocus >= m_hosts.size()) {
    m_hostFocus = m_hosts.empty() ? 0 : m_hosts.size() - 1;
  }
  if (m_focus >= ITEM_FIRST_HOST) {
    if (m_hosts.empty()) {
      m_focus = m_segment == SEGMENT_FAVORITES ? ITEM_SEGMENT_FAVORITES : ITEM_SEGMENT_RECENT;
    } else {
      m_focus = ITEM_FIRST_HOST + static_cast<int>(m_hostFocus);
    }
  }
  m_hover = ITEM_NONE;
  m_hoverStar = false;
  m_pressed = ITEM_NONE;
  m_pressedStar = false;
}

void HomePage::refresh()
{
  if (m_hwnd == 0) {
    return;
  }
  loadHosts();
  layout();
}

void HomePage::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  updateEditFont();
  layout();
}

void HomePage::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  float clientHeight = m_chrome.pixelsToDips(client.bottom - client.top);

  layoutSidebar(width, clientHeight);
  float contentLeft = m_sidebar.right;
  float contentWidth = width - contentLeft;
  // A narrow content area gives up part of its side margins first.
  float margin = contentWidth >= 2.0f * (kSideMargin + kCardMinWidth) ? kSideMargin
                                                                     : theme.spacingLarge;
  float column = (std::min)(kContentMaxWidth, contentWidth - 2.0f * margin);
  column = (std::max)(column, 120.0f);
  float left = contentLeft + std::floor((contentWidth - column) / 2.0f);
  float right = left + column;

  // Header band: the illustration only when it fits beside the heading.
  float headingWidth = m_chrome.measureText(kHeading, kHeadingSize, DWRITE_FONT_WEIGHT_BOLD);
  bool hero = column >= headingWidth + kHeroGap + kHeroWidth;
  float headerHeight = hero ? kHeaderHeight : kHeaderHeightCompact;
  m_header = D2D1::RectF(contentLeft, 0.0f, width, headerHeight);
  m_hero = hero ? D2D1::RectF(right - kHeroWidth, (headerHeight - kHeroHeight) / 2.0f + 6.0f,
                              right, (headerHeight + kHeroHeight) / 2.0f + 6.0f)
                : D2D1::RectF();
  float textTop = std::floor((headerHeight - kHeadingHeight - theme.spacingSmall -
                              kSubtitleHeight) / 2.0f);
  float textRight = hero ? m_hero.left - kHeroGap : right;
  m_heading = D2D1::RectF(left, textTop, textRight, textTop + kHeadingHeight);
  m_subtitle = D2D1::RectF(left, m_heading.bottom + theme.spacingSmall, textRight,
                           m_heading.bottom + theme.spacingSmall + kSubtitleHeight);
  float y = headerHeight + kFieldTopGap;

  m_connect = D2D1::RectF(right - kConnectWidth, y, right, y + kFieldHeight);
  m_field = D2D1::RectF(left, y, m_connect.left - theme.spacing - theme.spacingSmall,
                        y + kFieldHeight);
  y += kFieldHeight + kRowGap;

  // Connection options: a full-width row (the inline options come later in
  // this row; today it opens the options dialog).
  m_options = D2D1::RectF(left, y, right, y + kOptionsHeight);
  y += kOptionsHeight + kSectionGap;

  // Favorites | Recent: each tab as wide as its icon, label and count badge.
  float x = left;
  const wchar_t *labels[2] = { kFavorites, kRecents };
  size_t counts[2] = { m_favoriteCount, m_recentCount };
  D2D1_RECT_F *segments[2] = { &m_segmentFavorites, &m_segmentRecent };
  for (int i = 0; i < 2; i++) {
    std::wstring count = std::to_wstring(counts[i]);
    float badge = (std::max)(kBadgeHeight, m_chrome.measureText(count.c_str(), theme.fontSizeSmall,
                                                                DWRITE_FONT_WEIGHT_SEMI_BOLD) +
                                             2.0f * kBadgePadding);
    float tabWidth = kTabPadding + kTabIcon + kTabIconGap +
                     m_chrome.measureText(labels[i], theme.fontSizeBody,
                                          DWRITE_FONT_WEIGHT_SEMI_BOLD) +
                     kBadgeGap + badge + kTabPadding;
    *segments[i] = D2D1::RectF(x, y, std::ceil(x + tabWidth), y + kTabsHeight);
    x = segments[i]->right + kTabGap;
  }
  m_segments = D2D1::RectF(left, y, right, y + kTabsHeight);
  y += kTabsHeight + kGridTopGap;
  // The cards scroll inside the grid viewport below the fixed part; their
  // layout is in grid coordinates. The viewport ends at the bottom of the
  // client area at the latest: a short window clips the minimum height, and
  // the scroll range, the thumb and Page Up/Down must use what is seen.
  float viewport = fsv::shell::visibleListHeight(clientHeight, y, kBottomMargin, kListMinHeight);
  m_list = D2D1::RectF(left, y, (std::min)(right + kScrollbarGutter, width), y + viewport);
  m_columns = fsv::shell::gridColumns(column, kCardMinWidth, kCardGap);
  m_cardWidth = std::floor(fsv::shell::gridCardWidth(column, m_columns, kCardGap));
  m_listContent = fsv::shell::gridContentHeight(static_cast<int>(m_hosts.size()), m_columns,
                                                kCardHeight, kCardGap);

  placeEdit();
  // Keeps the scroll offset inside the new content.
  m_scroll = fsv::shell::clampScroll(m_scroll, m_listContent, viewport);
  invalidate();
}

void HomePage::layoutSidebar(float width, float height)
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_sidebar = m_logo = m_appName = m_appSubtitle = m_navHome = m_listen = m_version =
    m_settings = empty;
  if (width < kSidebarMinWindow) {
    return;
  }
  m_sidebar = D2D1::RectF(0.0f, 0.0f, kSidebarWidth, height);
  float left = kSidebarPadding;
  float right = kSidebarWidth - kSidebarPadding;
  float y = kSidebarTop;
  m_logo = D2D1::RectF(left, y, left + kLogoSize, y + kLogoSize);
  y += kLogoSize + 14.0f;
  m_appName = D2D1::RectF(left, y, right, y + kAppNameHeight);
  y += kAppNameHeight;
  m_appSubtitle = D2D1::RectF(left, y, right, y + kAppSubtitleHeight);
  m_navHome = D2D1::RectF(kSidebarItemInset, kNavTop, kSidebarWidth - kSidebarItemInset,
                          kNavTop + kNavHeight);
  y = m_navHome.bottom + kListenGap;
  m_listen = D2D1::RectF(kSidebarItemInset, y, kSidebarWidth - kSidebarItemInset,
                         y + kListenHeight);

  // The version at the bottom, Settings above it; in a short window they
  // stop below the listening block (and are clipped by the window edge).
  float bottom = (std::max)(height - kSidebarBottom, m_listen.bottom + kSectionGap +
                                                         kDividerGap + kSidebarButtonHeight +
                                                         kVersionHeight);
  m_version = D2D1::RectF(kSidebarItemInset, bottom - kVersionHeight,
                          kSidebarWidth - kSidebarItemInset, bottom);
  m_settings = D2D1::RectF(kSidebarItemInset, m_version.top - kSidebarButtonHeight,
                           kSidebarWidth - kSidebarItemInset, m_version.top);
}

void HomePage::placeEdit()
{
  if (m_edit == 0) {
    return;
  }
  // One line of text, vertically centered in the drawn box.
  int lineHeight = m_chrome.dipsToPixels(kFieldFontSize);
  HDC dc = GetDC(m_edit);
  if (dc != 0) {
    HGDIOBJ old = SelectObject(dc, m_editFont);
    TEXTMETRIC metrics;
    if (GetTextMetrics(dc, &metrics)) {
      lineHeight = metrics.tmHeight;
    }
    SelectObject(dc, old);
    ReleaseDC(m_edit, dc);
  }
  // Right of the monitor icon drawn inside the box.
  int left = m_chrome.dipsToPixels(m_field.left + kFieldPadding + kFieldIcon + 12.0f);
  int right = m_chrome.dipsToPixels(m_field.right - kFieldPadding);
  int top = m_chrome.dipsToPixels(m_field.top);
  int bottom = m_chrome.dipsToPixels(m_field.bottom);
  int editHeight = lineHeight + 2;
  int editTop = top + (bottom - top - editHeight) / 2;
  SetWindowPos(m_edit, 0, left, editTop, (std::max)(right - left, 0), editHeight,
               SWP_NOZORDER | SWP_NOACTIVATE);
}

void HomePage::scrollTo(float offset)
{
  offset = fsv::shell::clampScroll(offset, m_listContent, m_list.bottom - m_list.top);
  if (offset == m_scroll) {
    return;
  }
  m_scroll = offset;
  invalidate();
}

D2D1_RECT_F HomePage::itemRect(int item) const
{
  switch (item) {
  case ITEM_ADDRESS:
    return m_field;
  case ITEM_CONNECT:
    return m_connect;
  case ITEM_OPTIONS:
    return m_options;
  case ITEM_SEGMENT_FAVORITES:
    return m_segmentFavorites;
  case ITEM_SEGMENT_RECENT:
    return m_segmentRecent;
  case ITEM_LISTEN:
    return m_listen;
  case ITEM_SETTINGS:
    return m_settings;
  default:
    if (item >= ITEM_FIRST_HOST && static_cast<size_t>(item - ITEM_FIRST_HOST) < m_hosts.size()) {
      return hostRect(item - ITEM_FIRST_HOST);
    }
    return D2D1::RectF();
  }
}

D2D1_RECT_F HomePage::cardGridRect(size_t index) const
{
  fsv::shell::GridRect rect = fsv::shell::gridCardRect(static_cast<int>(index), m_columns,
                                                       m_cardWidth, kCardHeight, kCardGap);
  return D2D1::RectF(rect.left, rect.top, rect.right, rect.bottom);
}

D2D1_RECT_F HomePage::hostRect(size_t index) const
{
  D2D1_RECT_F rect = cardGridRect(index);
  float dy = m_list.top - m_scroll;
  return D2D1::RectF(m_list.left + rect.left, rect.top + dy, m_list.left + rect.right,
                     rect.bottom + dy);
}

D2D1_RECT_F HomePage::starRect(size_t index) const
{
  D2D1_RECT_F card = hostRect(index);
  return D2D1::RectF(card.right - kStarInset - kStarBox, card.top + kStarInset,
                     card.right - kStarInset, card.top + kStarInset + kStarBox);
}

bool HomePage::isFocusable(int item) const
{
  switch (item) {
  case ITEM_ADDRESS:
  case ITEM_OPTIONS:
  case ITEM_SEGMENT_FAVORITES:
  case ITEM_SEGMENT_RECENT:
    return true;
  case ITEM_LISTEN:
  case ITEM_SETTINGS:
    // Only with the brand panel shown.
    return m_sidebar.right > 0.0f;
  case ITEM_CONNECT:
    return !fieldText().empty();
  default:
    return item >= ITEM_FIRST_HOST && static_cast<size_t>(item - ITEM_FIRST_HOST) < m_hosts.size();
  }
}

int HomePage::hitTest(LPARAM lParam, bool *onStar) const
{
  float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
  float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
  if (onStar != 0) {
    *onStar = false;
  }
  const int fixed[] = { ITEM_ADDRESS, ITEM_OPTIONS, ITEM_SEGMENT_FAVORITES, ITEM_SEGMENT_RECENT,
                        ITEM_LISTEN, ITEM_SETTINGS };
  for (size_t i = 0; i < sizeof(fixed) / sizeof(fixed[0]); i++) {
    if (contains(itemRect(fixed[i]), x, y)) {
      return fixed[i];
    }
  }
  if (contains(m_connect, x, y)) {
    return fieldText().empty() ? static_cast<int>(ITEM_NONE) : static_cast<int>(ITEM_CONNECT);
  }
  // The cards only inside the grid viewport, in grid coordinates.
  float gridY;
  if (x < m_list.left || x >= m_list.right ||
      !fsv::shell::listPoint(listSpan(m_list), m_scroll, y, &gridY)) {
    return ITEM_NONE;
  }
  int index = fsv::shell::gridCardAt(x - m_list.left, gridY, static_cast<int>(m_hosts.size()),
                                     m_columns, m_cardWidth, kCardHeight, kCardGap);
  if (index < 0) {
    return ITEM_NONE;
  }
  if (onStar != 0) {
    *onStar = contains(starRect(index), x, y);
  }
  return ITEM_FIRST_HOST + index;
}

void HomePage::setHover(int item, bool onStar)
{
  if (item != m_hover || onStar != m_hoverStar) {
    m_hover = item;
    m_hoverStar = onStar;
    invalidate();
  }
}

void HomePage::setFocusItem(int item)
{
  if (!isFocusable(item)) {
    return;
  }
  m_focus = item;
  if (item >= ITEM_FIRST_HOST) {
    m_hostFocus = item - ITEM_FIRST_HOST;
  }
  ensureVisible(item);
  if (item == ITEM_ADDRESS) {
    if (m_edit != 0) {
      SetFocus(m_edit);
    }
  } else if (GetFocus() != m_hwnd) {
    SetFocus(m_hwnd);
  }
  invalidate();
}

void HomePage::moveFocus(bool forward)
{
  // Tab stops: the field, the buttons, the segmented control (one stop, the
  // selected segment), the card grid (one stop), then the brand panel
  // (listening mode and Settings).
  int segmentStop = m_segment == SEGMENT_FAVORITES ? ITEM_SEGMENT_FAVORITES : ITEM_SEGMENT_RECENT;
  std::vector<int> stops;
  stops.push_back(ITEM_ADDRESS);
  if (isFocusable(ITEM_CONNECT)) {
    stops.push_back(ITEM_CONNECT);
  }
  stops.push_back(ITEM_OPTIONS);
  stops.push_back(segmentStop);
  if (!m_hosts.empty()) {
    stops.push_back(ITEM_FIRST_HOST + static_cast<int>(m_hostFocus));
  }
  if (isFocusable(ITEM_LISTEN)) {
    stops.push_back(ITEM_LISTEN);
    stops.push_back(ITEM_SETTINGS);
  }
  bool onEdit = GetFocus() == m_edit;
  int current = onEdit ? static_cast<int>(ITEM_ADDRESS) : m_focus;
  if (current >= ITEM_FIRST_HOST) {
    current = ITEM_FIRST_HOST + static_cast<int>(m_hostFocus);
  } else if (current == ITEM_SEGMENT_FAVORITES || current == ITEM_SEGMENT_RECENT) {
    current = segmentStop;
  }
  std::vector<int>::iterator found = std::find(stops.begin(), stops.end(), current);
  size_t index = found == stops.end() ? 0 : found - stops.begin();
  size_t count = stops.size();
  index = forward ? (index + 1) % count : (index + count - 1) % count;
  setFocusItem(stops[index]);
}

void HomePage::moveInGrid(int dx, int dy)
{
  int index = m_focus >= ITEM_FIRST_HOST ? m_focus - ITEM_FIRST_HOST : 0;
  int target = fsv::shell::gridMove(index, static_cast<int>(m_hosts.size()), m_columns, dx, dy);
  if (target < 0) {
    // Up from the first row: back to the segmented control.
    setFocusItem(m_segment == SEGMENT_FAVORITES ? ITEM_SEGMENT_FAVORITES : ITEM_SEGMENT_RECENT);
    return;
  }
  setFocusItem(ITEM_FIRST_HOST + target);
}

void HomePage::selectSegment(Segment segment, bool focus)
{
  int item = segment == SEGMENT_FAVORITES ? ITEM_SEGMENT_FAVORITES : ITEM_SEGMENT_RECENT;
  m_segmentChosen = true;
  if (segment != m_segment) {
    m_segment = segment;
    m_hostFocus = 0;
    m_scroll = 0.0f;
    if (m_focus >= ITEM_FIRST_HOST) {
      m_focus = item;
    }
    loadHosts();
    layout();
  }
  if (focus) {
    setFocusItem(item);
  }
}

void HomePage::ensureVisible(int item)
{
  // Only the cards scroll; they are shown inside the grid viewport.
  if (item < ITEM_FIRST_HOST || static_cast<size_t>(item - ITEM_FIRST_HOST) >= m_hosts.size()) {
    return;
  }
  D2D1_RECT_F rect = cardGridRect(item - ITEM_FIRST_HOST);
  // The first row shows from the top of the grid; the others keep a margin
  // around them.
  float margin = rect.top <= 0.0f ? 0.0f : currentTheme().spacing;
  float viewport = m_list.bottom - m_list.top;
  scrollTo(fsv::shell::scrollToShow(m_scroll, rect.top, rect.bottom, viewport, margin));
}

void HomePage::activate(int item)
{
  switch (item) {
  case ITEM_ADDRESS:
  case ITEM_CONNECT:
    connectFromField();
    break;
  case ITEM_OPTIONS:
    showOptions();
    break;
  case ITEM_SEGMENT_FAVORITES:
    selectSegment(SEGMENT_FAVORITES, true);
    break;
  case ITEM_SEGMENT_RECENT:
    selectSegment(SEGMENT_RECENT, true);
    break;
  case ITEM_LISTEN:
    // The application refreshes every Home page (refresh()).
    m_actions->toggleListening();
    break;
  case ITEM_SETTINGS:
    // Same as the settings button of the title bar.
    PostMessage(m_shell, WM_COMMAND, IDS_TB_CONFIGURATION, 0);
    break;
  default:
    if (item >= ITEM_FIRST_HOST && static_cast<size_t>(item - ITEM_FIRST_HOST) < m_hosts.size()) {
      std::wstring host = m_hosts[item - ITEM_FIRST_HOST].host;
      connect(host, savedConfig(host));
    }
    break;
  }
}

std::wstring HomePage::fieldText() const
{
  if (m_edit == 0) {
    return std::wstring();
  }
  int length = GetWindowTextLengthW(m_edit);
  if (length <= 0) {
    return std::wstring();
  }
  std::wstring text(length + 1, L'\0');
  length = GetWindowTextW(m_edit, &text[0], length + 1);
  text.resize(length > 0 ? length : 0);
  return text;
}

void HomePage::connectFromField()
{
  // "host:N" is a display below 100 and a port from 100 on (HostAddress.h).
  std::wstring host = fsv::shell::homeFieldHost(fieldText());
  if (host.empty()) {
    if (m_edit != 0) {
      SetFocus(m_edit);
    }
    return;
  }
  // The options chosen for this connection, or the ones saved for the host.
  connect(host, m_optionsEdited ? m_connectionConfig : savedConfig(host));
}

void HomePage::connect(const std::wstring &host, const ConnectionConfig &config)
{
  // A double click or a repeated Enter must not start a second session in
  // the shell: the session replaces this page a moment later.
  if (m_connecting) {
    return;
  }
  m_connecting = true;
  StringStorage hostName = toStorage(host);
  m_actions->connectFromHome(m_shell, &hostName, &config);
}

void HomePage::showOptions()
{
  // Like the Options button of the former login dialog: the options of the
  // next connection, starting from the ones saved for the host in the field.
  if (!m_optionsEdited) {
    m_connectionConfig = savedConfig(fsv::shell::homeFieldHost(fieldText()));
  }
  std::shared_ptr<bool> alive = m_alive;
  ConnectionConfig config(m_connectionConfig);
  OptionsDialog dialog;
  dialog.setConnectionConfig(&config);
  Control owner(m_shell);
  dialog.setParent(&owner);
  if (dialog.showModal() == 1 && *alive) {
    m_connectionConfig = config;
    m_optionsEdited = true;
  }
}

void HomePage::toggleFavorite(size_t index)
{
  if (index >= m_hosts.size()) {
    return;
  }
  bool favorite = m_hosts[index].favorite;
  StringStorage hostName = toStorage(m_hosts[index].host);
  m_favorites.load();
  if (favorite ? m_favorites.remove(hostName.getString()) : m_favorites.add(hostName.getString())) {
    m_favorites.save();
  } else if (!favorite) {
    // The favorites are full.
    MessageBeep(MB_ICONWARNING);
  }
  refresh();
}

void HomePage::showHostMenu(size_t index, const POINT *screenPoint)
{
  if (index >= m_hosts.size()) {
    return;
  }
  const HostRow &row = m_hosts[index];
  std::wstring host = row.host;
  bool favorite = row.favorite;
  POINT point;
  if (screenPoint != 0) {
    point = *screenPoint;
  } else {
    // Keyboard: below the icon of the card, which is scrolled into view
    // first; the point stays inside the grid viewport, never over the fixed
    // part above it.
    ensureVisible(ITEM_FIRST_HOST + static_cast<int>(index));
    D2D1_RECT_F rect = hostRect(index);
    float bottom = rect.top + kCardPadding + kCardIcon;
    bottom = (std::max)(m_list.top, (std::min)(bottom, m_list.bottom));
    point.x = m_chrome.dipsToPixels(rect.left + kCardPadding);
    point.y = m_chrome.dipsToPixels(bottom);
    ClientToScreen(m_hwnd, &point);
  }

  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  AppendMenuW(menu, MF_STRING, MENU_CONNECT, kMenuConnect);
  SetMenuDefaultItem(menu, MENU_CONNECT, FALSE);
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  AppendMenuW(menu, MF_STRING, MENU_FAVORITE, favorite ? kMenuRemoveFavorite : kMenuAddFavorite);
  if (row.inHistory) {
    AppendMenuW(menu, MF_STRING, MENU_REMOVE_RECENT, kMenuRemoveRecent);
  }
  setFocusItem(ITEM_FIRST_HOST + static_cast<int>(index));

  std::shared_ptr<bool> alive = m_alive;
  int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                               point.x, point.y, 0, m_hwnd, 0);
  DestroyMenu(menu);
  if (!*alive) {
    return;
  }

  switch (command) {
  case MENU_CONNECT:
    connect(host, savedConfig(host));
    return;
  case MENU_FAVORITE:
    toggleFavorite(index);
    return;
  case MENU_REMOVE_RECENT:
  {
    StringStorage hostName = toStorage(host);
    ConnectionHistory *history = ViewerConfig::getInstance()->getConnectionHistory();
    m_favorites.load();
    // A favorite keeps its saved options; other hosts lose them with the entry.
    history->removeEntry(hostName.getString(), !m_favorites.contains(hostName.getString()));
    refresh();
    return;
  }
  }
}

void HomePage::onThemeChanged()
{
  // The brush of the field is a GDI object of the old palette.
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  Theme::applyControlTheme(m_edit);
  invalidate();
}

void HomePage::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void HomePage::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    // No Direct2D: the background only; the field still works.
    HBRUSH brush = CreateSolidBrush(toColorRef(theme.background));
    FillRect(dc, &ps.rcPaint, brush);
    DeleteObject(brush);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(theme.background);
  paintHeader();
  paintField();
  paintConnect();
  paintOptionsRow();
  paintSegments();

  // The cards: scrolled and clipped to the grid viewport.
  m_chrome.pushClip(m_list);
  if (m_hosts.empty()) {
    paintEmptyState();
  }
  for (size_t i = 0; i < m_hosts.size(); i++) {
    D2D1_RECT_F rect = hostRect(i);
    if (rect.bottom > m_list.top && rect.top < m_list.bottom) {
      paintHost(i);
    }
  }
  m_chrome.popClip();

  // A thin thumb inside the right edge of the grid when it overflows.
  float thumbTop = 0.0f;
  float thumbHeight = 0.0f;
  if (fsv::shell::scrollThumb(m_scroll, m_listContent, m_list.bottom - m_list.top,
                              kScrollbarMinThumb, &thumbTop, &thumbHeight)) {
    float thumbRight = m_list.right - kScrollbarInset;
    D2D1_RECT_F thumb = D2D1::RectF(thumbRight - kScrollbarWidth, m_list.top + thumbTop,
                                    thumbRight, m_list.top + thumbTop + thumbHeight);
    m_chrome.fillRoundRect(thumb, kScrollbarWidth / 2.0f, theme.border);
  }

  paintSidebar();
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}

void HomePage::paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box, ThemeColor color,
                         float glyphSize, bool filled)
{
  if (!m_chrome.drawSvgIcon(resourceId, box, color, filled)) {
    m_chrome.drawIconGlyph(glyph, box, color, glyphSize);
  }
}

void HomePage::paintSidebar()
{
  if (m_sidebar.right <= 0.0f) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  bool focused = GetFocus() == m_hwnd;
  m_chrome.fillGradientRect(m_sidebar, theme.brandGradientTop, theme.brandGradientBottom);

  // Decorative curve in the top right corner: a translucent crescent with a
  // brighter line along its inner edge, clipped to the panel.
  m_chrome.pushClip(m_sidebar);
  float w = m_sidebar.right;
  m_chrome.fillEllipse(D2D1::Point2F(w + 6.0f, 18.0f), 112.0f, 96.0f, theme.brandText,
                       kSwooshOpacity);
  D2D1_BEZIER_SEGMENT crescent[2] = {
    { D2D1::Point2F(w * 0.52f, 70.0f), D2D1::Point2F(w * 0.78f, 150.0f), D2D1::Point2F(w, 178.0f) },
    { D2D1::Point2F(w * 0.86f, 120.0f), D2D1::Point2F(w * 0.70f, 40.0f), D2D1::Point2F(w * 0.56f, 0.0f) },
  };
  m_chrome.fillPath(D2D1::Point2F(w * 0.30f, 0.0f), crescent, 2, theme.brandText, kSwooshOpacity);
  D2D1_BEZIER_SEGMENT line[1] = {
    { D2D1::Point2F(w * 0.56f, 64.0f), D2D1::Point2F(w * 0.80f, 140.0f), D2D1::Point2F(w + 2.0f, 166.0f) },
  };
  m_chrome.strokePath(D2D1::Point2F(w * 0.34f, 0.0f), line, 1, theme.brandText, 1.5f,
                      kSwooshLineOpacity);
  m_chrome.popClip();

  if (!m_chrome.drawIconResource(IDI_APPICON, m_logo)) {
    m_chrome.fillRoundRect(m_logo, kFieldRadius, theme.brandText, kListenFillOpacity);
  }
  m_chrome.drawText(kAppName, m_appName, theme.brandText, kAppNameSize, DWRITE_FONT_WEIGHT_BOLD);
  m_chrome.drawText(kAppSubtitle, m_appSubtitle, theme.brandMutedText, theme.fontSizeBody);

  // Home: the page shown, as the selected entry (a lighter pill).
  m_chrome.fillRoundRect(m_navHome, kNavRadius, theme.brandHover, kNavSelectedOpacity);
  float navY = (m_navHome.top + m_navHome.bottom) / 2.0f;
  float navLeft = m_navHome.left + kSidebarPadding - kSidebarItemInset;
  paintIcon(IDR_LUCIDE_HOUSE, kGlyphHome,
            D2D1::RectF(navLeft, navY - kSidebarGlyph / 2.0f, navLeft + kSidebarGlyph,
                        navY + kSidebarGlyph / 2.0f),
            theme.brandText, kSidebarGlyph - 2.0f);
  m_chrome.drawText(kNavHome, D2D1::RectF(navLeft + kSidebarGlyph + 12.0f, m_navHome.top,
                                          m_navHome.right, m_navHome.bottom),
                    theme.brandText, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);

  // Listening mode: a card with a switch, translucent white over the
  // gradient with a faint border (stronger when hovered or pressed).
  bool listening = m_actions->isListening();
  float fill = kListenFillOpacity;
  if (m_pressed == ITEM_LISTEN) {
    fill += theme.brandPressedOpacity;
  } else if (m_hover == ITEM_LISTEN) {
    fill += theme.brandHoverOpacity;
  }
  m_chrome.fillRoundRect(m_listen, kListenRadius, theme.brandHover, fill);
  m_chrome.drawRoundRect(m_listen, kListenRadius, theme.brandText, 1.0f, kListenBorderOpacity);
  float centerY = (m_listen.top + m_listen.bottom) / 2.0f;
  float iconLeft = m_listen.left + 14.0f;
  paintIcon(IDR_LUCIDE_RADIO, kGlyphListen,
            D2D1::RectF(iconLeft, centerY - kSidebarGlyph / 2.0f, iconLeft + kSidebarGlyph,
                        centerY + kSidebarGlyph / 2.0f),
            theme.brandText, kSidebarGlyph - 2.0f);
  D2D1_RECT_F knobTrack = D2D1::RectF(m_listen.right - 14.0f - kSwitchWidth,
                                      centerY - kSwitchHeight / 2.0f, m_listen.right - 14.0f,
                                      centerY + kSwitchHeight / 2.0f);
  float textLeft = iconLeft + kSidebarGlyph + 12.0f;
  float textRight = knobTrack.left - theme.spacing;
  m_chrome.drawText(kListen, D2D1::RectF(textLeft, centerY - 20.0f, textRight, centerY),
                    theme.brandText, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  wchar_t status[64];
  if (listening) {
    swprintf_s(status, kListenOnFormat, ViewerConfig::getInstance()->getListenPort());
  } else {
    wcscpy_s(status, kListenOff);
  }
  m_chrome.drawText(status, D2D1::RectF(textLeft, centerY, textRight, centerY + 18.0f),
                    theme.brandMutedText, theme.fontSizeSmall);
  // The switch: a white track with a brand knob when on, a faint track with
  // a white knob when off.
  float knobInset = (kSwitchHeight - kSwitchKnob) / 2.0f;
  float knobLeft = listening ? knobTrack.right - knobInset - kSwitchKnob : knobTrack.left + knobInset;
  D2D1_RECT_F knob = D2D1::RectF(knobLeft, centerY - kSwitchKnob / 2.0f, knobLeft + kSwitchKnob,
                                 centerY + kSwitchKnob / 2.0f);
  if (listening) {
    m_chrome.fillRoundRect(knobTrack, kSwitchHeight / 2.0f, theme.brandText);
    m_chrome.fillRoundRect(knob, kSwitchKnob / 2.0f, theme.brandGradientTop);
  } else {
    m_chrome.fillRoundRect(knobTrack, kSwitchHeight / 2.0f, theme.brandText, kSwitchOffOpacity);
    m_chrome.fillRoundRect(knob, kSwitchKnob / 2.0f, theme.brandText);
  }
  if (m_focus == ITEM_LISTEN && focused) {
    m_chrome.drawRoundRect(m_listen, kListenRadius, theme.brandText, 2.0f);
  }

  // A divider, Settings and the version at the bottom.
  float dividerY = m_settings.top - kDividerGap + 0.5f;
  m_chrome.drawLine(D2D1::Point2F(m_settings.left, dividerY),
                    D2D1::Point2F(m_settings.right, dividerY), theme.brandText, 1.0f,
                    kDividerOpacity);
  if (m_pressed == ITEM_SETTINGS) {
    m_chrome.fillRoundRect(m_settings, kNavRadius, theme.brandHover, theme.brandPressedOpacity);
  } else if (m_hover == ITEM_SETTINGS) {
    m_chrome.fillRoundRect(m_settings, kNavRadius, theme.brandHover, theme.brandHoverOpacity);
  }
  float settingsY = (m_settings.top + m_settings.bottom) / 2.0f;
  float settingsLeft = m_settings.left + kSidebarPadding - kSidebarItemInset;
  paintIcon(IDR_LUCIDE_SETTINGS, kGlyphSettings,
            D2D1::RectF(settingsLeft, settingsY - kSidebarGlyph / 2.0f,
                        settingsLeft + kSidebarGlyph, settingsY + kSidebarGlyph / 2.0f),
            theme.brandText, kSidebarGlyph - 2.0f);
  m_chrome.drawText(kSettings, D2D1::RectF(settingsLeft + kSidebarGlyph + 12.0f, m_settings.top,
                                           m_settings.right, m_settings.bottom),
                    theme.brandText, theme.fontSizeBody);
  if (m_focus == ITEM_SETTINGS && focused) {
    m_chrome.drawRoundRect(m_settings, kNavRadius, theme.brandText, 2.0f);
  }
  float versionY = (m_version.top + m_version.bottom) / 2.0f;
  float infoSize = kSidebarGlyph - 2.0f;
  float infoLeft = settingsLeft + (kSidebarGlyph - infoSize) / 2.0f;
  paintIcon(IDR_LUCIDE_INFO, kGlyphInfo,
            D2D1::RectF(infoLeft, versionY - infoSize / 2.0f, infoLeft + infoSize,
                        versionY + infoSize / 2.0f),
            theme.brandMutedText, infoSize - 2.0f);
  m_chrome.drawText(m_versionText.c_str(),
                    D2D1::RectF(settingsLeft + kSidebarGlyph + 12.0f, m_version.top,
                                m_version.right, m_version.bottom),
                    theme.brandMutedText, theme.fontSizeSmall + 1.0f);
}

void HomePage::paintHeader()
{
  // A light brand wash fading into the page, the heading and the subtitle,
  // and the illustration when it fits.
  const ThemeTokens &theme = currentTheme();
  m_chrome.fillGradientRect(m_header, theme.headerWash, theme.background);
  m_chrome.drawText(kHeading, m_heading, theme.text, kHeadingSize, DWRITE_FONT_WEIGHT_BOLD);
  m_chrome.drawText(kSubtitle, m_subtitle, theme.mutedText, kSubtitleSize);
  if (m_hero.right > m_hero.left) {
    paintHero();
  }
}

void HomePage::paintHero()
{
  // Shapes in a kHeroWidth x kHeroHeight box: a laptop on the left and a
  // monitor on the right, each showing the logo, joined by a dotted arc.
  const ThemeTokens &theme = currentTheme();
  bool dark = Theme::isDark();
  float x = m_hero.left;
  float y = m_hero.top;
  ThemeColor frameTop = dark ? 0x2B4C9B : 0x1E3A8A;
  ThemeColor frameBottom = dark ? 0x142A66 : 0x0B1F5C;
  ThemeColor screenTop = 0x5B9BFF;
  ThemeColor screenBottom = theme.brandGradientTop;
  ThemeColor metalTop = dark ? 0x3A4D78 : 0xC3D4F6;
  ThemeColor metalBottom = dark ? 0x2A3A5E : 0x93ADE6;
  // Soft ground shadow.
  m_chrome.fillEllipse(D2D1::Point2F(x + 150.0f, y + 143.0f), 150.0f, 5.0f, 0x000000,
                       dark ? 0.30f : 0.07f);

  // Monitor: frame, screen, neck and foot.
  D2D1_RECT_F neck = D2D1::RectF(x + 224.0f, y + 110.0f, x + 240.0f, y + 128.0f);
  m_chrome.fillGradientRoundRect(neck, 0.0f, D2D1::Point2F(neck.left, neck.top),
                                 D2D1::Point2F(neck.left, neck.bottom), metalBottom, metalTop);
  D2D1_RECT_F foot = D2D1::RectF(x + 204.0f, y + 126.0f, x + 260.0f, y + 134.0f);
  m_chrome.fillGradientRoundRect(foot, 3.5f, D2D1::Point2F(foot.left, foot.top),
                                 D2D1::Point2F(foot.left, foot.bottom), metalTop, metalBottom);
  D2D1_RECT_F monitor = D2D1::RectF(x + 166.0f, y + 26.0f, x + 298.0f, y + 112.0f);
  m_chrome.fillShadow(monitor, 9.0f, 0x000000, dark ? 0.35f : 0.12f, 10.0f, 3.0f);
  m_chrome.fillGradientRoundRect(monitor, 9.0f, D2D1::Point2F(monitor.left, monitor.top),
                                 D2D1::Point2F(monitor.right, monitor.bottom), frameTop, frameBottom);
  D2D1_RECT_F monitorScreen = inflate(monitor, -5.0f);
  m_chrome.fillGradientRoundRect(monitorScreen, 5.0f,
                                 D2D1::Point2F(monitorScreen.left, monitorScreen.top),
                                 D2D1::Point2F(monitorScreen.right, monitorScreen.bottom),
                                 screenTop, screenBottom);
  float monitorX = (monitorScreen.left + monitorScreen.right) / 2.0f;
  float monitorY = (monitorScreen.top + monitorScreen.bottom) / 2.0f;
  m_chrome.drawIconResource(IDI_APPICON, D2D1::RectF(monitorX - 20.0f, monitorY - 20.0f,
                                                     monitorX + 20.0f, monitorY + 20.0f));

  // Laptop: lid with its screen, then the base in front of it.
  D2D1_RECT_F lid = D2D1::RectF(x + 12.0f, y + 64.0f, x + 124.0f, y + 134.0f);
  m_chrome.fillShadow(lid, 8.0f, 0x000000, dark ? 0.35f : 0.12f, 10.0f, 3.0f);
  m_chrome.fillGradientRoundRect(lid, 8.0f, D2D1::Point2F(lid.left, lid.top),
                                 D2D1::Point2F(lid.right, lid.bottom), frameTop, frameBottom);
  D2D1_RECT_F laptopScreen = inflate(lid, -5.0f);
  m_chrome.fillGradientRoundRect(laptopScreen, 4.0f,
                                 D2D1::Point2F(laptopScreen.left, laptopScreen.top),
                                 D2D1::Point2F(laptopScreen.right, laptopScreen.bottom),
                                 screenTop, screenBottom);
  float laptopX = (laptopScreen.left + laptopScreen.right) / 2.0f;
  float laptopY = (laptopScreen.top + laptopScreen.bottom) / 2.0f;
  m_chrome.drawIconResource(IDI_APPICON, D2D1::RectF(laptopX - 16.0f, laptopY - 16.0f,
                                                     laptopX + 16.0f, laptopY + 16.0f));
  D2D1_RECT_F base = D2D1::RectF(x + 0.0f, y + 132.0f, x + 136.0f, y + 142.0f);
  m_chrome.fillGradientRoundRect(base, 4.0f, D2D1::Point2F(base.left, base.top),
                                 D2D1::Point2F(base.left, base.bottom), metalTop, metalBottom);
  m_chrome.fillRoundRect(D2D1::RectF(x + 54.0f, y + 132.0f, x + 82.0f, y + 135.0f), 1.5f,
                         metalBottom);

  // The connection: a dotted arc from the top of the laptop to the top of
  // the monitor, with a dot at each end.
  D2D1_POINT_2F from = D2D1::Point2F(x + 68.0f, y + 54.0f);
  D2D1_POINT_2F to = D2D1::Point2F(x + 232.0f, y + 16.0f);
  D2D1_BEZIER_SEGMENT arc[1] = {
    { D2D1::Point2F(x + 78.0f, y + 4.0f), D2D1::Point2F(x + 196.0f, y - 22.0f), to },
  };
  m_chrome.strokePath(from, arc, 1, theme.accent, 2.5f, 0.85f, true);
  m_chrome.fillEllipse(from, 3.5f, 3.5f, theme.accent);
  m_chrome.fillEllipse(to, 3.5f, 3.5f, theme.accent);
}

void HomePage::paintField()
{
  // A rounded box around the borderless EDIT, with a monitor icon inside.
  const ThemeTokens &theme = currentTheme();
  bool focused = m_edit != 0 && GetFocus() == m_edit;
  m_chrome.fillRoundRect(m_field, kFieldRadius, theme.field);
  if (focused) {
    m_chrome.drawRoundRect(m_field, kFieldRadius, theme.accent, 2.0f);
  } else {
    ThemeColor border = m_hover == ITEM_ADDRESS ? theme.disabledText : theme.border;
    m_chrome.drawRoundRect(m_field, kFieldRadius, border, 1.0f);
  }
  float centerY = (m_field.top + m_field.bottom) / 2.0f;
  D2D1_RECT_F icon = D2D1::RectF(m_field.left + kFieldPadding, centerY - kFieldIcon / 2.0f,
                                 m_field.left + kFieldPadding + kFieldIcon,
                                 centerY + kFieldIcon / 2.0f);
  paintIcon(IDR_LUCIDE_MONITOR, kGlyphHost, icon, focused ? theme.accent : theme.mutedText,
            kFieldIcon - 2.0f);
}

void HomePage::paintConnect()
{
  // The primary button: the log-in icon and the label, centered; a pale
  // brand tint while the field is empty.
  const ThemeTokens &theme = currentTheme();
  bool canConnect = !fieldText().empty();
  ThemeColor fill = theme.accentDisabled;
  ThemeColor text = theme.accentDisabledText;
  if (canConnect) {
    fill = theme.accent;
    text = theme.accentText;
    if (m_pressed == ITEM_CONNECT) {
      fill = theme.accentPressed;
    } else if (m_hover == ITEM_CONNECT) {
      fill = theme.accentHover;
    }
  }
  m_chrome.fillRoundRect(m_connect, kFieldRadius, fill);
  float labelWidth = m_chrome.measureText(kConnect, theme.fontSizeBody + 1.0f,
                                          DWRITE_FONT_WEIGHT_SEMI_BOLD);
  float groupWidth = kConnectIcon + theme.spacing + labelWidth;
  float x = std::floor((m_connect.left + m_connect.right - groupWidth) / 2.0f);
  float centerY = (m_connect.top + m_connect.bottom) / 2.0f;
  paintIcon(IDR_LUCIDE_LOG_IN, kGlyphHost,
            D2D1::RectF(x, centerY - kConnectIcon / 2.0f, x + kConnectIcon,
                        centerY + kConnectIcon / 2.0f),
            text, kConnectIcon - 2.0f);
  x += kConnectIcon + theme.spacing;
  m_chrome.drawText(kConnect, D2D1::RectF(x, m_connect.top, x + labelWidth + 2.0f, m_connect.bottom),
                    text, theme.fontSizeBody + 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  if (m_focus == ITEM_CONNECT && GetFocus() == m_hwnd && canConnect) {
    m_chrome.drawRoundRect(inflate(m_connect, 3.0f), kFieldRadius + 3.0f, theme.accent, 2.0f);
  }
}

void HomePage::paintOptionsRow()
{
  // A full-width row on the surface color: the sliders icon, the label and
  // a chevron at the right.
  const ThemeTokens &theme = currentTheme();
  ThemeColor fill = theme.surface;
  if (m_pressed == ITEM_OPTIONS) {
    fill = theme.pressed;
  } else if (m_hover == ITEM_OPTIONS) {
    fill = theme.hover;
  }
  m_chrome.fillRoundRect(m_options, kFieldRadius, fill);
  float centerY = (m_options.top + m_options.bottom) / 2.0f;
  float x = m_options.left + kFieldPadding;
  paintIcon(IDR_LUCIDE_SLIDERS, kGlyphOptions,
            D2D1::RectF(x, centerY - kOptionsIcon / 2.0f, x + kOptionsIcon,
                        centerY + kOptionsIcon / 2.0f),
            theme.text, kOptionsIcon - 2.0f);
  float chevronRight = m_options.right - kFieldPadding;
  paintIcon(IDR_LUCIDE_CHEVRON_DOWN, 0xE70D,
            D2D1::RectF(chevronRight - kOptionsIcon, centerY - kOptionsIcon / 2.0f, chevronRight,
                        centerY + kOptionsIcon / 2.0f),
            theme.mutedText, kOptionsIcon - 4.0f);
  m_chrome.drawText(kOptions, D2D1::RectF(x + kOptionsIcon + 12.0f, m_options.top,
                                          chevronRight - kOptionsIcon - theme.spacing,
                                          m_options.bottom),
                    theme.text, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  if (m_focus == ITEM_OPTIONS && GetFocus() == m_hwnd) {
    m_chrome.drawRoundRect(m_options, kFieldRadius, theme.accent, 2.0f);
  }
}

void HomePage::paintSegments()
{
  // Two tabs, each with its icon, label and count badge; the selected one is
  // a brand-tinted pill with brand text. A divider runs from the tabs to the
  // right edge of the column.
  const ThemeTokens &theme = currentTheme();
  bool focused = GetFocus() == m_hwnd;
  const int items[2] = { ITEM_SEGMENT_FAVORITES, ITEM_SEGMENT_RECENT };
  const wchar_t *labels[2] = { kFavorites, kRecents };
  const int icons[2] = { IDR_LUCIDE_STAR, IDR_LUCIDE_CLOCK };
  const wchar_t glyphs[2] = { kGlyphNotFavorite, kGlyphHistory };
  size_t counts[2] = { m_favoriteCount, m_recentCount };
  for (int i = 0; i < 2; i++) {
    D2D1_RECT_F rect = itemRect(items[i]);
    bool selected = (i == 0) == (m_segment == SEGMENT_FAVORITES);
    if (selected) {
      ThemeColor fill = theme.selected;
      if (m_pressed == items[i]) {
        fill = theme.selectedPressed;
      } else if (m_hover == items[i]) {
        fill = theme.selectedHover;
      }
      m_chrome.fillRoundRect(rect, kTabRadius, fill);
    } else if (m_pressed == items[i]) {
      m_chrome.fillRoundRect(rect, kTabRadius, theme.pressed);
    } else if (m_hover == items[i]) {
      m_chrome.fillRoundRect(rect, kTabRadius, theme.surface);
    }
    ThemeColor color = theme.mutedText;
    if (selected) {
      color = theme.selectedText;
    } else if (m_hover == items[i]) {
      color = theme.text;
    }
    float centerY = (rect.top + rect.bottom) / 2.0f;
    float x = rect.left + kTabPadding;
    paintIcon(icons[i], glyphs[i],
              D2D1::RectF(x, centerY - kTabIcon / 2.0f, x + kTabIcon, centerY + kTabIcon / 2.0f),
              color, kTabIcon - 2.0f, selected && i == 0);
    x += kTabIcon + kTabIconGap;
    float labelWidth = m_chrome.measureText(labels[i], theme.fontSizeBody,
                                            DWRITE_FONT_WEIGHT_SEMI_BOLD);
    m_chrome.drawText(labels[i], D2D1::RectF(x, rect.top, x + labelWidth + 1.0f, rect.bottom),
                      color, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    x += labelWidth + kBadgeGap;
    std::wstring count = std::to_wstring(counts[i]);
    D2D1_RECT_F badge = D2D1::RectF(x, centerY - kBadgeHeight / 2.0f,
                                    rect.right - kTabPadding, centerY + kBadgeHeight / 2.0f);
    m_chrome.fillRoundRect(badge, kBadgeHeight / 2.0f, selected ? theme.accent : theme.hover);
    m_chrome.drawText(count.c_str(), badge, selected ? theme.accentText : theme.mutedText,
                      theme.fontSizeSmall, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                      DWRITE_TEXT_ALIGNMENT_CENTER);
    if (m_focus == items[i] && focused) {
      m_chrome.drawRoundRect(rect, kTabRadius, theme.accent, 2.0f);
    }
  }
  float dividerLeft = m_segmentRecent.right + kDividerInset;
  float dividerY = std::floor((m_segments.top + m_segments.bottom) / 2.0f) + 0.5f;
  if (dividerLeft < m_segments.right) {
    m_chrome.drawLine(D2D1::Point2F(dividerLeft, dividerY),
                      D2D1::Point2F(m_segments.right, dividerY), theme.border, 1.0f);
  }
}

void HomePage::paintHost(size_t index)
{
  const ThemeTokens &theme = currentTheme();
  const HostRow &row = m_hosts[index];
  int item = ITEM_FIRST_HOST + static_cast<int>(index);
  D2D1_RECT_F rect = hostRect(index);
  bool hovered = m_hover == item;
  bool pressed = m_pressed == item && !m_pressedStar;
  bool focused = m_focus == item && GetFocus() == m_hwnd;

  // The card: the field color with a border; a hover tint, a stronger one
  // when pressed, and the accent ring when it has the focus.
  m_chrome.fillRoundRect(rect, kCardRadius, theme.field);
  if (pressed) {
    m_chrome.fillRoundRect(rect, kCardRadius, theme.hover);
  } else if (hovered && !m_hoverStar) {
    m_chrome.fillRoundRect(rect, kCardRadius, theme.hover, kCardHoverOpacity);
  }
  if (focused) {
    m_chrome.drawRoundRect(rect, kCardRadius, theme.accent, 2.0f);
  } else {
    m_chrome.drawRoundRect(rect, kCardRadius, hovered ? theme.disabledText : theme.border, 1.0f);
  }

  // Monitor icon on a brand-tinted tile.
  D2D1_RECT_F icon = D2D1::RectF(rect.left + kCardPadding, rect.top + kCardPadding,
                                 rect.left + kCardPadding + kCardIcon,
                                 rect.top + kCardPadding + kCardIcon);
  m_chrome.fillRoundRect(icon, kFieldRadius, theme.selected);
  float glyphInset = (kCardIcon - kCardGlyph) / 2.0f;
  paintIcon(IDR_LUCIDE_MONITOR, kGlyphHost, inflate(icon, -glyphInset), theme.selectedText,
            kCardGlyph - 2.0f);

  // Star: filled on a favorite, an outline on the hovered card.
  if (row.favorite || hovered) {
    D2D1_RECT_F star = starRect(index);
    bool starHovered = hovered && m_hoverStar;
    if (m_pressed == item && m_pressedStar) {
      m_chrome.fillRoundRect(star, kStarBox / 2.0f, theme.pressed);
    } else if (starHovered) {
      m_chrome.fillRoundRect(star, kStarBox / 2.0f, theme.hover);
    }
    float starInset = (kStarBox - kStarGlyph) / 2.0f;
    ThemeColor color = theme.mutedText;
    if (row.favorite) {
      color = theme.accent;
    } else if (starHovered) {
      color = theme.text;
    }
    paintIcon(IDR_LUCIDE_STAR, row.favorite ? kGlyphFavorite : kGlyphNotFavorite,
              inflate(star, -starInset), color, kStarGlyph - 2.0f, row.favorite);
  }

  float textLeft = rect.left + kCardPadding;
  float textRight = rect.right - kCardPadding;
  float nameTop = icon.bottom + 16.0f;
  m_chrome.drawText(row.name.c_str(), D2D1::RectF(textLeft, nameTop, textRight, nameTop + 20.0f),
                    theme.text, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  m_chrome.drawText(row.address.c_str(),
                    D2D1::RectF(textLeft, nameTop + 20.0f, textRight, nameTop + 38.0f),
                    theme.mutedText, theme.fontSizeSmall);
}

void HomePage::paintEmptyState()
{
  // A round icon and two lines, centered at the top of the grid viewport.
  const ThemeTokens &theme = currentTheme();
  bool favorites = m_segment == SEGMENT_FAVORITES;
  D2D1_RECT_F area = D2D1::RectF(m_list.left, m_list.top, m_list.right - kScrollbarGutter,
                                 m_list.bottom);
  float centerX = (area.left + area.right) / 2.0f;
  D2D1_RECT_F icon = D2D1::RectF(centerX - kEmptyCircle / 2.0f, area.top + kEmptyTop,
                                 centerX + kEmptyCircle / 2.0f, area.top + kEmptyTop + kEmptyCircle);
  m_chrome.fillRoundRect(icon, kEmptyCircle / 2.0f, theme.surface);
  float glyphInset = (kEmptyCircle - kEmptyGlyph) / 2.0f;
  paintIcon(favorites ? IDR_LUCIDE_STAR : IDR_LUCIDE_HISTORY,
            favorites ? kGlyphNotFavorite : kGlyphHistory, inflate(icon, -glyphInset),
            theme.mutedText, kEmptyGlyph - 2.0f);
  float y = icon.bottom + 16.0f;
  m_chrome.drawText(favorites ? kEmptyFavoritesTitle : kEmptyRecentTitle,
                    D2D1::RectF(area.left, y, area.right, y + 24.0f), theme.text,
                    theme.fontSizeBody + 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                    DWRITE_TEXT_ALIGNMENT_CENTER);
  y += 24.0f;
  m_chrome.drawText(favorites ? kEmptyFavoritesLine : kEmptyRecentLine,
                    D2D1::RectF(area.left, y, area.right, y + 20.0f), theme.mutedText,
                    theme.fontSizeSmall + 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
                    DWRITE_TEXT_ALIGNMENT_CENTER);
}
