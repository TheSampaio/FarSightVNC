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

#ifndef _SESSION_STATUS_PANEL_H_
#define _SESSION_STATUS_PANEL_H_

#include "gui/d2d/ChromeRenderer.h"

#include <string>
#include <vector>

// What the user did on the status panel.
class SessionStatusPanelListener
{
public:
  virtual ~SessionStatusPanelListener() {}
  // A button (click, Enter or Space on it), or Esc: the escape button.
  virtual void onStatusPanelButton(int id) = 0;
  // The timer of a panel that ticks (setTicking()), about five times a
  // second.
  virtual void onStatusPanelTick() {}
};

// A state of a session tab shown in the tab instead of a separate window,
// in the style of AnyDesk and RustDesk: a centered card over the whole
// session area with a Lucide icon on a tinted tile, a title, the host, an
// optional paragraph (the reason), an optional note (a countdown) and a row
// of buttons. The session view uses it for "connecting", for the reconnect
// prompt and for authentication errors; it decides what the buttons mean.
// The backdrop paints the whole area, so nothing of another tab shows
// through while the session has no picture.
//
// Keyboard: Tab, Shift+Tab, Left and Right move between the buttons; Enter
// and Space press the focused one; Esc presses the escape button. Drawn with
// Direct2D in the theme of the viewer (Light/Dark, live switch).
class SessionStatusPanel
{
public:
  struct Button
  {
    int id;
    std::wstring label;
    bool primary;
  };

  struct Content
  {
    // Lucide RCDATA resource and the system font glyph without SVG.
    int icon;
    wchar_t glyph;
    // The icon in the danger colors (an error).
    bool danger;
    std::wstring title;
    std::wstring host;
    std::wstring detail;
    std::wstring note;
    std::vector<Button> buttons;
    // The button focused first, and the one Esc presses (none: -1).
    int focusId;
    int escapeId;
  };

  SessionStatusPanel();
  ~SessionStatusPanel();

  // Creates the hidden panel as a child of parent. Returns false when the
  // window cannot be created (the caller then keeps its dialogs).
  bool create(HWND parent, SessionStatusPanelListener *listener);

  HWND getHWnd() const { return m_hwnd; }
  // The panel takes the keyboard itself (its buttons are drawn).
  HWND focusHwnd() const { return m_hwnd; }
  bool isShown() const { return m_shown; }

  // Shows content; the caller places the panel and decides about the focus.
  void show(const Content &content);
  // Changes the note (a countdown) and the buttons of the panel shown; the
  // focus stays on the same button id when it is still there.
  void update(const std::wstring &note, const std::vector<Button> &buttons, int escapeId);
  void hide();
  // Calls onStatusPanelTick() about five times a second while on.
  void setTicking(bool ticking);

  void setDpi(UINT dpi);

private:
  SessionStatusPanel(const SessionStatusPanel &);
  SessionStatusPanel &operator=(const SessionStatusPanel &);

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  bool onKey(WPARAM key);

  void layout();
  void paint();
  void paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box, ThemeColor color,
                 float glyphSize);
  // Index of the button under a client point in pixels, or -1.
  int hitTest(LPARAM lParam) const;
  int indexOf(int id) const;
  void setHover(int index);
  void moveFocus(bool forward);
  void press(int index);
  void invalidate();

  HWND m_hwnd;
  SessionStatusPanelListener *m_listener;
  ChromeRenderer m_chrome;
  Content m_content;
  bool m_shown;
  bool m_ticking;

  // Layout in DIPs, panel coordinates.
  D2D1_RECT_F m_card;
  D2D1_RECT_F m_icon;
  D2D1_RECT_F m_title;
  D2D1_RECT_F m_host;
  D2D1_RECT_F m_detail;
  D2D1_RECT_F m_note;
  std::vector<D2D1_RECT_F> m_buttons;

  // Indexes into m_content.buttons, or -1.
  int m_hover;
  int m_pressed;
  int m_focus;
  bool m_trackingMouse;
};

#endif
