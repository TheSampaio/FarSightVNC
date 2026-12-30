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

#ifndef _HOME_PAGE_H_
#define _HOME_PAGE_H_

#include "ConnectionOptionsView.h"
#include "HomeActions.h"
#include "FavoriteOrder.h"
#include "HomeLists.h"
#include "ListPaging.h"
#include "NameLookup.h"
#include "OnlineProbe.h"
#include "OnlineProbeSchedule.h"
#include "ShellPreferences.h"
#include "client-config/ConnectionConfig.h"
#include "client-config/ConnectionFavorites.h"
#include "gui/d2d/ChromeRenderer.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

class ConnectionHistory;
class HostMetadata;

// Start screen of a shell window (the Home tab), drawn with ChromeRenderer:
//
// - a navigation panel on the left (hidden in a very narrow window): the
//   logo, "FarSightVNC" and "Remote desktop viewer", the Home, Favorites and
//   Recent views (the selected one is a pill), a divider, Settings, and at
//   the bottom Listening Mode with its switch;
// - a status bar along the whole bottom: "FarSightVNC v<version>" (opens
//   Settings > Updates) and, while listening, "Listening on :<port>";
// - the content of the view, which scrolls as a whole:
//   - Home: the heading, the address field (a native borderless EDIT inside
//     a drawn box with a monitor icon, for IME and accessibility), the
//     Connect button, the "Connection options" row (expands the options of
//     the Options dialog in place, ConnectionOptionsView), the Favorites
//     section (the All/Online/Offline filter, then a grid of cards) and the
//     Recent Connections table (the five most recent computers, "See All"
//     opens the Recent view). The address field is also the search of Home:
//     what is typed filters the cards and the table by nickname, name or
//     address (HomeLists.h), and Enter still connects to the typed address;
//     Down moves into the results, where Enter connects to the chosen one;
//   - Favorites: every favorite as a card, with the search and the filter;
//   - Recent: every computer of the history in the table, with the search,
//     the filter and the sortable Name and Last Connected columns.
//   Both views show one page at a time (24 cards, 25 rows, ListPaging.h)
//   with a page bar under the list; the search, the filter and the sort
//   apply to the whole list first, and only the page on screen is probed.
//
// A card shows a monitor, the favorite star (a click removes the favorite),
// the name (label, machine name or host), "host:port", the online status
// and a play button (connect) and a menu button. A table row shows the same
// with the time of the last connection. The online status comes from
// OnlineProbe while the setting is on, for the cards and rows on screen.
//
// Mouse: a double click on a card or a row connects, as does its play
// button; the menu button and the right button open the menu of the host,
// where "Set nickname..." (or "Edit nickname...") edits the label in place
// (Enter or leaving the field saves it, Esc cancels) and "Remove nickname"
// clears it. A favorite card dragged to another place (a bar shows where it
// goes; the content scrolls near the edges) keeps that custom order, the
// default sort of the favorites (FavoriteOrder.h); Alt+arrows and the Move
// items of its menu do the same from the keyboard. The search box (the
// address field on Home) matches the
// nickname, the machine name, the host and the address; on Home it searches
// the favorites and the whole history.
//
// Keyboard: Tab and Shift+Tab move between the field, the buttons, the
// options (when expanded), the search box, the filter, the card grid and
// the table (one tab stop each), the column headers and the panel; the
// arrows, Home and End move in the grid and the table; Enter connects
// (field, Connect, a card or a row) or runs the focused button, Space runs
// buttons too; the menu key and Shift+F10 open the menu of a host; Esc
// collapses the options or clears the search; Page Up and Page Down scroll;
// Ctrl+N opens a new window on Home.
class HomePage : private ConnectionOptionsViewListener
{
public:
  // Creates the page as a child of shell.
  HomePage(HWND shell, HomeActions *actions);
  ~HomePage();

  HWND getHWnd() const { return m_hwnd; }
  // The address field (on Home), else the page.
  HWND focusHwnd() const;

  void setDpi(UINT dpi);
  // Reloads the hosts and repaints (listening mode, favorites, history).
  void refresh();
  // Shows the Home view and gives the address field the focus, its text
  // selected ("+" and Ctrl+T on a Home tab).
  void focusAddress();

private:
  HomePage(const HomePage &);
  HomePage &operator=(const HomePage &);

  // The views of the content area.
  enum View
  {
    VIEW_HOME,
    VIEW_FAVORITES,
    VIEW_RECENT
  };

  // Focusable and clickable parts of the page; the cards and the table rows
  // follow as ranges.
  enum Item
  {
    ITEM_NONE = -1,
    ITEM_ADDRESS,
    ITEM_CONNECT,
    ITEM_OPTIONS,
    // The tab stops of the expanded options (one item for all of them).
    ITEM_OPTIONS_FORM,
    ITEM_SEARCH,
    ITEM_FILTER,
    ITEM_SEE_ALL,
    ITEM_SORT_NAME,
    ITEM_SORT_LAST,
    // Modified for FarSightVNC on 2026-12-30: the page bar of the Favorites
    // and Recent views (ListPaging.h).
    ITEM_PAGE_PREV,
    ITEM_PAGE_NEXT,
    ITEM_NAV_HOME,
    ITEM_NAV_FAVORITES,
    ITEM_NAV_RECENT,
    ITEM_SETTINGS,
    ITEM_LISTEN,
    // "FarSightVNC v<version>" of the status bar: opens Settings > Updates.
    ITEM_VERSION,
    // The page numbers of the page bar, by index into m_pageButtons.
    ITEM_FIRST_PAGE = 500,
    ITEM_FIRST_CARD = 1000,
    ITEM_FIRST_ROW = 100000
  };

  // Parts of a card or a row under the pointer.
  enum Part
  {
    PART_BODY,
    PART_STAR,
    PART_PLAY,
    PART_MENU
  };

  struct HostRow
  {
    std::wstring host;     // As saved and connected to.
    std::wstring name;     // Host without the port.
    std::wstring address;  // Second line of a card ("host:port", HostDisplay.h).
    std::wstring title;    // First line of a card, Name of a row.
    // The computer's own name: ServerInit's, else the reverse DNS's.
    std::wstring machine;
    bool hasServerName;
    unsigned long long dnsChecked;  // Unix time of the reverse DNS lookup, 0 = never.
    // HostMetadata::canonicalAddress(): the key of its label, last
    // connection and online status; empty when the host cannot be parsed.
    std::wstring key;
    int port;
    // An SSH path ("gw/host"): never probed directly.
    bool tunneled;
    std::wstring label;
    bool hasLastConnected;
    unsigned long long lastConnected;
    bool favorite;
    bool inHistory;
    // fsv::hostKey() of the host: its place in the custom order of the
    // favorites (FavoriteOrder.h).
    std::wstring orderKey;
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK searchProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK labelEditProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  // Keys of the page and of its fields (from: the field, or 0 for the
  // page); true when handled.
  bool onKey(WPARAM key, HWND from);

  void createEdits();
  void updateEditFonts();
  void loadHosts();
  HostRow loadRow(const std::wstring &host, bool favorite, bool inHistory,
                  ConnectionHistory *history, HostMetadata &metadata);
  // The cards and rows of the view from the hosts, the search, the filter
  // and the sort order.
  void rebuildLists();
  fsv::shell::HostListEntry listEntry(const HostRow &row) const;
  fsv::shell::HostStatus statusOf(const HostRow &row) const;
  void layout();
  // The navigation panel and the status bar for a page of width x height
  // DIPs; the panel is empty when the window is too narrow for it.
  void layoutChrome(float width, float height);
  // Width of the search box of a section header titled title, between left
  // and right.
  float searchWidth(const wchar_t *title, float left, float right);
  // Places a native child at a rectangle of the content (content
  // coordinates), clipped to the viewport.
  void placeChild(HWND child, const D2D1_RECT_F &contentRect, bool show);
  void placeEdits();
  void placeOptionsView();
  void placeLabelEdit();
  void paint();
  void paintSidebar();
  void paintStatusBar();
  void paintHome();
  void paintField();
  void paintConnect();
  void paintOptionsRow();
  void paintSectionHeader(int iconId, wchar_t glyph, bool filledIcon, const wchar_t *title,
                          size_t count, const D2D1_RECT_F &row, bool tools);
  void paintSearchBox();
  void paintFilterButton();
  void paintSeeAll();
  void paintCards();
  void paintCard(size_t index);
  void paintTable();
  void paintRow(size_t index, const D2D1_RECT_F &rect);
  void paintEmpty(const D2D1_RECT_F &area, int iconId, const wchar_t *title, const wchar_t *line);
  void paintStatusDot(float x, float centerY, fsv::shell::HostStatus status, bool chip,
                      bool withText = true);
  // Lucide icon resourceId, or glyph of the system icon font without SVG.
  void paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box, ThemeColor color,
                 float glyphSize, bool filled = false);
  void paintFocusRing(const D2D1_RECT_F &rect, float radius);

  // A content rectangle as painted (scroll applied).
  D2D1_RECT_F scrolled(const D2D1_RECT_F &contentRect) const;
  // Rectangle of an item as painted (page coordinates).
  D2D1_RECT_F itemRect(int item) const;
  // Content rectangles of a card and of its parts.
  D2D1_RECT_F cardRect(size_t index) const;
  D2D1_RECT_F cardStarRect(size_t index) const;
  D2D1_RECT_F cardPlayRect(size_t index) const;
  D2D1_RECT_F cardMenuRect(size_t index) const;
  D2D1_RECT_F cardTitleRect(size_t index) const;
  // Content rectangles of a table row and of its menu button.
  D2D1_RECT_F rowRect(size_t index) const;
  D2D1_RECT_F rowMenuRect(size_t index) const;
  D2D1_RECT_F rowNameRect(size_t index) const;
  bool isCard(int item) const;
  bool isRow(int item) const;
  bool isFocusable(int item) const;
  // Item under a client point in pixels; *part (optional) receives the Part
  // of a card or a row under it.
  int hitTest(LPARAM lParam, int *part = 0) const;
  void setHover(int item, int part);
  void setFocusItem(int item);
  void moveFocus(bool forward);
  void moveInGrid(int dx, int dy);
  void moveInTable(int delta);
  void ensureVisible(int item);
  void ensureContentVisible(const D2D1_RECT_F &contentRect);
  void scrollTo(float offset);
  void activate(int item);
  void showView(View view, bool focusNav);
  void connectFromField();
  void connect(const std::wstring &host, const ConnectionConfig &config, bool viewOnly = false);
  // The host of a card or a row item, 0 for another item.
  HostRow *hostOf(int item);
  const HostRow *hostOf(int item) const;
  void toggleOptions();
  void setOptionsExpanded(bool expanded);
  // Modified for FarSightVNC on 2026-12-24: the menu of the connect area
  // ("Show Connection options"), at a screen point or under the focus.
  void showConnectAreaMenu(const POINT *screenPoint);
  // The point (client pixels) is in the connect area of the Home view: the
  // heading, the address field, Connect and the options row.
  bool isInConnectArea(int x, int y) const;
  // ShellPreferences changed: the options row, the sections, the status bar
  // and the entries of the side panel come or go.
  void applyPreferences();
  // The point (client pixels) is on a part of Home whose right click shows
  // the menu of what Home shows: a section header, the side panel or the
  // status bar.
  bool isInCustomizableArea(int x, int y) const;
  // The parts of Home the user shows (ShellPreferences::HomePart).
  void loadHomeParts();
  bool shown(ShellPreferences::HomePart part) const;
  // The view has the Favorites cards / the Recent table: their own pages
  // always, Home when the user shows the section or it has results of the
  // search typed in the address field.
  bool showsFavorites() const;
  bool showsRecent() const;
  // The options of the next connection, from the ones saved for the host in
  // the field until the user changes one.
  void loadOptions();
  // ConnectionOptionsViewListener.
  virtual void onOptionsChanged();
  virtual bool onOptionsKey(HWND control, WPARAM key);
  bool optionsHaveFocus() const;
  // The modal Options dialog: the fallback when the inline options cannot
  // be created.
  void showOptionsDialog();
  void showHostMenu(int item, const POINT *screenPoint);
  void showFilterMenu();
  // Modified for FarSightVNC on 2026-12-28: the custom order of the
  // favorites. The favorites (indices into m_favoriteHosts) in the order of
  // the sort chosen.
  std::vector<size_t> favoriteDisplayOrder() const;
  // Moves the card at index to the drop slot (FavoriteOrder.h) in the custom
  // order, saves the order and keeps the focus on the card.
  void moveCard(size_t index, size_t slot);
  // The same in the whole list of the view (every page): index and slot
  // count from its first card; the page follows the card.
  void moveListedCard(size_t index, size_t slot);
  // Alt+arrows and the Move items of the menu of a card.
  void moveCardBy(size_t index, int dx, int dy);
  bool canReorder() const;
  // Modified for FarSightVNC on 2026-12-30: the pages of the Favorites and
  // Recent views. The page shown (of the view), its first item in the whole
  // list, the page bar under the cards or the table, and a page item.
  size_t &currentPage();
  size_t pageFirst() const;
  void setPage(size_t page);
  void layoutPager(float left, float right, float top, size_t total, size_t perPage);
  void paintPager();
  bool isPageButton(int item) const;
  // Drag and drop of a card: the drop slot under a client point (pixels),
  // the end of the drag (drop: move the card) and the scrolling near the
  // edges of the viewport.
  void updateDrag(LPARAM lParam);
  void endDrag(bool drop);
  void onDragScroll();
  // Modified for FarSightVNC on 2026-12-24: puts text on the clipboard
  // ("Copy address" of a card or row).
  void copyText(const std::wstring &text);
  void toggleFavorite(const std::wstring &host);
  // In-place label editor of a card title or a row name (a native EDIT);
  // endLabelEdit() saves the text (save) or drops it.
  void beginLabelEdit(int item);
  void endLabelEdit(bool save);
  // Saves the nickname of the host key (empty: removes it) and updates the
  // lists.
  void saveLabel(const std::wstring &key, const std::wstring &label);
  // The search text of the view changed (EN_CHANGE of the search box).
  void onSearchChanged();
  std::wstring &searchText();
  fsv::shell::StatusFilter &statusFilter();
  // Starts the online probes that are due (OnlineProbeSchedule.h) for the
  // cards and rows on screen, and the first probe of any that has no status
  // yet.
  void updateOnlineStatus(fsv::shell::ProbeTrigger trigger);
  void onProbeResult(OnlineProbeResult *result);
  // The texts of a host from its label, machine name and host.
  static void updateRowTexts(HostRow &row);
  // Starts the reverse DNS lookup of the IP hosts that have no name yet.
  void startNameLookups();
  void onNameLookupResult(NameLookupResult *result);
  static std::wstring windowText(HWND hwnd);
  std::wstring fieldText() const;
  // Theme::changedMessage(): the GDI brush and the native fields follow the
  // new palette, the drawn part is painted again.
  void onThemeChanged();
  // UiLanguage::changedMessage(): the texts in the new language.
  void onLanguageChanged();
  void invalidate();

  HWND m_hwnd;
  HWND m_shell;
  HWND m_edit;
  WNDPROC m_editBaseProc;
  HFONT m_editFont;
  // Search box of the Favorites section and of the two list views.
  HWND m_search;
  WNDPROC m_searchBaseProc;
  HFONT m_searchFont;
  // The search box is being filled by the page (no EN_CHANGE handling).
  bool m_settingSearch;
  // Label editor (0 when not editing), the item it edits and its font.
  HWND m_labelEdit;
  WNDPROC m_labelEditBaseProc;
  HFONT m_labelFont;
  std::wstring m_labelKey;
  bool m_labelOnRow;
  HBRUSH m_fieldBrush;
  HomeActions *m_actions;
  ChromeRenderer m_chrome;

  View m_view;
  ConnectionFavorites m_favorites;
  // Every favorite and every recent host, in their own order.
  std::vector<HostRow> m_favoriteHosts;
  std::vector<HostRow> m_recentHosts;
  // What the view shows: indices into m_favoriteHosts (cards) and into
  // m_recentHosts (table rows).
  std::vector<size_t> m_cards;
  std::vector<size_t> m_rows;
  // Modified for FarSightVNC on 2026-12-30: on the Favorites and Recent views
  // m_cards and m_rows hold one page; m_cardsAll every card that matches
  // (every page) and m_rowTotal the number of rows that match.
  std::vector<size_t> m_cardsAll;
  size_t m_rowTotal;
  size_t m_favoritePage;
  size_t m_recentPage;
  // The page bar (content coordinates; empty with one page): the bar, the
  // previous and next buttons, the page numbers (kPageGap for a gap) and
  // their rectangles, and "1-24 of 130".
  D2D1_RECT_F m_pager;
  D2D1_RECT_F m_pagePrev;
  D2D1_RECT_F m_pageNext;
  std::vector<size_t> m_pageButtons;
  std::vector<D2D1_RECT_F> m_pageButtonRects;
  std::wstring m_pagerText;
  // Search, filter and sort order.
  std::wstring m_favoriteSearch;
  std::wstring m_recentSearch;
  fsv::shell::StatusFilter m_favoriteFilter;
  fsv::shell::StatusFilter m_recentFilter;
  fsv::shell::SortOrder m_sort;
  // The custom order of the favorites and how they are sorted
  // (ShellPreferences).
  std::vector<std::wstring> m_favoriteOrder;
  fsv::shell::FavoriteSort m_favoriteSort;
  // A card being dragged (index into m_cards, -1: none): where the button
  // went down, whether it moved far enough to be a drag, the drop slot and
  // the direction of the automatic scrolling (-1 up, 1 down, 0 none).
  int m_dragCard;
  POINT m_dragStart;
  POINT m_dragPoint;
  bool m_dragging;
  size_t m_dropSlot;
  int m_dragScroll;

  // Options set with "Connection options" for the next connection typed in
  // the field; otherwise the options saved for the host are used.
  ConnectionConfig m_connectionConfig;
  bool m_optionsEdited;
  // Inline options (created when first expanded), shown under their row.
  std::unique_ptr<ConnectionOptionsView> m_optionsView;
  bool m_optionsExpanded;
  // Modified for FarSightVNC on 2026-12-24: the "Connection options" row is
  // shown (ShellPreferences; right click on the connect area hides it).
  bool m_showOptions;
  // Modified for FarSightVNC on 2026-12-28: the parts of Home shown
  // (ShellPreferences::HomePart), by index.
  static constexpr size_t kHomePartCount = static_cast<size_t>(ShellPreferences::HomePart::Count);
  bool m_showPart[kHomePartCount];
  // Modified for FarSightVNC on 2026-12-30: the sections the Home view shows
  // now: the ones the user shows, and while the address field has text the
  // ones with results of the search (HomeLists.h, homeSections()).
  bool m_homeFavorites;
  bool m_homeRecent;

  // Chrome, page coordinates (DIPs). The panel rectangles are empty when the
  // panel is hidden.
  D2D1_RECT_F m_sidebar;
  D2D1_RECT_F m_logo;
  D2D1_RECT_F m_appName;
  D2D1_RECT_F m_appSubtitle;
  D2D1_RECT_F m_navHome;
  D2D1_RECT_F m_navFavorites;
  D2D1_RECT_F m_navRecent;
  D2D1_RECT_F m_settings;
  D2D1_RECT_F m_listen;
  D2D1_RECT_F m_statusBar;
  D2D1_RECT_F m_version;
  // The content area right of the panel and above the status bar.
  D2D1_RECT_F m_viewport;

  // Content coordinates (DIPs, from the top of the unscrolled content; x as
  // in the page). Empty rectangles for what the view does not show.
  D2D1_RECT_F m_heading;
  D2D1_RECT_F m_subtitle;
  D2D1_RECT_F m_field;
  D2D1_RECT_F m_connect;
  D2D1_RECT_F m_options;
  D2D1_RECT_F m_optionsPanel;
  D2D1_RECT_F m_favoritesHeader;
  D2D1_RECT_F m_searchBox;
  D2D1_RECT_F m_filter;
  D2D1_RECT_F m_grid;
  D2D1_RECT_F m_recentHeader;
  D2D1_RECT_F m_seeAll;
  D2D1_RECT_F m_table;
  D2D1_RECT_F m_sortName;
  D2D1_RECT_F m_sortLast;
  int m_columns;
  float m_cardWidth;
  float m_content;
  float m_scroll;
  std::wstring m_versionText;

  int m_hover;
  int m_hoverPart;
  int m_pressed;
  int m_pressedPart;
  int m_focus;
  // The card and the row that have the tab stop of the grid and the table.
  size_t m_cardFocus;
  size_t m_rowFocus;
  bool m_trackingMouse;
  // Focus rings show while the keyboard moves the focus, not after a click.
  bool m_focusCues;
  // A connection was just started from this page (until the session takes
  // over the window or kConnectGuardMs pass).
  bool m_connecting;
  DWORD m_connectTick;
  // Cleared by the destructor: the menus run a modal loop.
  std::shared_ptr<bool> m_alive;

  // Online status ("Show online status of saved computers"): the results by
  // HostRow::key (absent: unknown), the probes still running and the
  // rounds.
  bool m_showStatus;
  std::unique_ptr<OnlineProbe> m_probe;
  std::unique_ptr<NameLookup> m_nameLookup;
  // Keys of the reverse DNS lookups in progress.
  std::set<std::wstring> m_lookingUp;
  std::map<std::wstring, bool> m_online;
  std::set<std::wstring> m_probing;
  fsv::shell::ProbeRounds m_rounds;
};

#endif
