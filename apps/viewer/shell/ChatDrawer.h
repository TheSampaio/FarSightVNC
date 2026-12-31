// Copyright (C) 2026 FarSightVNC contributors. GPL-2.0-or-later.
//
// Added for FarSightVNC on 2026-12-30: the chat with the user of a FarSight
// server, as a drawer inside the session tab.
//

#ifndef _CHAT_DRAWER_H_
#define _CHAT_DRAWER_H_

#include "gui/d2d/ChromeRenderer.h"

#include <string>
#include <vector>

// What the user did in the chat drawer.
class ChatDrawerListener
{
public:
  virtual ~ChatDrawerListener() {}
  // Send (button or Enter) with what was typed; the session sends it and
  // adds it with addMessage() when it went out.
  virtual void onChatDrawerSend(const std::wstring &text) = 0;
  // The close button or Esc.
  virtual void onChatDrawerClose() = 0;
};

// The chat with the user of the remote computer (FarSight server only) as a
// drawer at the right of the session tab, like the options drawer and the
// chat of AnyDesk: a header with the title, the host and a close button, the
// messages (sender, time and text in a bubble; this side at the right), and
// at the bottom an input box with a Send button. Enter sends, Esc closes.
//
// The text is plain text drawn with DirectWrite: no markup is ever
// interpreted. The messages live only in memory: the session clears them
// when its connection ends. Drawn with Direct2D in the theme of the viewer
// (Light/Dark, live switch) and in the language of the viewer.
//
// A child window of the session view, hidden until show(); the session view
// places it (preferredWidth()). Messages can be added while it is hidden.
class ChatDrawer
{
public:
  ChatDrawer();
  ~ChatDrawer();

  // Creates the hidden drawer as a child of parent. Returns false when it
  // cannot be created.
  bool create(HWND parent, ChatDrawerListener *listener);

  HWND getHWnd() const { return m_hwnd; }
  bool isShown() const { return m_shown; }
  // The keyboard focus is in the drawer.
  bool hasFocus() const;
  // Window that takes the focus: the input box.
  HWND focusHwnd() const;
  // Width in pixels for a session area of availableWidth pixels.
  int preferredWidth(int availableWidth) const;

  // Shows the drawer for host (the session name).
  void show(const std::wstring &host);
  void hide();
  void place(HWND after, const RECT &bounds);

  // A message of this side (mine) or of the remote user, at the current
  // time.
  void addMessage(bool mine, const std::wstring &text);
  // Forgets every message (the connection ended).
  void clear();
  size_t messageCount() const { return m_entries.size(); }
  // The input box takes text only while the chat can be used.
  void setCanSend(bool canSend);

  void setDpi(UINT dpi);

private:
  ChatDrawer(const ChatDrawer &);
  ChatDrawer &operator=(const ChatDrawer &);

  enum Item
  {
    ITEM_NONE = -1,
    ITEM_CLOSE,
    ITEM_SEND
  };

  struct Entry
  {
    bool mine;
    std::wstring text;
    std::wstring time;
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  bool onKey(WPARAM key);
  void createEdit();
  void stepEntrance();
  void updateEditFont();
  void updateEditTexts();
  void onThemeChanged();

  void layout();
  void paint();
  // Height in DIPs of every message at the current width.
  float contentHeight();
  void scrollBy(float dips);
  D2D1_RECT_F itemRect(int item) const;
  int hitTest(LPARAM lParam) const;
  void setHover(int item);
  void activate(int item);
  void send();
  void invalidate();

  HWND m_hwnd;
  HWND m_edit;
  WNDPROC m_editBaseProc;
  HFONT m_editFont;
  HBRUSH m_fieldBrush;
  ChatDrawerListener *m_listener;
  ChromeRenderer m_chrome;
  std::wstring m_host;
  bool m_shown;
  bool m_canSend;
  RECT m_bounds = {};
  DWORD m_entranceStart = 0;
  bool m_entering = false;
  bool m_laidOut = false;

  std::vector<Entry> m_entries;
  // How far the list is scrolled up from its end, in DIPs.
  float m_scroll;

  // Layout in DIPs, drawer coordinates.
  D2D1_RECT_F m_title;
  D2D1_RECT_F m_subtitle;
  D2D1_RECT_F m_close;
  D2D1_RECT_F m_body;
  D2D1_RECT_F m_footer;
  D2D1_RECT_F m_field;
  D2D1_RECT_F m_send;

  int m_hover;
  int m_pressed;
  bool m_sendFocused;
  bool m_trackingMouse;
};

#endif
