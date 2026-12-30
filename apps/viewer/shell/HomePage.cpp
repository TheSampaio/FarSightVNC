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
#include "HostDisplay.h"
#include "Language.h"
#include "ProcessWindows.h"
#include "ShellPreferences.h"
#include "SettingsSections.h"

#include "gui/d2d/MenuIcons.h"
#include "gui/d2d/Theme.h"

#include "client-config/ConnectionConfigSM.h"
#include "client-config/HostMetadata.h"
#include "config/HostKey.h"
#include "client-config/ViewerConfig.h"
#include "gui/DpiUtils.h"
#include "../ConnectionData.h"
#include "../DefaultConnectionConfig.h"
#include "../NamingDefs.h"
#include "../OptionsDialog.h"
#include "../resource.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <cwchar>
#include "UiText.h"

#ifndef LOCALE_SMONTHDAY
#define LOCALE_SMONTHDAY 0x00000078
#endif

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

const wchar_t kWindowClassName[] = L"FsvHomePage";

// The texts of the page are in UiText.h (English and Brazilian Portuguese);
// the product name and the dash of an unknown status are the same in both.
// The search box matches the nickname, the machine name, the host and the
// address (HomeLists.h); on Home it searches the favorites and the history.
const wchar_t kAppName[] = L"FarSightVNC";
const wchar_t kVersionFormat[] = L"FarSightVNC v%s";
const wchar_t kUnknown[] = L"\x2014";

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
const wchar_t kGlyphChevronDown = 0xE70D; // ChevronDown
const wchar_t kGlyphChevronUp = 0xE70E;   // ChevronUp
const wchar_t kGlyphForward = 0xE72A;     // Forward
const wchar_t kGlyphPlay = 0xE768;        // Play
const wchar_t kGlyphSearch = 0xE721;      // Search
const wchar_t kGlyphFilter = 0xE71C;      // Filter
const wchar_t kGlyphSort = 0xE8CB;        // Sort
const wchar_t kGlyphMore = 0xE712;        // More

// Layout in DIPs: the v1.9.0 reference design, about 1.3 times larger in
// v1.10.0 (a comfortable desktop density at 100% DPI).
// Navigation panel (hidden in a window narrower than kSidebarMinWindow).
const float kSidebarWidth = fsv::shell::kHomeSidebarWidth;
const float kSidebarMinWindow = 560.0f;
const float kSidebarTop = 24.0f;
const float kLogoLeft = 20.0f;
const float kLogoSize = 44.0f;
const float kLogoGap = 12.0f;
const float kAppNameSize = 20.0f;
const float kAppSubtitleSize = 13.0f;
const float kNavInset = 12.0f;
const float kNavTop = 104.0f;
const float kNavHeight = 46.0f;
const float kNavGap = 6.0f;
const float kNavRadius = 9.0f;
const float kNavIcon = 21.0f;
const float kNavIconLeft = 16.0f;
const float kNavTextGap = 14.0f;
const float kNavTextSize = 15.5f;
const float kNavDividerGap = 12.0f;
const float kDividerInset = 8.0f;
// Listening Mode at the bottom of the panel, under a divider.
const float kListenHeight = 76.0f;
const float kListenInset = 8.0f;
const float kListenIcon = 21.0f;
const float kSwitchWidth = 40.0f;
const float kSwitchHeight = 22.0f;
const float kSwitchKnob = 18.0f;
// Status bar along the whole bottom.
const float kStatusHeight = 40.0f;
const float kStatusPadding = 20.0f;
const float kStatusIcon = 18.0f;
const float kStatusTextSize = 14.0f;
const float kStatusDot = 9.0f;
// Content.
const float kContentMargin = 28.0f;
const float kContentMaxWidth = 1400.0f;
// The connect area of a Home without its sections: its width at most, and
// where it sits (the share of the free height above it).
const float kCenteredMaxWidth = 760.0f;
const float kCenteredLift = 0.42f;
const float kHeadingTop = 28.0f;
const float kHeadingSize = 26.0f;
const float kHeadingHeight = 36.0f;
const float kSubtitleSize = 15.0f;
const float kSubtitleHeight = 22.0f;
// The address field (a monitor icon inside) and the Connect button.
const float kFieldTop = 114.0f;
const float kFieldHeight = 48.0f;
const float kFieldRadius = 10.0f;
const float kFieldPadding = 15.0f;
const float kFieldIcon = 22.0f;
const float kFieldFontSize = 15.5f;
const float kConnectWidth = 144.0f;
const float kConnectGap = 14.0f;
const float kConnectIcon = 19.0f;
const float kConnectTextSize = 16.0f;
// Connection options row; expanded, the options follow in a card under it.
const float kOptionsGap = 16.0f;
const float kOptionsHeight = 50.0f;
const float kOptionsIcon = 21.0f;
const float kOptionsPanelMin = 160.0f;
const float kOptionsPanelMax = 420.0f;
const float kOptionsDivider = 1.0f;
// Section headers ("Favorites (3)", "Recent Connections (5)") and their
// search box and filter button.
const float kSectionGap = 32.0f;
const float kSectionHeight = 40.0f;
const float kSectionIcon = 22.0f;
const float kSectionTitleSize = 19.0f;
const float kSearchWidth = 340.0f;
const float kSearchMinWidth = 150.0f;
const float kSearchIcon = 18.0f;
const float kSearchFontSize = 14.5f;
const float kFilterWidth = 40.0f;
const float kToolGap = 12.0f;
const float kToolRadius = 8.0f;
const float kSeeAllIcon = 18.0f;
const float kSeeAllSize = 15.0f;
const float kListGap = 18.0f;
const float kRecentGap = 32.0f;
const float kTableGap = 12.0f;
// The page bar under the cards or the table.
const float kPagerGap = 16.0f;
const float kPagerHeight = 36.0f;
const float kPagerButton = 34.0f;
const float kPagerSpacing = 4.0f;
const float kPagerTextSize = 13.0f;
// Favorite cards (their size is in HomeLayout.h).
const float kCardRadius = 12.0f;
const float kCardPadding = 20.0f;
const float kCardIcon = 28.0f;
const float kCardIconTop = 17.0f;
const float kCardStar = 21.0f;
const float kCardStarBox = 36.0f;
const float kCardTitleTop = 54.0f;
const float kCardTitleSize = 17.0f;
const float kCardAddressSize = 14.0f;
const float kCardRowFromBottom = 32.0f;
const float kPlayBox = 36.0f;
const float kPlayIcon = 18.0f;
const float kPlayFromRight = 62.0f;
const float kMenuBoxWidth = 30.0f;
const float kMenuBoxHeight = 36.0f;
const float kMenuIcon = 21.0f;
const float kMenuFromRight = 25.0f;
const float kChipHeight = 28.0f;
const float kChipPadding = 11.0f;
const float kChipDot = 8.0f;
const float kChipTextSize = 13.5f;
const float kCardShadowBlur = 10.0f;
const float kCardShadowOffset = 2.0f;
// Recent Connections table (row heights in HomeLists.h).
const float kTableRadius = 10.0f;
const float kTableTextSize = 14.5f;
const float kTableHeaderTextSize = 13.5f;
const float kTableIcon = 22.0f;
const float kTableIconGap = 14.0f;
const float kSortIcon = 15.0f;
const float kRowDot = 9.0f;
const float kTableEmptyHeight = 100.0f;
// Empty states of the grid.
const float kEmptyHeight = fsv::shell::kFavoriteCardHeight;
const float kEmptyIcon = 28.0f;
const float kBottomMargin = 24.0f;
const float kWheelStep = 72.0f;
const float kScrollbarWidth = 4.0f;
const float kScrollbarInset = 4.0f;
const float kScrollbarMinThumb = 24.0f;

enum MenuCommand
{
  MENU_CONNECT = 1,
  MENU_VIEW_ONLY,
  MENU_FAVORITE,
  MENU_EDIT_LABEL,
  MENU_CLEAR_LABEL,
  MENU_REMOVE_RECENT,
  MENU_COPY_ADDRESS,
  MENU_SHOW_OPTIONS,
  MENU_FILTER_ALL,
  MENU_FILTER_ONLINE,
  MENU_FILTER_OFFLINE,
  // The custom order of the favorites (FavoriteOrder.h).
  MENU_SORT_CUSTOM,
  MENU_SORT_NAME,
  MENU_SORT_LAST,
  MENU_MOVE_LEFT,
  MENU_MOVE_RIGHT,
  MENU_MOVE_UP,
  MENU_MOVE_DOWN,
  // "Show ..." of the parts of Home: this plus ShellPreferences::HomePart.
  MENU_SHOW_PART_FIRST = 100
};

// The automatic scrolling while a card is dragged near an edge of the
// viewport: the band at the edges, the timer and the step of each tick.
const float kDragScrollBand = 48.0f;
const UINT_PTR kDragScrollTimer = 2;
const UINT kDragScrollMs = 30;
const float kDragScrollStep = 14.0f;

// The items of the menu that hides or shows the parts of Home, in its order
// (a separator before the side panel).
const ShellPreferences::HomePart kMenuParts[] = {
  ShellPreferences::HomePart::Favorites,
  ShellPreferences::HomePart::Recent,
  ShellPreferences::HomePart::StatusBar,
  ShellPreferences::HomePart::SideFavorites,
  ShellPreferences::HomePart::SideRecent,
  ShellPreferences::HomePart::SideListening
};

fsv::i18n::T menuText(ShellPreferences::HomePart part)
{
  using ShellPreferences::HomePart;
  switch (part) {
  case HomePart::Favorites:
    return T::HomeMenuShowFavorites;
  case HomePart::Recent:
    return T::HomeMenuShowRecent;
  case HomePart::StatusBar:
    return T::HomeMenuShowStatusBar;
  case HomePart::SideFavorites:
    return T::HomeMenuShowSideFavorites;
  case HomePart::SideRecent:
    return T::HomeMenuShowSideRecent;
  default:
    return T::HomeMenuShowSideListening;
  }
}

// Results of the online probes (OnlineProbe), and the timer that checks
// whether a round is due (the rounds themselves are kProbeIntervalMs apart).
const UINT kProbeMessage = WM_APP + 1;
// Results of the reverse DNS lookups (NameLookup); at most this many at once.
const UINT kNameLookupMessage = WM_APP + 2;
const size_t kMaxNameLookups = 8;
const UINT_PTR kProbeTimer = 1;
const UINT kProbeTimerMs = 5000;
// How long a connection started from the page blocks another one (a double
// click or a repeated Enter), in milliseconds.
const DWORD kConnectGuardMs = 3000;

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

bool isEmpty(const D2D1_RECT_F &rect)
{
  return rect.right <= rect.left || rect.bottom <= rect.top;
}

D2D1_RECT_F centeredSquare(float x, float centerY, float size)
{
  return D2D1::RectF(x, centerY - size / 2.0f, x + size, centerY + size / 2.0f);
}

D2D1_RECT_F centeredIn(const D2D1_RECT_F &box, float size)
{
  float cx = (box.left + box.right) / 2.0f;
  float cy = (box.top + box.bottom) / 2.0f;
  return D2D1::RectF(cx - size / 2.0f, cy - size / 2.0f, cx + size / 2.0f, cy + size / 2.0f);
}

// "Today, 23:37", "Jan 21, 18:09" or the short date with the year, in the
// user's locale (HomeLists.h).
std::wstring lastConnectedLabel(unsigned long long unixSeconds)
{
  __time64_t then = static_cast<__time64_t>(unixSeconds);
  __time64_t now = _time64(0);
  tm thenLocal;
  tm nowLocal;
  if (_localtime64_s(&thenLocal, &then) != 0 || _localtime64_s(&nowLocal, &now) != 0) {
    return std::wstring();
  }
  SYSTEMTIME st;
  ZeroMemory(&st, sizeof(st));
  st.wYear = static_cast<WORD>(thenLocal.tm_year + 1900);
  st.wMonth = static_cast<WORD>(thenLocal.tm_mon + 1);
  st.wDay = static_cast<WORD>(thenLocal.tm_mday);
  st.wDayOfWeek = static_cast<WORD>(thenLocal.tm_wday);
  st.wHour = static_cast<WORD>(thenLocal.tm_hour);
  st.wMinute = static_cast<WORD>(thenLocal.tm_min);
  wchar_t buffer[128];
  std::wstring time = GetTimeFormatW(LOCALE_USER_DEFAULT, TIME_NOSECONDS, &st, 0, buffer, 128) > 0
                        ? std::wstring(buffer)
                        : fsv::shell::twentyFourHourTime(thenLocal.tm_hour, thenLocal.tm_min);
  std::wstring monthDay;
  if (GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_SMONTHDAY, buffer, 128) > 0) {
    std::wstring pattern = fsv::shell::abbreviatedMonthDayPattern(buffer);
    if (GetDateFormatW(LOCALE_USER_DEFAULT, 0, &st, pattern.c_str(), buffer, 128) > 0) {
      monthDay = buffer;
    }
  }
  if (monthDay.empty()) {
    monthDay = fsv::shell::englishMonthDay(st.wMonth, st.wDay);
  }
  std::wstring fullDate = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, 0, buffer, 128) > 0
                            ? std::wstring(buffer)
                            : monthDay + L" " + std::to_wstring(st.wYear);
  fsv::shell::LocalDay today = { nowLocal.tm_year + 1900, nowLocal.tm_mon + 1, nowLocal.tm_mday };
  fsv::shell::LocalDay day = { thenLocal.tm_year + 1900, thenLocal.tm_mon + 1, thenLocal.tm_mday };
  return fsv::shell::lastConnectedText(today, day, time, monthDay, fullDate);
}

}

HomePage::HomePage(HWND shell, HomeActions *actions)
: m_hwnd(0),
  m_shell(shell),
  m_edit(0),
  m_editBaseProc(0),
  m_editFont(0),
  m_search(0),
  m_searchBaseProc(0),
  m_searchFont(0),
  m_settingSearch(false),
  m_labelEdit(0),
  m_labelEditBaseProc(0),
  m_labelFont(0),
  m_labelOnRow(false),
  m_fieldBrush(CreateSolidBrush(toColorRef(currentTheme().field))),
  m_actions(actions),
  m_view(VIEW_HOME),
  m_favoriteFilter(fsv::shell::StatusFilter::All),
  m_recentFilter(fsv::shell::StatusFilter::All),
  m_sort(fsv::shell::defaultSort()),
  m_favoriteSort(fsv::shell::FavoriteSort::Custom),
  m_rowTotal(0),
  m_favoritePage(0),
  m_recentPage(0),
  m_dragCard(-1),
  m_dragging(false),
  m_dropSlot(0),
  m_dragScroll(0),
  m_optionsEdited(false),
  m_optionsExpanded(false),
  m_showOptions(ShellPreferences::showConnectionOptions()),
  m_homeFavorites(false),
  m_homeRecent(false),
  m_columns(1),
  m_cardWidth(0.0f),
  m_content(0.0f),
  m_scroll(0.0f),
  m_hover(ITEM_NONE),
  m_hoverPart(PART_BODY),
  m_pressed(ITEM_NONE),
  m_pressedPart(PART_BODY),
  m_focus(ITEM_ADDRESS),
  m_cardFocus(0),
  m_rowFocus(0),
  m_trackingMouse(false),
  m_focusCues(false),
  m_connecting(false),
  m_connectTick(0),
  m_alive(new bool(true)),
  m_showStatus(true)
{
  loadHomeParts();
  m_dragStart.x = m_dragStart.y = 0;
  m_dragPoint = m_dragStart;
  D2D1_RECT_F empty = D2D1::RectF();
  m_sidebar = m_logo = m_appName = m_appSubtitle = m_navHome = m_navFavorites = m_navRecent = empty;
  m_settings = m_listen = m_statusBar = m_version = m_viewport = empty;
  m_heading = m_subtitle = m_field = m_connect = m_options = m_optionsPanel = empty;
  m_favoritesHeader = m_searchBox = m_filter = m_grid = m_recentHeader = m_seeAll = empty;
  m_table = m_sortName = m_sortLast = empty;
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
  m_probe.reset(new OnlineProbe(m_hwnd, kProbeMessage));
  m_nameLookup.reset(new NameLookup(m_hwnd, kNameLookupMessage));
  SetTimer(m_hwnd, kProbeTimer, kProbeTimerMs, 0);
  createEdits();
  loadHosts();
  layout();
}

HomePage::~HomePage()
{
  *m_alive = false;
  // The options form is a child window of the page: it goes first.
  m_optionsView.reset();
  if (m_probe) {
    // The probes still running drop their results.
    m_probe->detach();
  }
  if (m_nameLookup) {
    m_nameLookup->detach();
  }
  if (m_hwnd != 0) {
    KillTimer(m_hwnd, kProbeTimer);
    DestroyWindow(m_hwnd);
  }
  HFONT fonts[3] = { m_labelFont, m_editFont, m_searchFont };
  for (int i = 0; i < 3; i++) {
    if (fonts[i] != 0) {
      DeleteObject(fonts[i]);
    }
  }
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
}

HWND HomePage::focusHwnd() const
{
  if (m_focus == ITEM_SEARCH && m_search != 0 && !isEmpty(m_searchBox)) {
    return m_search;
  }
  if (m_view == VIEW_HOME && m_edit != 0 && (m_focus == ITEM_ADDRESS || !isFocusable(m_focus))) {
    return m_edit;
  }
  return m_hwnd;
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

void HomePage::createEdits()
{
  m_edit = CreateWindowExW(0, L"EDIT", L"",
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                           0, 0, 0, 0, m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_edit != 0) {
    SetWindowLongPtr(m_edit, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    m_editBaseProc = reinterpret_cast<WNDPROC>(
      SetWindowLongPtr(m_edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(editProc)));
    // Shown while the field is empty, focused or not (Common Controls 6).
    SendMessage(m_edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::HomePlaceholder)));
    Theme::applyControlTheme(m_edit);
  }
  m_search = CreateWindowExW(0, L"EDIT", L"",
                             WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
                             0, 0, 0, 0, m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_search != 0) {
    SetWindowLongPtr(m_search, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    m_searchBaseProc = reinterpret_cast<WNDPROC>(
      SetWindowLongPtr(m_search, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(searchProc)));
    SendMessage(m_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::HomeSearchHint)));
    SendMessage(m_search, EM_LIMITTEXT, 128, 0);
    Theme::applyControlTheme(m_search);
  }
  updateEditFonts();
}

void HomePage::updateEditFonts()
{
  HWND edits[2] = { m_edit, m_search };
  HFONT *fonts[2] = { &m_editFont, &m_searchFont };
  float sizes[2] = { kFieldFontSize, kSearchFontSize };
  for (int i = 0; i < 2; i++) {
    if (edits[i] == 0) {
      continue;
    }
    HFONT font = CreateFontW(-m_chrome.dipsToPixels(sizes[i]), 0, 0, 0, FW_NORMAL, FALSE, FALSE,
                             FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                             currentTheme().fontFamily);
    SendMessage(edits[i], WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    SendMessage(edits[i], EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
    if (*fonts[i] != 0) {
      DeleteObject(*fonts[i]);
    }
    *fonts[i] = font;
  }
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
    page->m_search = 0;
    page->m_labelEdit = 0;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return page->onMessage(message, wParam, lParam);
}

LRESULT CALLBACK HomePage::editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  HomePage *page = reinterpret_cast<HomePage *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  switch (message) {
  case WM_KEYDOWN:
    if (page->onKey(wParam, hwnd)) {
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

LRESULT CALLBACK HomePage::searchProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  HomePage *page = reinterpret_cast<HomePage *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  switch (message) {
  case WM_KEYDOWN:
    if (page->onKey(wParam, hwnd)) {
      return 0;
    }
    break;
  case WM_CHAR:
    // Tab, Enter, Esc and Ctrl+N are handled on WM_KEYDOWN: no beep.
    if (wParam == L'\t' || wParam == L'\r' || wParam == L'\n' || wParam == 0x1B ||
        wParam == 0x0E) {
      return 0;
    }
    break;
  }
  return CallWindowProc(page->m_searchBaseProc, hwnd, message, wParam, lParam);
}

LRESULT HomePage::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == Theme::changedMessage()) {
    onThemeChanged();
    return 0;
  }
  if (message == UiLanguage::changedMessage()) {
    onLanguageChanged();
    return 0;
  }
  // Modified for FarSightVNC on 2026-12-24: the star of a session toolbar or
  // of another Home page changed the favorites.
  if (message == FavoritesSync::changedMessage()) {
    refresh();
    return 0;
  }
  if (message == ShellPreferences::changedMessage()) {
    applyPreferences();
    return 0;
  }
  switch (message) {
  case WM_SIZE:
    m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
    layout();
    return 0;
  case WM_SHOWWINDOW:
    if (wParam) {
      // Shown again (its tab became the active one): the status is checked
      // once the window is visible.
      PostMessage(m_hwnd, WM_TIMER, kProbeTimer, 1);
    }
    break;
  case WM_TIMER:
    if (wParam == kDragScrollTimer) {
      onDragScroll();
      return 0;
    }
    if (wParam == kProbeTimer) {
      // lParam 1: posted when the page was shown.
      updateOnlineStatus(lParam == 1 ? fsv::shell::ProbeTrigger::Shown
                                     : fsv::shell::ProbeTrigger::Timer);
      return 0;
    }
    break;
  case kProbeMessage:
    onProbeResult(reinterpret_cast<OnlineProbeResult *>(lParam));
    return 0;
  case kNameLookupMessage:
    onNameLookupResult(reinterpret_cast<NameLookupResult *>(lParam));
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
  {
    HWND control = reinterpret_cast<HWND>(lParam);
    if (control == m_labelEdit && m_labelEdit != 0) {
      if (HIWORD(wParam) == EN_KILLFOCUS) {
        // Leaving the label field saves it.
        endLabelEdit(true);
      }
      return 0;
    }
    if (control == m_edit && m_edit != 0) {
      switch (HIWORD(wParam)) {
      case EN_CHANGE:
        // Options not changed yet are the ones saved for the new host.
        if (m_optionsExpanded && !m_optionsEdited) {
          loadOptions();
        }
        // The field also searches the favorites and the recent computers.
        if (m_view == VIEW_HOME) {
          endLabelEdit(true);
          rebuildLists();
          layout();
        }
        break;
      case EN_SETFOCUS:
        m_focus = ITEM_ADDRESS;
        ensureVisible(ITEM_ADDRESS);
        invalidate();
        break;
      case EN_KILLFOCUS:
        invalidate();
        break;
      }
      return 0;
    }
    if (control == m_search && m_search != 0) {
      switch (HIWORD(wParam)) {
      case EN_CHANGE:
        if (!m_settingSearch) {
          onSearchChanged();
        }
        break;
      case EN_SETFOCUS:
        m_focus = ITEM_SEARCH;
        ensureVisible(ITEM_SEARCH);
        invalidate();
        break;
      case EN_KILLFOCUS:
        invalidate();
        break;
      }
      return 0;
    }
    break;
  }
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS;
  case WM_SETFOCUS:
    // A field takes the focus unless a drawn part or the options have it.
    if (m_focus == ITEM_OPTIONS_FORM && isFocusable(ITEM_OPTIONS_FORM)) {
      SetFocus(m_optionsView->nextTabStop(0, false));
      return 0;
    }
    if (!isFocusable(m_focus)) {
      m_focus = m_view == VIEW_HOME ? ITEM_ADDRESS : ITEM_SEARCH;
    }
    if (m_focus == ITEM_ADDRESS && m_edit != 0) {
      SetFocus(m_edit);
    } else if (m_focus == ITEM_SEARCH && m_search != 0) {
      SetFocus(m_search);
    }
    invalidate();
    return 0;
  case WM_KILLFOCUS:
    invalidate();
    return 0;
  case WM_KEYDOWN:
    if (onKey(wParam, 0)) {
      return 0;
    }
    break;
  case WM_SYSKEYDOWN:
    // Alt+arrows move the focused favorite card in the custom order.
    if ((wParam == VK_LEFT || wParam == VK_RIGHT || wParam == VK_UP || wParam == VK_DOWN) &&
        isCard(m_focus) && canReorder()) {
      moveCardBy(m_focus - ITEM_FIRST_CARD, wParam == VK_LEFT ? -1 : wParam == VK_RIGHT ? 1 : 0,
                 wParam == VK_UP ? -1 : wParam == VK_DOWN ? 1 : 0);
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
      if (item == ITEM_ADDRESS || item == ITEM_SEARCH) {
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
    if (m_dragCard >= 0 && (wParam & MK_LBUTTON) != 0) {
      // A card pressed and moved beyond the drag distance is dragged.
      int x = static_cast<short>(LOWORD(lParam));
      int y = static_cast<short>(HIWORD(lParam));
      if (!m_dragging && (abs(x - m_dragStart.x) > GetSystemMetrics(SM_CXDRAG) ||
                          abs(y - m_dragStart.y) > GetSystemMetrics(SM_CYDRAG))) {
        m_dragging = true;
        m_pressed = ITEM_NONE;
        m_dropSlot = static_cast<size_t>(m_dragCard);
      }
      if (m_dragging) {
        updateDrag(lParam);
        return 0;
      }
    }
    int part = PART_BODY;
    int item = hitTest(lParam, &part);
    setHover(item, part);
    return 0;
  }
  case WM_MOUSELEAVE:
    m_trackingMouse = false;
    setHover(ITEM_NONE, PART_BODY);
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
  {
    m_focusCues = false;
    int part = PART_BODY;
    int item = hitTest(lParam, &part);
    if (item == ITEM_ADDRESS || item == ITEM_SEARCH) {
      // The box around a field.
      HWND field = item == ITEM_ADDRESS ? m_edit : m_search;
      if (field != 0) {
        SetFocus(field);
      }
      return 0;
    }
    if (message == WM_LBUTTONDBLCLK && (isCard(item) || isRow(item)) && part == PART_BODY) {
      // A double click on a card or a row connects.
      setFocusItem(item);
      activate(item);
      return 0;
    }
    if (item != ITEM_NONE) {
      m_pressed = item;
      m_pressedPart = part;
      // The body of a favorite card may start a drag (custom order).
      m_dragCard = isCard(item) && part == PART_BODY && canReorder() ? item - ITEM_FIRST_CARD : -1;
      m_dragStart.x = static_cast<short>(LOWORD(lParam));
      m_dragStart.y = static_cast<short>(HIWORD(lParam));
      SetCapture(m_hwnd);
      invalidate();
    }
    return 0;
  }
  case WM_LBUTTONUP:
  {
    if (m_dragging) {
      endDrag(true);
      return 0;
    }
    m_dragCard = -1;
    int pressed = m_pressed;
    int pressedPart = m_pressedPart;
    if (pressed == ITEM_NONE) {
      return 0;
    }
    m_pressed = ITEM_NONE;
    m_pressedPart = PART_BODY;
    ReleaseCapture();
    invalidate();
    int part = PART_BODY;
    if (hitTest(lParam, &part) != pressed || part != pressedPart) {
      return 0;
    }
    if (isCard(pressed) || isRow(pressed)) {
      // A click selects (a double click connects); the star removes the
      // favorite, the play button connects, the menu button opens the menu.
      setFocusItem(pressed);
      if (pressedPart == PART_STAR) {
        const HostRow *row = hostOf(pressed);
        if (row != 0) {
          toggleFavorite(row->host);
        }
      } else if (pressedPart == PART_PLAY) {
        activate(pressed);
      } else if (pressedPart == PART_MENU) {
        showHostMenu(pressed, 0);
      }
      return 0;
    }
    activate(pressed);
    return 0;
  }
  case WM_CAPTURECHANGED:
    if (m_dragging) {
      // Another window took the mouse: the drag ends without a drop.
      endDrag(false);
    }
    m_dragCard = -1;
    if (m_pressed != ITEM_NONE) {
      m_pressed = ITEM_NONE;
      m_pressedPart = PART_BODY;
      invalidate();
    }
    return 0;
  case WM_MOUSEWHEEL:
  {
    // The content scrolls with the pointer over it (screen point).
    POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    ScreenToClient(m_hwnd, &point);
    if (!contains(m_viewport, m_chrome.pixelsToDips(point.x), m_chrome.pixelsToDips(point.y))) {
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
      if (isCard(m_focus) || isRow(m_focus)) {
        showHostMenu(m_focus, 0);
      } else if (m_focus == ITEM_CONNECT || m_focus == ITEM_OPTIONS) {
        showConnectAreaMenu(0);
      }
      return 0;
    }
    POINT point = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    POINT client = point;
    ScreenToClient(m_hwnd, &client);
    int item = hitTest(MAKELPARAM(client.x, client.y));
    if (isCard(item) || isRow(item)) {
      showHostMenu(item, &point);
    } else if (isInConnectArea(client.x, client.y) || isInCustomizableArea(client.x, client.y)) {
      // The connect area, a section header, the side panel or the status
      // bar: what Home shows.
      showConnectAreaMenu(&point);
    }
    return 0;
  }
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

bool HomePage::onKey(WPARAM key, HWND from)
{
  bool shift = GetKeyState(VK_SHIFT) < 0;
  bool control = GetKeyState(VK_CONTROL) < 0;
  bool alt = GetKeyState(VK_MENU) < 0;
  bool fromField = from != 0 && from == m_edit;
  bool fromSearch = from != 0 && from == m_search;
  bool onPage = from == 0;
  bool onCard = onPage && isCard(m_focus);
  bool onRow = onPage && isRow(m_focus);
  bool onSort = onPage && (m_focus == ITEM_SORT_NAME || m_focus == ITEM_SORT_LAST);
  bool onNav = onPage && m_focus >= ITEM_NAV_HOME && m_focus <= ITEM_VERSION;
  if (key == VK_TAB || (key >= VK_PRIOR && key <= VK_DOWN)) {
    if (!m_focusCues) {
      m_focusCues = true;
      invalidate();
    }
  }
  switch (key) {
  case VK_TAB:
    if (control || alt) {
      return false;
    }
    moveFocus(!shift);
    return true;
  case VK_RETURN:
    if (fromField) {
      activate(ITEM_ADDRESS);
    } else if (fromSearch) {
      // Into the results.
      if (!m_cards.empty()) {
        setFocusItem(ITEM_FIRST_CARD + static_cast<int>(m_cardFocus));
      } else if (!m_rows.empty()) {
        setFocusItem(ITEM_FIRST_ROW + static_cast<int>(m_rowFocus));
      }
    } else {
      activate(m_focus);
    }
    return true;
  case VK_SPACE:
    if (!onPage) {
      return false;
    }
    activate(m_focus);
    return true;
  case VK_ESCAPE:
    if (m_dragging) {
      endDrag(false);
      return true;
    }
    if (fromSearch && !windowText(m_search).empty()) {
      SetWindowTextW(m_search, L"");
      return true;
    }
    // The address field is the search of Home: Esc clears it first.
    if (fromField && !fieldText().empty()) {
      SetWindowTextW(m_edit, L"");
      return true;
    }
    // Collapses the inline options.
    if (m_optionsExpanded) {
      setOptionsExpanded(false);
      return true;
    }
    return false;
  case VK_LEFT:
  case VK_RIGHT:
    if (onCard) {
      moveInGrid(key == VK_LEFT ? -1 : 1, 0);
      return true;
    }
    if (onSort) {
      setFocusItem(key == VK_LEFT ? ITEM_SORT_NAME : ITEM_SORT_LAST);
      return true;
    }
    return false;
  case VK_DOWN:
    if (fromField || fromSearch || (onPage && m_focus == ITEM_FILTER)) {
      // From the field or the search into the cards, else the table.
      if (!m_cards.empty() && (fromSearch || m_focus == ITEM_FILTER || m_view != VIEW_RECENT)) {
        setFocusItem(ITEM_FIRST_CARD + static_cast<int>(m_cardFocus));
        return true;
      }
      if (!m_rows.empty()) {
        setFocusItem(ITEM_FIRST_ROW + static_cast<int>(m_rowFocus));
        return true;
      }
      return !fromField && !fromSearch;
    }
    if (onCard) {
      moveInGrid(0, 1);
      return true;
    }
    if (onSort) {
      if (!m_rows.empty()) {
        setFocusItem(ITEM_FIRST_ROW + static_cast<int>(m_rowFocus));
      }
      return true;
    }
    if (onRow) {
      moveInTable(1);
      return true;
    }
    if (onNav) {
      int next = m_focus + 1;
      while (next <= ITEM_VERSION && !isFocusable(next)) {
        next++;
      }
      if (next <= ITEM_VERSION) {
        setFocusItem(next);
      }
      return true;
    }
    return false;
  case VK_UP:
    if (onCard) {
      moveInGrid(0, -1);
      return true;
    }
    if (onRow) {
      moveInTable(-1);
      return true;
    }
    if (onNav) {
      int previous = m_focus - 1;
      while (previous >= ITEM_NAV_HOME && !isFocusable(previous)) {
        previous--;
      }
      if (previous >= ITEM_NAV_HOME) {
        setFocusItem(previous);
      }
      return true;
    }
    if (onSort) {
      setFocusItem(m_view == VIEW_RECENT ? ITEM_SEARCH : ITEM_SEE_ALL);
      return true;
    }
    return false;
  case VK_HOME:
  case VK_END:
    if (onCard && !m_cards.empty()) {
      setFocusItem(key == VK_HOME ? static_cast<int>(ITEM_FIRST_CARD)
                                  : ITEM_FIRST_CARD + static_cast<int>(m_cards.size()) - 1);
      return true;
    }
    if (onRow && !m_rows.empty()) {
      setFocusItem(key == VK_HOME ? static_cast<int>(ITEM_FIRST_ROW)
                                  : ITEM_FIRST_ROW + static_cast<int>(m_rows.size()) - 1);
      return true;
    }
    return false;
  case VK_PRIOR:
  case VK_NEXT:
    // A page of the content.
    if (fromField || fromSearch) {
      return false;
    }
    scrollTo(m_scroll + (key == VK_NEXT ? 1.0f : -1.0f) * (m_viewport.bottom - m_viewport.top));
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

HomePage::HostRow HomePage::loadRow(const std::wstring &host, bool favorite, bool inHistory,
                                    ConnectionHistory *history, HostMetadata &metadata)
{
  HostRow row;
  row.host = host;
  StringStorage hostName = toStorage(host);
  row.favorite = favorite || m_favorites.contains(hostName.getString());
  row.inHistory = inHistory;
  for (size_t j = 0; j < history->getHostCount() && !row.inHistory; j++) {
    row.inHistory = ConnectionFavorites::isSameHost(history->getHost(j), hostName.getString());
  }
  ConnectionData data;
  data.setHost(&hostName);
  StringStorage reduced;
  data.getReducedHost(&reduced);
  row.name = toWide(reduced.getString());
  if (row.name.empty()) {
    row.name = row.host;
  }
  row.port = data.getPort();
  row.tunneled = row.host.find(L'/') != std::wstring::npos;
  StringStorage key = HostMetadata::canonicalAddress(reduced.getString(), row.port);
  row.key = toWide(key.getString());
  StringStorage label;
  if (!key.isEmpty() && metadata.getLabel(key.getString(), &label)) {
    row.label = toWide(label.getString());
  }
  row.lastConnected = 0;
  row.hasLastConnected = !key.isEmpty() &&
                         metadata.getLastConnected(key.getString(), &row.lastConnected);
  // The machine name: from ServerInit, else from the reverse DNS.
  StringStorage serverName;
  StringStorage dnsName;
  row.hasServerName = !key.isEmpty() && metadata.getMachineName(key.getString(), &serverName);
  row.dnsChecked = 0;
  if (!key.isEmpty()) {
    metadata.getDnsName(key.getString(), &dnsName, &row.dnsChecked);
  }
  row.machine = fsv::shell::chooseMachineName(toWide(serverName.getString()),
                                              toWide(dnsName.getString()));
  row.orderKey = fsv::hostKey(row.host);
  updateRowTexts(row);
  return row;
}

void HomePage::loadHosts()
{
  ConnectionHistory *history = ViewerConfig::getInstance()->getConnectionHistory();
  history->load();
  m_favorites.load();
  m_favoriteOrder = ShellPreferences::loadFavoriteOrder();
  m_favoriteSort = ShellPreferences::favoriteSort();
  // The same computer written in more than one way (case, default port) is
  // one entry: the first spelling, the most recent position.
  std::vector<std::basic_string<TCHAR>> favoriteHosts;
  for (size_t i = 0; i < m_favorites.getCount(); i++) {
    favoriteHosts.push_back(m_favorites.getHost(i));
  }
  favoriteHosts = fsv::collapseSameComputer(favoriteHosts);
  std::vector<std::basic_string<TCHAR>> recentHosts;
  for (size_t i = 0; i < history->getHostCount(); i++) {
    recentHosts.push_back(history->getHost(i));
  }
  recentHosts = fsv::collapseSameComputer(recentHosts);

  // Labels, machine names and last connection times (FarSightVNC's own key).
  HostMetadata metadata;
  m_showStatus = metadata.isOnlineStatusShown();
  m_favoriteHosts.clear();
  for (size_t i = 0; i < favoriteHosts.size(); i++) {
    m_favoriteHosts.push_back(loadRow(toWide(favoriteHosts[i].c_str()), true, false, history,
                                      metadata));
  }
  m_recentHosts.clear();
  for (size_t i = 0; i < recentHosts.size(); i++) {
    m_recentHosts.push_back(loadRow(toWide(recentHosts[i].c_str()), false, true, history,
                                    metadata));
  }
  m_hover = ITEM_NONE;
  m_hoverPart = PART_BODY;
  m_pressed = ITEM_NONE;
  m_pressedPart = PART_BODY;
  rebuildLists();
}

fsv::shell::HostStatus HomePage::statusOf(const HostRow &row) const
{
  if (!m_showStatus || row.key.empty() || row.tunneled) {
    return fsv::shell::HostStatus::Unknown;
  }
  std::map<std::wstring, bool>::const_iterator found = m_online.find(row.key);
  if (found == m_online.end()) {
    return fsv::shell::HostStatus::Unknown;
  }
  return found->second ? fsv::shell::HostStatus::Online : fsv::shell::HostStatus::Offline;
}

fsv::shell::HostListEntry HomePage::listEntry(const HostRow &row) const
{
  fsv::shell::HostListEntry entry;
  entry.title = row.title;
  entry.label = row.label;
  entry.machine = row.machine;
  entry.host = row.host;
  entry.address = row.address;
  entry.hasLastConnected = row.hasLastConnected;
  entry.lastConnected = row.lastConnected;
  entry.status = statusOf(row);
  return entry;
}

void HomePage::rebuildLists()
{
  using namespace fsv::shell;
  // Without the online status, Online and Offline would hide everything.
  StatusFilter favoriteFilter = m_showStatus ? m_favoriteFilter : StatusFilter::All;
  StatusFilter recentFilter = m_showStatus ? m_recentFilter : StatusFilter::All;
  m_cards.clear();
  m_rows.clear();
  // Home: while the address field has text the matches show even in a
  // section the user hid (homeSections()).
  bool homeSearch = m_view == VIEW_HOME && !searchQuery(fieldText()).empty();
  m_homeFavorites = shown(ShellPreferences::HomePart::Favorites) || homeSearch;
  m_homeRecent = shown(ShellPreferences::HomePart::Recent) || homeSearch;
  if (showsFavorites()) {
    // In the order chosen (the custom order by default), then searched and
    // filtered; m_cards keeps indices into m_favoriteHosts.
    std::vector<size_t> order = favoriteDisplayOrder();
    std::vector<HostListEntry> entries;
    for (size_t i = 0; i < order.size(); i++) {
      entries.push_back(listEntry(m_favoriteHosts[order[i]]));
    }
    // Home: the address field searches both lists (one field, no search box).
    std::vector<size_t> shown = filterRows(entries, m_view == VIEW_HOME ? fieldText() : m_favoriteSearch,
                                           favoriteFilter);
    for (size_t i = 0; i < shown.size(); i++) {
      m_cards.push_back(order[shown[i]]);
    }
  }
  if (showsRecent()) {
    std::vector<HostListEntry> entries;
    for (size_t i = 0; i < m_recentHosts.size(); i++) {
      entries.push_back(listEntry(m_recentHosts[i]));
    }
    m_rows = m_view == VIEW_HOME ? homeRecentRows(entries, fieldText(), m_sort)
                                 : recentPageRows(entries, m_recentSearch, recentFilter, m_sort);
  }
  if (m_view == VIEW_HOME) {
    HomeSections sections = homeSections(shown(ShellPreferences::HomePart::Favorites),
                                         shown(ShellPreferences::HomePart::Recent), homeSearch,
                                         m_cards.size(), m_rows.size());
    m_homeFavorites = sections.favorites;
    m_homeRecent = sections.recent;
    if (!m_homeFavorites) {
      m_cards.clear();
    }
    if (!m_homeRecent) {
      m_rows.clear();
    }
  }
  // The Favorites and Recent views show one page of what matches.
  m_cardsAll = m_cards;
  m_rowTotal = m_rows.size();
  if (m_view == VIEW_FAVORITES) {
    m_favoritePage = clampPage(m_favoritePage, m_cardsAll.size(), kFavoritesPerPage);
    PageRange range = pageRange(m_favoritePage, m_cardsAll.size(), kFavoritesPerPage);
    m_cards.assign(m_cardsAll.begin() + range.first, m_cardsAll.begin() + range.first + range.count);
  } else if (m_view == VIEW_RECENT) {
    m_recentPage = clampPage(m_recentPage, m_rowTotal, kRecentPerPage);
    PageRange range = pageRange(m_recentPage, m_rowTotal, kRecentPerPage);
    std::vector<size_t> page(m_rows.begin() + range.first, m_rows.begin() + range.first + range.count);
    m_rows.swap(page);
  }
  if (m_cardFocus >= m_cards.size()) {
    m_cardFocus = m_cards.empty() ? 0 : m_cards.size() - 1;
  }
  if (m_rowFocus >= m_rows.size()) {
    m_rowFocus = m_rows.empty() ? 0 : m_rows.size() - 1;
  }
  if (m_focus >= ITEM_FIRST_CARD) {
    int field = m_view == VIEW_HOME ? ITEM_ADDRESS : ITEM_SEARCH;
    if (m_focus >= ITEM_FIRST_ROW) {
      m_focus = m_rows.empty() ? field : ITEM_FIRST_ROW + static_cast<int>(m_rowFocus);
    } else {
      m_focus = m_cards.empty() ? field : ITEM_FIRST_CARD + static_cast<int>(m_cardFocus);
    }
  }
}

void HomePage::refresh()
{
  if (m_hwnd == 0) {
    return;
  }
  // A label being edited is saved before the lists are rebuilt.
  endLabelEdit(true);
  // Back on the page (or another refresh): a new connection may start.
  m_connecting = false;
  loadHosts();
  layout();
  updateOnlineStatus(fsv::shell::ProbeTrigger::Shown);
}

void HomePage::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  updateEditFonts();
  if (m_optionsView) {
    m_optionsView->setDpi(dpi);
  }
  layout();
}

void HomePage::layoutChrome(float width, float height)
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_sidebar = m_logo = m_appName = m_appSubtitle = m_navHome = m_navFavorites = m_navRecent =
    m_settings = m_listen = empty;
  // Without the status bar the panel and the content reach the bottom.
  m_statusBar = m_version = empty;
  float statusTop = height;
  if (shown(ShellPreferences::HomePart::StatusBar)) {
    statusTop = (std::max)(0.0f, height - kStatusHeight);
    m_statusBar = D2D1::RectF(0.0f, statusTop, width, height);
    float versionWidth = m_chrome.measureText(m_versionText.c_str(), kStatusTextSize);
    m_version = D2D1::RectF(kStatusPadding - 8.0f, statusTop + 4.0f,
                            kStatusPadding + kStatusIcon + 8.0f + versionWidth + 8.0f,
                            height - 4.0f);
  }
  if (width < kSidebarMinWindow) {
    return;
  }
  m_sidebar = D2D1::RectF(0.0f, 0.0f, kSidebarWidth, statusTop);
  m_logo = D2D1::RectF(kLogoLeft, kSidebarTop, kLogoLeft + kLogoSize, kSidebarTop + kLogoSize);
  float textLeft = m_logo.right + kLogoGap;
  m_appName = D2D1::RectF(textLeft, kSidebarTop - 1.0f, kSidebarWidth - 8.0f, kSidebarTop + 26.0f);
  m_appSubtitle = D2D1::RectF(textLeft, kSidebarTop + 26.0f, kSidebarWidth - 8.0f,
                              kSidebarTop + 46.0f);
  // A hidden entry leaves no gap.
  D2D1_RECT_F *nav[3] = { &m_navHome, &m_navFavorites, &m_navRecent };
  bool navShown[3] = { true, shown(ShellPreferences::HomePart::SideFavorites),
                       shown(ShellPreferences::HomePart::SideRecent) };
  float y = kNavTop;
  for (int i = 0; i < 3; i++) {
    if (!navShown[i]) {
      continue;
    }
    *nav[i] = D2D1::RectF(kNavInset, y, kSidebarWidth - kNavInset, y + kNavHeight);
    y += kNavHeight + kNavGap;
  }
  y += 2.0f * kNavDividerGap - kNavGap;
  m_settings = D2D1::RectF(kNavInset, y, kSidebarWidth - kNavInset, y + kNavHeight);
  // Listening Mode at the bottom; in a short window it stops below Settings.
  if (shown(ShellPreferences::HomePart::SideListening)) {
    float listenTop = (std::max)(statusTop - kListenHeight, m_settings.bottom + kNavDividerGap);
    m_listen = D2D1::RectF(kListenInset, listenTop + 6.0f, kSidebarWidth - kListenInset,
                           listenTop + kListenHeight - 6.0f);
  }
}

void HomePage::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  float height = m_chrome.pixelsToDips(client.bottom - client.top);
  layoutChrome(width, height);
  m_viewport = D2D1::RectF(m_sidebar.right, 0.0f, width, isEmpty(m_statusBar) ? height : m_statusBar.top);

  float left = m_viewport.left + kContentMargin;
  float right = (std::min)(m_viewport.right - kContentMargin, left + kContentMaxWidth);
  right = (std::max)(right, left + 120.0f);
  float viewportHeight = m_viewport.bottom - m_viewport.top;
  // Home without its sections (the default): the connect area alone, in a
  // narrower column in the middle of the view; while a search shows
  // results the column goes up to its usual place, the results under it.
  bool centered = m_view == VIEW_HOME && !shown(ShellPreferences::HomePart::Favorites) &&
                  !shown(ShellPreferences::HomePart::Recent);
  if (centered && right - left > kCenteredMaxWidth) {
    float middle = (m_viewport.left + m_viewport.right) / 2.0f;
    left = middle - kCenteredMaxWidth / 2.0f;
    right = middle + kCenteredMaxWidth / 2.0f;
  }

  D2D1_RECT_F empty = D2D1::RectF();
  m_field = m_connect = m_options = m_optionsPanel = empty;
  m_favoritesHeader = m_searchBox = m_filter = m_grid = empty;
  m_recentHeader = m_seeAll = m_table = m_sortName = m_sortLast = empty;
  m_pager = m_pagePrev = m_pageNext = empty;
  m_pageButtons.clear();
  m_pageButtonRects.clear();

  m_heading = D2D1::RectF(left, kHeadingTop, right, kHeadingTop + kHeadingHeight);
  m_subtitle = D2D1::RectF(left, m_heading.bottom + 2.0f, right,
                           m_heading.bottom + 2.0f + kSubtitleHeight);
  float y = kFieldTop;
  if (m_view == VIEW_HOME) {
    m_connect = D2D1::RectF(right - kConnectWidth, y, right, y + kFieldHeight);
    m_field = D2D1::RectF(left, y, m_connect.left - kConnectGap, y + kFieldHeight);
    y += kFieldHeight;
    if (m_showOptions) {
      y += kOptionsGap;
      m_options = D2D1::RectF(left, y, right, y + kOptionsHeight);
      y += kOptionsHeight;
    }
    if (m_showOptions && m_optionsExpanded && m_optionsView) {
      float padding = kOptionsDivider + kFieldRadius;
      float panelHeight = fsv::shell::optionsPanelHeight(m_optionsView->contentHeight() + padding,
                                                         viewportHeight, 0.0f, 0.0f,
                                                         kOptionsPanelMin, kOptionsPanelMax);
      m_optionsPanel = D2D1::RectF(left, y, right, y + panelHeight);
      y += panelHeight;
    }
    if (centered && !showsFavorites() && !showsRecent()) {
      // A little above the middle, where the eye expects it; never above
      // the usual place in a short window.
      float block = y - kHeadingTop;
      float shift = (std::max)(0.0f, (viewportHeight - block) * kCenteredLift - kHeadingTop);
      D2D1_RECT_F *moved[] = { &m_heading, &m_subtitle, &m_field, &m_connect, &m_options, &m_optionsPanel };
      for (D2D1_RECT_F *rect : moved) {
        if (!isEmpty(*rect)) {
          rect->top += shift;
          rect->bottom += shift;
        }
      }
      y += shift;
    }
    if (showsFavorites() || showsRecent()) {
      y += kSectionGap;
    }
  }

  // Favorites: the header with the search and the filter, then the cards.
  if (showsFavorites()) {
    m_favoritesHeader = D2D1::RectF(left, y, right, y + kSectionHeight);
    m_filter = D2D1::RectF(right - kFilterWidth, y, right, y + kSectionHeight);
    // Home has no search box: its address field searches the lists.
    if (m_view == VIEW_FAVORITES) {
      m_searchBox = D2D1::RectF(m_filter.left - kToolGap - searchWidth(tr(T::HomeFavoritesTitle), left, right), y,
                                m_filter.left - kToolGap, y + kSectionHeight);
    }
    y += kSectionHeight + kListGap;
    float column = right - left;
    m_columns = fsv::shell::gridColumns(column, fsv::shell::kFavoriteCardMinWidth,
                                        fsv::shell::kFavoriteCardGap);
    m_cardWidth = std::floor(fsv::shell::gridCardWidth(column, m_columns,
                                                       fsv::shell::kFavoriteCardGap));
    float gridHeight = m_cards.empty()
                         ? kEmptyHeight
                         : fsv::shell::gridContentHeight(static_cast<int>(m_cards.size()),
                                                         m_columns, fsv::shell::kFavoriteCardHeight,
                                                         fsv::shell::kFavoriteCardGap);
    m_grid = D2D1::RectF(left, y, right, y + gridHeight);
    y = m_grid.bottom;
    if (m_view == VIEW_FAVORITES && fsv::shell::pageCount(m_cardsAll.size(), fsv::shell::kFavoritesPerPage) > 1) {
      layoutPager(left, right, y + kPagerGap, m_cardsAll.size(), fsv::shell::kFavoritesPerPage);
      y = m_pager.bottom;
    }
    y += showsRecent() ? kRecentGap : 0.0f;
  }

  // Recent Connections: the header (with See All on Home, the search and the
  // filter on the Recent view), then the table.
  if (showsRecent()) {
    m_recentHeader = D2D1::RectF(left, y, right, y + kSectionHeight);
    if (m_view == VIEW_HOME) {
      float linkWidth = m_chrome.measureText(tr(T::HomeSeeAll), kSeeAllSize, DWRITE_FONT_WEIGHT_SEMI_BOLD) +
                        6.0f + kSeeAllIcon;
      m_seeAll = D2D1::RectF(right - linkWidth - 4.0f, y, right + 2.0f, y + kSectionHeight);
    } else {
      m_filter = D2D1::RectF(right - kFilterWidth, y, right, y + kSectionHeight);
      m_searchBox = D2D1::RectF(m_filter.left - kToolGap - searchWidth(tr(T::HomeRecentTitle), left, right), y,
                                m_filter.left - kToolGap, y + kSectionHeight);
    }
    y += kSectionHeight + kTableGap;
    float tableHeight = m_rows.empty() ? fsv::shell::kTableHeaderHeight + kTableEmptyHeight
                                       : fsv::shell::tableHeight(m_rows.size());
    m_table = D2D1::RectF(left, y, right, y + tableHeight);
    fsv::shell::TableColumns columns = fsv::shell::tableColumns(right - left);
    float headerBottom = y + fsv::shell::kTableHeaderHeight;
    m_sortName = D2D1::RectF(left + columns.name - 6.0f, y + 3.0f,
                             left + columns.name + 6.0f +
                               m_chrome.measureText(tr(T::HomeColumnName), kTableHeaderTextSize) + 6.0f +
                               kSortIcon,
                             headerBottom - 3.0f);
    m_sortLast = D2D1::RectF(left + columns.lastConnected - 6.0f, y + 3.0f,
                             left + columns.lastConnected + 6.0f +
                               m_chrome.measureText(tr(T::HomeColumnLast), kTableHeaderTextSize) + 6.0f +
                               kSortIcon,
                             headerBottom - 3.0f);
    y = m_table.bottom;
    if (m_view == VIEW_RECENT && fsv::shell::pageCount(m_rowTotal, fsv::shell::kRecentPerPage) > 1) {
      layoutPager(left, right, y + kPagerGap, m_rowTotal, fsv::shell::kRecentPerPage);
      y = m_pager.bottom;
    }
  }
  m_content = y + kBottomMargin;

  // Keeps the scroll offset inside the new content.
  m_scroll = fsv::shell::clampScroll(m_scroll, m_content, viewportHeight);
  placeEdits();
  placeOptionsView();
  placeLabelEdit();
  invalidate();
  // Cards and rows that came on screen get their first status.
  updateOnlineStatus(fsv::shell::ProbeTrigger::Timer);
}

float HomePage::searchWidth(const wchar_t *title, float left, float right)
{
  // kSearchWidth when the header has room; narrower in a narrow window, so
  // the title and its count stay readable at its left.
  float reserved = kSectionIcon + 10.0f +
                   m_chrome.measureText(title, kSectionTitleSize, DWRITE_FONT_WEIGHT_BOLD) + 7.0f +
                   m_chrome.measureText(L"(00)", kSectionTitleSize) + 16.0f;
  float room = right - left - reserved - kFilterWidth - kToolGap;
  return (std::max)(kSearchMinWidth, (std::min)(kSearchWidth, room));
}

void HomePage::placeChild(HWND child, const D2D1_RECT_F &contentRect, bool show)
{
  if (child == 0) {
    return;
  }
  D2D1_RECT_F rect = scrolled(contentRect);
  if (!show || isEmpty(contentRect)) {
    ShowWindow(child, SW_HIDE);
    return;
  }
  int left = m_chrome.dipsToPixels(rect.left);
  int top = m_chrome.dipsToPixels(rect.top);
  int width = (std::max)(0, m_chrome.dipsToPixels(rect.right) - left);
  int height = (std::max)(0, m_chrome.dipsToPixels(rect.bottom) - top);
  SetWindowPos(child, 0, left, top, width, height,
               SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
  // Only the part inside the viewport shows (never over the status bar).
  int viewTop = m_chrome.dipsToPixels(m_viewport.top);
  int viewBottom = m_chrome.dipsToPixels(m_viewport.bottom);
  if (top >= viewTop && top + height <= viewBottom) {
    SetWindowRgn(child, 0, TRUE);
  } else {
    // Scrolled (partly) out of the viewport: an empty region hides it and
    // it keeps the focus it may have.
    int clipTop = (std::min)(height, (std::max)(0, viewTop - top));
    int clipBottom = (std::max)(clipTop, (std::min)(height, viewBottom - top));
    SetWindowRgn(child, CreateRectRgn(0, clipTop, width, clipBottom), TRUE);
  }
}

void HomePage::placeEdits()
{
  // One line of text, vertically centered in the drawn box.
  HWND edits[2] = { m_edit, m_search };
  HFONT fonts[2] = { m_editFont, m_searchFont };
  const D2D1_RECT_F *boxes[2] = { &m_field, &m_searchBox };
  float insets[2] = { kFieldPadding + kFieldIcon + 12.0f, 12.0f + kSearchIcon + 10.0f };
  for (int i = 0; i < 2; i++) {
    if (edits[i] == 0) {
      continue;
    }
    const D2D1_RECT_F &box = *boxes[i];
    const wchar_t *longCue = tr(i == 0 ? T::HomePlaceholder : T::HomeSearchHint);
    float lineHeight = 16.0f;
    // Width of the long placeholder as the field draws it (GDI, its font).
    float cueWidth = 1.0e6f;
    HDC dc = GetDC(edits[i]);
    if (dc != 0) {
      HGDIOBJ old = SelectObject(dc, fonts[i]);
      TEXTMETRIC metrics;
      if (GetTextMetrics(dc, &metrics)) {
        lineHeight = m_chrome.pixelsToDips(metrics.tmHeight + 2);
      }
      SIZE extent;
      if (GetTextExtentPoint32W(dc, longCue, static_cast<int>(wcslen(longCue)), &extent)) {
        cueWidth = m_chrome.pixelsToDips(extent.cx + 4);
      }
      SelectObject(dc, old);
      ReleaseDC(edits[i], dc);
    }
    float top = std::floor((box.top + box.bottom - lineHeight) / 2.0f);
    D2D1_RECT_F rect = D2D1::RectF(box.left + insets[i], top, box.right - 10.0f, top + lineHeight);
    placeChild(edits[i], rect, !isEmpty(box));
    // The long placeholder only when it fits; else the short one.
    const wchar_t *cue = cueWidth <= rect.right - rect.left
                           ? longCue
                           : tr(i == 0 ? T::HomeShortPlaceholder : T::HomeSearchShort);
    SendMessage(edits[i], EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(cue));
  }
  if (m_search != 0) {
    m_settingSearch = true;
    std::wstring wanted = m_view == VIEW_RECENT ? m_recentSearch : m_favoriteSearch;
    if (windowText(m_search) != wanted) {
      SetWindowTextW(m_search, wanted.c_str());
    }
    m_settingSearch = false;
  }
}

void HomePage::placeOptionsView()
{
  if (!m_optionsView || m_optionsView->getHWnd() == 0) {
    return;
  }
  // Inside the border of the card, under its divider and above the rounded
  // bottom (drawn by the page).
  D2D1_RECT_F rect = D2D1::RectF(m_optionsPanel.left + 1.0f, m_optionsPanel.top + kOptionsDivider,
                                 m_optionsPanel.right - 1.0f, m_optionsPanel.bottom - kFieldRadius);
  placeChild(m_optionsView->getHWnd(), rect, m_optionsExpanded && m_view == VIEW_HOME);
}

void HomePage::scrollTo(float offset)
{
  offset = fsv::shell::clampScroll(offset, m_content, m_viewport.bottom - m_viewport.top);
  if (offset == m_scroll) {
    return;
  }
  m_scroll = offset;
  placeEdits();
  placeOptionsView();
  placeLabelEdit();
  invalidate();
  // Cards and rows scrolled into view get their first status.
  updateOnlineStatus(fsv::shell::ProbeTrigger::Timer);
}

D2D1_RECT_F HomePage::scrolled(const D2D1_RECT_F &rect) const
{
  float dy = m_viewport.top - m_scroll;
  return D2D1::RectF(rect.left, rect.top + dy, rect.right, rect.bottom + dy);
}

bool HomePage::isCard(int item) const
{
  return item >= ITEM_FIRST_CARD && item < ITEM_FIRST_ROW &&
         static_cast<size_t>(item - ITEM_FIRST_CARD) < m_cards.size();
}

bool HomePage::isRow(int item) const
{
  return item >= ITEM_FIRST_ROW && static_cast<size_t>(item - ITEM_FIRST_ROW) < m_rows.size();
}

HomePage::HostRow *HomePage::hostOf(int item)
{
  if (isCard(item)) {
    return &m_favoriteHosts[m_cards[item - ITEM_FIRST_CARD]];
  }
  if (isRow(item)) {
    return &m_recentHosts[m_rows[item - ITEM_FIRST_ROW]];
  }
  return 0;
}

const HomePage::HostRow *HomePage::hostOf(int item) const
{
  return const_cast<HomePage *>(this)->hostOf(item);
}

D2D1_RECT_F HomePage::cardRect(size_t index) const
{
  fsv::shell::GridRect rect = fsv::shell::gridCardRect(static_cast<int>(index), m_columns,
                                                       m_cardWidth, fsv::shell::kFavoriteCardHeight,
                                                       fsv::shell::kFavoriteCardGap);
  return D2D1::RectF(m_grid.left + rect.left, m_grid.top + rect.top, m_grid.left + rect.right,
                     m_grid.top + rect.bottom);
}

D2D1_RECT_F HomePage::cardStarRect(size_t index) const
{
  D2D1_RECT_F card = cardRect(index);
  float cx = card.right - 26.0f;
  float cy = card.top + 26.0f;
  return D2D1::RectF(cx - kCardStarBox / 2.0f, cy - kCardStarBox / 2.0f, cx + kCardStarBox / 2.0f,
                     cy + kCardStarBox / 2.0f);
}

D2D1_RECT_F HomePage::cardPlayRect(size_t index) const
{
  D2D1_RECT_F card = cardRect(index);
  float cx = card.right - kPlayFromRight;
  float cy = card.bottom - kCardRowFromBottom;
  return D2D1::RectF(cx - kPlayBox / 2.0f, cy - kPlayBox / 2.0f, cx + kPlayBox / 2.0f,
                     cy + kPlayBox / 2.0f);
}

D2D1_RECT_F HomePage::cardMenuRect(size_t index) const
{
  D2D1_RECT_F card = cardRect(index);
  float cx = card.right - kMenuFromRight;
  float cy = card.bottom - kCardRowFromBottom;
  return D2D1::RectF(cx - kMenuBoxWidth / 2.0f, cy - kMenuBoxHeight / 2.0f,
                     cx + kMenuBoxWidth / 2.0f, cy + kMenuBoxHeight / 2.0f);
}

D2D1_RECT_F HomePage::cardTitleRect(size_t index) const
{
  D2D1_RECT_F card = cardRect(index);
  return D2D1::RectF(card.left + kCardPadding, card.top + kCardTitleTop,
                     card.right - kCardPadding, card.top + kCardTitleTop + 25.0f);
}

D2D1_RECT_F HomePage::rowRect(size_t index) const
{
  float top = m_table.top + fsv::shell::kTableHeaderHeight +
              static_cast<float>(index) * fsv::shell::kTableRowHeight;
  return D2D1::RectF(m_table.left, top, m_table.right, top + fsv::shell::kTableRowHeight);
}

D2D1_RECT_F HomePage::rowMenuRect(size_t index) const
{
  D2D1_RECT_F row = rowRect(index);
  float cx = row.right - fsv::shell::kTableMenuWidth / 2.0f;
  float cy = (row.top + row.bottom) / 2.0f;
  return D2D1::RectF(cx - kMenuBoxWidth / 2.0f, cy - kMenuBoxHeight / 2.0f,
                     cx + kMenuBoxWidth / 2.0f, cy + kMenuBoxHeight / 2.0f);
}

D2D1_RECT_F HomePage::rowNameRect(size_t index) const
{
  D2D1_RECT_F row = rowRect(index);
  fsv::shell::TableColumns columns = fsv::shell::tableColumns(m_table.right - m_table.left);
  float left = row.left + columns.name + kTableIcon + kTableIconGap;
  if (columns.compact) {
    // The name is the first of two lines.
    return D2D1::RectF(left, row.top + 3.0f, row.left + columns.address - 12.0f,
                       row.top + 24.0f);
  }
  return D2D1::RectF(left, row.top + 7.0f, row.left + columns.address - 12.0f, row.bottom - 7.0f);
}

D2D1_RECT_F HomePage::itemRect(int item) const
{
  switch (item) {
  case ITEM_ADDRESS:
    return scrolled(m_field);
  case ITEM_CONNECT:
    return scrolled(m_connect);
  case ITEM_OPTIONS:
    return scrolled(m_options);
  case ITEM_OPTIONS_FORM:
    return scrolled(m_optionsPanel);
  case ITEM_SEARCH:
    return scrolled(m_searchBox);
  case ITEM_FILTER:
    return scrolled(m_filter);
  case ITEM_SEE_ALL:
    return scrolled(m_seeAll);
  case ITEM_SORT_NAME:
    return scrolled(m_sortName);
  case ITEM_SORT_LAST:
    return scrolled(m_sortLast);
  case ITEM_NAV_HOME:
    return m_navHome;
  case ITEM_NAV_FAVORITES:
    return m_navFavorites;
  case ITEM_NAV_RECENT:
    return m_navRecent;
  case ITEM_SETTINGS:
    return m_settings;
  case ITEM_LISTEN:
    return m_listen;
  case ITEM_VERSION:
    return m_version;
  case ITEM_PAGE_PREV:
    return scrolled(m_pagePrev);
  case ITEM_PAGE_NEXT:
    return scrolled(m_pageNext);
  default:
    if (isPageButton(item)) {
      return scrolled(m_pageButtonRects[item - ITEM_FIRST_PAGE]);
    }
    if (isCard(item)) {
      return scrolled(cardRect(item - ITEM_FIRST_CARD));
    }
    if (isRow(item)) {
      return scrolled(rowRect(item - ITEM_FIRST_ROW));
    }
    return D2D1::RectF();
  }
}

bool HomePage::isFocusable(int item) const
{
  switch (item) {
  case ITEM_ADDRESS:
  case ITEM_CONNECT:
    return m_view == VIEW_HOME;
  case ITEM_OPTIONS:
    return m_view == VIEW_HOME && m_showOptions;
  case ITEM_OPTIONS_FORM:
    return m_view == VIEW_HOME && m_optionsExpanded && m_optionsView &&
           m_optionsView->nextTabStop(0, false) != 0;
  case ITEM_SEARCH:
    return !isEmpty(m_searchBox);
  case ITEM_FILTER:
    return !isEmpty(m_filter);
  case ITEM_SEE_ALL:
    return !isEmpty(m_seeAll);
  case ITEM_SORT_NAME:
  case ITEM_SORT_LAST:
    return !isEmpty(m_table) && !m_rows.empty();
  case ITEM_NAV_HOME:
  case ITEM_NAV_FAVORITES:
  case ITEM_NAV_RECENT:
  case ITEM_SETTINGS:
  case ITEM_LISTEN:
    // Only with the panel shown, and an entry the user did not hide.
    return m_sidebar.right > 0.0f && !isEmpty(itemRect(item));
  case ITEM_VERSION:
    return !isEmpty(m_version);
  case ITEM_PAGE_PREV:
    return !isEmpty(m_pager) && const_cast<HomePage *>(this)->currentPage() > 0;
  case ITEM_PAGE_NEXT:
    return !isEmpty(m_pager) &&
           const_cast<HomePage *>(this)->currentPage() + 1 <
             fsv::shell::pageCount(m_view == VIEW_RECENT ? m_rowTotal : m_cardsAll.size(),
                                   m_view == VIEW_RECENT ? fsv::shell::kRecentPerPage
                                                         : fsv::shell::kFavoritesPerPage);
  default:
    return isCard(item) || isRow(item) || isPageButton(item);
  }
}

int HomePage::hitTest(LPARAM lParam, int *part) const
{
  float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
  float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
  if (part != 0) {
    *part = PART_BODY;
  }
  const int chrome[] = { ITEM_VERSION, ITEM_NAV_HOME, ITEM_NAV_FAVORITES, ITEM_NAV_RECENT,
                         ITEM_SETTINGS, ITEM_LISTEN };
  for (size_t i = 0; i < sizeof(chrome) / sizeof(chrome[0]); i++) {
    if (contains(itemRect(chrome[i]), x, y)) {
      return chrome[i];
    }
  }
  if (!contains(m_viewport, x, y)) {
    return ITEM_NONE;
  }
  const int fixed[] = { ITEM_ADDRESS, ITEM_CONNECT, ITEM_OPTIONS, ITEM_SEARCH, ITEM_FILTER,
                        ITEM_SEE_ALL, ITEM_SORT_NAME, ITEM_SORT_LAST };
  for (size_t i = 0; i < sizeof(fixed) / sizeof(fixed[0]); i++) {
    if ((fixed[i] < ITEM_SORT_NAME || isFocusable(fixed[i])) &&
        contains(itemRect(fixed[i]), x, y)) {
      return fixed[i];
    }
  }
  float contentY = y - m_viewport.top + m_scroll;
  if (contains(m_pager, x, contentY)) {
    if (isFocusable(ITEM_PAGE_PREV) && contains(m_pagePrev, x, contentY)) {
      return ITEM_PAGE_PREV;
    }
    if (isFocusable(ITEM_PAGE_NEXT) && contains(m_pageNext, x, contentY)) {
      return ITEM_PAGE_NEXT;
    }
    for (size_t i = 0; i < m_pageButtonRects.size(); i++) {
      if (isPageButton(ITEM_FIRST_PAGE + static_cast<int>(i)) && contains(m_pageButtonRects[i], x, contentY)) {
        return ITEM_FIRST_PAGE + static_cast<int>(i);
      }
    }
    return ITEM_NONE;
  }
  if (contains(m_grid, x, contentY)) {
    int index = fsv::shell::gridCardAt(x - m_grid.left, contentY - m_grid.top,
                                       static_cast<int>(m_cards.size()), m_columns, m_cardWidth,
                                       fsv::shell::kFavoriteCardHeight,
                                       fsv::shell::kFavoriteCardGap);
    if (index < 0) {
      return ITEM_NONE;
    }
    if (part != 0) {
      if (contains(cardStarRect(index), x, contentY)) {
        *part = PART_STAR;
      } else if (contains(cardPlayRect(index), x, contentY)) {
        *part = PART_PLAY;
      } else if (contains(cardMenuRect(index), x, contentY)) {
        *part = PART_MENU;
      }
    }
    return ITEM_FIRST_CARD + index;
  }
  if (contains(m_table, x, contentY)) {
    int index = fsv::shell::tableRowAt(contentY - m_table.top, m_rows.size());
    if (index < 0) {
      return ITEM_NONE;
    }
    if (part != 0 && contains(rowMenuRect(index), x, contentY)) {
      *part = PART_MENU;
    }
    return ITEM_FIRST_ROW + index;
  }
  return ITEM_NONE;
}

void HomePage::setHover(int item, int part)
{
  if (item != m_hover || part != m_hoverPart) {
    m_hover = item;
    m_hoverPart = part;
    invalidate();
  }
}

void HomePage::setFocusItem(int item)
{
  if (!isFocusable(item)) {
    return;
  }
  m_focus = item;
  if (item == ITEM_OPTIONS_FORM) {
    // The first option.
    SetFocus(m_optionsView->nextTabStop(0, false));
    invalidate();
    return;
  }
  if (isCard(item)) {
    m_cardFocus = item - ITEM_FIRST_CARD;
  } else if (isRow(item)) {
    m_rowFocus = item - ITEM_FIRST_ROW;
  }
  ensureVisible(item);
  if (item == ITEM_ADDRESS && m_edit != 0) {
    SetFocus(m_edit);
  } else if (item == ITEM_SEARCH && m_search != 0) {
    SetFocus(m_search);
  } else if (GetFocus() != m_hwnd) {
    SetFocus(m_hwnd);
  }
  invalidate();
}

void HomePage::moveFocus(bool forward)
{
  // Tab stops of the view, then the panel and the status bar.
  std::vector<int> stops;
  if (m_view == VIEW_HOME) {
    stops.push_back(ITEM_ADDRESS);
    stops.push_back(ITEM_CONNECT);
    if (isFocusable(ITEM_OPTIONS)) {
      stops.push_back(ITEM_OPTIONS);
    }
    if (isFocusable(ITEM_OPTIONS_FORM)) {
      stops.push_back(ITEM_OPTIONS_FORM);
    }
  }
  if (m_view != VIEW_RECENT) {
    if (isFocusable(ITEM_SEARCH)) {
      stops.push_back(ITEM_SEARCH);
    }
    if (isFocusable(ITEM_FILTER)) {
      stops.push_back(ITEM_FILTER);
    }
  }
  // The page bar follows the cards or the table it pages.
  std::vector<int> pager;
  if (isFocusable(ITEM_PAGE_PREV)) {
    pager.push_back(ITEM_PAGE_PREV);
  }
  for (size_t i = 0; i < m_pageButtons.size(); i++) {
    if (isPageButton(ITEM_FIRST_PAGE + static_cast<int>(i))) {
      pager.push_back(ITEM_FIRST_PAGE + static_cast<int>(i));
    }
  }
  if (isFocusable(ITEM_PAGE_NEXT)) {
    pager.push_back(ITEM_PAGE_NEXT);
  }
  if (!m_cards.empty()) {
    stops.push_back(ITEM_FIRST_CARD + static_cast<int>(m_cardFocus));
  }
  if (m_view == VIEW_FAVORITES) {
    stops.insert(stops.end(), pager.begin(), pager.end());
  }
  if (isFocusable(ITEM_SEE_ALL)) {
    stops.push_back(ITEM_SEE_ALL);
  }
  if (m_view == VIEW_RECENT) {
    if (isFocusable(ITEM_SEARCH)) {
      stops.push_back(ITEM_SEARCH);
    }
    if (isFocusable(ITEM_FILTER)) {
      stops.push_back(ITEM_FILTER);
    }
  }
  if (isFocusable(ITEM_SORT_NAME)) {
    stops.push_back(ITEM_SORT_NAME);
    stops.push_back(ITEM_SORT_LAST);
  }
  if (!m_rows.empty()) {
    stops.push_back(ITEM_FIRST_ROW + static_cast<int>(m_rowFocus));
  }
  if (m_view == VIEW_RECENT) {
    stops.insert(stops.end(), pager.begin(), pager.end());
  }
  for (int item = ITEM_NAV_HOME; item <= ITEM_VERSION; item++) {
    if (isFocusable(item)) {
      stops.push_back(item);
    }
  }
  HWND focus = GetFocus();
  int current = m_focus;
  if (focus == m_edit && m_edit != 0) {
    current = ITEM_ADDRESS;
  } else if (focus == m_search && m_search != 0) {
    current = ITEM_SEARCH;
  } else if (optionsHaveFocus()) {
    current = ITEM_OPTIONS_FORM;
  }
  if (isCard(current)) {
    current = ITEM_FIRST_CARD + static_cast<int>(m_cardFocus);
  } else if (isRow(current)) {
    current = ITEM_FIRST_ROW + static_cast<int>(m_rowFocus);
  }
  if (stops.empty()) {
    return;
  }
  std::vector<int>::iterator found = std::find(stops.begin(), stops.end(), current);
  size_t index = found == stops.end() ? stops.size() - 1 : found - stops.begin();
  size_t count = stops.size();
  index = forward ? (index + 1) % count : (index + count - 1) % count;
  if (stops[index] == ITEM_OPTIONS_FORM) {
    // Into the options at their first stop, or at their last one backwards.
    m_focus = ITEM_OPTIONS_FORM;
    SetFocus(m_optionsView->nextTabStop(0, !forward));
    invalidate();
    return;
  }
  setFocusItem(stops[index]);
}

void HomePage::moveInGrid(int dx, int dy)
{
  int index = isCard(m_focus) ? m_focus - ITEM_FIRST_CARD : 0;
  int count = static_cast<int>(m_cards.size());
  if (dy > 0 && m_view == VIEW_HOME && !m_rows.empty() &&
      fsv::shell::gridCell(index, m_columns).row == fsv::shell::gridRows(count, m_columns) - 1) {
    // Down from the last row of cards: into the table.
    setFocusItem(ITEM_FIRST_ROW + static_cast<int>(m_rowFocus));
    return;
  }
  int target = fsv::shell::gridMove(index, count, m_columns, dx, dy);
  if (target < 0) {
    // Up from the first row: back to the search box (the address field on
    // Home).
    setFocusItem(m_view == VIEW_HOME ? ITEM_ADDRESS : ITEM_SEARCH);
    return;
  }
  setFocusItem(ITEM_FIRST_CARD + target);
}

void HomePage::moveInTable(int delta)
{
  int index = isRow(m_focus) ? m_focus - ITEM_FIRST_ROW : 0;
  int target = fsv::shell::tableMove(index, static_cast<int>(m_rows.size()), delta);
  if (target < 0) {
    // Up from the first row: the column headers.
    setFocusItem(ITEM_SORT_NAME);
    return;
  }
  setFocusItem(ITEM_FIRST_ROW + target);
}

void HomePage::ensureContentVisible(const D2D1_RECT_F &rect)
{
  if (isEmpty(rect)) {
    return;
  }
  float viewport = m_viewport.bottom - m_viewport.top;
  float margin = rect.top <= kFieldTop ? rect.top : 12.0f;
  scrollTo(fsv::shell::scrollToShow(m_scroll, rect.top, rect.bottom, viewport, margin));
}

void HomePage::ensureVisible(int item)
{
  switch (item) {
  case ITEM_ADDRESS:
    ensureContentVisible(m_field);
    return;
  case ITEM_CONNECT:
    ensureContentVisible(m_connect);
    return;
  case ITEM_OPTIONS:
    ensureContentVisible(m_options);
    return;
  case ITEM_SEARCH:
  case ITEM_FILTER:
    ensureContentVisible(m_searchBox);
    return;
  case ITEM_SEE_ALL:
    ensureContentVisible(m_seeAll);
    return;
  case ITEM_SORT_NAME:
  case ITEM_SORT_LAST:
    ensureContentVisible(m_sortName);
    return;
  case ITEM_PAGE_PREV:
  case ITEM_PAGE_NEXT:
    ensureContentVisible(m_pager);
    return;
  default:
    if (isPageButton(item)) {
      ensureContentVisible(m_pager);
    } else if (isCard(item)) {
      ensureContentVisible(cardRect(item - ITEM_FIRST_CARD));
    } else if (isRow(item)) {
      ensureContentVisible(rowRect(item - ITEM_FIRST_ROW));
    }
  }
}

void HomePage::showView(View view, bool focusNav)
{
  int navItem = view == VIEW_HOME ? ITEM_NAV_HOME
                : view == VIEW_FAVORITES ? ITEM_NAV_FAVORITES : ITEM_NAV_RECENT;
  if (view != m_view) {
    endLabelEdit(true);
    m_view = view;
    m_scroll = 0.0f;
    m_cardFocus = 0;
    m_rowFocus = 0;
    if (m_focus < ITEM_NAV_HOME || m_focus > ITEM_VERSION) {
      m_focus = navItem;
    }
    rebuildLists();
    layout();
    updateOnlineStatus(fsv::shell::ProbeTrigger::Timer);
  }
  if (focusNav && isFocusable(navItem)) {
    setFocusItem(navItem);
  } else if (!focusNav) {
    setFocusItem(view == VIEW_HOME ? ITEM_ADDRESS : ITEM_SEARCH);
  }
  invalidate();
}

void HomePage::activate(int item)
{
  switch (item) {
  case ITEM_ADDRESS:
  case ITEM_CONNECT:
    connectFromField();
    break;
  case ITEM_OPTIONS:
    toggleOptions();
    break;
  case ITEM_SEARCH:
    if (m_search != 0) {
      SetFocus(m_search);
    }
    break;
  case ITEM_FILTER:
    showFilterMenu();
    break;
  case ITEM_SEE_ALL:
    showView(VIEW_RECENT, false);
    break;
  case ITEM_SORT_NAME:
  case ITEM_SORT_LAST:
    m_sort = fsv::shell::clickSort(m_sort, item == ITEM_SORT_NAME ? fsv::shell::SortColumn::Name
                                                                  : fsv::shell::SortColumn::LastConnected);
    // A new order starts on its first page.
    m_recentPage = 0;
    rebuildLists();
    layout();
    break;
  case ITEM_NAV_HOME:
    showView(VIEW_HOME, true);
    break;
  case ITEM_NAV_FAVORITES:
    showView(VIEW_FAVORITES, true);
    break;
  case ITEM_NAV_RECENT:
    showView(VIEW_RECENT, true);
    break;
  case ITEM_LISTEN:
    // The application refreshes every Home page (refresh()).
    m_actions->toggleListening();
    break;
  case ITEM_SETTINGS:
    PostMessage(m_shell, WM_COMMAND, IDS_TB_CONFIGURATION, 0);
    break;
  case ITEM_VERSION:
    // The shell takes lParam - 1 as the section to open.
    PostMessage(m_shell, WM_COMMAND, IDS_TB_CONFIGURATION, SETTINGS_UPDATES + 1);
    break;
  case ITEM_PAGE_PREV:
    if (currentPage() > 0) {
      setPage(currentPage() - 1);
    }
    break;
  case ITEM_PAGE_NEXT:
    if (isFocusable(ITEM_PAGE_NEXT)) {
      setPage(currentPage() + 1);
    }
    break;
  default:
  {
    if (isPageButton(item)) {
      setPage(m_pageButtons[item - ITEM_FIRST_PAGE]);
      break;
    }
    const HostRow *row = hostOf(item);
    if (row != 0) {
      std::wstring host = row->host;
      connect(host, savedConfig(host));
    }
    break;
  }
  }
}

void HomePage::focusAddress()
{
  if (m_hwnd == 0) {
    return;
  }
  // The address field is on the Home view; showView() focuses it.
  showView(VIEW_HOME, false);
  if (m_edit != 0) {
    SetFocus(m_edit);
    SendMessage(m_edit, EM_SETSEL, 0, -1);
  }
}

std::wstring HomePage::windowText(HWND hwnd)
{
  if (hwnd == 0) {
    return std::wstring();
  }
  int length = GetWindowTextLengthW(hwnd);
  if (length <= 0) {
    return std::wstring();
  }
  std::wstring text(length + 1, L'\0');
  length = GetWindowTextW(hwnd, &text[0], length + 1);
  text.resize(length > 0 ? length : 0);
  return text;
}

std::wstring HomePage::fieldText() const
{
  return windowText(m_edit);
}

void HomePage::connectFromField()
{
  // "host:N" is a display below 100 and a port from 100 on (HostAddress.h).
  std::wstring host = fsv::shell::homeFieldHost(fieldText());
  if (host.empty()) {
    // Nothing to connect to: the field takes the focus.
    if (m_edit != 0) {
      SetFocus(m_edit);
    }
    return;
  }
  // The options chosen for this connection, or the ones saved for the host.
  connect(host, m_optionsEdited ? m_connectionConfig : savedConfig(host));
}

void HomePage::connect(const std::wstring &host, const ConnectionConfig &config, bool viewOnly)
{
  // A double click or a repeated Enter must not start two sessions. After
  // the session took over (or a few seconds, when it never came) the page
  // connects again.
  DWORD now = GetTickCount();
  if (m_connecting && now - m_connectTick < kConnectGuardMs) {
    return;
  }
  m_connecting = true;
  m_connectTick = now;
  StringStorage hostName = toStorage(host);
  m_actions->connectFromHome(m_shell, &hostName, &config, viewOnly);
}

void HomePage::toggleOptions()
{
  setOptionsExpanded(!m_optionsExpanded);
}

void HomePage::setOptionsExpanded(bool expanded)
{
  if (expanded == m_optionsExpanded || m_hwnd == 0) {
    return;
  }
  if (expanded) {
    if (!m_optionsView) {
      m_optionsView.reset(new ConnectionOptionsView(m_hwnd, this));
      if (m_optionsView->getHWnd() == 0) {
        // No inline options: the dialog, as before.
        m_optionsView.reset();
        showOptionsDialog();
        return;
      }
    }
    loadOptions();
    m_optionsExpanded = true;
  } else {
    bool hadFocus = optionsHaveFocus();
    m_optionsExpanded = false;
    if (hadFocus) {
      // The row stays focused, as after Enter on it.
      m_focus = ITEM_OPTIONS;
      SetFocus(m_hwnd);
    }
  }
  layout();
}

bool HomePage::isInConnectArea(int x, int y) const
{
  if (m_view != VIEW_HOME) {
    return false;
  }
  float dx = m_chrome.pixelsToDips(x);
  float dy = m_chrome.pixelsToDips(y);
  D2D1_RECT_F top = scrolled(m_heading);
  D2D1_RECT_F bottom = scrolled(isEmpty(m_options) ? m_connect : m_options);
  D2D1_RECT_F area = D2D1::RectF(top.left, top.top, bottom.right, bottom.bottom);
  return contains(m_viewport, dx, dy) && contains(area, dx, dy);
}

void HomePage::showConnectAreaMenu(const POINT *screenPoint)
{
  POINT point;
  if (screenPoint != 0) {
    point = *screenPoint;
  } else {
    // The keyboard: below the focused button.
    D2D1_RECT_F anchor = itemRect(m_focus);
    point.x = m_chrome.dipsToPixels(anchor.left);
    point.y = m_chrome.dipsToPixels(anchor.bottom + 2.0f);
    ClientToScreen(m_hwnd, &point);
  }
  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  AppendMenuW(menu, MF_STRING | (m_showOptions ? MF_CHECKED : 0), MENU_SHOW_OPTIONS,
              tr(T::HomeMenuShowOptions));
  for (size_t i = 0; i < sizeof(kMenuParts) / sizeof(kMenuParts[0]); i++) {
    if (kMenuParts[i] == ShellPreferences::HomePart::SideFavorites) {
      AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    }
    AppendMenuW(menu, MF_STRING | (shown(kMenuParts[i]) ? MF_CHECKED : 0),
                MENU_SHOW_PART_FIRST + static_cast<int>(kMenuParts[i]), tr(menuText(kMenuParts[i])));
  }
  std::shared_ptr<bool> alive = m_alive;
  int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                               point.x, point.y, 0, m_hwnd, 0);
  DestroyMenu(menu);
  if (!*alive) {
    return;
  }
  // Every Home page follows (ShellPreferences::changedMessage()).
  if (command == MENU_SHOW_OPTIONS) {
    ShellPreferences::setShowConnectionOptions(!m_showOptions);
  } else if (command >= MENU_SHOW_PART_FIRST &&
             command < MENU_SHOW_PART_FIRST + static_cast<int>(ShellPreferences::HomePart::Count)) {
    ShellPreferences::HomePart part = static_cast<ShellPreferences::HomePart>(command - MENU_SHOW_PART_FIRST);
    ShellPreferences::setShowHomePart(part, !shown(part));
  }
}

bool HomePage::isInCustomizableArea(int x, int y) const
{
  float dx = m_chrome.pixelsToDips(x);
  float dy = m_chrome.pixelsToDips(y);
  if (contains(m_sidebar, dx, dy) || contains(m_statusBar, dx, dy)) {
    return true;
  }
  if (!contains(m_viewport, dx, dy)) {
    return false;
  }
  return contains(scrolled(m_favoritesHeader), dx, dy) || contains(scrolled(m_recentHeader), dx, dy);
}

void HomePage::loadHomeParts()
{
  for (size_t i = 0; i < kHomePartCount; i++) {
    m_showPart[i] = ShellPreferences::showHomePart(static_cast<ShellPreferences::HomePart>(i));
  }
}

bool HomePage::shown(ShellPreferences::HomePart part) const
{
  size_t index = static_cast<size_t>(part);
  return index >= kHomePartCount || m_showPart[index];
}

bool HomePage::showsFavorites() const
{
  return m_view == VIEW_FAVORITES || (m_view == VIEW_HOME && m_homeFavorites);
}

bool HomePage::showsRecent() const
{
  return m_view == VIEW_RECENT || (m_view == VIEW_HOME && m_homeRecent);
}

void HomePage::applyPreferences()
{
  // The parts of Home: the lists of the view follow, and a view whose entry
  // left the side panel gives way to Home.
  loadHomeParts();
  if (m_dragging) {
    endDrag(false);
  }
  m_favoriteOrder = ShellPreferences::loadFavoriteOrder();
  fsv::shell::FavoriteSort sort = ShellPreferences::favoriteSort();
  if (sort != m_favoriteSort) {
    m_favoritePage = 0;
  }
  m_favoriteSort = sort;
  if ((m_view == VIEW_FAVORITES && !shown(ShellPreferences::HomePart::SideFavorites)) ||
      (m_view == VIEW_RECENT && !shown(ShellPreferences::HomePart::SideRecent))) {
    showView(VIEW_HOME, false);
  }
  if (!isFocusable(m_focus) && !isCard(m_focus) && !isRow(m_focus)) {
    m_focus = m_view == VIEW_HOME ? ITEM_ADDRESS : ITEM_SEARCH;
  }
  rebuildLists();
  bool show = ShellPreferences::showConnectionOptions();
  if (show == m_showOptions) {
    layout();
    invalidate();
    return;
  }
  if (!show) {
    // The row and its panel go; the keyboard focus leaves them.
    if (m_optionsExpanded) {
      setOptionsExpanded(false);
    }
    if (m_focus == ITEM_OPTIONS || m_focus == ITEM_OPTIONS_FORM) {
      m_focus = ITEM_CONNECT;
    }
  }
  m_showOptions = show;
  layout();
  invalidate();
}

void HomePage::loadOptions()
{
  // Like the Options button of the former login dialog: the options of the
  // next connection, starting from the ones saved for the host in the field.
  if (!m_optionsEdited) {
    m_connectionConfig = savedConfig(fsv::shell::homeFieldHost(fieldText()));
  }
  if (m_optionsView) {
    m_optionsView->load(&m_connectionConfig, false);
  }
}

void HomePage::onOptionsChanged()
{
  // Every change applies to the next connection typed in the field, like
  // OK in the Options dialog.
  if (m_optionsView) {
    m_optionsView->save(&m_connectionConfig);
    m_optionsEdited = true;
  }
}

bool HomePage::onOptionsKey(HWND control, WPARAM key)
{
  if (GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) {
    return false;
  }
  switch (key) {
  case VK_TAB:
  {
    bool backward = GetKeyState(VK_SHIFT) < 0;
    HWND next = m_optionsView->nextTabStop(control, backward);
    if (next != 0) {
      SetFocus(next);
    } else {
      // Out of the options: the search box, or back to the row.
      moveFocus(!backward);
    }
    return true;
  }
  case VK_ESCAPE:
    setOptionsExpanded(false);
    return true;
  }
  return false;
}

bool HomePage::optionsHaveFocus() const
{
  return m_optionsView && m_optionsView->contains(GetFocus());
}

void HomePage::showOptionsDialog()
{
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

void HomePage::toggleFavorite(const std::wstring &host)
{
  // The stored favorites decide, not the card: a session toolbar may have
  // changed them since the page was drawn.
  StringStorage hostName = toStorage(host);
  m_favorites.load();
  ConnectionFavorites::ToggleResult result = m_favorites.toggle(hostName.getString());
  if (result == ConnectionFavorites::TOGGLE_ADDED || result == ConnectionFavorites::TOGGLE_REMOVED) {
    m_favorites.save();
    // The other Home pages and the star of the sessions of this computer.
    FavoritesSync::notifyChanged();
  } else if (result == ConnectionFavorites::TOGGLE_FULL) {
    MessageBeep(MB_ICONWARNING);
  }
  refresh();
}

void HomePage::showHostMenu(int item, const POINT *screenPoint)
{
  const HostRow *found = hostOf(item);
  if (found == 0) {
    return;
  }
  HostRow row = *found;
  setFocusItem(item);
  POINT point;
  UINT align = TPM_LEFTALIGN;
  if (screenPoint != 0) {
    point = *screenPoint;
  } else {
    // The menu button or the keyboard: below the menu button, right aligned
    // with it, kept inside the viewport.
    D2D1_RECT_F button = scrolled(isCard(item) ? cardMenuRect(item - ITEM_FIRST_CARD)
                                               : rowMenuRect(item - ITEM_FIRST_ROW));
    float bottom = (std::max)(m_viewport.top, (std::min)(button.bottom + 2.0f, m_viewport.bottom));
    point.x = m_chrome.dipsToPixels(button.right);
    point.y = m_chrome.dipsToPixels(bottom);
    ClientToScreen(m_hwnd, &point);
    align = TPM_RIGHTALIGN;
  }

  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  AppendMenuW(menu, MF_STRING, MENU_CONNECT, tr(T::HomeMenuConnect));
  SetMenuDefaultItem(menu, MENU_CONNECT, FALSE);
  AppendMenuW(menu, MF_STRING, MENU_VIEW_ONLY, tr(T::HomeMenuViewOnly));
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  AppendMenuW(menu, MF_STRING, MENU_FAVORITE, row.favorite ? tr(T::HomeMenuRemoveFavorite) : tr(T::HomeMenuAddFavorite));
  if (!row.key.empty()) {
    // The nickname: shown as the name of the computer and found by the search.
    AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    AppendMenuW(menu, MF_STRING, MENU_EDIT_LABEL, row.label.empty() ? tr(T::HomeMenuSetLabel) : tr(T::HomeMenuEditLabel));
    if (!row.label.empty()) {
      AppendMenuW(menu, MF_STRING, MENU_CLEAR_LABEL, tr(T::HomeMenuClearLabel));
    }
  }
  // A favorite card in the custom order: the keyboard way to drag it.
  if (isCard(item) && canReorder() && m_cards.size() > 1) {
    size_t index = static_cast<size_t>(item - ITEM_FIRST_CARD);
    size_t count = m_cards.size();
    size_t columns = static_cast<size_t>((std::max)(1, m_columns));
    AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    const UINT moves[4] = { MENU_MOVE_LEFT, MENU_MOVE_RIGHT, MENU_MOVE_UP, MENU_MOVE_DOWN };
    const T texts[4] = { T::HomeMenuMoveLeft, T::HomeMenuMoveRight, T::HomeMenuMoveUp, T::HomeMenuMoveDown };
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };
    for (int i = 0; i < 4; i++) {
      bool can = fsv::shell::keyboardMoveSlot(index, count, columns, dx[i], dy[i]) != index;
      AppendMenuW(menu, MF_STRING | (can ? 0 : MF_GRAYED), moves[i], tr(texts[i]));
    }
  }
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  AppendMenuW(menu, MF_STRING, MENU_COPY_ADDRESS, tr(T::HomeMenuCopyAddress));
  if (row.inHistory) {
    AppendMenuW(menu, MF_STRING, MENU_REMOVE_RECENT, tr(T::HomeMenuRemoveRecent));
  }
  // Modified for FarSightVNC on 2026-12-24: Lucide icons in the menu.
  MenuIcons icons(m_chrome.getDpi());
  icons.set(menu, MENU_CONNECT, IDR_LUCIDE_LOG_IN);
  icons.set(menu, MENU_VIEW_ONLY, IDR_LUCIDE_EYE);
  icons.set(menu, MENU_FAVORITE, row.favorite ? IDR_LUCIDE_STAR_OFF : IDR_LUCIDE_STAR);
  icons.set(menu, MENU_EDIT_LABEL, IDR_LUCIDE_PENCIL);
  icons.set(menu, MENU_CLEAR_LABEL, IDR_LUCIDE_ERASER);
  icons.set(menu, MENU_COPY_ADDRESS, IDR_LUCIDE_COPY);
  icons.set(menu, MENU_REMOVE_RECENT, IDR_LUCIDE_TRASH);

  std::shared_ptr<bool> alive = m_alive;
  int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY | align,
                               point.x, point.y, 0, m_hwnd, 0);
  DestroyMenu(menu);
  if (!*alive) {
    return;
  }

  switch (command) {
  case MENU_CONNECT:
    connect(row.host, savedConfig(row.host));
    return;
  case MENU_VIEW_ONLY:
    connect(row.host, savedConfig(row.host), true);
    return;
  case MENU_FAVORITE:
    toggleFavorite(row.host);
    return;
  case MENU_EDIT_LABEL:
    beginLabelEdit(item);
    return;
  case MENU_CLEAR_LABEL:
    saveLabel(row.key, std::wstring());
    return;
  case MENU_COPY_ADDRESS:
    copyText(row.address.empty() ? row.host : row.address);
    return;
  case MENU_MOVE_LEFT:
  case MENU_MOVE_RIGHT:
  case MENU_MOVE_UP:
  case MENU_MOVE_DOWN:
    if (isCard(item)) {
      moveCardBy(item - ITEM_FIRST_CARD, command == MENU_MOVE_LEFT ? -1 : command == MENU_MOVE_RIGHT ? 1 : 0,
                 command == MENU_MOVE_UP ? -1 : command == MENU_MOVE_DOWN ? 1 : 0);
    }
    return;
  case MENU_REMOVE_RECENT:
  {
    StringStorage hostName = toStorage(row.host);
    ConnectionHistory *history = ViewerConfig::getInstance()->getConnectionHistory();
    m_favorites.load();
    // A favorite keeps its saved options; other hosts lose them with the entry.
    history->removeEntry(hostName.getString(), !m_favorites.contains(hostName.getString()));
    refresh();
    return;
  }
  }
}

void HomePage::copyText(const std::wstring &text)
{
  if (text.empty() || !OpenClipboard(m_hwnd)) {
    return;
  }
  EmptyClipboard();
  size_t bytes = (text.size() + 1) * sizeof(wchar_t);
  HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
  void *target = data != 0 ? GlobalLock(data) : 0;
  if (target != 0) {
    memcpy(target, text.c_str(), bytes);
    GlobalUnlock(data);
    if (SetClipboardData(CF_UNICODETEXT, data) != 0) {
      data = 0;
    }
  }
  if (data != 0) {
    GlobalFree(data);
  }
  CloseClipboard();
}

void HomePage::showFilterMenu()
{
  using fsv::shell::StatusFilter;
  StatusFilter &filter = statusFilter();
  D2D1_RECT_F button = itemRect(ITEM_FILTER);
  POINT point = { m_chrome.dipsToPixels(button.right), m_chrome.dipsToPixels(button.bottom + 4.0f) };
  ClientToScreen(m_hwnd, &point);
  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  // Online and Offline need the online status (a setting).
  UINT status = m_showStatus ? MF_ENABLED : MF_GRAYED;
  AppendMenuW(menu, MF_STRING, MENU_FILTER_ALL, tr(T::HomeFilterAll));
  AppendMenuW(menu, MF_STRING | status, MENU_FILTER_ONLINE, tr(T::HomeFilterOnline));
  AppendMenuW(menu, MF_STRING | status, MENU_FILTER_OFFLINE, tr(T::HomeFilterOffline));
  StatusFilter shown = m_showStatus ? filter : StatusFilter::All;
  UINT checked = shown == StatusFilter::Online ? MENU_FILTER_ONLINE
                 : shown == StatusFilter::Offline ? MENU_FILTER_OFFLINE : MENU_FILTER_ALL;
  CheckMenuRadioItem(menu, MENU_FILTER_ALL, MENU_FILTER_OFFLINE, checked, MF_BYCOMMAND);
  // The favorites: the order of the cards, the custom one by default.
  bool favorites = m_view != VIEW_RECENT;
  if (favorites) {
    AppendMenuW(menu, MF_SEPARATOR, 0, 0);
    AppendMenuW(menu, MF_STRING, MENU_SORT_CUSTOM, tr(T::HomeSortCustom));
    AppendMenuW(menu, MF_STRING, MENU_SORT_NAME, tr(T::HomeSortName));
    AppendMenuW(menu, MF_STRING, MENU_SORT_LAST, tr(T::HomeSortLast));
    UINT sorted = m_favoriteSort == fsv::shell::FavoriteSort::Name ? MENU_SORT_NAME
                  : m_favoriteSort == fsv::shell::FavoriteSort::LastConnected ? MENU_SORT_LAST
                  : MENU_SORT_CUSTOM;
    CheckMenuRadioItem(menu, MENU_SORT_CUSTOM, MENU_SORT_LAST, sorted, MF_BYCOMMAND);
  }
  m_focus = ITEM_FILTER;
  if (GetFocus() != m_hwnd) {
    SetFocus(m_hwnd);
  }
  invalidate();
  std::shared_ptr<bool> alive = m_alive;
  int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RIGHTALIGN,
                               point.x, point.y, 0, m_hwnd, 0);
  DestroyMenu(menu);
  if (!*alive || command == 0) {
    return;
  }
  if (command >= MENU_SORT_CUSTOM && command <= MENU_SORT_LAST) {
    // Every Home page follows (ShellPreferences::changedMessage()).
    ShellPreferences::setFavoriteSort(command == MENU_SORT_NAME ? fsv::shell::FavoriteSort::Name
                                      : command == MENU_SORT_LAST ? fsv::shell::FavoriteSort::LastConnected
                                      : fsv::shell::FavoriteSort::Custom);
    return;
  }
  statusFilter() = command == MENU_FILTER_ONLINE ? StatusFilter::Online
                   : command == MENU_FILTER_OFFLINE ? StatusFilter::Offline : StatusFilter::All;
  m_cardFocus = 0;
  m_rowFocus = 0;
  // The filter applies to the whole list: its first page.
  currentPage() = 0;
  rebuildLists();
  layout();
}

size_t &HomePage::currentPage()
{
  return m_view == VIEW_RECENT ? m_recentPage : m_favoritePage;
}

size_t HomePage::pageFirst() const
{
  return m_view == VIEW_FAVORITES ? m_favoritePage * fsv::shell::kFavoritesPerPage : 0;
}

bool HomePage::isPageButton(int item) const
{
  if (item < ITEM_FIRST_PAGE || item >= ITEM_FIRST_CARD) {
    return false;
  }
  size_t index = static_cast<size_t>(item - ITEM_FIRST_PAGE);
  return index < m_pageButtons.size() && m_pageButtons[index] != fsv::shell::kPageGap;
}

void HomePage::setPage(size_t page)
{
  if (m_view == VIEW_HOME || page == currentPage()) {
    return;
  }
  bool pagerFocused = m_focus == ITEM_PAGE_PREV || m_focus == ITEM_PAGE_NEXT || isPageButton(m_focus);
  endLabelEdit(true);
  currentPage() = page;
  m_cardFocus = 0;
  m_rowFocus = 0;
  rebuildLists();
  layout();
  if (pagerFocused) {
    // The keyboard stays on the page bar, on the number of the new page.
    m_focus = isFocusable(m_focus) && !isPageButton(m_focus) ? m_focus : ITEM_PAGE_PREV;
    for (size_t i = 0; i < m_pageButtons.size(); i++) {
      if (m_pageButtons[i] == currentPage()) {
        m_focus = ITEM_FIRST_PAGE + static_cast<int>(i);
      }
    }
    ensureVisible(m_focus);
  } else {
    // The new page from its top.
    const D2D1_RECT_F &header = m_view == VIEW_RECENT ? m_recentHeader : m_favoritesHeader;
    scrollTo((std::max)(0.0f, header.top - 16.0f));
  }
  updateOnlineStatus(fsv::shell::ProbeTrigger::Shown);
  invalidate();
}

void HomePage::layoutPager(float left, float right, float top, size_t total, size_t perPage)
{
  using namespace fsv::shell;
  size_t page = clampPage(currentPage(), total, perPage);
  size_t pages = pageCount(total, perPage);
  PageRange range = pageRange(page, total, perPage);
  wchar_t text[96];
  swprintf_s(text, tr(T::HomePageRange), static_cast<unsigned>(range.first + 1),
             static_cast<unsigned>(range.first + range.count), static_cast<unsigned>(total));
  m_pagerText = text;
  m_pager = D2D1::RectF(left, top, right, top + kPagerHeight);
  m_pageButtons = pageButtons(page, pages);
  // Right aligned: Previous, the numbers, Next.
  std::vector<float> widths;
  float width = 2.0f * kPagerButton;
  for (size_t number : m_pageButtons) {
    float w = kPagerButton;
    if (number == kPageGap) {
      w = 22.0f;
    } else {
      std::wstring label = std::to_wstring(number + 1);
      w = (std::max)(kPagerButton, m_chrome.measureText(label.c_str(), kPagerTextSize) + 18.0f);
    }
    widths.push_back(w);
    width += w;
  }
  width += kPagerSpacing * static_cast<float>(m_pageButtons.size() + 1);
  float x = (std::max)(left, right - width);
  float buttonTop = top + 1.0f;
  float buttonBottom = top + kPagerHeight - 1.0f;
  m_pagePrev = D2D1::RectF(x, buttonTop, x + kPagerButton, buttonBottom);
  x = m_pagePrev.right + kPagerSpacing;
  for (size_t i = 0; i < m_pageButtons.size(); i++) {
    m_pageButtonRects.push_back(D2D1::RectF(x, buttonTop, x + widths[i], buttonBottom));
    x += widths[i] + kPagerSpacing;
  }
  m_pageNext = D2D1::RectF(x, buttonTop, x + kPagerButton, buttonBottom);
}

void HomePage::paintPager()
{
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F bar = scrolled(m_pager);
  bool focused = GetFocus() == m_hwnd;
  // "25-48 of 130" at the left, when it does not run into the buttons.
  D2D1_RECT_F prev = scrolled(m_pagePrev);
  if (prev.left - bar.left > m_chrome.measureText(m_pagerText.c_str(), kPagerTextSize) + 12.0f) {
    m_chrome.drawText(m_pagerText.c_str(), D2D1::RectF(bar.left + 2.0f, bar.top, prev.left - 8.0f, bar.bottom),
                      theme.mutedText, kPagerTextSize);
  }
  auto button = [&](int item, const D2D1_RECT_F &rect, bool current, bool enabled) {
    ThemeColor fill = current ? theme.selected : theme.field;
    if (enabled && m_pressed == item) {
      fill = theme.pressed;
    } else if (enabled && m_hover == item) {
      fill = current ? theme.selectedHover : theme.hover;
    }
    m_chrome.fillRoundRect(rect, kToolRadius, fill);
    m_chrome.drawRoundRect(inflate(rect, -0.5f), kToolRadius, current ? theme.accent : theme.fieldBorder, 1.0f);
    if (focused && m_focus == item) {
      paintFocusRing(rect, kToolRadius);
    }
  };
  bool hasPrev = isFocusable(ITEM_PAGE_PREV);
  bool hasNext = isFocusable(ITEM_PAGE_NEXT);
  button(ITEM_PAGE_PREV, prev, false, hasPrev);
  paintIcon(IDR_LUCIDE_ARROW_LEFT, 0xE72B, centeredIn(prev, 16.0f), hasPrev ? theme.text : theme.mutedText, 14.0f);
  D2D1_RECT_F next = scrolled(m_pageNext);
  button(ITEM_PAGE_NEXT, next, false, hasNext);
  paintIcon(IDR_LUCIDE_ARROW_RIGHT, kGlyphForward, centeredIn(next, 16.0f), hasNext ? theme.text : theme.mutedText,
            14.0f);
  for (size_t i = 0; i < m_pageButtons.size(); i++) {
    D2D1_RECT_F rect = scrolled(m_pageButtonRects[i]);
    if (m_pageButtons[i] == fsv::shell::kPageGap) {
      m_chrome.drawText(L"\x2026", rect, theme.mutedText, kPagerTextSize, DWRITE_FONT_WEIGHT_NORMAL,
                        DWRITE_TEXT_ALIGNMENT_CENTER);
      continue;
    }
    bool current = m_pageButtons[i] == currentPage();
    int item = ITEM_FIRST_PAGE + static_cast<int>(i);
    button(item, rect, current, true);
    std::wstring label = std::to_wstring(m_pageButtons[i] + 1);
    m_chrome.drawText(label.c_str(), rect, current ? theme.selectedText : theme.text, kPagerTextSize,
                      current ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
                      DWRITE_TEXT_ALIGNMENT_CENTER);
  }
}

std::vector<size_t> HomePage::favoriteDisplayOrder() const
{
  std::vector<std::wstring> keys;
  for (size_t i = 0; i < m_favoriteHosts.size(); i++) {
    keys.push_back(m_favoriteHosts[i].orderKey);
  }
  std::vector<size_t> order = fsv::shell::applyFavoriteOrder(keys, m_favoriteOrder);
  if (m_favoriteSort == fsv::shell::FavoriteSort::Custom) {
    return order;
  }
  // By name (A to Z) or by the last connection (newest first), from the
  // custom order for the ties.
  std::vector<fsv::shell::HostListEntry> entries;
  std::vector<size_t> rows;
  for (size_t i = 0; i < m_favoriteHosts.size(); i++) {
    entries.push_back(listEntry(m_favoriteHosts[i]));
  }
  fsv::shell::SortOrder sort = { m_favoriteSort == fsv::shell::FavoriteSort::Name
                                   ? fsv::shell::SortColumn::Name : fsv::shell::SortColumn::LastConnected,
                                 m_favoriteSort == fsv::shell::FavoriteSort::LastConnected };
  return fsv::shell::sortRows(entries, order, sort);
}

bool HomePage::canReorder() const
{
  // The cards follow the custom order only when it is the order chosen.
  return m_favoriteSort == fsv::shell::FavoriteSort::Custom && !m_cards.empty();
}

void HomePage::moveCard(size_t index, size_t slot)
{
  // A card of the page moves among the cards of the page (a drop); in the
  // whole list that is the same place.
  moveListedCard(pageFirst() + index, pageFirst() + slot);
}

void HomePage::moveListedCard(size_t index, size_t slot)
{
  if (!canReorder() || index >= m_cardsAll.size()) {
    return;
  }
  std::vector<std::wstring> all;
  std::vector<size_t> order = favoriteDisplayOrder();
  for (size_t i = 0; i < order.size(); i++) {
    all.push_back(m_favoriteHosts[order[i]].orderKey);
  }
  // Every card that matches, on every page.
  std::vector<std::wstring> shown;
  for (size_t i = 0; i < m_cardsAll.size(); i++) {
    shown.push_back(m_favoriteHosts[m_cardsAll[i]].orderKey);
  }
  std::wstring key = shown[index];
  std::vector<std::wstring> next = fsv::shell::moveFavorite(all, shown, index, slot);
  if (next == all) {
    return;
  }
  m_favoriteOrder = next;
  rebuildLists();
  // The page of the card that moved (Alt+arrows across a page edge), and the
  // focus stays on it.
  for (size_t i = 0; i < m_cardsAll.size(); i++) {
    if (m_favoriteHosts[m_cardsAll[i]].orderKey == key) {
      if (m_view == VIEW_FAVORITES && fsv::shell::pageOf(i, fsv::shell::kFavoritesPerPage) != m_favoritePage) {
        m_favoritePage = fsv::shell::pageOf(i, fsv::shell::kFavoritesPerPage);
        rebuildLists();
      }
      break;
    }
  }
  for (size_t i = 0; i < m_cards.size(); i++) {
    if (m_favoriteHosts[m_cards[i]].orderKey == key) {
      m_cardFocus = i;
      if (isCard(m_focus)) {
        m_focus = ITEM_FIRST_CARD + static_cast<int>(i);
      }
      break;
    }
  }
  layout();
  if (isCard(m_focus)) {
    ensureVisible(m_focus);
  }
  // Saved last: every Home page reloads it (ShellPreferences::changedMessage()).
  ShellPreferences::saveFavoriteOrder(next);
}

void HomePage::moveCardBy(size_t index, int dx, int dy)
{
  // In the whole list, so a card at the edge of a page goes to the next or
  // the previous page.
  size_t columns = static_cast<size_t>((std::max)(1, m_columns));
  size_t listed = pageFirst() + index;
  size_t slot = fsv::shell::keyboardMoveSlot(listed, m_cardsAll.size(), columns, dx, dy);
  if (slot == listed) {
    MessageBeep(MB_OK);
    return;
  }
  m_focusCues = true;
  moveListedCard(listed, slot);
}

void HomePage::updateDrag(LPARAM lParam)
{
  m_dragPoint.x = static_cast<short>(LOWORD(lParam));
  m_dragPoint.y = static_cast<short>(HIWORD(lParam));
  SetCursor(LoadCursor(0, IDC_SIZEALL));
  float x = m_chrome.pixelsToDips(m_dragPoint.x);
  float y = m_chrome.pixelsToDips(m_dragPoint.y);
  float contentY = y - m_viewport.top + m_scroll;
  size_t slot = fsv::shell::gridDropSlot(x - m_grid.left, contentY - m_grid.top, m_cards.size(),
                                         static_cast<size_t>((std::max)(1, m_columns)), m_cardWidth,
                                         fsv::shell::kFavoriteCardHeight, fsv::shell::kFavoriteCardGap);
  if (slot != m_dropSlot) {
    m_dropSlot = slot;
    invalidate();
  }
  // Near the top or the bottom of the viewport the content scrolls.
  int direction = y < m_viewport.top + kDragScrollBand ? -1
                  : y > m_viewport.bottom - kDragScrollBand ? 1 : 0;
  if (direction != m_dragScroll) {
    m_dragScroll = direction;
    if (direction != 0) {
      SetTimer(m_hwnd, kDragScrollTimer, kDragScrollMs, 0);
    } else {
      KillTimer(m_hwnd, kDragScrollTimer);
    }
  }
}

void HomePage::onDragScroll()
{
  if (!m_dragging || m_dragScroll == 0) {
    KillTimer(m_hwnd, kDragScrollTimer);
    return;
  }
  scrollTo(m_scroll + m_dragScroll * kDragScrollStep);
  // The slot under the pointer changes with the content.
  updateDrag(MAKELPARAM(m_dragPoint.x, m_dragPoint.y));
}

void HomePage::endDrag(bool drop)
{
  bool dragging = m_dragging;
  size_t from = m_dragCard >= 0 ? static_cast<size_t>(m_dragCard) : 0;
  size_t slot = m_dropSlot;
  m_dragging = false;
  m_dragCard = -1;
  m_dragScroll = 0;
  KillTimer(m_hwnd, kDragScrollTimer);
  if (GetCapture() == m_hwnd) {
    ReleaseCapture();
  }
  invalidate();
  if (drop && dragging) {
    m_focus = ITEM_FIRST_CARD + static_cast<int>(from);
    moveCard(from, slot);
  }
}
std::wstring &HomePage::searchText()
{
  return m_view == VIEW_RECENT ? m_recentSearch : m_favoriteSearch;
}

fsv::shell::StatusFilter &HomePage::statusFilter()
{
  return m_view == VIEW_RECENT ? m_recentFilter : m_favoriteFilter;
}

void HomePage::onSearchChanged()
{
  std::wstring text = windowText(m_search);
  if (text == searchText()) {
    return;
  }
  searchText() = text;
  endLabelEdit(true);
  m_cardFocus = 0;
  m_rowFocus = 0;
  // The search looks at every page: its results start on their first page.
  currentPage() = 0;
  rebuildLists();
  layout();
}

LRESULT CALLBACK HomePage::labelEditProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  HomePage *page = reinterpret_cast<HomePage *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  WNDPROC baseProc = page->m_labelEditBaseProc;
  switch (message) {
  case WM_KEYDOWN:
    if (wParam == VK_RETURN || wParam == VK_TAB) {
      page->endLabelEdit(true);
      return 0;
    }
    if (wParam == VK_ESCAPE) {
      page->endLabelEdit(false);
      return 0;
    }
    break;
  case WM_CHAR:
    // Handled on WM_KEYDOWN: no beep.
    if (wParam == L'\r' || wParam == L'\t' || wParam == 0x1B) {
      return 0;
    }
    break;
  }
  return CallWindowProc(baseProc, hwnd, message, wParam, lParam);
}

void HomePage::beginLabelEdit(int item)
{
  const HostRow *row = hostOf(item);
  if (row == 0 || row->key.empty()) {
    return;
  }
  std::wstring label = row->label;
  std::wstring key = row->key;
  endLabelEdit(true);
  ensureVisible(item);
  m_labelEdit = CreateWindowExW(0, L"EDIT", label.c_str(), WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0,
                                m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_labelEdit == 0) {
    return;
  }
  m_labelKey = key;
  m_labelOnRow = isRow(item);
  SetWindowLongPtr(m_labelEdit, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  m_labelEditBaseProc = reinterpret_cast<WNDPROC>(
    SetWindowLongPtr(m_labelEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(labelEditProc)));
  SendMessage(m_labelEdit, EM_LIMITTEXT, 64, 0);
  SendMessage(m_labelEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::HomeLabelCue)));
  if (m_labelFont != 0) {
    DeleteObject(m_labelFont);
  }
  float size = m_labelOnRow ? kTableTextSize : kCardTitleSize;
  m_labelFont = CreateFontW(-m_chrome.dipsToPixels(size), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                            currentTheme().fontFamily);
  SendMessage(m_labelEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_labelFont), FALSE);
  SendMessage(m_labelEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
  Theme::applyControlTheme(m_labelEdit);
  m_focus = item;
  placeLabelEdit();
  SetFocus(m_labelEdit);
  SendMessage(m_labelEdit, EM_SETSEL, 0, -1);
  invalidate();
}

void HomePage::placeLabelEdit()
{
  if (m_labelEdit == 0) {
    return;
  }
  D2D1_RECT_F box = D2D1::RectF();
  if (m_labelOnRow) {
    for (size_t i = 0; i < m_rows.size(); i++) {
      if (m_recentHosts[m_rows[i]].key == m_labelKey) {
        box = rowNameRect(i);
        break;
      }
    }
  } else {
    for (size_t i = 0; i < m_cards.size(); i++) {
      if (m_favoriteHosts[m_cards[i]].key == m_labelKey) {
        box = cardTitleRect(i);
        break;
      }
    }
  }
  float lineHeight = 18.0f;
  HDC dc = GetDC(m_labelEdit);
  if (dc != 0) {
    HGDIOBJ old = SelectObject(dc, m_labelFont);
    TEXTMETRIC metrics;
    if (GetTextMetrics(dc, &metrics)) {
      lineHeight = m_chrome.pixelsToDips(metrics.tmHeight + 2);
    }
    SelectObject(dc, old);
    ReleaseDC(m_labelEdit, dc);
  }
  float top = std::floor((box.top + box.bottom - lineHeight) / 2.0f);
  D2D1_RECT_F rect = D2D1::RectF(box.left + 6.0f, top, box.right - 6.0f, top + lineHeight);
  placeChild(m_labelEdit, rect, !isEmpty(box));
  if (!isEmpty(box)) {
    SetWindowPos(m_labelEdit, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  }
}

void HomePage::endLabelEdit(bool save)
{
  if (m_labelEdit == 0) {
    return;
  }
  // Cleared first: destroying the field sends EN_KILLFOCUS, which calls this
  // again.
  HWND edit = m_labelEdit;
  m_labelEdit = 0;
  bool hadFocus = GetFocus() == edit;
  std::wstring text = windowText(edit);
  if (hadFocus) {
    // The focus goes back to the page before the field disappears.
    SetFocus(m_hwnd);
  }
  DestroyWindow(edit);
  size_t first = text.find_first_not_of(L" \t");
  size_t last = text.find_last_not_of(L" \t");
  text = first == std::wstring::npos ? std::wstring() : text.substr(first, last - first + 1);
  std::wstring key = m_labelKey;
  m_labelKey.clear();
  if (save) {
    saveLabel(key, text);
  }
  invalidate();
}

void HomePage::saveLabel(const std::wstring &key, const std::wstring &label)
{
  StringStorage keyName = toStorage(key);
  StringStorage labelText = toStorage(label);
  HostMetadata().setLabel(keyName.getString(), labelText.getString());
  std::vector<HostRow> *lists[2] = { &m_favoriteHosts, &m_recentHosts };
  for (int l = 0; l < 2; l++) {
    for (size_t i = 0; i < lists[l]->size(); i++) {
      if ((*lists[l])[i].key == key) {
        (*lists[l])[i].label = label;
        updateRowTexts((*lists[l])[i]);
      }
    }
  }
  // The name may now sort or match differently.
  rebuildLists();
  layout();
}

void HomePage::updateRowTexts(HostRow &row)
{
  row.title = fsv::shell::cardTitle(row.label, row.machine, row.name);
  row.address = fsv::shell::cardAddress(row.label, row.machine, row.name, row.port);
}

void HomePage::startNameLookups()
{
  if (m_hwnd == 0 || !m_nameLookup) {
    return;
  }
  unsigned long long now = static_cast<unsigned long long>(_time64(0));
  const std::vector<HostRow> *lists[2] = { &m_favoriteHosts, &m_recentHosts };
  for (int l = 0; l < 2; l++) {
    for (size_t i = 0; i < lists[l]->size() && m_lookingUp.size() < kMaxNameLookups; i++) {
      const HostRow &row = (*lists[l])[i];
      if (row.key.empty() || row.tunneled || m_lookingUp.count(row.key) != 0 ||
          !fsv::shell::dnsLookupDue(row.name, row.hasServerName, row.dnsChecked, now)) {
        continue;
      }
      m_lookingUp.insert(row.key);
      m_nameLookup->lookup(row.key, row.name);
    }
  }
}

void HomePage::onNameLookupResult(NameLookupResult *result)
{
  std::unique_ptr<NameLookupResult> owned(result);
  if (result == 0) {
    return;
  }
  m_lookingUp.erase(result->address);
  // Recorded even when nothing was found: the lookup runs once a day.
  unsigned long long now = static_cast<unsigned long long>(_time64(0));
  StringStorage key = toStorage(result->address);
  StringStorage name = toStorage(result->name);
  HostMetadata().setDnsName(key.getString(), name.getString(), now);
  std::vector<HostRow> *lists[2] = { &m_favoriteHosts, &m_recentHosts };
  for (int l = 0; l < 2; l++) {
    for (size_t i = 0; i < lists[l]->size(); i++) {
      HostRow &row = (*lists[l])[i];
      if (row.key == result->address) {
        row.dnsChecked = now;
        row.machine = fsv::shell::chooseMachineName(row.hasServerName ? row.machine : std::wstring(),
                                                    result->name);
        updateRowTexts(row);
      }
    }
  }
  invalidate();
}

void HomePage::updateOnlineStatus(fsv::shell::ProbeTrigger trigger)
{
  if (m_hwnd == 0 || !m_probe) {
    return;
  }
  startNameLookups();
  // Only while the setting is on and the page is on screen; the cards and
  // rows inside the viewport.
  HWND root = GetAncestor(m_hwnd, GA_ROOT);
  bool visible = IsWindowVisible(m_hwnd) && (root == 0 || !IsIconic(root));
  bool enabled = m_showStatus;
  std::vector<std::wstring> onScreen;
  std::vector<const HostRow *> hosts;
  for (size_t i = 0; i < m_cards.size(); i++) {
    D2D1_RECT_F rect = scrolled(cardRect(i));
    if (rect.bottom > m_viewport.top && rect.top < m_viewport.bottom) {
      hosts.push_back(&m_favoriteHosts[m_cards[i]]);
    }
  }
  for (size_t i = 0; i < m_rows.size(); i++) {
    D2D1_RECT_F rect = scrolled(rowRect(i));
    if (rect.bottom > m_viewport.top && rect.top < m_viewport.bottom) {
      hosts.push_back(&m_recentHosts[m_rows[i]]);
    }
  }
  for (size_t i = 0; i < hosts.size(); i++) {
    if (!hosts[i]->key.empty() && !hosts[i]->tunneled &&
        std::find(onScreen.begin(), onScreen.end(), hosts[i]->key) == onScreen.end()) {
      onScreen.push_back(hosts[i]->key);
    }
  }
  std::vector<std::wstring> wanted;
  unsigned int now = GetTickCount();
  if (fsv::shell::probeRoundDue(m_rounds, enabled, visible, trigger, now)) {
    m_rounds.started = true;
    m_rounds.lastRound = now;
    wanted = onScreen;
  } else if (enabled && visible) {
    // Between rounds: the first probe of hosts that have no status yet
    // (scrolled into view, added).
    for (size_t i = 0; i < onScreen.size(); i++) {
      if (m_online.count(onScreen[i]) == 0) {
        wanted.push_back(onScreen[i]);
      }
    }
  }
  std::vector<std::wstring> targets = fsv::shell::probeTargets(wanted, m_probing);
  for (size_t t = 0; t < targets.size(); t++) {
    for (size_t i = 0; i < hosts.size(); i++) {
      if (hosts[i]->key == targets[t]) {
        m_probing.insert(targets[t]);
        m_probe->probe(targets[t], hosts[i]->name, hosts[i]->port);
        break;
      }
    }
  }
}

void HomePage::onProbeResult(OnlineProbeResult *result)
{
  std::unique_ptr<OnlineProbeResult> owned(result);
  if (result == 0) {
    return;
  }
  m_probing.erase(result->address);
  std::map<std::wstring, bool>::iterator previous = m_online.find(result->address);
  bool changed = previous == m_online.end() || previous->second != result->online;
  m_online[result->address] = result->online;
  if (changed && statusFilter() != fsv::shell::StatusFilter::All && m_labelEdit == 0) {
    // A filtered list follows the new status.
    rebuildLists();
    layout();
    return;
  }
  invalidate();
}

void HomePage::onThemeChanged()
{
  // The brush of the fields is a GDI object of the old palette.
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  Theme::applyControlTheme(m_edit);
  Theme::applyControlTheme(m_search);
  invalidate();
  if (m_edit != 0) {
    InvalidateRect(m_edit, 0, TRUE);
  }
  if (m_search != 0) {
    InvalidateRect(m_search, 0, TRUE);
  }
}

void HomePage::onLanguageChanged()
{
  // The inline options are built again in the new language when they are
  // expanded next (or at once when they are).
  bool expanded = m_optionsExpanded;
  if (m_optionsView) {
    if (expanded) {
      setOptionsExpanded(false);
    }
    m_optionsView.reset();
    if (expanded) {
      setOptionsExpanded(true);
    }
  }
  if (m_labelEdit != 0) {
    SendMessage(m_labelEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::HomeLabelCue)));
  }
  // The placeholders (placeEdits()) and the drawn texts.
  layout();
}

void HomePage::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

// ---------------------------------------------------------------- Painting

void HomePage::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    // No Direct2D: the background only; the fields still work.
    HBRUSH brush = CreateSolidBrush(toColorRef(theme.background));
    FillRect(dc, &ps.rcPaint, brush);
    DeleteObject(brush);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(theme.background);
  m_chrome.pushClip(m_viewport);
  paintHome();
  m_chrome.popClip();

  // A thin thumb at the right edge of the content when it overflows.
  float thumbTop = 0.0f;
  float thumbHeight = 0.0f;
  float viewport = m_viewport.bottom - m_viewport.top;
  if (fsv::shell::scrollThumb(m_scroll, m_content, viewport, kScrollbarMinThumb, &thumbTop,
                              &thumbHeight)) {
    float right = m_viewport.right - kScrollbarInset;
    D2D1_RECT_F thumb = D2D1::RectF(right - kScrollbarWidth, m_viewport.top + thumbTop, right,
                                    m_viewport.top + thumbTop + thumbHeight);
    m_chrome.fillRoundRect(thumb, kScrollbarWidth / 2.0f, theme.border);
  }

  paintSidebar();
  paintStatusBar();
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

void HomePage::paintFocusRing(const D2D1_RECT_F &rect, float radius)
{
  // Only while the keyboard moves the focus, like the focus rectangles of
  // the system (a click does not show them).
  if (m_focusCues) {
    m_chrome.drawRoundRect(rect, radius, currentTheme().accent, 2.0f);
  }
}

void HomePage::paintSidebar()
{
  if (m_sidebar.right <= 0.0f) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  bool focused = GetFocus() == m_hwnd;
  m_chrome.fillRect(m_sidebar, theme.sidebar);
  float line = m_chrome.pixelsToDips(1);
  m_chrome.fillRect(D2D1::RectF(m_sidebar.right - line, m_sidebar.top, m_sidebar.right,
                                m_sidebar.bottom),
                    theme.sidebarBorder);

  // The logo, the name and what it is.
  if (!m_chrome.drawIconResource(IDI_APPICON, m_logo)) {
    m_chrome.fillRoundRect(m_logo, kNavRadius, theme.accent);
  }
  m_chrome.drawText(kAppName, m_appName, theme.text, kAppNameSize, DWRITE_FONT_WEIGHT_BOLD);
  m_chrome.drawText(tr(T::HomeAppSubtitle), m_appSubtitle, theme.mutedText, kAppSubtitleSize);

  // Home, Favorites, Recent (the view shown is a pill), a divider, Settings.
  const int items[4] = { ITEM_NAV_HOME, ITEM_NAV_FAVORITES, ITEM_NAV_RECENT, ITEM_SETTINGS };
  const wchar_t *labels[4] = { tr(T::HomeNavHome), tr(T::HomeNavFavorites), tr(T::HomeNavRecent), tr(T::HomeNavSettings) };
  const int icons[4] = { IDR_LUCIDE_HOUSE, IDR_LUCIDE_STAR, IDR_LUCIDE_CLOCK, IDR_LUCIDE_SETTINGS };
  const wchar_t glyphs[4] = { kGlyphHome, kGlyphNotFavorite, kGlyphHistory, kGlyphSettings };
  const View views[3] = { VIEW_HOME, VIEW_FAVORITES, VIEW_RECENT };
  for (int i = 0; i < 4; i++) {
    D2D1_RECT_F rect = itemRect(items[i]);
    if (isEmpty(rect)) {
      continue;
    }
    bool selected = i < 3 && views[i] == m_view;
    ThemeColor color = theme.text;
    if (selected) {
      m_chrome.fillRoundRect(rect, kNavRadius, theme.navSelected);
      color = theme.navSelectedText;
    } else if (m_pressed == items[i]) {
      m_chrome.fillRoundRect(rect, kNavRadius, theme.pressed);
    } else if (m_hover == items[i]) {
      m_chrome.fillRoundRect(rect, kNavRadius, theme.hover);
    }
    float centerY = (rect.top + rect.bottom) / 2.0f;
    float x = rect.left + kNavIconLeft;
    paintIcon(icons[i], glyphs[i], centeredSquare(x, centerY, kNavIcon), color, kNavIcon - 2.0f);
    x += kNavIcon + kNavTextGap;
    m_chrome.drawText(labels[i], D2D1::RectF(x, rect.top, rect.right - 8.0f, rect.bottom), color,
                      kNavTextSize,
                      selected ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL);
    if (m_focus == items[i] && focused) {
      paintFocusRing(rect, kNavRadius);
    }
  }
  float dividerY = std::floor(m_settings.top - kNavDividerGap) + 0.5f;
  m_chrome.drawLine(D2D1::Point2F(m_settings.left + kDividerInset, dividerY),
                    D2D1::Point2F(m_settings.right - kDividerInset, dividerY), theme.sidebarBorder,
                    1.0f);

  // Listening Mode under a divider at the bottom: the radio icon, the name,
  // what it does and the switch.
  if (isEmpty(m_listen)) {
    return;
  }
  float listenDivider = std::floor(m_listen.top - 6.0f) + 0.5f;
  m_chrome.drawLine(D2D1::Point2F(kNavInset, listenDivider),
                    D2D1::Point2F(m_sidebar.right - kNavInset, listenDivider), theme.sidebarBorder, 1.0f);
  if (m_pressed == ITEM_LISTEN) {
    m_chrome.fillRoundRect(m_listen, kNavRadius, theme.pressed);
  } else if (m_hover == ITEM_LISTEN) {
    m_chrome.fillRoundRect(m_listen, kNavRadius, theme.hover);
  }
  bool listening = m_actions->isListening();
  float centerY = (m_listen.top + m_listen.bottom) / 2.0f;
  float iconLeft = m_listen.left + 2.0f;
  paintIcon(IDR_LUCIDE_RADIO, kGlyphListen, centeredSquare(iconLeft, centerY, kListenIcon),
            theme.mutedText, kListenIcon - 2.0f);
  D2D1_RECT_F track = D2D1::RectF(m_listen.right - 4.0f - kSwitchWidth, centerY - kSwitchHeight / 2.0f,
                                  m_listen.right - 4.0f, centerY + kSwitchHeight / 2.0f);
  float textLeft = iconLeft + kListenIcon + 8.0f;
  float textRight = track.left - 4.0f;
  m_chrome.drawText(tr(T::HomeListen), D2D1::RectF(textLeft, centerY - 20.0f, textRight, centerY + 1.0f),
                    theme.text, 14.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  m_chrome.drawText(tr(T::HomeListenLine), D2D1::RectF(textLeft, centerY + 1.0f, textRight, centerY + 19.0f),
                    theme.mutedText, 11.5f);
  // The switch: brand blue with the knob at the right when on, a gray track
  // with the knob at the left when off.
  float knobInset = (kSwitchHeight - kSwitchKnob) / 2.0f;
  float knobLeft = listening ? track.right - knobInset - kSwitchKnob : track.left + knobInset;
  m_chrome.fillRoundRect(track, kSwitchHeight / 2.0f, listening ? theme.accent : theme.switchOff);
  m_chrome.fillRoundRect(D2D1::RectF(knobLeft, centerY - kSwitchKnob / 2.0f, knobLeft + kSwitchKnob,
                                     centerY + kSwitchKnob / 2.0f),
                         kSwitchKnob / 2.0f, 0xFFFFFF);
  if (m_focus == ITEM_LISTEN && focused) {
    paintFocusRing(m_listen, kNavRadius);
  }
}

void HomePage::paintStatusBar()
{
  if (isEmpty(m_statusBar)) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  m_chrome.fillRect(m_statusBar, theme.statusBar);
  float line = m_chrome.pixelsToDips(1);
  m_chrome.fillRect(D2D1::RectF(m_statusBar.left, m_statusBar.top, m_statusBar.right,
                                m_statusBar.top + line),
                    theme.border);
  float centerY = (m_statusBar.top + m_statusBar.bottom) / 2.0f;
  // The version: opens Settings > Updates.
  if (m_pressed == ITEM_VERSION) {
    m_chrome.fillRoundRect(m_version, 6.0f, theme.pressed);
  } else if (m_hover == ITEM_VERSION) {
    m_chrome.fillRoundRect(m_version, 6.0f, theme.hover);
  }
  float x = kStatusPadding;
  paintIcon(IDR_LUCIDE_INFO, kGlyphInfo, centeredSquare(x, centerY, kStatusIcon), theme.mutedText,
            kStatusIcon - 2.0f);
  x += kStatusIcon + 8.0f;
  m_chrome.drawText(m_versionText.c_str(), D2D1::RectF(x, m_statusBar.top, m_version.right,
                                                       m_statusBar.bottom),
                    theme.text, kStatusTextSize);
  if (m_focus == ITEM_VERSION && GetFocus() == m_hwnd) {
    paintFocusRing(m_version, 6.0f);
  }
  // Listening: a green dot and the port, at the right.
  if (m_actions->isListening()) {
    wchar_t text[64];
    swprintf_s(text, tr(T::HomeListeningFormat), ViewerConfig::getInstance()->getListenPort());
    float width = m_chrome.measureText(text, kStatusTextSize);
    float right = m_statusBar.right - kContentMargin;
    float textLeft = right - width - 1.0f;
    m_chrome.drawText(text, D2D1::RectF(textLeft, m_statusBar.top, right + 1.0f, m_statusBar.bottom),
                      theme.text, kStatusTextSize);
    m_chrome.fillEllipse(D2D1::Point2F(textLeft - 10.0f - kStatusDot / 2.0f, centerY),
                         kStatusDot / 2.0f, kStatusDot / 2.0f, theme.success);
  }
}

void HomePage::paintHome()
{
  const ThemeTokens &theme = currentTheme();
  const wchar_t *heading = m_view == VIEW_HOME ? tr(T::HomeHeading)
                           : m_view == VIEW_FAVORITES ? tr(T::HomeFavoritesHeading) : tr(T::HomeRecentHeading);
  const wchar_t *subtitle = m_view == VIEW_HOME ? tr(T::HomeSubtitle)
                            : m_view == VIEW_FAVORITES ? tr(T::HomeFavoritesSubtitle) : tr(T::HomeRecentSubtitle);
  m_chrome.drawText(heading, scrolled(m_heading), theme.text, kHeadingSize, DWRITE_FONT_WEIGHT_BOLD);
  m_chrome.drawText(subtitle, scrolled(m_subtitle), theme.mutedText, kSubtitleSize);
  if (m_view == VIEW_HOME) {
    paintField();
    paintConnect();
    if (m_showOptions) {
      paintOptionsRow();
    }
  }
  if (!isEmpty(m_favoritesHeader)) {
    // Every card that matches, on every page.
    paintSectionHeader(IDR_LUCIDE_STAR, kGlyphFavorite, true, tr(T::HomeFavoritesTitle), m_cardsAll.size(),
                       m_favoritesHeader, true);
    paintCards();
  }
  if (!isEmpty(m_recentHeader)) {
    // Home counts the whole history, unless a search narrows the table.
    bool searching = !fsv::shell::searchQuery(fieldText()).empty();
    size_t count = m_view == VIEW_HOME && !searching ? m_recentHosts.size() : m_rowTotal;
    paintSectionHeader(IDR_LUCIDE_CLOCK, kGlyphHistory, false, tr(T::HomeRecentTitle), count, m_recentHeader,
                       m_view == VIEW_RECENT);
    if (m_view == VIEW_HOME) {
      paintSeeAll();
    }
    paintTable();
  }
  if (!isEmpty(m_pager)) {
    paintPager();
  }
}

void HomePage::paintField()
{
  // A rounded box around the borderless EDIT, with a monitor icon inside.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F field = scrolled(m_field);
  bool focused = m_edit != 0 && GetFocus() == m_edit;
  m_chrome.fillRoundRect(field, kFieldRadius, theme.field);
  if (focused) {
    m_chrome.drawRoundRect(field, kFieldRadius, theme.accent, 2.0f);
  } else {
    ThemeColor border = m_hover == ITEM_ADDRESS ? theme.mutedText : theme.fieldBorder;
    m_chrome.drawRoundRect(inflate(field, -0.5f), kFieldRadius, border, 1.0f);
  }
  float centerY = (field.top + field.bottom) / 2.0f;
  paintIcon(IDR_LUCIDE_MONITOR, kGlyphHost, centeredSquare(field.left + kFieldPadding, centerY, kFieldIcon),
            focused ? theme.accent : theme.mutedText, kFieldIcon - 2.0f);
}

void HomePage::paintConnect()
{
  // The primary button, always brand blue: the arrow and the label.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F button = scrolled(m_connect);
  ThemeColor fill = theme.accent;
  if (m_pressed == ITEM_CONNECT) {
    fill = theme.accentPressed;
  } else if (m_hover == ITEM_CONNECT) {
    fill = theme.accentHover;
  }
  m_chrome.fillRoundRect(button, kFieldRadius, fill);
  float labelWidth = m_chrome.measureText(tr(T::HomeConnect), kConnectTextSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  float groupWidth = kConnectIcon + 8.0f + labelWidth;
  float x = std::floor((button.left + button.right - groupWidth) / 2.0f);
  float centerY = (button.top + button.bottom) / 2.0f;
  paintIcon(IDR_LUCIDE_ARROW_RIGHT, kGlyphForward, centeredSquare(x, centerY, kConnectIcon),
            theme.accentText, kConnectIcon - 2.0f);
  x += kConnectIcon + 8.0f;
  m_chrome.drawText(tr(T::HomeConnect), D2D1::RectF(x, button.top, x + labelWidth + 2.0f, button.bottom),
                    theme.accentText, kConnectTextSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  if (m_focus == ITEM_CONNECT && GetFocus() == m_hwnd) {
    paintFocusRing(inflate(button, 3.0f), kFieldRadius + 3.0f);
  }
}

void HomePage::paintOptionsRow()
{
  // A full-width row on the surface color: the sliders icon, the label and
  // a chevron at the right. Expanded, the row is the head of a card that
  // holds the options.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F row = scrolled(m_options);
  ThemeColor fill = theme.surface;
  if (m_pressed == ITEM_OPTIONS) {
    fill = theme.pressed;
  } else if (m_hover == ITEM_OPTIONS) {
    fill = theme.hover;
  }
  bool expanded = m_optionsExpanded && !isEmpty(m_optionsPanel);
  if (expanded) {
    D2D1_RECT_F panel = scrolled(m_optionsPanel);
    D2D1_RECT_F card = D2D1::RectF(row.left, row.top, row.right, panel.bottom);
    m_chrome.fillRoundRect(card, kFieldRadius, Theme::isDark() ? theme.surface : theme.background);
    // The head: rounded at the top only.
    m_chrome.pushClip(row);
    m_chrome.fillRoundRect(card, kFieldRadius, fill);
    m_chrome.popClip();
    m_chrome.fillRect(D2D1::RectF(row.left, row.bottom, row.right, row.bottom + kOptionsDivider),
                      theme.border);
    m_chrome.drawRoundRect(inflate(card, -0.5f), kFieldRadius, theme.border, 1.0f);
  } else {
    m_chrome.fillRoundRect(row, kFieldRadius, fill);
    m_chrome.drawRoundRect(inflate(row, -0.5f), kFieldRadius, theme.border, 1.0f);
  }
  float centerY = (row.top + row.bottom) / 2.0f;
  float x = row.left + kFieldPadding + 2.0f;
  paintIcon(IDR_LUCIDE_SLIDERS, kGlyphOptions, centeredSquare(x, centerY, kOptionsIcon), theme.text,
            kOptionsIcon - 2.0f);
  float chevronRight = row.right - kFieldPadding - 2.0f;
  paintIcon(expanded ? IDR_LUCIDE_CHEVRON_UP : IDR_LUCIDE_CHEVRON_DOWN,
            expanded ? kGlyphChevronUp : kGlyphChevronDown,
            centeredSquare(chevronRight - kOptionsIcon, centerY, kOptionsIcon), theme.text,
            kOptionsIcon - 4.0f);
  m_chrome.drawText(tr(T::HomeOptions), D2D1::RectF(x + kOptionsIcon + 12.0f, row.top,
                                          chevronRight - kOptionsIcon - 8.0f, row.bottom),
                    theme.text, kConnectTextSize - 0.5f);
  if (m_focus == ITEM_OPTIONS && GetFocus() == m_hwnd) {
    paintFocusRing(row, kFieldRadius);
  }
}

void HomePage::paintSectionHeader(int iconId, wchar_t glyph, bool filledIcon, const wchar_t *title,
                                  size_t count, const D2D1_RECT_F &contentRow, bool tools)
{
  // The icon, the bold title and the count, then the search box and the
  // filter button at the right.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F row = scrolled(contentRow);
  float centerY = (row.top + row.bottom) / 2.0f;
  float x = row.left;
  paintIcon(iconId, glyph, centeredSquare(x, centerY, kSectionIcon),
            filledIcon ? theme.accent : theme.text, kSectionIcon - 2.0f, filledIcon);
  x += kSectionIcon + 10.0f;
  float titleWidth = m_chrome.measureText(title, kSectionTitleSize, DWRITE_FONT_WEIGHT_BOLD);
  m_chrome.drawText(title, D2D1::RectF(x, row.top, x + titleWidth + 2.0f, row.bottom), theme.text,
                    kSectionTitleSize, DWRITE_FONT_WEIGHT_BOLD);
  x += titleWidth + 7.0f;
  std::wstring countText = L"(" + std::to_wstring(count) + L")";
  m_chrome.drawText(countText.c_str(), D2D1::RectF(x, row.top, x + 60.0f, row.bottom), theme.text,
                    kSectionTitleSize);
  if (tools) {
    if (!isEmpty(m_searchBox)) {
      paintSearchBox();
    }
    paintFilterButton();
  }
}

void HomePage::paintSearchBox()
{
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F box = scrolled(m_searchBox);
  bool focused = m_search != 0 && GetFocus() == m_search;
  m_chrome.fillRoundRect(box, kToolRadius, theme.field);
  if (focused) {
    m_chrome.drawRoundRect(box, kToolRadius, theme.accent, 2.0f);
  } else {
    m_chrome.drawRoundRect(inflate(box, -0.5f), kToolRadius,
                           m_hover == ITEM_SEARCH ? theme.mutedText : theme.fieldBorder, 1.0f);
  }
  float centerY = (box.top + box.bottom) / 2.0f;
  paintIcon(IDR_LUCIDE_SEARCH, kGlyphSearch, centeredSquare(box.left + 12.0f, centerY, kSearchIcon),
            theme.mutedText, kSearchIcon - 2.0f);
}

void HomePage::paintFilterButton()
{
  // The filter icon; brand blue on a tint while a filter is on.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F button = scrolled(m_filter);
  bool active = m_showStatus && statusFilter() != fsv::shell::StatusFilter::All;
  ThemeColor fill = active ? theme.selected : theme.field;
  if (m_pressed == ITEM_FILTER) {
    fill = theme.pressed;
  } else if (m_hover == ITEM_FILTER) {
    fill = active ? theme.selectedHover : theme.hover;
  }
  m_chrome.fillRoundRect(button, kToolRadius, fill);
  m_chrome.drawRoundRect(inflate(button, -0.5f), kToolRadius, theme.fieldBorder, 1.0f);
  paintIcon(IDR_LUCIDE_FILTER, kGlyphFilter, centeredIn(button, 19.0f),
            active ? theme.selectedText : theme.text, 17.0f);
  if (m_focus == ITEM_FILTER && GetFocus() == m_hwnd) {
    paintFocusRing(button, kToolRadius);
  }
}

void HomePage::paintSeeAll()
{
  // "See All" and an arrow in the link color, right aligned.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F link = scrolled(m_seeAll);
  ThemeColor color = m_hover == ITEM_SEE_ALL || m_pressed == ITEM_SEE_ALL ? theme.accentHover
                                                                          : theme.link;
  if (Theme::isDark() && (m_hover == ITEM_SEE_ALL || m_pressed == ITEM_SEE_ALL)) {
    color = theme.selectedText;
  }
  float centerY = (link.top + link.bottom) / 2.0f;
  float right = link.right - 2.0f;
  paintIcon(IDR_LUCIDE_ARROW_RIGHT, kGlyphForward, centeredSquare(right - kSeeAllIcon, centerY, kSeeAllIcon),
            color, kSeeAllIcon - 2.0f);
  float textWidth = m_chrome.measureText(tr(T::HomeSeeAll), kSeeAllSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  float textRight = right - kSeeAllIcon - 6.0f;
  m_chrome.drawText(tr(T::HomeSeeAll), D2D1::RectF(textRight - textWidth - 1.0f, link.top, textRight + 1.0f,
                                         link.bottom),
                    color, kSeeAllSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  if (m_focus == ITEM_SEE_ALL && GetFocus() == m_hwnd) {
    paintFocusRing(link, 6.0f);
  }
}

void HomePage::paintEmpty(const D2D1_RECT_F &area, int iconId, const wchar_t *title,
                          const wchar_t *line)
{
  // An icon and two centered lines.
  const ThemeTokens &theme = currentTheme();
  float centerX = (area.left + area.right) / 2.0f;
  float top = (area.top + area.bottom) / 2.0f - 42.0f;
  paintIcon(iconId, kGlyphHistory, D2D1::RectF(centerX - kEmptyIcon / 2.0f, top,
                                               centerX + kEmptyIcon / 2.0f, top + kEmptyIcon),
            theme.mutedText, kEmptyIcon - 2.0f);
  top += kEmptyIcon + 10.0f;
  m_chrome.drawText(title, D2D1::RectF(area.left, top, area.right, top + 26.0f), theme.text,
                    kCardTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  top += 26.0f;
  m_chrome.drawText(line, D2D1::RectF(area.left, top, area.right, top + 22.0f), theme.mutedText,
                    kCardAddressSize, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
}

void HomePage::paintCards()
{
  const ThemeTokens &theme = currentTheme();
  if (m_cards.empty()) {
    D2D1_RECT_F area = scrolled(m_grid);
    m_chrome.drawRoundRect(inflate(area, -0.5f), kCardRadius, theme.border, 1.0f);
    bool none = m_favoriteHosts.empty();
    paintEmpty(area, none ? IDR_LUCIDE_STAR : IDR_LUCIDE_SEARCH,
               none ? tr(T::HomeEmptyFavoritesTitle) : tr(T::HomeNoMatchTitle),
               none ? tr(T::HomeEmptyFavoritesLine) : tr(T::HomeNoMatchLine));
    return;
  }
  for (size_t i = 0; i < m_cards.size(); i++) {
    D2D1_RECT_F rect = scrolled(cardRect(i));
    if (rect.bottom > m_viewport.top && rect.top < m_viewport.bottom) {
      paintCard(i);
    }
  }
  if (m_dragging && m_dragCard >= 0 && static_cast<size_t>(m_dragCard) < m_cards.size()) {
    // The card being dragged is outlined; the drop indicator is a bar in the
    // gap where it goes (none where it already is).
    m_chrome.drawRoundRect(scrolled(cardRect(m_dragCard)), kCardRadius, theme.accent, 2.0f);
    size_t from = static_cast<size_t>(m_dragCard);
    if (m_dropSlot != from && m_dropSlot != from + 1) {
      bool after = m_dropSlot >= m_cards.size();
      D2D1_RECT_F card = scrolled(cardRect(after ? m_cards.size() - 1 : m_dropSlot));
      float x = after ? card.right + fsv::shell::kFavoriteCardGap / 2.0f
                      : card.left - fsv::shell::kFavoriteCardGap / 2.0f;
      m_chrome.fillRoundRect(D2D1::RectF(x - 2.0f, card.top + 6.0f, x + 2.0f, card.bottom - 6.0f), 2.0f,
                             theme.accent);
    }
  }
}

void HomePage::paintStatusDot(float x, float centerY, fsv::shell::HostStatus status, bool chip,
                              bool withText)
{
  // "● Online" in green or "● Offline" in gray; on a card as a chip.
  const ThemeTokens &theme = currentTheme();
  bool online = status == fsv::shell::HostStatus::Online;
  const wchar_t *text = online ? tr(T::HomeOnline) : tr(T::HomeOffline);
  float size = chip ? kChipTextSize : kTableTextSize;
  float textWidth = m_chrome.measureText(text, size);
  float dot = chip ? kChipDot : kRowDot;
  if (chip) {
    D2D1_RECT_F pill = D2D1::RectF(x, centerY - kChipHeight / 2.0f,
                                   x + std::ceil(kChipPadding + dot + 6.0f + textWidth + kChipPadding),
                                   centerY + kChipHeight / 2.0f);
    m_chrome.fillRoundRect(pill, 6.0f, online ? theme.successSurface : theme.offlineSurface);
    x += kChipPadding;
  }
  m_chrome.fillEllipse(D2D1::Point2F(x + dot / 2.0f, centerY), dot / 2.0f, dot / 2.0f,
                       online ? theme.success : theme.offlineDot);
  if (!withText) {
    // A compact table: the dot only.
    return;
  }
  x += dot + (chip ? 6.0f : 8.0f);
  m_chrome.drawText(text, D2D1::RectF(x, centerY - 12.0f, x + textWidth + 2.0f, centerY + 12.0f),
                    online ? theme.success : theme.mutedText, size,
                    online && !chip ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL);
}

void HomePage::paintCard(size_t index)
{
  const ThemeTokens &theme = currentTheme();
  const HostRow &row = m_favoriteHosts[m_cards[index]];
  int item = ITEM_FIRST_CARD + static_cast<int>(index);
  D2D1_RECT_F rect = scrolled(cardRect(index));
  bool hovered = m_hover == item;
  bool pressed = m_pressed == item && m_pressedPart == PART_BODY;
  bool focused = m_focus == item && (GetFocus() == m_hwnd ||
                                     (m_labelEdit != 0 && GetFocus() == m_labelEdit));

  // The card: a soft shadow, the card color and a faint border (lighter when
  // hovered); a tint when pressed and the accent ring with the focus.
  m_chrome.fillShadow(rect, kCardRadius, 0x000000, theme.cardShadowOpacity * (hovered ? 1.5f : 1.0f),
                      kCardShadowBlur, kCardShadowOffset);
  m_chrome.fillRoundRect(rect, kCardRadius, theme.card);
  if (pressed) {
    m_chrome.fillRoundRect(rect, kCardRadius, theme.hover, 0.6f);
  }
  if (focused) {
    paintFocusRing(rect, kCardRadius);
  } else {
    m_chrome.drawRoundRect(inflate(rect, -0.5f), kCardRadius,
                           hovered ? theme.disabledText : theme.border, 1.0f);
  }

  // The monitor in brand blue, no tile.
  paintIcon(IDR_LUCIDE_MONITOR, kGlyphHost,
            D2D1::RectF(rect.left + kCardPadding, rect.top + kCardIconTop,
                        rect.left + kCardPadding + kCardIcon, rect.top + kCardIconTop + kCardIcon),
            theme.accent, kCardIcon - 2.0f);

  // The star of the favorite: a click removes it.
  D2D1_RECT_F star = scrolled(cardStarRect(index));
  bool starHovered = hovered && m_hoverPart == PART_STAR;
  if (m_pressed == item && m_pressedPart == PART_STAR) {
    m_chrome.fillRoundRect(star, kCardStarBox / 2.0f, theme.pressed);
  } else if (starHovered) {
    m_chrome.fillRoundRect(star, kCardStarBox / 2.0f, theme.hover);
  }
  paintIcon(IDR_LUCIDE_STAR, kGlyphFavorite, centeredIn(star, kCardStar), theme.accent,
            kCardStar - 2.0f, true);

  // The name (or the label being edited) and the address.
  D2D1_RECT_F title = scrolled(cardTitleRect(index));
  if (m_labelEdit != 0 && !m_labelOnRow && row.key == m_labelKey) {
    D2D1_RECT_F box = D2D1::RectF(title.left - 2.0f, title.top - 2.0f, title.right, title.bottom + 2.0f);
    m_chrome.fillRoundRect(box, 5.0f, theme.field);
    m_chrome.drawRoundRect(box, 5.0f, theme.accent, 1.5f);
  } else {
    m_chrome.drawText(row.title.c_str(), title, theme.text, kCardTitleSize,
                      DWRITE_FONT_WEIGHT_SEMI_BOLD);
  }
  m_chrome.drawText(row.address.c_str(),
                    D2D1::RectF(title.left, title.bottom, title.right, title.bottom + 22.0f),
                    theme.mutedText, kCardAddressSize);

  // The status chip, the play button and the menu button.
  float centerY = rect.bottom - kCardRowFromBottom;
  fsv::shell::HostStatus status = statusOf(row);
  if (status != fsv::shell::HostStatus::Unknown) {
    paintStatusDot(rect.left + kCardPadding, centerY, status, true);
  }
  D2D1_RECT_F play = scrolled(cardPlayRect(index));
  bool playHovered = hovered && m_hoverPart == PART_PLAY;
  ThemeColor playFill = theme.control;
  if (m_pressed == item && m_pressedPart == PART_PLAY) {
    playFill = theme.pressed;
  } else if (playHovered) {
    playFill = theme.hover;
  }
  m_chrome.fillRoundRect(play, 6.0f, playFill);
  m_chrome.drawRoundRect(inflate(play, -0.5f), 6.0f, theme.border, 1.0f);
  paintIcon(IDR_LUCIDE_PLAY, kGlyphPlay, centeredIn(play, kPlayIcon),
            playHovered ? theme.accent : theme.text, kPlayIcon - 2.0f);
  D2D1_RECT_F menu = scrolled(cardMenuRect(index));
  bool menuHovered = hovered && m_hoverPart == PART_MENU;
  if (m_pressed == item && m_pressedPart == PART_MENU) {
    m_chrome.fillRoundRect(menu, 6.0f, theme.pressed);
  } else if (menuHovered) {
    m_chrome.fillRoundRect(menu, 6.0f, theme.hover);
  }
  paintIcon(IDR_LUCIDE_ELLIPSIS, kGlyphMore, centeredIn(menu, kMenuIcon), theme.text,
            kMenuIcon - 2.0f);
}

void HomePage::paintTable()
{
  using namespace fsv::shell;
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F table = scrolled(m_table);
  D2D1_RECT_F header = D2D1::RectF(table.left, table.top, table.right,
                                   table.top + kTableHeaderHeight);
  bool focused = GetFocus() == m_hwnd;
  // The table: the card color, the header on its own tint, a border.
  m_chrome.fillRoundRect(table, kTableRadius, theme.card);
  m_chrome.pushClip(header);
  m_chrome.fillRoundRect(table, kTableRadius, theme.tableHeader);
  m_chrome.popClip();

  // Header: Name and Last Connected sort (the sort column shows its
  // direction, the other one the up-down chevrons).
  TableColumns columns = tableColumns(table.right - table.left);
  float centerY = (header.top + header.bottom) / 2.0f;
  struct Column
  {
    const wchar_t *label;
    float x;
    int item;
    SortColumn sort;
  };
  const Column headers[4] = {
    { tr(T::HomeColumnName), columns.name, ITEM_SORT_NAME, SortColumn::Name },
    { tr(T::HomeColumnAddress), columns.address, ITEM_NONE, SortColumn::Name },
    { tr(T::HomeColumnLast), columns.lastConnected, ITEM_SORT_LAST, SortColumn::LastConnected },
    { tr(T::HomeColumnStatus), columns.status, ITEM_NONE, SortColumn::Name },
  };
  for (int i = 0; i < 4; i++) {
    float x = table.left + headers[i].x;
    int item = headers[i].item;
    if (columns.compact && headers[i].label == tr(T::HomeColumnAddress)) {
      continue;
    }
    if (columns.compact && headers[i].label == tr(T::HomeColumnStatus) &&
        m_chrome.measureText(tr(T::HomeColumnStatus), kTableHeaderTextSize) > columns.menu - columns.status) {
      continue;
    }
    if (item != ITEM_NONE && !m_rows.empty()) {
      D2D1_RECT_F button = itemRect(item);
      if (m_pressed == item) {
        m_chrome.fillRoundRect(button, 5.0f, theme.pressed);
      } else if (m_hover == item) {
        m_chrome.fillRoundRect(button, 5.0f, theme.hover);
      }
    }
    float width = m_chrome.measureText(headers[i].label, kTableHeaderTextSize);
    m_chrome.drawText(headers[i].label, D2D1::RectF(x, header.top, x + width + 2.0f, header.bottom),
                      theme.text, kTableHeaderTextSize);
    if (item != ITEM_NONE) {
      bool sorted = m_sort.column == headers[i].sort;
      int icon = !sorted ? IDR_LUCIDE_CHEVRONS_UP_DOWN
                 : m_sort.descending ? IDR_LUCIDE_CHEVRON_DOWN : IDR_LUCIDE_CHEVRON_UP;
      wchar_t glyph = !sorted ? kGlyphSort : m_sort.descending ? kGlyphChevronDown : kGlyphChevronUp;
      paintIcon(icon, glyph, centeredSquare(x + width + 6.0f, centerY, kSortIcon),
                sorted ? theme.text : theme.mutedText, kSortIcon - 2.0f);
      if (m_focus == item && focused && !m_rows.empty()) {
        paintFocusRing(itemRect(item), 5.0f);
      }
    }
  }
  float line = m_chrome.pixelsToDips(1);
  m_chrome.fillRect(D2D1::RectF(table.left, header.bottom - line, table.right, header.bottom),
                    theme.border);

  if (m_rows.empty()) {
    D2D1_RECT_F area = D2D1::RectF(table.left, header.bottom, table.right, table.bottom);
    bool none = m_recentHosts.empty();
    paintEmpty(area, none ? IDR_LUCIDE_HISTORY : IDR_LUCIDE_SEARCH,
               none ? tr(T::HomeEmptyRecentTitle) : tr(T::HomeNoMatchTitle), none ? tr(T::HomeEmptyRecentLine) : tr(T::HomeNoMatchLine));
  }
  for (size_t i = 0; i < m_rows.size(); i++) {
    D2D1_RECT_F rect = scrolled(rowRect(i));
    if (rect.bottom > m_viewport.top && rect.top < m_viewport.bottom) {
      paintRow(i, rect);
    }
  }
  m_chrome.drawRoundRect(inflate(table, -0.5f), kTableRadius, theme.border, 1.0f);
}

void HomePage::paintRow(size_t index, const D2D1_RECT_F &rect)
{
  using namespace fsv::shell;
  const ThemeTokens &theme = currentTheme();
  const HostRow &row = m_recentHosts[m_rows[index]];
  int item = ITEM_FIRST_ROW + static_cast<int>(index);
  bool hovered = m_hover == item;
  bool focused = m_focus == item && (GetFocus() == m_hwnd ||
                                     (m_labelEdit != 0 && GetFocus() == m_labelEdit));
  bool last = index + 1 == m_rows.size();
  // Hover and pressed fills stay inside the rounded bottom of the table.
  D2D1_RECT_F fillRect = rect;
  if (last) {
    fillRect.bottom -= 1.0f;
  }
  if (m_pressed == item && m_pressedPart == PART_BODY) {
    m_chrome.fillRoundRect(fillRect, last ? kTableRadius - 1.0f : 0.0f, theme.pressed);
  } else if (hovered) {
    m_chrome.fillRoundRect(fillRect, last ? kTableRadius - 1.0f : 0.0f, theme.rowHover);
  }
  if (index > 0) {
    float line = m_chrome.pixelsToDips(1);
    m_chrome.fillRect(D2D1::RectF(rect.left + 1.0f, rect.top, rect.right - 1.0f, rect.top + line),
                      theme.border);
  }
  TableColumns columns = tableColumns(rect.right - rect.left);
  float centerY = (rect.top + rect.bottom) / 2.0f;
  float x = rect.left + columns.name;
  paintIcon(IDR_LUCIDE_MONITOR, kGlyphHost, centeredSquare(x, centerY, kTableIcon), theme.accent,
            kTableIcon - 2.0f);
  D2D1_RECT_F name = scrolled(rowNameRect(index));
  if (m_labelEdit != 0 && m_labelOnRow && row.key == m_labelKey) {
    m_chrome.fillRoundRect(name, 5.0f, theme.field);
    m_chrome.drawRoundRect(name, 5.0f, theme.accent, 1.5f);
  } else {
    D2D1_RECT_F line = columns.compact ? name : D2D1::RectF(name.left, rect.top, name.right, rect.bottom);
    m_chrome.drawText(row.title.c_str(), line, theme.text,
                      columns.compact ? kTableTextSize : kTableTextSize + 0.5f,
                      DWRITE_FONT_WEIGHT_SEMI_BOLD);
  }
  std::wstring address = row.name + L":" + std::to_wstring(row.port);
  if (columns.compact) {
    // Under the name.
    m_chrome.drawText(address.c_str(), D2D1::RectF(name.left, name.bottom - 1.0f, name.right,
                                                   rect.bottom - 3.0f),
                      theme.mutedText, kTableTextSize - 2.0f);
  } else {
    m_chrome.drawText(address.c_str(),
                      D2D1::RectF(rect.left + columns.address, rect.top,
                                  rect.left + columns.lastConnected - 12.0f, rect.bottom),
                      theme.text, kTableTextSize);
  }
  std::wstring when = row.hasLastConnected ? lastConnectedLabel(row.lastConnected) : tr(T::HomeNever);
  m_chrome.drawText(when.c_str(),
                    D2D1::RectF(rect.left + columns.lastConnected, rect.top,
                                rect.left + columns.status - 12.0f, rect.bottom),
                    row.hasLastConnected ? theme.text : theme.mutedText, kTableTextSize);
  HostStatus status = statusOf(row);
  if (status == HostStatus::Unknown) {
    m_chrome.drawText(kUnknown, D2D1::RectF(rect.left + columns.status, rect.top,
                                            rect.left + columns.menu, rect.bottom),
                      theme.mutedText, kTableTextSize);
  } else {
    paintStatusDot(rect.left + columns.status, centerY, status, false, !columns.compact);
  }
  D2D1_RECT_F menu = scrolled(rowMenuRect(index));
  bool menuHovered = hovered && m_hoverPart == PART_MENU;
  if (m_pressed == item && m_pressedPart == PART_MENU) {
    m_chrome.fillRoundRect(menu, 6.0f, theme.pressed);
  } else if (menuHovered) {
    m_chrome.fillRoundRect(menu, 6.0f, theme.hover);
  }
  paintIcon(IDR_LUCIDE_ELLIPSIS, kGlyphMore, centeredIn(menu, kMenuIcon), theme.text,
            kMenuIcon - 2.0f);
  if (focused) {
    paintFocusRing(inflate(rect, -2.0f), 5.0f);
  }
}
