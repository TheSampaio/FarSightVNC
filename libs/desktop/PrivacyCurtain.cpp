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
// Added for FarSightVNC on 2026-12-30: privacy mode, the black screen on the
// monitors of the server machine.
//

#include "PrivacyCurtain.h"

#include "rfb/MsgDefs.h"

namespace {

const wchar_t kClassName[] = L"FarSightPrivacyScreen";

// Not in the Windows XP headers of the server.
const DWORD kWdaExcludeFromCapture = 0x00000011;
const DWORD kRequiredBuild = 19041;

typedef BOOL (WINAPI *SetWindowDisplayAffinityFn)(HWND, DWORD);
typedef LONG (WINAPI *RtlGetVersionFn)(OSVERSIONINFOW *);

SetWindowDisplayAffinityFn displayAffinityFunction()
{
  return reinterpret_cast<SetWindowDisplayAffinityFn>(
    GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowDisplayAffinity"));
}

}

PrivacyCurtain::PrivacyCurtain(HWND notifyWindow, UINT notifyMessage, LogWriter *log)
: m_notifyWindow(notifyWindow),
  m_notifyMessage(notifyMessage),
  m_log(log)
{
}

PrivacyCurtain::~PrivacyCurtain()
{
  destroyWindows();
}

bool PrivacyCurtain::isSupportedOs()
{
  RtlGetVersionFn getVersion = reinterpret_cast<RtlGetVersionFn>(
    GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
  if (getVersion == 0 || displayAffinityFunction() == 0) {
    return false;
  }
  OSVERSIONINFOW version;
  ZeroMemory(&version, sizeof(version));
  version.dwOSVersionInfoSize = sizeof(version);
  if (getVersion(&version) != 0) {
    return false;
  }
  if (version.dwMajorVersion != 10) {
    return version.dwMajorVersion > 10;
  }
  return version.dwBuildNumber >= kRequiredBuild;
}

unsigned char PrivacyCurtain::show()
{
  if (isShown()) {
    raise();
    return PrivacyDefs::PRIVACY_ANSWER;
  }
  if (!isSupportedOs()) {
    m_log->message(_T("Privacy mode refused: Windows 10 version 2004 or later is required"));
    return PrivacyDefs::PRIVACY_UNSUPPORTED_OS;
  }
  m_look = RemoteAssistLook::read(m_log);
  unsigned char result = createWindows();
  if (result != PrivacyDefs::PRIVACY_ANSWER) {
    destroyWindows();
  }
  return result;
}

void PrivacyCurtain::hide()
{
  destroyWindows();
}

BOOL CALLBACK PrivacyCurtain::monitorProc(HMONITOR, HDC, LPRECT rect, LPARAM data)
{
  reinterpret_cast<PrivacyCurtain *>(data)->m_monitors.push_back(*rect);
  return TRUE;
}

unsigned char PrivacyCurtain::createWindows()
{
  HINSTANCE instance = GetModuleHandleW(0);
  WNDCLASSEXW wc;
  if (!GetClassInfoExW(instance, kClassName, &wc)) {
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = kClassName;
    if (RegisterClassExW(&wc) == 0) {
      m_log->error(_T("Privacy mode failed: cannot register the window class"));
      return PrivacyDefs::PRIVACY_FAILED;
    }
  }
  m_monitors.clear();
  EnumDisplayMonitors(0, 0, monitorProc, reinterpret_cast<LPARAM>(this));
  if (m_monitors.empty()) {
    m_log->error(_T("Privacy mode failed: no monitor"));
    return PrivacyDefs::PRIVACY_FAILED;
  }
  SetWindowDisplayAffinityFn setAffinity = displayAffinityFunction();
  for (size_t i = 0; i < m_monitors.size(); i++) {
    const RECT &r = m_monitors[i];
    // Layered and transparent: the pointer and the clicks of the viewers go
    // to the desktop below. No activation, no taskbar button.
    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE |
                                WS_EX_LAYERED | WS_EX_TRANSPARENT,
                                kClassName, L"", WS_POPUP, r.left, r.top,
                                r.right - r.left, r.bottom - r.top, 0, 0, instance, this);
    if (hwnd == 0) {
      m_log->error(_T("Privacy mode failed: cannot create the black screen (%u)"),
                   (unsigned)GetLastError());
      return PrivacyDefs::PRIVACY_FAILED;
    }
    m_windows.push_back(hwnd);
    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    // Before it is shown: it must never appear in a captured frame.
    if (setAffinity == 0 || !setAffinity(hwnd, kWdaExcludeFromCapture)) {
      m_log->error(_T("Privacy mode failed: the black screen cannot be excluded from")
                   _T(" capture (%u)"), (unsigned)GetLastError());
      return PrivacyDefs::PRIVACY_FAILED;
    }
  }
  for (size_t i = 0; i < m_windows.size(); i++) {
    ShowWindow(m_windows[i], SW_SHOWNOACTIVATE);
  }
  raise();
  m_log->message(_T("Privacy mode: the %u monitor(s) of this machine are black"),
                 (unsigned)m_windows.size());
  return PrivacyDefs::PRIVACY_ANSWER;
}

void PrivacyCurtain::destroyWindows()
{
  if (m_windows.empty()) {
    return;
  }
  for (size_t i = 0; i < m_windows.size(); i++) {
    DestroyWindow(m_windows[i]);
  }
  m_windows.clear();
  m_log->message(_T("Privacy mode: the monitors of this machine are shown again"));
}

void PrivacyCurtain::raise()
{
  for (size_t i = 0; i < m_windows.size(); i++) {
    SetWindowPos(m_windows[i], HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
  }
}

void PrivacyCurtain::onDisplayChange()
{
  if (!isShown()) {
    return;
  }
  destroyWindows();
  if (createWindows() != PrivacyDefs::PRIVACY_ANSWER) {
    // Never a half covered screen: the session gets its state at the next
    // renewal, the monitors are shown.
    destroyWindows();
  }
}

void PrivacyCurtain::paint(HWND hwnd)
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(hwnd, &ps);
  if (dc == 0) {
    return;
  }
  RECT client;
  GetClientRect(hwnd, &client);
  FillRect(dc, &client, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
  int dpi = GetDeviceCaps(dc, LOGPIXELSY);
  HFONT title = CreateFontW(-MulDiv(20, dpi, 72), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
  HFONT detail = CreateFontW(-MulDiv(12, dpi, 72), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
  SetBkMode(dc, TRANSPARENT);
  int middle = (client.top + client.bottom) / 2;
  RECT line = client;
  line.top = middle - MulDiv(40, dpi, 96);
  line.bottom = middle;
  HGDIOBJ old = SelectObject(dc, title);
  SetTextColor(dc, RGB(0xC8, 0xCC, 0xD2));
  DrawTextW(dc, m_look.text(RA_PRIVACY_TITLE), -1, &line,
            DT_CENTER | DT_BOTTOM | DT_SINGLELINE | DT_NOPREFIX);
  line.top = middle + MulDiv(8, dpi, 96);
  line.bottom = middle + MulDiv(48, dpi, 96);
  SelectObject(dc, detail);
  SetTextColor(dc, RGB(0x8A, 0x92, 0x9C));
  DrawTextW(dc, m_look.text(RA_PRIVACY_DETAIL), -1, &line,
            DT_CENTER | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
  SelectObject(dc, old);
  DeleteObject(title);
  DeleteObject(detail);
  EndPaint(hwnd, &ps);
}

LRESULT CALLBACK PrivacyCurtain::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  PrivacyCurtain *curtain;
  if (message == WM_NCCREATE) {
    CREATESTRUCTW *create = reinterpret_cast<CREATESTRUCTW *>(lParam);
    curtain = static_cast<PrivacyCurtain *>(create->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(curtain));
  } else {
    curtain = reinterpret_cast<PrivacyCurtain *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }
  switch (message) {
  case WM_PAINT:
    if (curtain != 0) {
      curtain->paint(hwnd);
      return 0;
    }
    break;
  case WM_MOUSEACTIVATE:
    return MA_NOACTIVATE;
  case WM_DISPLAYCHANGE:
    if (curtain != 0) {
      PostMessageW(curtain->m_notifyWindow, curtain->m_notifyMessage, 0, 0);
    }
    break;
  case WM_NCHITTEST:
    return HTTRANSPARENT;
  case WM_CLOSE:
    // Only the server ends privacy mode (Alt+F4 never reaches it: it never
    // has the focus).
    return 0;
  case WM_NCDESTROY:
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    break;
  }
  return DefWindowProcW(hwnd, message, wParam, lParam);
}
