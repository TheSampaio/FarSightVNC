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

#include "HomeActions.h"
#include "client-config-lib/ConnectionConfig.h"
#include "client-config-lib/ConnectionFavorites.h"
#include "gui/d2d/ChromeRenderer.h"

#include <memory>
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
// responsive grid of cards (HomeLayout.h), drawn with ChromeRenderer.
//
// Mouse: a click on a card selects it, a double click connects; the star of
// a card (shown on a favorite and on the hovered card) adds or removes the
// favorite; the right button opens the menu of a host.
//
// Keyboard: Tab and Shift+Tab move between the field, the buttons, the
// segmented control (one tab stop), the card grid (one tab stop) and the
// brand panel; Left and Right switch the segment; the arrows, Home and End
// move in the grid (Up from its first row goes back to the segmented
// control); Enter connects (field, Connect, a card) or runs the focused
// button, Space runs buttons too; the menu key and Shift+F10 open the menu of
// a host; Ctrl+N opens a new window on Home. Only the grid scrolls (mouse
// wheel over it, Page Up and Page Down) when it is taller than its viewport.
class HomePage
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
    ITEM_SEGMENT_FAVORITES,
    ITEM_SEGMENT_RECENT,
    ITEM_LISTEN,
    ITEM_SETTINGS,
    ITEM_FIRST_HOST
  };

  // The hosts the grid shows.
  enum Segment
  {
    SEGMENT_FAVORITES,
    SEGMENT_RECENT
  };

  struct HostRow
  {
    std::wstring host;     // As saved and connected to.
    std::wstring name;     // Host without the port.
    std::wstring address;  // Host and port.
    bool favorite;
    bool inHistory;
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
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
  void paintEmptyState();

  // Rectangle of a fixed item in DIPs, page coordinates.
  D2D1_RECT_F itemRect(int item) const;
  // Rectangle of a card in grid coordinates (unscrolled, from the top left
  // corner of the first card).
  D2D1_RECT_F cardGridRect(size_t index) const;
  // Rectangle of a card in page coordinates, as painted (scroll applied).
  D2D1_RECT_F hostRect(size_t index) const;
  // Favorite toggle of a card, page coordinates.
  D2D1_RECT_F starRect(size_t index) const;
  bool isFocusable(int item) const;
  // Item under a client point in pixels; *onStar (optional) tells whether the
  // point is on the star of the card.
  int hitTest(LPARAM lParam, bool *onStar = 0) const;
  void setHover(int item, bool onStar);
  void setFocusItem(int item);
  void moveFocus(bool forward);
  // Arrow keys in the grid (HomeLayout.h gridMove()).
  void moveInGrid(int dx, int dy);
  void selectSegment(Segment segment, bool focus);
  void ensureVisible(int item);
  void scrollTo(float offset);
  void activate(int item);
  void connectFromField();
  void connect(const std::wstring &host, const ConnectionConfig &config);
  void showOptions();
  void showHostMenu(size_t index, const POINT *screenPoint);
  // Adds the host to the favorites or removes it, then reloads the page.
  void toggleFavorite(size_t index);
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
  // The pointer is on the star of the hovered card.
  bool m_hoverStar;
  int m_pressed;
  bool m_pressedStar;
  int m_focus;
  // Host that has the tab stop of the grid.
  size_t m_hostFocus;
  bool m_trackingMouse;
  // A connection was asked for: the session replaces the page soon.
  bool m_connecting;
  // Cleared by the destructor: the menu of a host runs a modal loop.
  std::shared_ptr<bool> m_alive;
};

#endif
