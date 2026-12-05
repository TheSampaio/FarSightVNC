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

#include "PasswordPanel.h"

#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"
#include "../resource.h"

#include <algorithm>
#include <vector>

namespace {

const wchar_t kWindowClassName[] = L"FsvPasswordPanel";

// Texts of the panel (the viewer UI is in English).
const wchar_t kTitle[] = L"Password required";
const wchar_t kHostFormatBefore[] = L"Enter the password for ";
const wchar_t kHostFormatAfter[] = L".";
const wchar_t kPlaceholder[] = L"Password";
const wchar_t kConnect[] = L"Connect";
const wchar_t kCancel[] = L"Cancel";

// System icon font glyphs: the fallback of the Lucide icons (no SVG before
// Windows 10 1703).
const wchar_t kGlyphLock = 0xE72E;    // Lock
const wchar_t kGlyphShow = 0xE7B3;    // RedEye
const wchar_t kGlyphHide = 0xED1A;    // Hide

// Layout in DIPs.
const float kCardWidth = 400.0f;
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
const float kHostGap = 24.0f;
const float kFieldHeight = 44.0f;
const float kFieldRadius = 8.0f;
const float kFieldPadding = 14.0f;
const float kFieldFontSize = 15.0f;
const float kToggleBox = 32.0f;
const float kToggleInset = 6.0f;
const float kToggleGlyph = 18.0f;
const float kButtonsGap = 28.0f;
const float kButtonHeight = 40.0f;
const float kButtonGap = 8.0f;
const float kCardHeight = kCardPadding + kIconTile + kIconGap + kTitleHeight + kTitleGap +
                          kHostHeight + kHostGap + kFieldHeight + kButtonsGap + kButtonHeight +
                          kCardPadding;

COLORREF toColorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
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

// Background around the card: one step below the card in both palettes, so
// the card stands out (light: zinc-100 under white; dark: the page color
// under the raised surface).
ThemeColor backdropColor(const ThemeTokens &theme)
{
  return Theme::isDark() ? theme.background : theme.surface;
}

ThemeColor cardColor(const ThemeTokens &theme)
{
  return Theme::isDark() ? theme.surface : theme.background;
}

}

PasswordPanel::PasswordPanel()
: m_hwnd(0),
  m_edit(0),
  m_editBaseProc(0),
  m_editFont(0),
  m_fieldBrush(0),
  m_passwordChar(0),
  m_listener(0),
  m_shown(false),
  m_revealed(false),
  m_hover(ITEM_NONE),
  m_pressed(ITEM_NONE),
  m_focus(ITEM_FIELD),
  m_trackingMouse(false)
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_card = m_icon = m_title = m_host = m_field = m_toggle = m_connect = m_cancel = empty;
}

PasswordPanel::~PasswordPanel()
{
  if (m_hwnd != 0) {
    wipeField();
    DestroyWindow(m_hwnd);
  }
  if (m_editFont != 0) {
    DeleteObject(m_editFont);
  }
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
}

bool PasswordPanel::create(HWND parent, PasswordPanelListener *listener)
{
  m_listener = listener;
  if (!registerClass()) {
    return false;
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  CreateWindowExW(0, kWindowClassName, L"Password required",
                  WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                  0, 0, 0, 0, parent, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return false;
  }
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  createEdit();
  if (m_edit == 0) {
    DestroyWindow(m_hwnd);
    return false;
  }
  return true;
}

bool PasswordPanel::registerClass()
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

void PasswordPanel::createEdit()
{
  m_edit = CreateWindowExW(0, L"EDIT", L"",
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | ES_PASSWORD,
                           0, 0, 0, 0, m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_edit == 0) {
    return;
  }
  SetWindowLongPtr(m_edit, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  m_editBaseProc = reinterpret_cast<WNDPROC>(
    SetWindowLongPtr(m_edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(editProc)));
  // The mask of the field (Common Controls 6 uses a dot), restored when the
  // password is hidden again.
  m_passwordChar = SendMessage(m_edit, EM_GETPASSWORDCHAR, 0, 0);
  if (m_passwordChar == 0) {
    m_passwordChar = L'*';
  }
  SendMessage(m_edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(kPlaceholder));
  Theme::applyControlTheme(m_edit);
  updateEditFont();
}

void PasswordPanel::updateEditFont()
{
  if (m_edit == 0) {
    return;
  }
  HFONT font = CreateFontW(-m_chrome.dipsToPixels(kFieldFontSize), 0, 0, 0, FW_NORMAL,
                           FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                           currentTheme().fontFamily);
  SendMessage(m_edit, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  SendMessage(m_edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
  if (m_editFont != 0) {
    DeleteObject(m_editFont);
  }
  m_editFont = font;
}

LRESULT CALLBACK PasswordPanel::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  PasswordPanel *panel;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    panel = static_cast<PasswordPanel *>(create->lpCreateParams);
    panel->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(panel));
  } else {
    panel = reinterpret_cast<PasswordPanel *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (panel == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    panel->m_hwnd = 0;
    panel->m_edit = 0;
    panel->m_shown = false;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return panel->onMessage(message, wParam, lParam);
}

LRESULT CALLBACK PasswordPanel::editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  PasswordPanel *panel = reinterpret_cast<PasswordPanel *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  switch (message) {
  case WM_KEYDOWN:
    if (panel->onKey(wParam)) {
      return 0;
    }
    break;
  case WM_CHAR:
    // Tab, Enter and Esc are handled on WM_KEYDOWN: no beep.
    if (wParam == L'\t' || wParam == L'\r' || wParam == L'\n' || wParam == 0x1B) {
      return 0;
    }
    break;
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS | CallWindowProc(panel->m_editBaseProc, hwnd, message, wParam, lParam);
  }
  return CallWindowProc(panel->m_editBaseProc, hwnd, message, wParam, lParam);
}

LRESULT PasswordPanel::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == Theme::changedMessage()) {
    onThemeChanged();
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
  case WM_CTLCOLOREDIT:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, toColorRef(currentTheme().text));
    SetBkColor(dc, toColorRef(currentTheme().field));
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_COMMAND:
    if (reinterpret_cast<HWND>(lParam) == m_edit && m_edit != 0) {
      switch (HIWORD(wParam)) {
      case EN_SETFOCUS:
        m_focus = ITEM_FIELD;
        invalidate();
        break;
      case EN_KILLFOCUS:
        invalidate();
        break;
      }
      return 0;
    }
    break;
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS;
  case WM_SETFOCUS:
    // The field takes the focus unless a drawn part has it.
    if (m_focus == ITEM_FIELD || m_focus == ITEM_NONE) {
      m_focus = ITEM_FIELD;
      if (m_edit != 0) {
        SetFocus(m_edit);
      }
    }
    invalidate();
    return 0;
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
      int item = hitTest(MAKELPARAM(point.x, point.y));
      LPCTSTR cursor = IDC_ARROW;
      if (item == ITEM_FIELD) {
        cursor = IDC_IBEAM;
      } else if (item != ITEM_NONE) {
        cursor = IDC_HAND;
      }
      SetCursor(LoadCursor(0, cursor));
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
    if (item == ITEM_FIELD) {
      // The box around the field.
      if (m_edit != 0) {
        SetFocus(m_edit);
      }
      return 0;
    }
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

bool PasswordPanel::onKey(WPARAM key)
{
  bool shift = GetKeyState(VK_SHIFT) < 0;
  bool control = GetKeyState(VK_CONTROL) < 0;
  bool alt = GetKeyState(VK_MENU) < 0;
  bool fromEdit = GetFocus() == m_edit;
  switch (key) {
  case VK_TAB:
    // Ctrl+Tab belongs to the tabs of the window (ShellWindow).
    if (control || alt) {
      return false;
    }
    moveFocus(!shift);
    return true;
  case VK_RETURN:
    // Enter connects, unless Cancel or the toggle has the focus.
    if (!fromEdit && (m_focus == ITEM_CANCEL || m_focus == ITEM_TOGGLE)) {
      activate(m_focus);
    } else {
      activate(ITEM_CONNECT);
    }
    return true;
  case VK_ESCAPE:
    activate(ITEM_CANCEL);
    return true;
  case VK_SPACE:
    if (fromEdit) {
      return false;
    }
    activate(m_focus);
    return true;
  }
  return false;
}

void PasswordPanel::show(const std::wstring &host)
{
  if (m_hwnd == 0) {
    return;
  }
  m_hostLine = std::wstring(kHostFormatBefore) + host + kHostFormatAfter;
  wipeField();
  setRevealed(false);
  m_focus = ITEM_FIELD;
  m_hover = ITEM_NONE;
  m_pressed = ITEM_NONE;
  m_shown = true;
  layout();
  SetWindowPos(m_hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
  invalidate();
}

void PasswordPanel::hide()
{
  if (m_hwnd == 0) {
    return;
  }
  m_shown = false;
  wipeField();
  setRevealed(false);
  ShowWindow(m_hwnd, SW_HIDE);
}

void PasswordPanel::takePassword(std::wstring *password)
{
  password->clear();
  if (m_edit == 0) {
    return;
  }
  int length = GetWindowTextLengthW(m_edit);
  if (length > 0) {
    std::vector<wchar_t> buffer(static_cast<size_t>(length) + 1, L'\0');
    int copied = GetWindowTextW(m_edit, &buffer[0], length + 1);
    password->assign(&buffer[0], copied > 0 ? static_cast<size_t>(copied) : 0);
    SecureZeroMemory(&buffer[0], buffer.size() * sizeof(wchar_t));
  }
  wipeField();
}

void PasswordPanel::wipeField()
{
  if (m_edit == 0) {
    return;
  }
  // Overwrite the characters in the buffer of the control (same length, so
  // the buffer is reused) before emptying it; the undo buffer would keep
  // the old text otherwise.
  int length = GetWindowTextLengthW(m_edit);
  if (length > 0) {
    std::wstring filler(static_cast<size_t>(length), L' ');
    SetWindowTextW(m_edit, filler.c_str());
  }
  SetWindowTextW(m_edit, L"");
  SendMessage(m_edit, EM_EMPTYUNDOBUFFER, 0, 0);
}

void PasswordPanel::setRevealed(bool revealed)
{
  m_revealed = revealed;
  if (m_edit != 0) {
    SendMessage(m_edit, EM_SETPASSWORDCHAR, revealed ? 0 : m_passwordChar, 0);
    InvalidateRect(m_edit, 0, TRUE);
  }
  invalidate();
}

void PasswordPanel::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  updateEditFont();
  layout();
}

void PasswordPanel::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left);
  float height = m_chrome.pixelsToDips(client.bottom - client.top);

  // Centered; a window smaller than the card keeps it at the top left
  // margin and clips the rest.
  float cardWidth = (std::min)(kCardWidth, (std::max)(width - 2.0f * kCardMargin, 280.0f));
  float left = (std::max)(kCardMargin, (width - cardWidth) / 2.0f);
  float top = (std::max)(kCardMargin, (height - kCardHeight) / 2.0f);
  // Whole pixels for crisp edges.
  left = m_chrome.pixelsToDips(m_chrome.dipsToPixels(left));
  top = m_chrome.pixelsToDips(m_chrome.dipsToPixels(top));
  m_card = D2D1::RectF(left, top, left + cardWidth, top + kCardHeight);

  float contentLeft = m_card.left + kCardPadding;
  float contentRight = m_card.right - kCardPadding;
  float y = m_card.top + kCardPadding;
  float center = (m_card.left + m_card.right) / 2.0f;
  m_icon = D2D1::RectF(center - kIconTile / 2.0f, y, center + kIconTile / 2.0f, y + kIconTile);
  y = m_icon.bottom + kIconGap;
  m_title = D2D1::RectF(contentLeft, y, contentRight, y + kTitleHeight);
  y = m_title.bottom + kTitleGap;
  m_host = D2D1::RectF(contentLeft, y, contentRight, y + kHostHeight);
  y = m_host.bottom + kHostGap;
  m_field = D2D1::RectF(contentLeft, y, contentRight, y + kFieldHeight);
  float toggleTop = m_field.top + (kFieldHeight - kToggleBox) / 2.0f;
  m_toggle = D2D1::RectF(m_field.right - kToggleInset - kToggleBox, toggleTop,
                         m_field.right - kToggleInset, toggleTop + kToggleBox);
  y = m_field.bottom + kButtonsGap;
  // Connect, then Cancel (the order of the classic dialog), sharing the row.
  float buttonWidth = (contentRight - contentLeft - kButtonGap) / 2.0f;
  m_connect = D2D1::RectF(contentLeft, y, contentLeft + buttonWidth, y + kButtonHeight);
  m_cancel = D2D1::RectF(m_connect.right + kButtonGap, y, contentRight, y + kButtonHeight);

  placeEdit();
  invalidate();
}

void PasswordPanel::placeEdit()
{
  if (m_edit == 0) {
    return;
  }
  // One line of text, vertically centered in the drawn box, left of the
  // toggle.
  int lineHeight = m_chrome.dipsToPixels(kFieldFontSize);
  HDC dc = GetDC(m_edit);
  if (dc != 0) {
    HGDIOBJ old = SelectObject(dc, m_editFont);
    TEXTMETRIC metrics;
    if (GetTextMetrics(dc, &metrics)) {
      lineHeight = metrics.tmHeight;
    }
    SelectObject(dc, old);
    ReleaseDC(m_edit, dc);
  }
  int left = m_chrome.dipsToPixels(m_field.left + kFieldPadding);
  int right = m_chrome.dipsToPixels(m_toggle.left - 4.0f);
  int top = m_chrome.dipsToPixels(m_field.top);
  int bottom = m_chrome.dipsToPixels(m_field.bottom);
  int editHeight = lineHeight + 2;
  int editTop = top + (bottom - top - editHeight) / 2;
  SetWindowPos(m_edit, 0, left, editTop, (std::max)(right - left, 0), editHeight,
               SWP_NOZORDER | SWP_NOACTIVATE);
}

D2D1_RECT_F PasswordPanel::itemRect(int item) const
{
  switch (item) {
  case ITEM_FIELD:
    return m_field;
  case ITEM_TOGGLE:
    return m_toggle;
  case ITEM_CONNECT:
    return m_connect;
  case ITEM_CANCEL:
    return m_cancel;
  }
  return D2D1::RectF();
}

int PasswordPanel::hitTest(LPARAM lParam) const
{
  float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
  float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
  // The toggle is inside the field box: test it first.
  if (contains(m_toggle, x, y)) {
    return ITEM_TOGGLE;
  }
  for (int item = ITEM_FIELD; item < ITEM_COUNT; item++) {
    if (contains(itemRect(item), x, y)) {
      return item;
    }
  }
  return ITEM_NONE;
}

void PasswordPanel::setHover(int item)
{
  if (item != m_hover) {
    m_hover = item;
    invalidate();
  }
}

void PasswordPanel::setFocusItem(int item)
{
  m_focus = item;
  if (item == ITEM_FIELD) {
    if (m_edit != 0) {
      SetFocus(m_edit);
    }
  } else if (m_hwnd != 0) {
    SetFocus(m_hwnd);
  }
  invalidate();
}

void PasswordPanel::moveFocus(bool forward)
{
  int current = GetFocus() == m_edit ? static_cast<int>(ITEM_FIELD) : m_focus;
  if (current < ITEM_FIELD || current >= ITEM_COUNT) {
    current = ITEM_FIELD;
  }
  int next = (current + (forward ? 1 : ITEM_COUNT - 1)) % ITEM_COUNT;
  setFocusItem(next);
}

void PasswordPanel::activate(int item)
{
  switch (item) {
  case ITEM_FIELD:
    setFocusItem(ITEM_FIELD);
    break;
  case ITEM_TOGGLE:
    setRevealed(!m_revealed);
    break;
  case ITEM_CONNECT:
    if (m_listener != 0) {
      m_listener->onPasswordPanelSubmit();
    }
    break;
  case ITEM_CANCEL:
    if (m_listener != 0) {
      m_listener->onPasswordPanelCancel();
    }
    break;
  }
}

void PasswordPanel::onThemeChanged()
{
  // The brush of the field is a GDI object of the old palette.
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  Theme::applyControlTheme(m_edit);
  if (m_edit != 0) {
    InvalidateRect(m_edit, 0, TRUE);
  }
  invalidate();
}

void PasswordPanel::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void PasswordPanel::paintIcon(int resourceId, wchar_t glyph, const D2D1_RECT_F &box,
                              ThemeColor color, float glyphSize)
{
  if (!m_chrome.drawSvgIcon(resourceId, box, color)) {
    m_chrome.drawIconGlyph(glyph, box, color, glyphSize);
  }
}

void PasswordPanel::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    // No Direct2D: the background only; the field, Enter and Esc still work.
    HBRUSH brush = CreateSolidBrush(toColorRef(backdropColor(theme)));
    FillRect(dc, &ps.rcPaint, brush);
    DeleteObject(brush);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(backdropColor(theme));

  // The card.
  m_chrome.fillRoundRect(m_card, kCardRadius, cardColor(theme));
  m_chrome.drawRoundRect(inflate(m_card, -0.5f), kCardRadius, theme.border, 1.0f);

  // Lock on a brand-tinted tile, as the host cards of the Home page.
  m_chrome.fillRoundRect(m_icon, kIconRadius, theme.selected);
  float glyphInset = (kIconTile - kIconGlyph) / 2.0f;
  paintIcon(IDR_LUCIDE_LOCK, kGlyphLock, inflate(m_icon, -glyphInset), theme.selectedText,
            kIconGlyph - 2.0f);

  m_chrome.drawText(kTitle, m_title, theme.text, kTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                    DWRITE_TEXT_ALIGNMENT_CENTER);
  m_chrome.drawText(m_hostLine.c_str(), m_host, theme.mutedText, theme.fontSizeBody,
                    DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);

  // Password field: a rounded box around the borderless EDIT.
  bool fieldFocused = m_edit != 0 && GetFocus() == m_edit;
  m_chrome.fillRoundRect(m_field, kFieldRadius, theme.field);
  if (fieldFocused) {
    m_chrome.drawRoundRect(inflate(m_field, -1.0f), kFieldRadius - 1.0f, theme.accent, 2.0f);
  } else {
    ThemeColor border = m_hover == ITEM_FIELD ? theme.disabledText : theme.border;
    m_chrome.drawRoundRect(inflate(m_field, -0.5f), kFieldRadius, border, 1.0f);
  }

  // Show/hide toggle inside the field: the eye shows the password, the
  // crossed eye hides it again.
  bool panelFocused = GetFocus() == m_hwnd;
  if (m_pressed == ITEM_TOGGLE) {
    m_chrome.fillRoundRect(m_toggle, theme.cornerRadius, theme.pressed);
  } else if (m_hover == ITEM_TOGGLE) {
    m_chrome.fillRoundRect(m_toggle, theme.cornerRadius, theme.hover);
  }
  float toggleInset = (kToggleBox - kToggleGlyph) / 2.0f;
  paintIcon(m_revealed ? IDR_LUCIDE_EYE_OFF : IDR_LUCIDE_EYE,
            m_revealed ? kGlyphHide : kGlyphShow, inflate(m_toggle, -toggleInset),
            m_hover == ITEM_TOGGLE ? theme.text : theme.mutedText, kToggleGlyph - 2.0f);
  if (panelFocused && m_focus == ITEM_TOGGLE) {
    m_chrome.drawRoundRect(inflate(m_toggle, -1.0f), theme.cornerRadius - 1.0f, theme.accent, 2.0f);
  }

  paintButton(ITEM_CONNECT, kConnect, true);
  paintButton(ITEM_CANCEL, kCancel, false);

  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}

void PasswordPanel::paintButton(int item, const wchar_t *label, bool primary)
{
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F rect = itemRect(item);
  bool focused = GetFocus() == m_hwnd && m_focus == item;
  if (primary) {
    ThemeColor fill = theme.accent;
    if (m_pressed == item) {
      fill = theme.accentPressed;
    } else if (m_hover == item) {
      fill = theme.accentHover;
    }
    m_chrome.fillRoundRect(rect, kFieldRadius, fill);
    m_chrome.drawText(label, rect, theme.accentText, theme.fontSizeBody,
                      DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  } else {
    // Secondary: the card color with a border, tinted on hover/press.
    ThemeColor fill = cardColor(theme);
    if (m_pressed == item) {
      fill = theme.pressed;
    } else if (m_hover == item) {
      fill = theme.hover;
    }
    m_chrome.fillRoundRect(rect, kFieldRadius, fill);
    m_chrome.drawRoundRect(inflate(rect, -0.5f), kFieldRadius, theme.border, 1.0f);
    m_chrome.drawText(label, rect, theme.text, theme.fontSizeBody,
                      DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  if (focused) {
    m_chrome.drawRoundRect(inflate(rect, 2.5f), kFieldRadius + 2.5f, theme.accent, 2.0f);
  }
}
