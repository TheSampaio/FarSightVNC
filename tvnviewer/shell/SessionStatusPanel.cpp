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

#include "SessionStatusPanel.h"

#include "PanelChrome.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"

#include <algorithm>
#include <cmath>

namespace {

const wchar_t kWindowClassName[] = L"FsvSessionStatusPanel";

const UINT_PTR kTickTimer = 1;
const UINT kTickMs = 200;

// Layout in DIPs.
const float kCardWidth = 440.0f;
const float kCardPadding = 32.0f;
const float kCardRadius = 12.0f;
const float kCardMargin = 16.0f;
const float kIconTile = 56.0f;
const float kIconGlyph = 26.0f;
const float kIconRadius = 14.0f;
const float kIconGap = 20.0f;
const float kTitleSize = 20.0f;
const float kTitleHeight = 28.0f;
const float kTitleGap = 4.0f;
const float kHostHeight = 20.0f;
const float kDetailGap = 16.0f;
const float kDetailSize = 14.0f;
const float kNoteGap = 12.0f;
const float kButtonsGap = 28.0f;
const float kButtonHeight = 40.0f;
const float kButtonGap = 8.0f;

COLORREF toColorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

bool contains(const D2D1_RECT_F &rect, float x, float y)
{
  return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

}

SessionStatusPanel::SessionStatusPanel()
: m_hwnd(0),
  m_listener(0),
  m_shown(false),
  m_ticking(false),
  m_hover(-1),
  m_pressed(-1),
  m_focus(-1),
  m_trackingMouse(false)
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_card = m_icon = m_title = m_host = m_detail = m_note = empty;
  m_content.icon = 0;
  m_content.glyph = 0;
  m_content.danger = false;
  m_content.focusId = -1;
  m_content.escapeId = -1;
}

SessionStatusPanel::~SessionStatusPanel()
{
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
}

bool SessionStatusPanel::create(HWND parent, SessionStatusPanelListener *listener)
{
  m_listener = listener;
  if (!registerClass()) {
    return false;
  }
  CreateWindowExW(0, kWindowClassName, L"", WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                  0, 0, 0, 0, parent, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return false;
  }
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  return true;
}

bool SessionStatusPanel::registerClass()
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

LRESULT CALLBACK SessionStatusPanel::windowProc(HWND hwnd, UINT message, WPARAM wParam,
                                                LPARAM lParam)
{
  SessionStatusPanel *panel;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    panel = static_cast<SessionStatusPanel *>(create->lpCreateParams);
    panel->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(panel));
  } else {
    panel = reinterpret_cast<SessionStatusPanel *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (panel == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    panel->m_hwnd = 0;
    panel->m_shown = false;
    panel->m_ticking = false;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return panel->onMessage(message, wParam, lParam);
}

void SessionStatusPanel::show(const Content &content)
{
  if (m_hwnd == 0) {
    return;
  }
  m_content = content;
  m_hover = -1;
  m_pressed = -1;
  m_focus = indexOf(content.focusId);
  if (m_focus < 0 && !content.buttons.empty()) {
    m_focus = 0;
  }
  m_shown = true;
  layout();
  SetWindowPos(m_hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  invalidate();
}

void SessionStatusPanel::update(const std::wstring &note, const std::vector<Button> &buttons,
                                int escapeId)
{
  int focusId = m_focus >= 0 && m_focus < static_cast<int>(m_content.buttons.size())
                ? m_content.buttons[m_focus].id : -1;
  m_content.note = note;
  m_content.buttons = buttons;
  m_content.escapeId = escapeId;
  m_focus = indexOf(focusId);
  if (m_focus < 0 && !buttons.empty()) {
    m_focus = 0;
  }
  if (m_hover >= static_cast<int>(buttons.size())) {
    m_hover = -1;
  }
  m_pressed = -1;
  // The note may take another number of lines, the buttons another width.
  layout();
}

void SessionStatusPanel::hide()
{
  setTicking(false);
  if (m_hwnd == 0) {
    return;
  }
  m_shown = false;
  ShowWindow(m_hwnd, SW_HIDE);
}

void SessionStatusPanel::setTicking(bool ticking)
{
  if (m_hwnd == 0 || ticking == m_ticking) {
    return;
  }
  m_ticking = ticking;
  if (ticking) {
    SetTimer(m_hwnd, kTickTimer, kTickMs, 0);
  } else {
    KillTimer(m_hwnd, kTickTimer);
  }
}

void SessionStatusPanel::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  layout();
}

int SessionStatusPanel::indexOf(int id) const
{
  for (size_t i = 0; i < m_content.buttons.size(); i++) {
    if (m_content.buttons[i].id == id) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

LRESULT SessionStatusPanel::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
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
  case WM_TIMER:
    if (wParam == kTickTimer) {
      if (m_listener != 0) {
        m_listener->onStatusPanelTick();
      }
      return 0;
    }
    break;
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS;
  case WM_SETFOCUS:
  case WM_KILLFOCUS:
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
      SetCursor(LoadCursor(0, hitTest(MAKELPARAM(point.x, point.y)) >= 0 ? IDC_HAND : IDC_ARROW));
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
    setHover(-1);
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
  {
    int index = hitTest(lParam);
    if (index >= 0) {
      m_pressed = index;
      SetCapture(m_hwnd);
      invalidate();
    }
    return 0;
  }
  case WM_LBUTTONUP:
  {
    int pressed = m_pressed;
    if (pressed < 0) {
      return 0;
    }
    m_pressed = -1;
    ReleaseCapture();
    invalidate();
    if (hitTest(lParam) == pressed) {
      press(pressed);
    }
    return 0;
  }
  case WM_CAPTURECHANGED:
    if (m_pressed >= 0) {
      m_pressed = -1;
      invalidate();
    }
    return 0;
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

bool SessionStatusPanel::onKey(WPARAM key)
{
  bool control = GetKeyState(VK_CONTROL) < 0;
  bool alt = GetKeyState(VK_MENU) < 0;
  if (control || alt) {
    // Ctrl+Tab and the other shortcuts belong to the window.
    return false;
  }
  switch (key) {
  case VK_TAB:
    moveFocus(GetKeyState(VK_SHIFT) >= 0);
    return true;
  case VK_RIGHT:
  case VK_LEFT:
    moveFocus(key == VK_RIGHT);
    return true;
  case VK_RETURN:
  case VK_SPACE:
    press(m_focus);
    return true;
  case VK_ESCAPE:
    press(indexOf(m_content.escapeId));
    return true;
  }
  return false;
}

void SessionStatusPanel::moveFocus(bool forward)
{
  int count = static_cast<int>(m_content.buttons.size());
  if (count == 0) {
    return;
  }
  int current = m_focus < 0 ? 0 : m_focus;
  m_focus = forward ? (current + 1) % count : (current + count - 1) % count;
  invalidate();
}

void SessionStatusPanel::press(int index)
{
  if (index < 0 || index >= static_cast<int>(m_content.buttons.size()) || m_listener == 0) {
    return;
  }
  // The listener may change or hide the panel.
  m_listener->onStatusPanelButton(m_content.buttons[index].id);
}

void SessionStatusPanel::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  float height = m_chrome.pixelsToDips(client.bottom - client.top);
  const ThemeTokens &theme = currentTheme();

  float cardWidth = (std::min)(kCardWidth, (std::max)(width - 2.0f * kCardMargin, 280.0f));
  float textWidth = cardWidth - 2.0f * kCardPadding;
  float detailHeight = m_content.detail.empty()
    ? 0.0f : std::ceil(m_chrome.measureParagraph(m_content.detail.c_str(), textWidth, kDetailSize));
  float noteHeight = m_content.note.empty()
    ? 0.0f : std::ceil(m_chrome.measureParagraph(m_content.note.c_str(), textWidth,
                                                 theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD));
  float cardHeight = kCardPadding + kIconTile + kIconGap + kTitleHeight + kTitleGap + kHostHeight +
                     (detailHeight > 0.0f ? kDetailGap + detailHeight : 0.0f) +
                     (noteHeight > 0.0f ? kNoteGap + noteHeight : 0.0f) +
                     (m_content.buttons.empty() ? 0.0f : kButtonsGap + kButtonHeight) +
                     kCardPadding;

  // Centered; a window smaller than the card keeps it at the top left
  // margin and clips the rest.
  float left = (std::max)(kCardMargin, (width - cardWidth) / 2.0f);
  float top = (std::max)(kCardMargin, (height - cardHeight) / 2.0f);
  left = m_chrome.pixelsToDips(m_chrome.dipsToPixels(left));
  top = m_chrome.pixelsToDips(m_chrome.dipsToPixels(top));
  m_card = D2D1::RectF(left, top, left + cardWidth, top + cardHeight);

  float contentLeft = m_card.left + kCardPadding;
  float contentRight = m_card.right - kCardPadding;
  float center = (m_card.left + m_card.right) / 2.0f;
  float y = m_card.top + kCardPadding;
  m_icon = D2D1::RectF(center - kIconTile / 2.0f, y, center + kIconTile / 2.0f, y + kIconTile);
  y = m_icon.bottom + kIconGap;
  m_title = D2D1::RectF(contentLeft, y, contentRight, y + kTitleHeight);
  y = m_title.bottom + kTitleGap;
  m_host = D2D1::RectF(contentLeft, y, contentRight, y + kHostHeight);
  y = m_host.bottom;
  m_detail = D2D1::RectF();
  if (detailHeight > 0.0f) {
    y += kDetailGap;
    m_detail = D2D1::RectF(contentLeft, y, contentRight, y + detailHeight);
    y = m_detail.bottom;
  }
  m_note = D2D1::RectF();
  if (noteHeight > 0.0f) {
    y += kNoteGap;
    m_note = D2D1::RectF(contentLeft, y, contentRight, y + noteHeight);
    y = m_note.bottom;
  }
  m_buttons.clear();
  size_t count = m_content.buttons.size();
  if (count > 0) {
    y += kButtonsGap;
    float buttonWidth = (contentRight - contentLeft - kButtonGap * (count - 1)) / count;
    for (size_t i = 0; i < count; i++) {
      float x = contentLeft + i * (buttonWidth + kButtonGap);
      m_buttons.push_back(D2D1::RectF(x, y, x + buttonWidth, y + kButtonHeight));
    }
  }
  invalidate();
}

int SessionStatusPanel::hitTest(LPARAM lParam) const
{
  float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
  float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
  for (size_t i = 0; i < m_buttons.size(); i++) {
    if (contains(m_buttons[i], x, y)) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

void SessionStatusPanel::setHover(int index)
{
  if (index != m_hover) {
    m_hover = index;
    invalidate();
  }
}

void SessionStatusPanel::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void SessionStatusPanel::paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box,
                                   ThemeColor color, float glyphSize)
{
  if (!m_chrome.drawSvgIcon(resourceId, box, color)) {
    m_chrome.drawIconGlyph(glyph, box, color, glyphSize);
  }
}

void SessionStatusPanel::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    // No Direct2D: the background only, which still covers the area; the
    // keys work.
    HBRUSH brush = CreateSolidBrush(toColorRef(PanelChrome::backdropColor(theme)));
    FillRect(dc, &ps.rcPaint, brush);
    DeleteObject(brush);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(PanelChrome::backdropColor(theme));

  m_chrome.fillRoundRect(m_card, kCardRadius, PanelChrome::cardColor(theme));
  m_chrome.drawRoundRect(PanelChrome::inflate(m_card, -0.5f), kCardRadius, theme.border, 1.0f);

  m_chrome.fillRoundRect(m_icon, kIconRadius, m_content.danger ? theme.dangerSurface : theme.selected);
  float glyphInset = (kIconTile - kIconGlyph) / 2.0f;
  paintIcon(m_content.icon, m_content.glyph, PanelChrome::inflate(m_icon, -glyphInset),
            m_content.danger ? theme.danger : theme.selectedText, kIconGlyph - 2.0f);

  m_chrome.drawText(m_content.title.c_str(), m_title, theme.text, kTitleSize,
                    DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  m_chrome.drawText(m_content.host.c_str(), m_host, theme.mutedText, theme.fontSizeBody,
                    DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
  if (!m_content.detail.empty()) {
    m_chrome.drawParagraph(m_content.detail.c_str(), m_detail, theme.mutedText, kDetailSize,
                           DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  if (!m_content.note.empty()) {
    m_chrome.drawParagraph(m_content.note.c_str(), m_note, theme.text, theme.fontSizeBody,
                           DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  }

  bool focused = GetFocus() == m_hwnd;
  for (size_t i = 0; i < m_buttons.size() && i < m_content.buttons.size(); i++) {
    int index = static_cast<int>(i);
    PanelChrome::paintButton(&m_chrome, m_buttons[i], m_content.buttons[i].label.c_str(),
                             m_content.buttons[i].primary, m_hover == index, m_pressed == index,
                             focused && m_focus == index);
  }
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}
