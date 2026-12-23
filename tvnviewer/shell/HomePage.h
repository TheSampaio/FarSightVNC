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
#include "NameLookup.h"
#include "OnlineProbe.h"
#include "OnlineProbeSchedule.h"
#include "client-config-lib/ConnectionConfig.h"
#include "client-config-lib/ConnectionFavorites.h"
#include "gui/d2d/ChromeRenderer.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

// Start screen of a shell window, in the style of AnyDesk and RustDesk: a
// brand panel on the left (the FarSight gradient with a decorative curve, the
// logo, the Home entry, listening mode, Settings and the version; hidden in a
// very narrow window) and a content column under a header band (a light
// brand wash with the heading and, when there is room, a vector illustration
// of a laptop and a monitor joined by a dotted arc) with the address field (a
// native borderless EDIT inside a drawn rounded box with a monitor icon, for
// IME and accessibility), the Connect button, the connection options row, a
// Favorites | Recent tab pair with counts and the
// hosts of the chosen segment (ConnectionFavorites, ConnectionHistory) as a
// responsive grid of cards (HomeLayout.h), drawn with ChromeRenderer. A
// card shows a monitor tile, the name, "host:port", a star and a menu button
// (the menu of the host), and chips: on Favorites the label of the computer
// and its online status (OnlineProbe, while the setting is on), on Recent the
// time of the last connection (HostMetadata keeps both in FarSightVNC's own
// key).
//
// Mouse: a click on a card selects it, a double click connects; the star of
// a card (shown on a favorite and on the hovered card) adds or removes the
// favorite; the menu button and the right button open the menu of a host,
// where "Edit label..." edits the label of a favorite in place, inside the
// card (Enter or leaving the field saves it, Esc cancels).
//
// The connection options row expands the options of the Options dialog in
// place (ConnectionOptionsView, the rows of the Settings page) in a card
// under it, pushing the tabs and the grid down; a short window gives the
// card less height and the options scroll inside it. A change applies to the
// next connection typed in the field, as the result of the dialog did.
//
// Keyboard: Tab and Shift+Tab move between the field, the buttons, the
// options (when expanded), the segmented control (one tab stop), the card
// grid (one tab stop) and the brand panel; Esc in the options collapses them; Left and Right switch the segment; the arrows, Home and End
// move in the grid (Up from its first row goes back to the segmented
// control); Enter connects (field, Connect, a card) or runs the focused
// button, Space runs buttons too; the menu key and Shift+F10 open the menu of
// a host; Ctrl+N opens a new window on Home. Only the grid scrolls (mouse
// wheel over it, Page Up and Page Down) when it is taller than its viewport.
class HomePage : private ConnectionOptionsViewListener
{
public:
  // Creates the page as a child of shell.
  HomePage(HWND shell, HomeActions *actions);
  ~HomePage();

  HWND getHWnd() const { return m_hwnd; }
  // The address field.
  HWND focusHwnd() const { return m_edit; }

  void setDpi(UINT dpi);
  // Reloads the hosts and repaints (listening mode, favorites, history).
  void refresh();

private:
  HomePage(const HomePage &);
  HomePage &operator=(const HomePage &);

  // Focusable parts of the page; the hosts follow.
  enum Item
  {
    ITEM_NONE = -1,
    ITEM_ADDRESS,
    ITEM_CONNECT,
    ITEM_OPTIONS,
    // The tab stops of the expanded options (one item for all of them).
    ITEM_OPTIONS_FORM,
    ITEM_SEGMENT_FAVORITES,
    ITEM_SEGMENT_RECENT,
    ITEM_LISTEN,
    ITEM_SETTINGS,
    // The "Version x.y.z" row: opens Settings on its Updates section.
    ITEM_VERSION,
    ITEM_FIRST_HOST
  };

  // The hosts the grid shows.
  enum Segment
  {
    SEGMENT_FAVORITES,
    SEGMENT_RECENT
  };

  // Parts of a card under the pointer.
  enum CardPart
  {
    PART_BODY,
    PART_STAR,
    PART_MENU
  };

  struct HostRow
  {
    std::wstring host;     // As saved and connected to.
    std::wstring name;     // Host without the port.
    std::wstring address;  // Second line of the card ("host:port", HostDisplay.h).
    std::wstring title;    // First line of the card.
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
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK labelEditProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  // Keys of the page and of the field; true when handled.
  bool onKey(WPARAM key, bool fromEdit);

  void createEdit();
  void updateEditFont();
  void loadHosts();
  void layout();
  // The brand panel (m_sidebar and its parts) for a page of width x height
  // DIPs; all empty when the window is too narrow for it.
  void layoutSidebar(float width, float height);
  void placeEdit();
  // The options form inside its card (hidden while collapsed).
  void placeOptionsView();
  void paint();
  void paintSidebar();
  void paintHeader();
  // Laptop and monitor with the logo on their screens, joined by a dotted
  // arc, drawn in m_hero (vector shapes and the application icon).
  void paintHero();
  void paintField();
  void paintConnect();
  void paintOptionsRow();
  void paintSegments();
  // Lucide icon resourceId, or glyph of the system icon font without SVG.
  void paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box, ThemeColor color,
                 float glyphSize, bool filled = false);
  void paintHost(size_t index);
  // Chips of the card at the bottom left, from left to right until right.
  void paintChips(size_t index, const D2D1_RECT_F &row);
  // One chip at x on the row; returns its right edge, or x when it does not
  // fit before right (then nothing is drawn).
  float paintChip(float x, float right, const D2D1_RECT_F &row, const wchar_t *text,
                  ThemeColor fill, ThemeColor color, int iconId, ThemeColor dot);
  void paintEmptyState();

  // Rectangle of a fixed item in DIPs, page coordinates.
  D2D1_RECT_F itemRect(int item) const;
  // Rectangle of a card in grid coordinates (unscrolled, from the top left
  // corner of the first card).
  D2D1_RECT_F cardGridRect(size_t index) const;
  // Rectangle of a card in page coordinates, as painted (scroll applied).
  D2D1_RECT_F hostRect(size_t index) const;
  // Favorite toggle, menu button and chip row of a card, page coordinates.
  D2D1_RECT_F starRect(size_t index) const;
  D2D1_RECT_F menuRect(size_t index) const;
  D2D1_RECT_F chipRowRect(size_t index) const;
  bool isFocusable(int item) const;
  // Item under a client point in pixels; *part (optional) receives the
  // CardPart of a card under it.
  int hitTest(LPARAM lParam, int *part = 0) const;
  void setHover(int item, int part);
  void setFocusItem(int item);
  void moveFocus(bool forward);
  // Arrow keys in the grid (HomeLayout.h gridMove()).
  void moveInGrid(int dx, int dy);
  void selectSegment(Segment segment, bool focus);
  void ensureVisible(int item);
  void scrollTo(float offset);
  void activate(int item);
  void connectFromField();
  void connect(const std::wstring &host, const ConnectionConfig &config, bool viewOnly = false);
  // Expands or collapses the inline connection options.
  void toggleOptions();
  void setOptionsExpanded(bool expanded);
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
  void showHostMenu(size_t index, const POINT *screenPoint);
  // Adds the host to the favorites or removes it, then reloads the page.
  void toggleFavorite(size_t index);
  // In-place label editor of a favorite card (a native EDIT over its chip
  // row); endLabelEdit() saves the text (save) or drops it.
  void beginLabelEdit(size_t index);
  void endLabelEdit(bool save);
  void placeLabelEdit();
  // Starts the online probes that are due (OnlineProbeSchedule.h), and the
  // first probe of any card on screen without a status yet.
  void updateOnlineStatus(fsv::shell::ProbeTrigger trigger);
  void onProbeResult(OnlineProbeResult *result);
  // The texts of a card from its label, machine name and host.
  static void updateRowTexts(HostRow &row);
  // Starts the reverse DNS lookup of the IP hosts that have no name yet.
  void startNameLookups();
  void onNameLookupResult(NameLookupResult *result);
  std::wstring fieldText() const;
  // Theme::changedMessage(): the GDI brush and the native field follow the
  // new palette, the drawn part is painted again.
  void onThemeChanged();
  void invalidate();

  HWND m_hwnd;
  HWND m_shell;
  HWND m_edit;
  WNDPROC m_editBaseProc;
  HFONT m_editFont;
  // Label editor (0 when not editing), the card it edits and its font.
  HWND m_labelEdit;
  WNDPROC m_labelEditBaseProc;
  HFONT m_labelFont;
  std::wstring m_labelKey;
  HBRUSH m_fieldBrush;
  HomeActions *m_actions;
  ChromeRenderer m_chrome;

  ConnectionFavorites m_favorites;
  // Hosts of the current segment, in grid order.
  std::vector<HostRow> m_hosts;
  Segment m_segment;
  // The segment was chosen (by the user or because a list was not empty):
  // reloads keep it.
  bool m_segmentChosen;
  size_t m_favoriteCount;
  size_t m_recentCount;
  // Options set with "Connection options..." for the next connection typed
  // in the field; otherwise the options saved for the host are used.
  ConnectionConfig m_connectionConfig;
  bool m_optionsEdited;
  // Inline options (created when first expanded) and the card under the
  // row that holds them, empty while collapsed.
  std::unique_ptr<ConnectionOptionsView> m_optionsView;
  bool m_optionsExpanded;
  D2D1_RECT_F m_optionsPanel;

  // Layout in DIPs, page coordinates.
  // Header band right of the brand panel, and the illustration in it (empty
  // when the column is too narrow for it).
  D2D1_RECT_F m_header;
  D2D1_RECT_F m_hero;
  D2D1_RECT_F m_heading;
  D2D1_RECT_F m_subtitle;
  D2D1_RECT_F m_field;
  D2D1_RECT_F m_connect;
  D2D1_RECT_F m_options;
  D2D1_RECT_F m_segments;
  D2D1_RECT_F m_segmentFavorites;
  D2D1_RECT_F m_segmentRecent;
  // Brand panel on the left: empty rectangles when it is hidden.
  D2D1_RECT_F m_sidebar;
  D2D1_RECT_F m_logo;
  D2D1_RECT_F m_appName;
  D2D1_RECT_F m_appSubtitle;
  // "Home" entry of the panel, always selected (the page shown).
  D2D1_RECT_F m_navHome;
  D2D1_RECT_F m_listen;
  D2D1_RECT_F m_version;
  D2D1_RECT_F m_settings;
  std::wstring m_versionText;
  // Viewport of the card grid, page coordinates (the cards start at its
  // top left corner and are clipped to it; the scrollbar thumb is in its
  // right gutter).
  D2D1_RECT_F m_list;
  // Grid: columns, card width, height of the content, scroll offset.
  int m_columns;
  float m_cardWidth;
  float m_listContent;
  float m_scroll;

  int m_hover;
  // CardPart of the hovered card under the pointer.
  int m_hoverPart;
  int m_pressed;
  int m_pressedPart;
  int m_focus;
  // Host that has the tab stop of the grid.
  size_t m_hostFocus;
  bool m_trackingMouse;
  // A connection was asked for: the session replaces the page soon.
  // A connection was just started from this page (until the session takes
  // over the window or kConnectGuardMs pass).
  bool m_connecting;
  DWORD m_connectTick;
  // Cleared by the destructor: the menu of a host runs a modal loop.
  std::shared_ptr<bool> m_alive;

  // Online status of the favorites ("Show online status of saved
  // computers"): the results by HostRow::key (absent: unknown), the probes
  // still running and the rounds.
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
