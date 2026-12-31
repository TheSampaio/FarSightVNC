// Copyright (C) 2026 FarSightVNC contributors. GPL-2.0-or-later.
//
// Added for FarSightVNC on 2026-12-30: the chat drawer of a session tab.
//

#include "ChatDrawer.h"

#include "Language.h"
#include "PanelChrome.h"
#include "HomeLayout.h"
#include "UiMotion.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"
#include "rfb/ChatText.h"
#include "../resource.h"

#include <CommCtrl.h>
#include <algorithm>
#include "UiText.h"

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

const wchar_t kWindowClassName[] = L"FsvChatDrawer";

const wchar_t kGlyphClose = 0xE711;  // Cancel

// Layout in DIPs.
const float kWidth = 360.0f;
const float kMinWidth = 270.0f;
const UINT_PTR kEntranceTimer = 1;
const DWORD kEntranceDuration = 220;
const float kEntranceShift = 24.0f;
const float kPadding = 20.0f;
const float kHeaderHeight = 76.0f;
const float kTitleTop = 18.0f;
const float kTitleSize = 18.0f;
const float kTitleHeight = 24.0f;
const float kSubtitleHeight = 20.0f;
const float kCloseBox = 32.0f;
const float kCloseGlyph = 16.0f;
const float kFooterHeight = 72.0f;
const float kFieldHeight = 40.0f;
const float kFieldRadius = 8.0f;
const float kFieldPadding = 12.0f;
const float kFieldFontSize = 14.0f;
const float kSendWidth = 84.0f;
const float kGap = 8.0f;
// Messages.
const float kListPadding = 16.0f;
const float kEntryGap = 12.0f;
const float kMetaHeight = 18.0f;
const float kBubblePadding = 10.0f;
const float kBubbleRadius = 10.0f;
const float kBubbleMaxShare = 0.82f;
const float kTextSize = 14.0f;
const float kWheelStep = 48.0f;

bool contains(const D2D1_RECT_F &rect, float x, float y)
{
  return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

COLORREF toColorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

std::wstring timeNow()
{
  SYSTEMTIME now;
  GetLocalTime(&now);
  wchar_t text[16];
  swprintf_s(text, L"%02u:%02u", static_cast<unsigned>(now.wHour), static_cast<unsigned>(now.wMinute));
  return text;
}

std::wstring windowText(HWND hwnd)
{
  int length = GetWindowTextLengthW(hwnd);
  if (length <= 0) {
    return std::wstring();
  }
  std::wstring text(static_cast<size_t>(length) + 1, L'\0');
  int got = GetWindowTextW(hwnd, &text[0], length + 1);
  text.resize(got > 0 ? static_cast<size_t>(got) : 0);
  return text;
}

}

ChatDrawer::ChatDrawer()
: m_hwnd(0),
  m_edit(0),
  m_editBaseProc(0),
  m_editFont(0),
  m_fieldBrush(0),
  m_listener(0),
  m_shown(false),
  m_canSend(true),
  m_scroll(0.0f),
  m_hover(ITEM_NONE),
  m_pressed(ITEM_NONE),
  m_sendFocused(false),
  m_trackingMouse(false)
{
  D2D1_RECT_F empty = D2D1::RectF();
  m_title = m_subtitle = m_close = m_body = m_footer = m_field = m_send = empty;
}

ChatDrawer::~ChatDrawer()
{
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
  if (m_editFont != 0) {
    DeleteObject(m_editFont);
  }
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
}

bool ChatDrawer::create(HWND parent, ChatDrawerListener *listener)
{
  m_listener = listener;
  if (!registerClass()) {
    return false;
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  CreateWindowExW(0, kWindowClassName, tr(T::ChatTitle), WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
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

bool ChatDrawer::registerClass()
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

void ChatDrawer::createEdit()
{
  m_edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                           0, 0, 0, 0, m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_edit == 0) {
    return;
  }
  SetWindowLongPtr(m_edit, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  m_editBaseProc = reinterpret_cast<WNDPROC>(
    SetWindowLongPtr(m_edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(editProc)));
  SendMessage(m_edit, EM_SETLIMITTEXT, ChatText::MAX_INPUT_CHARS, 0);
  Theme::applyControlTheme(m_edit);
  updateEditTexts();
  updateEditFont();
}

void ChatDrawer::updateEditTexts()
{
  if (m_edit != 0) {
    SendMessage(m_edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::ChatPlaceholder)));
  }
}

void ChatDrawer::updateEditFont()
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

void ChatDrawer::onThemeChanged()
{
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  if (m_edit != 0) {
    Theme::applyControlTheme(m_edit);
    InvalidateRect(m_edit, 0, TRUE);
  }
  invalidate();
}

LRESULT CALLBACK ChatDrawer::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  ChatDrawer *drawer;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    drawer = static_cast<ChatDrawer *>(create->lpCreateParams);
    drawer->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(drawer));
  } else {
    drawer = reinterpret_cast<ChatDrawer *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (drawer == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    drawer->m_hwnd = 0;
    drawer->m_edit = 0;
    drawer->m_shown = false;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return drawer->onMessage(message, wParam, lParam);
}

LRESULT CALLBACK ChatDrawer::editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  ChatDrawer *drawer = reinterpret_cast<ChatDrawer *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  switch (message) {
  case WM_KEYDOWN:
    if (drawer->onKey(wParam)) {
      return 0;
    }
    break;
  case WM_CHAR:
    // Tab, Enter and Esc are handled on WM_KEYDOWN: no beep.
    if (wParam == L'\t' || wParam == L'\r' || wParam == L'\n' || wParam == 0x1B) {
      return 0;
    }
    break;
  case WM_MOUSEWHEEL:
    drawer->scrollBy(static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA * kWheelStep);
    return 0;
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS | CallWindowProc(drawer->m_editBaseProc, hwnd, message, wParam, lParam);
  }
  return CallWindowProc(drawer->m_editBaseProc, hwnd, message, wParam, lParam);
}

bool ChatDrawer::hasFocus() const
{
  HWND focus = GetFocus();
  return m_hwnd != 0 && m_shown && focus != 0 && (focus == m_hwnd || IsChild(m_hwnd, focus));
}

HWND ChatDrawer::focusHwnd() const
{
  if (m_sendFocused || m_edit == 0) {
    return m_hwnd;
  }
  return m_edit;
}

int ChatDrawer::preferredWidth(int availableWidth) const
{
  int width = m_chrome.dipsToPixels(kWidth);
  int minimum = m_chrome.dipsToPixels(kMinWidth);
  // Keep the remote screen visible alongside the conversation, even when
  // the session occupies one quarter of the monitor.
  int target = (std::max)(minimum, (std::min)(width, availableWidth * 2 / 3));
  return (std::max)(0, (std::min)(target, availableWidth));
}

void ChatDrawer::show(const std::wstring &host)
{
  if (m_hwnd == 0) {
    return;
  }
  m_host = host;
  m_hover = ITEM_NONE;
  m_pressed = ITEM_NONE;
  m_sendFocused = false;
  m_shown = true;
  m_laidOut = false;
  m_entranceStart = GetTickCount();
  m_entering = fsv::shell::clientAnimationsEnabled() &&
               SetTimer(m_hwnd, kEntranceTimer, 15, nullptr) != 0;
}

void ChatDrawer::hide()
{
  if (m_hwnd == 0) {
    return;
  }
  m_shown = false;
  m_entering = false;
  KillTimer(m_hwnd, kEntranceTimer);
  ShowWindow(m_hwnd, SW_HIDE);
}

void ChatDrawer::place(HWND after, const RECT &bounds)
{
  m_bounds = bounds;
  m_laidOut = true;
  int offset = m_entering ? m_chrome.dipsToPixels(kEntranceShift) : 0;
  SetWindowPos(m_hwnd, after, bounds.left + offset, bounds.top,
               bounds.right - bounds.left, bounds.bottom - bounds.top,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void ChatDrawer::stepEntrance()
{
  if (!m_entering || !m_laidOut) {
    return;
  }
  float progress = static_cast<float>(GetTickCount() - m_entranceStart) / kEntranceDuration;
  if (progress >= 1.0f || !IsWindowVisible(m_hwnd)) {
    m_entering = false;
    KillTimer(m_hwnd, kEntranceTimer);
    progress = 1.0f;
  }
  int offset = m_chrome.dipsToPixels(kEntranceShift * (1.0f - fsv::shell::easeOut(progress)));
  SetWindowPos(m_hwnd, nullptr, m_bounds.left + offset, m_bounds.top, 0, 0,
               SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void ChatDrawer::addMessage(bool mine, const std::wstring &text)
{
  Entry entry;
  entry.mine = mine;
  entry.text = text;
  entry.time = timeNow();
  // Preserve what is being read when a message arrives above the composer.
  float previousHeight = m_scroll > 0.0f && !mine ? contentHeight() : 0.0f;
  m_entries.push_back(entry);
  if (previousHeight > 0.0f) {
    m_scroll += contentHeight() - previousHeight;
  } else {
    m_scroll = 0.0f;
  }
  invalidate();
}

void ChatDrawer::clear()
{
  m_entries.clear();
  m_scroll = 0.0f;
  if (m_edit != 0) {
    SetWindowTextW(m_edit, L"");
  }
  invalidate();
}

void ChatDrawer::setCanSend(bool canSend)
{
  if (canSend == m_canSend) {
    return;
  }
  m_canSend = canSend;
  if (m_edit != 0) {
    EnableWindow(m_edit, canSend ? TRUE : FALSE);
  }
  invalidate();
}

void ChatDrawer::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  updateEditFont();
  layout();
}

LRESULT ChatDrawer::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not constants (RegisterWindowMessage), so they cannot be case labels.
  if (message == Theme::changedMessage()) {
    onThemeChanged();
    return 0;
  }
  if (message == UiLanguage::changedMessage()) {
    updateEditTexts();
    invalidate();
    return 0;
  }
  switch (message) {
  case WM_TIMER:
    if (wParam == kEntranceTimer) {
      stepEntrance();
      return 0;
    }
    break;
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
  case WM_CTLCOLORSTATIC:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, toColorRef(m_canSend ? currentTheme().text : currentTheme().disabledText));
    SetBkColor(dc, toColorRef(currentTheme().field));
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_COMMAND:
    if (reinterpret_cast<HWND>(lParam) == m_edit && m_edit != 0) {
      switch (HIWORD(wParam)) {
      case EN_SETFOCUS:
        m_sendFocused = false;
        invalidate();
        break;
      case EN_KILLFOCUS:
      case EN_CHANGE:
        invalidate();
        break;
      }
      return 0;
    }
    break;
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS;
  case WM_SETFOCUS:
    if (!m_sendFocused && m_edit != 0) {
      SetFocus(m_edit);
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
    return 0;
  case WM_MOUSEWHEEL:
    scrollBy(static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA * kWheelStep);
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
    } else if (m_edit != 0 && m_canSend) {
      // A click in the list or the footer puts the caret in the input box.
      SetFocus(m_edit);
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

bool ChatDrawer::onKey(WPARAM key)
{
  if (GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) {
    // Ctrl+Tab and the other shortcuts belong to the window.
    return false;
  }
  switch (key) {
  case VK_TAB:
    // The input box and the Send button, around.
    if (m_sendFocused || m_edit == 0) {
      m_sendFocused = false;
      if (m_edit != 0) {
        SetFocus(m_edit);
      }
    } else {
      m_sendFocused = true;
      SetFocus(m_hwnd);
    }
    invalidate();
    return true;
  case VK_RETURN:
    send();
    return true;
  case VK_SPACE:
    if (m_sendFocused) {
      send();
      return true;
    }
    return false;
  case VK_ESCAPE:
    activate(ITEM_CLOSE);
    return true;
  case VK_PRIOR:
    if (m_sendFocused) {
      scrollBy(kWheelStep * 4.0f);
      return true;
    }
    return false;
  case VK_NEXT:
    if (m_sendFocused) {
      scrollBy(-kWheelStep * 4.0f);
      return true;
    }
    return false;
  }
  return false;
}

void ChatDrawer::activate(int item)
{
  switch (item) {
  case ITEM_SEND:
    send();
    if (m_edit != 0 && m_canSend) {
      m_sendFocused = false;
      SetFocus(m_edit);
    }
    break;
  case ITEM_CLOSE:
    if (m_listener != 0) {
      m_listener->onChatDrawerClose();
    }
    break;
  }
}

void ChatDrawer::send()
{
  if (m_edit == 0 || !m_canSend || m_listener == 0) {
    return;
  }
  std::wstring text = ChatText::clean(windowText(m_edit));
  if (text.empty()) {
    return;
  }
  SetWindowTextW(m_edit, L"");
  m_listener->onChatDrawerSend(text);
}

void ChatDrawer::layout()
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
  m_title = D2D1::RectF(left + 30.0f, kTitleTop, m_close.left - 8.0f, kTitleTop + kTitleHeight);
  m_subtitle = D2D1::RectF(m_title.left, m_title.bottom + 2.0f, m_close.left - 8.0f,
                           m_title.bottom + 2.0f + kSubtitleHeight);
  float footerTop = (std::max)(kHeaderHeight, height - kFooterHeight);
  m_body = D2D1::RectF(0.0f, kHeaderHeight, width, footerTop);
  m_footer = D2D1::RectF(0.0f, footerTop, width, height);
  float fieldTop = footerTop + (kFooterHeight - kFieldHeight) / 2.0f;
  m_send = D2D1::RectF(right - kSendWidth, fieldTop, right, fieldTop + kFieldHeight);
  m_field = D2D1::RectF(left, fieldTop, (std::max)(left, m_send.left - kGap), fieldTop + kFieldHeight);
  if (m_edit != 0) {
    int lineHeight = m_chrome.dipsToPixels(kFieldFontSize * 1.4f);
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
    int editLeft = m_chrome.dipsToPixels(m_field.left + kFieldPadding);
    int editRight = m_chrome.dipsToPixels(m_field.right - kFieldPadding);
    int top = m_chrome.dipsToPixels(m_field.top);
    int bottom = m_chrome.dipsToPixels(m_field.bottom);
    int editHeight = lineHeight + 2;
    SetWindowPos(m_edit, 0, editLeft, top + (bottom - top - editHeight) / 2,
                 (std::max)(editRight - editLeft, 0), editHeight, SWP_NOZORDER | SWP_NOACTIVATE);
  }
  scrollBy(0.0f);
  invalidate();
}

float ChatDrawer::contentHeight()
{
  float width = m_body.right - m_body.left - 2.0f * kListPadding;
  float bubbleText = (std::max)(40.0f, width * kBubbleMaxShare - 2.0f * kBubblePadding);
  float total = kListPadding;
  for (size_t i = 0; i < m_entries.size(); i++) {
    float textHeight = m_chrome.measureParagraph(m_entries[i].text.c_str(), bubbleText, kTextSize);
    if (textHeight <= 0.0f) {
      textHeight = kTextSize * 1.4f;
    }
    total += kMetaHeight + textHeight + 2.0f * kBubblePadding + kEntryGap;
  }
  return total + kListPadding - (m_entries.empty() ? 0.0f : kEntryGap);
}

void ChatDrawer::scrollBy(float dips)
{
  float visible = m_body.bottom - m_body.top;
  float overflow = (std::max)(0.0f, contentHeight() - visible);
  float scroll = (std::min)(overflow, (std::max)(0.0f, m_scroll + dips));
  if (scroll != m_scroll) {
    m_scroll = scroll;
    invalidate();
  }
}

D2D1_RECT_F ChatDrawer::itemRect(int item) const
{
  switch (item) {
  case ITEM_CLOSE:
    return m_close;
  case ITEM_SEND:
    return m_send;
  }
  return D2D1::RectF();
}

int ChatDrawer::hitTest(LPARAM lParam) const
{
  float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
  float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
  if (contains(m_close, x, y)) {
    return ITEM_CLOSE;
  }
  if (m_canSend && contains(m_send, x, y)) {
    return ITEM_SEND;
  }
  return ITEM_NONE;
}

void ChatDrawer::setHover(int item)
{
  if (item != m_hover) {
    m_hover = item;
    invalidate();
  }
}

void ChatDrawer::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void ChatDrawer::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  ThemeColor card = PanelChrome::cardColor(theme);
  if (!m_chrome.beginDraw()) {
    HBRUSH brush = CreateSolidBrush(toColorRef(card));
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
  m_chrome.fillRect(D2D1::RectF(0.0f, 0.0f, 1.0f, height), theme.border);
  m_chrome.fillRect(D2D1::RectF(1.0f, m_body.top, width, m_body.top + 1.0f), theme.border);
  m_chrome.fillRect(D2D1::RectF(1.0f, m_footer.top, width, m_footer.top + 1.0f), theme.border);

  D2D1_RECT_F badge = D2D1::RectF(m_title.left - 30.0f, m_title.top + 2.0f,
                                 m_title.left - 10.0f, m_title.top + 22.0f);
  if (!m_chrome.drawSvgIcon(IDR_LUCIDE_MESSAGE_SQUARE, badge, theme.accent)) {
    m_chrome.drawIconGlyph(0xE8F2, badge, theme.accent, 18.0f);
  }
  m_chrome.drawText(tr(T::ChatTitle), m_title, theme.text, kTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  m_chrome.drawText(m_host.c_str(), m_subtitle, theme.mutedText, theme.fontSizeBody);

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

  // The messages, from the bottom of the list up.
  D2D1_RECT_F list = D2D1::RectF(1.0f, m_body.top + 1.0f, width, m_body.bottom);
  m_chrome.pushClip(list);
  float listWidth = width - 2.0f * kListPadding;
  if (m_entries.empty()) {
    D2D1_RECT_F note = D2D1::RectF(kListPadding + 8.0f, list.top + 32.0f,
                                   width - kListPadding - 8.0f, list.bottom);
    m_chrome.drawParagraph(tr(T::ChatEmpty), note, theme.mutedText, theme.fontSizeBody,
                           DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
  } else {
    float bubbleText = (std::max)(40.0f, listWidth * kBubbleMaxShare - 2.0f * kBubblePadding);
    float y = list.bottom - kListPadding + m_scroll;
    for (size_t n = m_entries.size(); n > 0; n--) {
      const Entry &entry = m_entries[n - 1];
      float textHeight = m_chrome.measureParagraph(entry.text.c_str(), bubbleText, kTextSize);
      if (textHeight <= 0.0f) {
        textHeight = kTextSize * 1.4f;
      }
      float textWidth = m_chrome.measureText(entry.text.c_str(), kTextSize);
      if (textWidth <= 0.0f || textWidth > bubbleText || entry.text.find(L'\n') != std::wstring::npos) {
        textWidth = bubbleText;
      }
      float bubbleHeight = textHeight + 2.0f * kBubblePadding;
      float bubbleWidth = textWidth + 2.0f * kBubblePadding + 1.0f;
      float bubbleTop = y - bubbleHeight;
      float metaTop = bubbleTop - kMetaHeight;
      if (y > list.top - 1.0f && metaTop < list.bottom + 1.0f) {
        float bubbleLeft = entry.mine ? width - kListPadding - bubbleWidth : kListPadding;
        D2D1_RECT_F bubble = D2D1::RectF(bubbleLeft, bubbleTop, bubbleLeft + bubbleWidth, y);
        m_chrome.fillRoundRect(bubble, kBubbleRadius, entry.mine ? theme.accent : theme.surface);
        if (!entry.mine) {
          m_chrome.drawRoundRect(PanelChrome::inflate(bubble, -0.5f), kBubbleRadius, theme.border, 1.0f);
        }
        D2D1_RECT_F text = D2D1::RectF(bubble.left + kBubblePadding, bubble.top + kBubblePadding,
                                       bubble.right - kBubblePadding + 1.0f, bubble.bottom);
        m_chrome.drawParagraph(entry.text.c_str(), text, entry.mine ? theme.accentText : theme.text,
                               kTextSize);
        std::wstring meta = std::wstring(entry.mine ? tr(T::ChatYou) : tr(T::ChatRemoteUser)) +
                            L"  \x00B7  " + entry.time;
        D2D1_RECT_F metaRect = D2D1::RectF(kListPadding, metaTop, width - kListPadding, bubbleTop - 2.0f);
        m_chrome.drawText(meta.c_str(), metaRect, theme.mutedText, theme.fontSizeSmall,
                          DWRITE_FONT_WEIGHT_NORMAL,
                          entry.mine ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
      }
      y = metaTop - kEntryGap;
      if (y < list.top - 2000.0f) {
        break;
      }
    }
  }
  m_chrome.popClip();
  if (m_scroll > 0.0f) {
    float total = contentHeight();
    float visible = list.bottom - list.top;
    float thumbTop = 0.0f;
    float thumbHeight = 0.0f;
    if (fsv::shell::scrollThumb(total - visible - m_scroll, total, visible, 24.0f,
                               &thumbTop, &thumbHeight)) {
      m_chrome.fillRoundRect(D2D1::RectF(width - 6.0f, list.top + thumbTop,
                                         width - 3.0f, list.top + thumbTop + thumbHeight),
                              1.5f, theme.mutedText);
    }
  }

  // The input box: a rounded box around the borderless EDIT, and Send.
  bool fieldFocused = m_edit != 0 && GetFocus() == m_edit;
  m_chrome.fillRoundRect(m_field, kFieldRadius, theme.field);
  if (fieldFocused) {
    m_chrome.drawRoundRect(PanelChrome::inflate(m_field, -1.0f), kFieldRadius - 1.0f, theme.accent, 2.0f);
  } else {
    m_chrome.drawRoundRect(PanelChrome::inflate(m_field, -0.5f), kFieldRadius, theme.border, 1.0f);
  }
  bool focused = GetFocus() == m_hwnd && m_sendFocused;
  if (m_canSend) {
    PanelChrome::paintButton(&m_chrome, m_send, tr(T::ChatSend), true, m_hover == ITEM_SEND,
                             m_pressed == ITEM_SEND, focused);
  } else {
    m_chrome.fillRoundRect(m_send, PanelChrome::kButtonRadius, theme.disabledText);
    m_chrome.drawText(tr(T::ChatSend), m_send, theme.accentText, theme.fontSizeBody,
                      DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}
