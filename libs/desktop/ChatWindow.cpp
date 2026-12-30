// Copyright (C) 2026 FarSightVNC contributors.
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
// Added for FarSightVNC on 2026-12-30: the chat window of the server machine.
//

#include "ChatWindow.h"

#include "rfb/ChatText.h"

#include <commctrl.h>
#include <shellapi.h>

namespace {

const wchar_t kClassName[] = L"FarSightRemoteChatWindow";

// Layout in pixels at 96 DPI.
const int kWidth = 380;
const int kHeight = 460;
const int kMinWidth = 300;
const int kMinHeight = 320;
const int kPadding = 12;
const int kNoticeHeight = 22;
const int kInputHeight = 34;
const int kSendWidth = 84;
const int kGap = 8;
const int kScreenMargin = 16;

const int ID_SEND = 101;

// The history keeps about this many characters; older messages go first.
const int kHistoryLimit = 200000;

// Functions newer than the Windows XP headers of the server.
typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);
typedef HRESULT (WINAPI *DwmSetWindowAttributeFn)(HWND, DWORD, LPCVOID, DWORD);
typedef HRESULT (WINAPI *SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);

UINT windowDpi(HWND hwnd)
{
  static GetDpiForWindowFn getDpiForWindow = reinterpret_cast<GetDpiForWindowFn>(
    GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
  if (getDpiForWindow != 0 && hwnd != 0) {
    UINT dpi = getDpiForWindow(hwnd);
    if (dpi != 0) {
      return dpi;
    }
  }
  HDC dc = GetDC(0);
  UINT dpi = dc != 0 ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
  if (dc != 0) {
    ReleaseDC(0, dc);
  }
  return dpi != 0 ? dpi : 96;
}

void setDarkTitleBar(HWND hwnd, bool dark)
{
  HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
  if (dwm == 0) {
    return;
  }
  DwmSetWindowAttributeFn setAttribute = reinterpret_cast<DwmSetWindowAttributeFn>(
    GetProcAddress(dwm, "DwmSetWindowAttribute"));
  if (setAttribute != 0) {
    BOOL value = dark ? TRUE : FALSE;
    // DWMWA_USE_IMMERSIVE_DARK_MODE: 20 since Windows 10 20H1, 19 before.
    if (FAILED(setAttribute(hwnd, 20, &value, sizeof(value)))) {
      setAttribute(hwnd, 19, &value, sizeof(value));
    }
  }
  FreeLibrary(dwm);
}

void setControlTheme(HWND hwnd, bool dark)
{
  static SetWindowThemeFn setWindowTheme = reinterpret_cast<SetWindowThemeFn>(
    GetProcAddress(LoadLibraryW(L"uxtheme.dll"), "SetWindowTheme"));
  if (setWindowTheme != 0) {
    setWindowTheme(hwnd, dark ? L"DarkMode_Explorer" : L"Explorer", 0);
  }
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

// "\n" becomes "\r\n" for the edit control.
std::wstring forEdit(const std::wstring &text)
{
  std::wstring out;
  out.reserve(text.size() + 8);
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] == L'\n') {
      out += L"\r\n";
    } else {
      out += text[i];
    }
  }
  return out;
}

}

ChatWindow::ChatWindow(std::function<void(const std::wstring &)> onSend, LogWriter *log)
: m_onSend(onSend),
  m_log(log),
  m_hwnd(0),
  m_notice(0),
  m_history(0),
  m_input(0),
  m_sendButton(0),
  m_inputBaseProc(0),
  m_font(0),
  m_noticeFont(0),
  m_backgroundBrush(0),
  m_fieldBrush(0),
  m_iconLarge(0),
  m_iconSmall(0),
  m_dpi(96),
  m_everShown(false)
{
  SetRectEmpty(&m_historyBox);
  SetRectEmpty(&m_inputBox);
  m_look = RemoteAssistLook::read(m_log);
}

ChatWindow::~ChatWindow()
{
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
  if (m_font != 0) DeleteObject(m_font);
  if (m_noticeFont != 0) DeleteObject(m_noticeFont);
  if (m_backgroundBrush != 0) DeleteObject(m_backgroundBrush);
  if (m_fieldBrush != 0) DeleteObject(m_fieldBrush);
  if (m_iconLarge != 0) DestroyIcon(m_iconLarge);
  if (m_iconSmall != 0) DestroyIcon(m_iconSmall);
}

bool ChatWindow::create()
{
  if (m_hwnd != 0) {
    return true;
  }
  HINSTANCE instance = GetModuleHandleW(0);
  WNDCLASSEXW wc;
  if (!GetClassInfoExW(instance, kClassName, &wc)) {
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.lpszClassName = kClassName;
    if (RegisterClassExW(&wc) == 0) {
      m_log->error(_T("Cannot register the chat window class"));
      return false;
    }
  }
  CreateWindowExW(WS_EX_TOPMOST, kClassName, m_look.text(RA_CHAT_TITLE),
                  WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX |
                  WS_CLIPCHILDREN,
                  CW_USEDEFAULT, CW_USEDEFAULT, kWidth, kHeight, 0, 0, instance, this);
  if (m_hwnd == 0) {
    m_log->error(_T("Cannot create the chat window"));
    return false;
  }
  m_dpi = windowDpi(m_hwnd);

  wchar_t module[MAX_PATH];
  if (GetModuleFileNameW(0, module, MAX_PATH) != 0) {
    ExtractIconExW(module, 0, &m_iconLarge, &m_iconSmall, 1);
    if (m_iconLarge != 0) SendMessageW(m_hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(m_iconLarge));
    if (m_iconSmall != 0) SendMessageW(m_hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(m_iconSmall));
  }

  m_notice = CreateWindowExW(0, L"STATIC", m_look.text(RA_CHAT_NOTICE),
                             WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS,
                             0, 0, 0, 0, m_hwnd, 0, instance, 0);
  m_history = CreateWindowExW(0, L"EDIT", L"",
                              WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY |
                              ES_AUTOVSCROLL,
                              0, 0, 0, 0, m_hwnd, 0, instance, 0);
  m_input = CreateWindowExW(0, L"EDIT", L"",
                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                            0, 0, 0, 0, m_hwnd, 0, instance, 0);
  m_sendButton = CreateWindowExW(0, L"BUTTON", m_look.text(RA_CHAT_SEND),
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                 0, 0, 0, 0, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SEND)),
                                 instance, 0);
  if (m_history == 0 || m_input == 0 || m_sendButton == 0) {
    m_log->error(_T("Cannot create the controls of the chat window"));
    DestroyWindow(m_hwnd);
    return false;
  }
  SendMessageW(m_history, EM_SETLIMITTEXT, kHistoryLimit * 2, 0);
  SendMessageW(m_input, EM_SETLIMITTEXT, ChatText::MAX_INPUT_CHARS, 0);
  SendMessageW(m_input, EM_SETCUEBANNER, TRUE,
               reinterpret_cast<LPARAM>(m_look.text(RA_CHAT_PLACEHOLDER)));
  SetWindowLongPtrW(m_input, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  m_inputBaseProc = reinterpret_cast<WNDPROC>(
    SetWindowLongPtrW(m_input, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(inputProc)));

  // At the bottom right of the work area of the primary monitor.
  RECT work;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  int width = scale(kWidth);
  int height = scale(kHeight);
  SetWindowPos(m_hwnd, HWND_TOPMOST, work.right - width - scale(kScreenMargin),
               work.bottom - height - scale(kScreenMargin), width, height,
               SWP_NOACTIVATE);
  createFonts();
  applyLook();
  layout();
  return true;
}

int ChatWindow::scale(int value) const
{
  return MulDiv(value, static_cast<int>(m_dpi), 96);
}

void ChatWindow::createFonts()
{
  if (m_font != 0) DeleteObject(m_font);
  if (m_noticeFont != 0) DeleteObject(m_noticeFont);
  m_font = CreateFontW(-MulDiv(10, static_cast<int>(m_dpi), 72), 0, 0, 0, FW_NORMAL, FALSE, FALSE,
                       FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
  m_noticeFont = CreateFontW(-MulDiv(9, static_cast<int>(m_dpi), 72), 0, 0, 0, FW_SEMIBOLD, FALSE,
                             FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
  SendMessageW(m_notice, WM_SETFONT, reinterpret_cast<WPARAM>(m_noticeFont), TRUE);
  SendMessageW(m_history, WM_SETFONT, reinterpret_cast<WPARAM>(m_font), TRUE);
  SendMessageW(m_input, WM_SETFONT, reinterpret_cast<WPARAM>(m_font), TRUE);
  SendMessageW(m_sendButton, WM_SETFONT, reinterpret_cast<WPARAM>(m_font), TRUE);
  int margin = scale(6);
  SendMessageW(m_history, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(margin, margin));
  SendMessageW(m_input, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(margin, margin));
}

void ChatWindow::applyLook()
{
  if (m_backgroundBrush != 0) DeleteObject(m_backgroundBrush);
  if (m_fieldBrush != 0) DeleteObject(m_fieldBrush);
  m_backgroundBrush = CreateSolidBrush(m_look.background());
  m_fieldBrush = CreateSolidBrush(m_look.field());
  setDarkTitleBar(m_hwnd, m_look.dark);
  setControlTheme(m_history, m_look.dark);
  setControlTheme(m_input, m_look.dark);
  SetWindowTextW(m_hwnd, m_look.text(RA_CHAT_TITLE));
  SetWindowTextW(m_notice, m_look.text(RA_CHAT_NOTICE));
  SetWindowTextW(m_sendButton, m_look.text(RA_CHAT_SEND));
  SendMessageW(m_input, EM_SETCUEBANNER, TRUE,
               reinterpret_cast<LPARAM>(m_look.text(RA_CHAT_PLACEHOLDER)));
  InvalidateRect(m_hwnd, 0, TRUE);
  RedrawWindow(m_hwnd, 0, 0, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

void ChatWindow::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  int padding = scale(kPadding);
  int width = client.right - padding * 2;
  int inputHeight = scale(kInputHeight);
  int sendWidth = scale(kSendWidth);
  int noticeHeight = scale(kNoticeHeight);
  int inputTop = client.bottom - padding - inputHeight;
  int historyTop = padding + noticeHeight + scale(4);
  MoveWindow(m_notice, padding, padding, width, noticeHeight, TRUE);

  // The boxes are drawn by the window (WM_PAINT); the controls sit inside.
  SetRect(&m_historyBox, padding, historyTop, padding + width,
          max(historyTop, inputTop - scale(kGap)));
  SetRect(&m_inputBox, padding, inputTop, max(padding, padding + width - sendWidth - scale(kGap)),
          inputTop + inputHeight);
  int inset = scale(6);
  MoveWindow(m_history, m_historyBox.left + 1, m_historyBox.top + scale(4),
             max(0, (int)(m_historyBox.right - m_historyBox.left) - 2),
             max(0, (int)(m_historyBox.bottom - m_historyBox.top) - scale(8)), TRUE);
  // One line of text, centered in its box.
  HDC dc = GetDC(m_hwnd);
  TEXTMETRICW metrics;
  HGDIOBJ old = SelectObject(dc, m_font);
  GetTextMetricsW(dc, &metrics);
  SelectObject(dc, old);
  ReleaseDC(m_hwnd, dc);
  int lineHeight = metrics.tmHeight + scale(2);
  MoveWindow(m_input, m_inputBox.left + inset,
             m_inputBox.top + (inputHeight - lineHeight) / 2,
             max(0, (int)(m_inputBox.right - m_inputBox.left) - inset * 2), lineHeight, TRUE);
  MoveWindow(m_sendButton, client.right - padding - sendWidth, inputTop, sendWidth, inputHeight, TRUE);
  InvalidateRect(m_hwnd, 0, TRUE);
}

void ChatWindow::paintBoxes(HDC dc)
{
  RECT client;
  GetClientRect(m_hwnd, &client);
  FillRect(dc, &client, m_backgroundBrush);
  HPEN pen = CreatePen(PS_SOLID, 1, m_look.border());
  HGDIOBJ oldPen = SelectObject(dc, pen);
  HGDIOBJ oldBrush = SelectObject(dc, m_fieldBrush);
  int radius = scale(8);
  const RECT *boxes[] = { &m_historyBox, &m_inputBox };
  for (size_t i = 0; i < 2; i++) {
    if (boxes[i]->right > boxes[i]->left && boxes[i]->bottom > boxes[i]->top) {
      RoundRect(dc, boxes[i]->left, boxes[i]->top, boxes[i]->right, boxes[i]->bottom, radius, radius);
    }
  }
  SelectObject(dc, oldBrush);
  SelectObject(dc, oldPen);
  DeleteObject(pen);
}

bool ChatWindow::isShown() const
{
  return m_hwnd != 0 && IsWindowVisible(m_hwnd);
}

void ChatWindow::showTechnicianMessage(const std::wstring &text)
{
  if (!create()) {
    return;
  }
  if (!text.empty()) {
    appendMessage(m_look.text(RA_CHAT_TECHNICIAN), text);
  }
  bool wasShown = isShown() && !IsIconic(m_hwnd);
  if (!wasShown) {
    ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
  }
  SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  m_everShown = true;
  if (GetForegroundWindow() != m_hwnd && !text.empty()) {
    FLASHWINFO flash;
    ZeroMemory(&flash, sizeof(flash));
    flash.cbSize = sizeof(flash);
    flash.hwnd = m_hwnd;
    flash.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
    flash.uCount = 3;
    FlashWindowEx(&flash);
  }
}

void ChatWindow::reset()
{
  if (m_hwnd == 0) {
    return;
  }
  SetWindowTextW(m_history, L"");
  SetWindowTextW(m_input, L"");
  ShowWindow(m_hwnd, SW_HIDE);
}

void ChatWindow::raise()
{
  if (isShown()) {
    SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  }
}

void ChatWindow::appendMessage(const wchar_t *sender, const std::wstring &text)
{
  SYSTEMTIME now;
  GetLocalTime(&now);
  wchar_t header[96];
  _snwprintf_s(header, _TRUNCATE, L"%s  %02u:%02u\r\n", sender, (unsigned)now.wHour,
               (unsigned)now.wMinute);
  std::wstring entry;
  if (GetWindowTextLengthW(m_history) > 0) {
    entry += L"\r\n";
  }
  entry += header;
  entry += forEdit(text);
  entry += L"\r\n";

  // Drop the oldest messages once the history is long.
  int length = GetWindowTextLengthW(m_history);
  if (length + static_cast<int>(entry.size()) > kHistoryLimit) {
    SendMessageW(m_history, EM_SETSEL, 0, length / 2);
    SendMessageW(m_history, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(L""));
    length = GetWindowTextLengthW(m_history);
  }
  SendMessageW(m_history, EM_SETSEL, length, length);
  SendMessageW(m_history, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(entry.c_str()));
  SendMessageW(m_history, WM_VSCROLL, SB_BOTTOM, 0);
}

void ChatWindow::send()
{
  std::wstring text = ChatText::clean(windowText(m_input));
  if (text.empty()) {
    return;
  }
  SetWindowTextW(m_input, L"");
  appendMessage(m_look.text(RA_CHAT_YOU), text);
  if (m_onSend) {
    m_onSend(text);
  }
}

void ChatWindow::drawSendButton(const DRAWITEMSTRUCT *item)
{
  bool pressed = (item->itemState & ODS_SELECTED) != 0;
  HBRUSH back = CreateSolidBrush(m_look.background());
  FillRect(item->hDC, &item->rcItem, back);
  DeleteObject(back);
  COLORREF fill = m_look.accent();
  if (pressed) {
    fill = RGB(GetRValue(fill) * 4 / 5, GetGValue(fill) * 4 / 5, GetBValue(fill) * 4 / 5);
  }
  HBRUSH brush = CreateSolidBrush(fill);
  HPEN pen = CreatePen(PS_SOLID, 1, fill);
  HGDIOBJ oldBrush = SelectObject(item->hDC, brush);
  HGDIOBJ oldPen = SelectObject(item->hDC, pen);
  int radius = scale(8);
  RoundRect(item->hDC, item->rcItem.left, item->rcItem.top, item->rcItem.right,
            item->rcItem.bottom, radius, radius);
  SelectObject(item->hDC, oldBrush);
  SelectObject(item->hDC, oldPen);
  DeleteObject(brush);
  DeleteObject(pen);
  SetBkMode(item->hDC, TRANSPARENT);
  SetTextColor(item->hDC, m_look.accentText());
  HGDIOBJ oldFont = SelectObject(item->hDC, m_font);
  RECT text = item->rcItem;
  DrawTextW(item->hDC, m_look.text(RA_CHAT_SEND), -1, &text,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
  SelectObject(item->hDC, oldFont);
  if ((item->itemState & ODS_FOCUS) != 0) {
    RECT focus = item->rcItem;
    InflateRect(&focus, -scale(3), -scale(3));
    DrawFocusRect(item->hDC, &focus);
  }
}

LRESULT CALLBACK ChatWindow::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  ChatWindow *window;
  if (message == WM_NCCREATE) {
    CREATESTRUCTW *create = reinterpret_cast<CREATESTRUCTW *>(lParam);
    window = static_cast<ChatWindow *>(create->lpCreateParams);
    window->m_hwnd = hwnd;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
  } else {
    window = reinterpret_cast<ChatWindow *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }
  if (window == 0) {
    return DefWindowProcW(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    window->m_hwnd = 0;
    window->m_notice = window->m_history = window->m_input = window->m_sendButton = 0;
    return DefWindowProcW(hwnd, message, wParam, lParam);
  }
  return window->onMessage(message, wParam, lParam);
}

LRESULT CALLBACK ChatWindow::inputProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  ChatWindow *window = reinterpret_cast<ChatWindow *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  if (message == WM_KEYDOWN && wParam == VK_RETURN) {
    window->send();
    return 0;
  }
  if (message == WM_CHAR && (wParam == L'\r' || wParam == L'\n')) {
    return 0;
  }
  return CallWindowProcW(window->m_inputBaseProc, hwnd, message, wParam, lParam);
}

LRESULT ChatWindow::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  switch (message) {
  case WM_SIZE:
    layout();
    return 0;
  case WM_GETMINMAXINFO:
  {
    MINMAXINFO *info = reinterpret_cast<MINMAXINFO *>(lParam);
    info->ptMinTrackSize.x = scale(kMinWidth);
    info->ptMinTrackSize.y = scale(kMinHeight);
    return 0;
  }
  case 0x02E0: // WM_DPICHANGED
  {
    m_dpi = HIWORD(wParam);
    const RECT *suggested = reinterpret_cast<const RECT *>(lParam);
    createFonts();
    SetWindowPos(m_hwnd, 0, suggested->left, suggested->top, suggested->right - suggested->left,
                 suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
    return 0;
  }
  case WM_SETTINGCHANGE:
    // The app theme changed (Settings > Personalization > Colors).
    if (lParam != 0 && lstrcmpiW(reinterpret_cast<const wchar_t *>(lParam), L"ImmersiveColorSet") == 0) {
      m_look = RemoteAssistLook::read(m_log);
      applyLook();
    }
    break;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT:
  {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(m_hwnd, &ps);
    if (dc != 0) {
      paintBoxes(dc);
      EndPaint(m_hwnd, &ps);
    }
    return 0;
  }
  case WM_CTLCOLORSTATIC:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    bool history = reinterpret_cast<HWND>(lParam) == m_history;
    SetTextColor(dc, history ? m_look.textColor() : m_look.mutedText());
    SetBkColor(dc, history ? m_look.field() : m_look.background());
    return reinterpret_cast<LRESULT>(history ? m_fieldBrush : m_backgroundBrush);
  }
  case WM_CTLCOLOREDIT:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, m_look.textColor());
    SetBkColor(dc, m_look.field());
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_DRAWITEM:
    if (wParam == ID_SEND) {
      drawSendButton(reinterpret_cast<const DRAWITEMSTRUCT *>(lParam));
      return TRUE;
    }
    break;
  case WM_COMMAND:
    if (LOWORD(wParam) == ID_SEND && HIWORD(wParam) == BN_CLICKED) {
      send();
      SetFocus(m_input);
      return 0;
    }
    break;
  case WM_ACTIVATE:
    if (LOWORD(wParam) != WA_INACTIVE && m_input != 0) {
      SetFocus(m_input);
    }
    return 0;
  case WM_CLOSE:
    // Only hidden: the next message of the technician shows it again.
    ShowWindow(m_hwnd, SW_HIDE);
    return 0;
  }
  return DefWindowProcW(m_hwnd, message, wParam, lParam);
}
