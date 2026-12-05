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

#ifndef _OPTIONS_DRAWER_H_
#define _OPTIONS_DRAWER_H_

#include "ConnectionOptionsView.h"
#include "gui/d2d/ChromeRenderer.h"

#include <memory>
#include <string>

class ConnectionConfig;

// What the user did in the options drawer.
class OptionsDrawerListener
{
public:
  virtual ~OptionsDrawerListener() {}
  // OK (button or Enter): save() gives the options shown.
  virtual void onOptionsDrawerOk() = 0;
  // Cancel (button, the close button or Esc).
  virtual void onOptionsDrawerCancel() = 0;
};

// The connection options of a running session as a drawer at the right of
// the session tab, in the style of AnyDesk, instead of the modal Options
// dialog: a header with the title, the host and a close button, the options
// (ConnectionOptionsView, the rows of the Settings page), and OK and Cancel
// at the bottom. The session stays visible at its left. It only shows and
// reads the options; the session decides what OK means (the dialog's
// result).
//
// Keyboard: Tab and Shift+Tab cycle through the options, OK and Cancel;
// Enter is OK (except on Cancel or in an open drop-down list), Esc is
// Cancel. Drawn with Direct2D in the theme of the viewer (Light/Dark, live
// switch).
//
// A child window of the session view, hidden until show(); the session view
// places it (preferredWidth()).
class OptionsDrawer : private ConnectionOptionsViewListener
{
public:
  OptionsDrawer();
  ~OptionsDrawer();

  // Creates the hidden drawer as a child of parent. Returns false when it
  // cannot be created (the caller then keeps the dialog).
  bool create(HWND parent, OptionsDrawerListener *listener);

  HWND getHWnd() const { return m_hwnd; }
  bool isShown() const { return m_shown; }
  // The keyboard focus is in the drawer.
  bool hasFocus() const;
  // Window that takes the focus: the option that had it last, else the
  // first one.
  HWND focusHwnd() const;
  // Width in pixels for a session area of availableWidth pixels.
  int preferredWidth(int availableWidth) const;

  // Shows the options of config (a running session: the shared flag is
  // fixed) for host ("host:port").
  void show(const ConnectionConfig *config, const std::wstring &host);
  void hide();
  // Writes the options shown into config.
  void save(ConnectionConfig *config);

  void setDpi(UINT dpi);

private:
  OptionsDrawer(const OptionsDrawer &);
  OptionsDrawer &operator=(const OptionsDrawer &);

  // Drawn parts that take the focus or a click.
  enum Item
  {
    ITEM_NONE = -1,
    ITEM_CLOSE,
    ITEM_OK,
    ITEM_CANCEL
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  bool onKey(WPARAM key);
  // ConnectionOptionsViewListener.
  virtual void onOptionsChanged() {}
  virtual bool onOptionsKey(HWND control, WPARAM key);

  void layout();
  void paint();
  D2D1_RECT_F itemRect(int item) const;
  int hitTest(LPARAM lParam) const;
  void setHover(int item);
  void setFocusItem(int item);
  // Tab order: the options, OK, Cancel, around.
  void moveFocus(HWND from, bool backward);
  void activate(int item);
  void invalidate();

  HWND m_hwnd;
  OptionsDrawerListener *m_listener;
  ChromeRenderer m_chrome;
  std::unique_ptr<ConnectionOptionsView> m_view;
  std::wstring m_host;
  bool m_shown;
  // Last option that had the focus (restored when the tab is shown again).
  HWND m_lastOption;

  // Layout in DIPs, drawer coordinates.
  D2D1_RECT_F m_title;
  D2D1_RECT_F m_subtitle;
  D2D1_RECT_F m_close;
  D2D1_RECT_F m_body;
  D2D1_RECT_F m_footer;
  D2D1_RECT_F m_ok;
  D2D1_RECT_F m_cancel;

  int m_hover;
  int m_pressed;
  int m_focus;
  bool m_trackingMouse;
};

#endif
