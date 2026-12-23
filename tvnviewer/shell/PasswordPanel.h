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

#ifndef _PASSWORD_PANEL_H_
#define _PASSWORD_PANEL_H_

#include "gui/d2d/ChromeRenderer.h"

#include <string>

// What the user did on the password panel.
class PasswordPanelListener
{
public:
  virtual ~PasswordPanelListener() {}
  // Connect (button or Enter): takePassword() gives the text.
  virtual void onPasswordPanelSubmit() = 0;
  // Cancel (button or Esc).
  virtual void onPasswordPanelCancel() = 0;
};

// The VNC password prompt inside a session tab, in the style of AnyDesk and
// RustDesk: a centered card over the session area with the Lucide lock, the
// title, the host, a native password field (IME, accessibility, ES_PASSWORD)
// with a show/hide toggle, Connect and Cancel. Enter connects, Esc cancels,
// Tab moves between the field, the toggle and the buttons. Drawn with
// Direct2D in the theme of the viewer (Light/Dark, live switch). After a
// wrong password the panel shows the error in the danger color under the
// empty field (setError()); typing clears it.
//
// A child window of the session view, hidden until show(). It only shows and
// reads the field; the session view decides what an answer means.
class PasswordPanel
{
public:
  PasswordPanel();
  ~PasswordPanel();

  // Creates the hidden panel as a child of parent. Returns false when the
  // window cannot be created (the caller then keeps the classic dialog).
  bool create(HWND parent, PasswordPanelListener *listener);

  HWND getHWnd() const { return m_hwnd; }
  // The password field.
  HWND focusHwnd() const { return m_edit; }
  bool isShown() const { return m_shown; }

  // Shows the panel, with an empty masked field, for host (as typed by the
  // user, e.g. "host::5901"). The caller places the panel and decides about
  // the focus.
  void show(const std::wstring &host);
  // Hides the panel and wipes the field.
  void hide();
  // Error line under the field of the panel shown (empty: none); the field
  // is emptied for the next try.
  void setError(const std::wstring &error);
  // Moves the text of the field into *password and wipes the field.
  void takePassword(std::wstring *password);

  void setDpi(UINT dpi);

private:
  PasswordPanel(const PasswordPanel &);
  PasswordPanel &operator=(const PasswordPanel &);

  // Focusable parts, in tab order.
  enum Item
  {
    ITEM_NONE = -1,
    ITEM_FIELD,
    ITEM_TOGGLE,
    ITEM_CONNECT,
    ITEM_CANCEL,
    ITEM_COUNT
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  // Keys of the panel and of the field; true when handled.
  bool onKey(WPARAM key);

  void createEdit();
  void updateEditFont();
  void layout();
  void placeEdit();
  void paint();
  void paintButton(int item, const wchar_t *label, bool primary);
  void paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box, ThemeColor color,
                 float glyphSize);
  D2D1_RECT_F itemRect(int item) const;
  int hitTest(LPARAM lParam) const;
  void setHover(int item);
  void setFocusItem(int item);
  void moveFocus(bool forward);
  void activate(int item);
  void setRevealed(bool revealed);
  // Empties the field after overwriting its characters.
  void wipeField();
  void onThemeChanged();
  void invalidate();

  HWND m_hwnd;
  HWND m_edit;
  WNDPROC m_editBaseProc;
  HFONT m_editFont;
  HBRUSH m_fieldBrush;
  WPARAM m_passwordChar;
  PasswordPanelListener *m_listener;
  ChromeRenderer m_chrome;

  std::wstring m_hostLine;
  std::wstring m_error;
  bool m_shown;
  bool m_revealed;

  // Layout in DIPs, panel coordinates.
  D2D1_RECT_F m_card;
  D2D1_RECT_F m_icon;
  D2D1_RECT_F m_title;
  D2D1_RECT_F m_host;
  D2D1_RECT_F m_field;
  D2D1_RECT_F m_errorLine;
  D2D1_RECT_F m_toggle;
  D2D1_RECT_F m_connect;
  D2D1_RECT_F m_cancel;

  int m_hover;
  int m_pressed;
  int m_focus;
  bool m_trackingMouse;
};

#endif
