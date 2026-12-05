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

#include "OptionsDrawer.h"

#include "PanelChrome.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"
#include "../resource.h"

#include <algorithm>

namespace {

const wchar_t kWindowClassName[] = L"FsvOptionsDrawer";

// Texts of the drawer (the viewer UI is in English).
const wchar_t kTitle[] = L"Connection options";
const wchar_t kOk[] = L"OK";
const wchar_t kCancel[] = L"Cancel";

const wchar_t kGlyphClose = 0xE711;  // Cancel

// Layout in DIPs.
const float kWidth = 440.0f;
const float kMinWidth = 300.0f;
const float kPadding = 24.0f;
const float kHeaderHeight = 76.0f;
const float kTitleTop = 18.0f;
const float kTitleSize = 18.0f;
const float kTitleHeight = 24.0f;
const float kSubtitleHeight = 20.0f;
const float kCloseBox = 32.0f;
const float kCloseGlyph = 16.0f;
const float kFooterHeight = 72.0f;
const float kButtonWidth = 104.0f;
const float kButtonHeight = 40.0f;
const float kButtonGap = 8.0f;

bool contains(const D2D1_RECT_F &rect, float x, float y)
{
  return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

}

OptionsDrawer::OptionsDrawer()
: m_hwnd(0),
  m_listener(0),
  m_shown(false),
  m_lastOption(0),
  m_hover(ITEM_NONE),
  m_pressed(ITEM_NONE),
  m_focus(ITEM_NONE),
  m_trackingMouse(false)
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_title = m_subtitle = m_close = m_body = m_footer = m_ok = m_cancel = empty;
}

OptionsDrawer::~OptionsDrawer()
{
  // The form is a child window of the drawer: it goes first.
  m_view.reset();
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
}

bool OptionsDrawer::create(HWND parent, OptionsDrawerListener *listener)
{
  m_listener = listener;
  if (!registerClass()) {
    return false;
  }
  CreateWindowExW(0, kWindowClassName, kTitle, WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                  0, 0, 0, 0, parent, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return false;
  }
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  m_view.reset(new ConnectionOptionsView(m_hwnd, this));
  if (m_view->getHWnd() == 0) {
    m_view.reset();
    DestroyWindow(m_hwnd);
    return false;
  }
  return true;
}

bool OptionsDrawer::registerClass()
{
  WNDCLASSEXW wc;
  if (GetClassInfoExW(GetModuleHandle(0), kWindowClassName, &wc)) {
    return true;
  }
  ZeroMemory(&wc, sizeof(wc));
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = windowProc;
  wc.hInstance = GetModuleHandle(0);
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.lpszClassName = kWindowClassName;
  return RegisterClassExW(&wc) != 0;
}

LRESULT CALLBACK OptionsDrawer::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  OptionsDrawer *drawer;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    drawer = static_cast<OptionsDrawer *>(create->lpCreateParams);
    drawer->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(drawer));
  } else {
    drawer = reinterpret_cast<OptionsDrawer *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (drawer == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    drawer->m_hwnd = 0;
    drawer->m_shown = false;
    drawer->m_lastOption = 0;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return drawer->onMessage(message, wParam, lParam);
}

bool OptionsDrawer::hasFocus() const
{
  HWND focus = GetFocus();
  return m_hwnd != 0 && m_shown && focus != 0 && (focus == m_hwnd || IsChild(m_hwnd, focus));
}

HWND OptionsDrawer::focusHwnd() const
{
  if (m_focus != ITEM_NONE || !m_view) {
    return m_hwnd;
  }
  if (m_lastOption != 0 && IsWindow(m_lastOption) && m_view->contains(m_lastOption)) {
    return m_lastOption;
  }
  HWND first = m_view->nextTabStop(0, false);
  return first != 0 ? first : m_hwnd;
}

int OptionsDrawer::preferredWidth(int availableWidth) const
{
  int width = m_chrome.dipsToPixels(kWidth);
  int minimum = m_chrome.dipsToPixels(kMinWidth);
  // A narrow session area: the drawer takes it all, or as much as there is.
  if (availableWidth < width + minimum / 2) {
    width = availableWidth;
  }
  return (std::max)(0, width);
}

void OptionsDrawer::show(const ConnectionConfig *config, const std::wstring &host)
{
  if (m_hwnd == 0 || !m_view) {
    return;
  }
  m_host = host;
  m_view->load(config, true);
  m_hover = ITEM_NONE;
  m_pressed = ITEM_NONE;
  m_focus = ITEM_NONE;
  m_lastOption = 0;
  m_shown = true;
  SetWindowPos(m_hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  layout();
}

void OptionsDrawer::hide()
{
  if (m_hwnd == 0) {
    return;
  }
  m_shown = false;
  ShowWindow(m_hwnd, SW_HIDE);
}

void OptionsDrawer::save(ConnectionConfig *config)
{
  if (m_view) {
    m_view->save(config);
  }
}

void OptionsDrawer::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  if (m_view) {
    m_view->setDpi(dpi);
  }
  layout();
}

LRESULT OptionsDrawer::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == Theme::changedMessage()) {
    invalidate();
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
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS;
  case WM_SETFOCUS:
    // A drawn part keeps the focus; otherwise the options take it.
    if (m_focus == ITEM_NONE) {
      HWND target = focusHwnd();
      if (target != m_hwnd) {
        SetFocus(target);
      }
    }
    invalidate();
    return 0;
  case WM_KILLFOCUS:
    // An option took the focus (a click): no drawn part has it any more.
    if (m_view && m_view->contains(reinterpret_cast<HWND>(wParam))) {
      m_focus = ITEM_NONE;
    }
    invalidate();
    return 0;
  case WM_KEYDOWN:
    if (onKey(wParam)) {
      return 0;
    }
    break;
  case WM_CHAR:
    // Keys handled on WM_KEYDOWN: no beep.
    return 0;
  case WM_SETCURSOR:
    if (reinterpret_cast<HWND>(wParam) == m_hwnd && LOWORD(lParam) == HTCLIENT) {
      POINT point;
      GetCursorPos(&point);
      ScreenToClient(m_hwnd, &point);
      int item = hitTest(MAKELPARAM(point.x, point.y));
      SetCursor(LoadCursor(0, item != ITEM_NONE ? IDC_HAND : IDC_ARROW));
      return TRUE;
    }
    break;
  case WM_MOUSEMOVE:
    if (!m_trackingMouse) {
      TRACKMOUSEEVENT track;
      track.cbSize = sizeof(track);
      track.dwFlags = TME_LEAVE;
      track.hwndTrack = m_hwnd;
      track.dwHoverTime = 0;
      m_trackingMouse = !!TrackMouseEvent(&track);
    }
    setHover(hitTest(lParam));
    return 0;
  case WM_MOUSELEAVE:
    m_trackingMouse = false;
    setHover(ITEM_NONE);
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
  {
    int item = hitTest(lParam);
    if (item != ITEM_NONE) {
      m_pressed = item;
      SetCapture(m_hwnd);
      invalidate();
    }
    return 0;
  }
  case WM_LBUTTONUP:
  {
    int pressed = m_pressed;
    if (pressed == ITEM_NONE) {
      return 0;
    }
    m_pressed = ITEM_NONE;
    ReleaseCapture();
    invalidate();
    if (hitTest(lParam) == pressed) {
      activate(pressed);
    }
    return 0;
  }
  case WM_CAPTURECHANGED:
    if (m_pressed != ITEM_NONE) {
      m_pressed = ITEM_NONE;
      invalidate();
    }
    return 0;
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

bool OptionsDrawer::onKey(WPARAM key)
{
  if (GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) {
    // Ctrl+Tab and the other shortcuts belong to the window.
    return false;
  }
  switch (key) {
  case VK_TAB:
    moveFocus(0, GetKeyState(VK_SHIFT) < 0);
    return true;
  case VK_RETURN:
    activate(m_focus == ITEM_CANCEL || m_focus == ITEM_CLOSE ? m_focus : ITEM_OK);
    return true;
  case VK_SPACE:
    if (m_focus != ITEM_NONE) {
      activate(m_focus);
    }
    return true;
  case VK_ESCAPE:
    activate(ITEM_CANCEL);
    return true;
  }
  return false;
}

bool OptionsDrawer::onOptionsKey(HWND control, WPARAM key)
{
  if (GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) {
    return false;
  }
  switch (key) {
  case VK_TAB:
    moveFocus(control, GetKeyState(VK_SHIFT) < 0);
    return true;
  case VK_RETURN:
    activate(ITEM_OK);
    return true;
  case VK_ESCAPE:
    activate(ITEM_CANCEL);
    return true;
  }
  return false;
}

void OptionsDrawer::moveFocus(HWND from, bool backward)
{
  // The options, then OK and Cancel, around. from is a control of the form,
  // or 0 when a drawn part has the focus.
  if (from != 0 && m_view) {
    HWND next = m_view->nextTabStop(from, backward);
    if (next != 0) {
      SetFocus(next);
      return;
    }
    setFocusItem(backward ? ITEM_CANCEL : ITEM_OK);
    return;
  }
  HWND edge = m_view ? m_view->nextTabStop(0, backward) : 0;
  if (!backward) {
    if (m_focus == ITEM_OK) {
      setFocusItem(ITEM_CANCEL);
    } else if (edge != 0) {
      m_focus = ITEM_NONE;
      SetFocus(edge);
    } else {
      setFocusItem(ITEM_OK);
    }
  } else {
    if (m_focus == ITEM_CANCEL) {
      setFocusItem(ITEM_OK);
    } else if (edge != 0) {
      m_focus = ITEM_NONE;
      SetFocus(edge);
    } else {
      setFocusItem(ITEM_CANCEL);
    }
  }
  invalidate();
}

void OptionsDrawer::setFocusItem(int item)
{
  HWND focus = GetFocus();
  if (m_view && m_view->contains(focus) && focus != m_view->getHWnd()) {
    m_lastOption = focus;
  }
  m_focus = item;
  if (m_hwnd != 0) {
    SetFocus(m_hwnd);
  }
  invalidate();
}

void OptionsDrawer::activate(int item)
{
  if (m_listener == 0) {
    return;
  }
  switch (item) {
  case ITEM_OK:
    m_listener->onOptionsDrawerOk();
    break;
  case ITEM_CANCEL:
  case ITEM_CLOSE:
    m_listener->onOptionsDrawerCancel();
    break;
  }
}

void OptionsDrawer::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  float height = m_chrome.pixelsToDips(client.bottom - client.top);
  float left = kPadding;
  float right = width - kPadding;
  m_close = D2D1::RectF(right - kCloseBox, kTitleTop - 4.0f, right, kTitleTop - 4.0f + kCloseBox);
  m_title = D2D1::RectF(left, kTitleTop, m_close.left - 8.0f, kTitleTop + kTitleHeight);
  m_subtitle = D2D1::RectF(left, m_title.bottom + 2.0f, m_close.left - 8.0f,
                           m_title.bottom + 2.0f + kSubtitleHeight);
  float footerTop = (std::max)(kHeaderHeight, height - kFooterHeight);
  m_body = D2D1::RectF(0.0f, kHeaderHeight, width, footerTop);
  m_footer = D2D1::RectF(0.0f, footerTop, width, height);
  float buttonTop = footerTop + (kFooterHeight - kButtonHeight) / 2.0f;
  m_cancel = D2D1::RectF(right - kButtonWidth, buttonTop, right, buttonTop + kButtonHeight);
  m_ok = D2D1::RectF(m_cancel.left - kButtonGap - kButtonWidth, buttonTop,
                     m_cancel.left - kButtonGap, buttonTop + kButtonHeight);
  if (m_view) {
    // Between the dividers, right of the left border.
    int x = m_chrome.dipsToPixels(1.0f);
    int top = m_chrome.dipsToPixels(m_body.top + 1.0f);
    int bottom = m_chrome.dipsToPixels(m_body.bottom);
    SetWindowPos(m_view->getHWnd(), 0, x, top, (std::max)(0L, client.right - x),
                 (std::max)(0, bottom - top), SWP_NOZORDER | SWP_NOACTIVATE);
  }
  invalidate();
}

D2D1_RECT_F OptionsDrawer::itemRect(int item) const
{
  switch (item) {
  case ITEM_CLOSE:
    return m_close;
  case ITEM_OK:
    return m_ok;
  case ITEM_CANCEL:
    return m_cancel;
  }
  return D2D1::RectF();
}

int OptionsDrawer::hitTest(LPARAM lParam) const
{
  float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
  float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
  const int items[] = { ITEM_CLOSE, ITEM_OK, ITEM_CANCEL };
  for (size_t i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
    if (contains(itemRect(items[i]), x, y)) {
      return items[i];
    }
  }
  return ITEM_NONE;
}

void OptionsDrawer::setHover(int item)
{
  if (item != m_hover) {
    m_hover = item;
    invalidate();
  }
}

void OptionsDrawer::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void OptionsDrawer::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  ThemeColor card = PanelChrome::cardColor(theme);
  if (!m_chrome.beginDraw()) {
    // No Direct2D: the background only; the options, Enter and Esc work.
    HBRUSH brush = CreateSolidBrush(RGB((card >> 16) & 0xFF, (card >> 8) & 0xFF, card & 0xFF));
    FillRect(dc, &ps.rcPaint, brush);
    DeleteObject(brush);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(card);
  RECT client;
  GetClientRect(m_hwnd, &client);
  float height = m_chrome.pixelsToDips(client.bottom - client.top);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  // The edge toward the session, and the dividers of the header and footer.
  m_chrome.fillRect(D2D1::RectF(0.0f, 0.0f, 1.0f, height), theme.border);
  m_chrome.fillRect(D2D1::RectF(1.0f, m_body.top, width, m_body.top + 1.0f), theme.border);
  m_chrome.fillRect(D2D1::RectF(1.0f, m_footer.top, width, m_footer.top + 1.0f), theme.border);

  m_chrome.drawText(kTitle, m_title, theme.text, kTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  m_chrome.drawText(m_host.c_str(), m_subtitle, theme.mutedText, theme.fontSizeBody);

  bool focused = GetFocus() == m_hwnd;
  if (m_pressed == ITEM_CLOSE) {
    m_chrome.fillRoundRect(m_close, theme.cornerRadius, theme.pressed);
  } else if (m_hover == ITEM_CLOSE) {
    m_chrome.fillRoundRect(m_close, theme.cornerRadius, theme.hover);
  }
  float inset = (kCloseBox - kCloseGlyph) / 2.0f;
  D2D1_RECT_F glyph = PanelChrome::inflate(m_close, -inset);
  if (!m_chrome.drawSvgIcon(IDR_LUCIDE_X, glyph, theme.mutedText)) {
    m_chrome.drawIconGlyph(kGlyphClose, glyph, theme.mutedText, kCloseGlyph - 2.0f);
  }

  PanelChrome::paintButton(&m_chrome, m_ok, kOk, true, m_hover == ITEM_OK,
                           m_pressed == ITEM_OK, focused && m_focus == ITEM_OK);
  PanelChrome::paintButton(&m_chrome, m_cancel, kCancel, false, m_hover == ITEM_CANCEL,
                           m_pressed == ITEM_CANCEL, focused && m_focus == ITEM_CANCEL);
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}
