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
// Added for FarSightVNC on 2026-12-30: the windows of the server machine.
//

#include "RemoteAssistUi.h"

#include "ChatWindow.h"

#include <string>

namespace {

const wchar_t kMessageClassName[] = L"FarSightRemoteAssist";

}

RemoteAssistUi::RemoteAssistUi(LocalChatListener *localChat, LogWriter *log)
: m_localChat(localChat),
  m_log(log),
  m_window(0),
  m_chat(0)
{
  resume();
  // The window exists (or failed) before the first call is handed over.
  m_started.waitForEvent(5000);
}

RemoteAssistUi::~RemoteAssistUi()
{
  terminate();
  wait();
}

void RemoteAssistUi::showChat(const StringStorage *text)
{
  if (m_window == 0) {
    return;
  }
  std::wstring *copy = new std::wstring(text->getString());
  if (!PostMessageW(m_window, WM_ASSIST_SHOW_CHAT, 0, reinterpret_cast<LPARAM>(copy))) {
    delete copy;
  }
}

void RemoteAssistUi::resetChat()
{
  if (m_window != 0) {
    PostMessageW(m_window, WM_ASSIST_RESET_CHAT, 0, 0);
  }
}

void RemoteAssistUi::onTerminate()
{
  DWORD id = getThreadId();
  if (id != 0) {
    PostThreadMessageW(id, WM_QUIT, 0, 0);
  }
}

void RemoteAssistUi::execute()
{
  HINSTANCE instance = GetModuleHandleW(0);
  WNDCLASSEXW wc;
  if (!GetClassInfoExW(instance, kMessageClassName, &wc)) {
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = kMessageClassName;
    RegisterClassExW(&wc);
  }
  HWND window = CreateWindowExW(0, kMessageClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, 0,
                                instance, this);
  if (window == 0) {
    m_log->error(_T("Cannot create the window of the remote assist thread"));
    m_started.notify();
    return;
  }
  m_chat = new ChatWindow([this](const std::wstring &text) {
    StringStorage message(text.c_str());
    m_localChat->onLocalChatMessage(&message);
  }, m_log);
  m_window = window;
  m_started.notify();

  MSG msg;
  while (!isTerminating() && GetMessageW(&msg, 0, 0, 0) > 0) {
    if (msg.message == WM_QUIT) {
      break;
    }
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }

  m_window = 0;
  delete m_chat;
  m_chat = 0;
  DestroyWindow(window);
  // Messages posted before the window went: free what they carry.
  while (PeekMessageW(&msg, 0, WM_ASSIST_SHOW_CHAT, WM_ASSIST_SHOW_CHAT, PM_REMOVE)) {
    delete reinterpret_cast<std::wstring *>(msg.lParam);
  }
}

LRESULT CALLBACK RemoteAssistUi::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  RemoteAssistUi *ui;
  if (message == WM_NCCREATE) {
    CREATESTRUCTW *create = reinterpret_cast<CREATESTRUCTW *>(lParam);
    ui = static_cast<RemoteAssistUi *>(create->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ui));
  } else {
    ui = reinterpret_cast<RemoteAssistUi *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }
  if (ui == 0 || message == WM_NCDESTROY) {
    if (message == WM_NCDESTROY) {
      SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
  }
  return ui->onMessage(hwnd, message, wParam, lParam);
}

LRESULT RemoteAssistUi::onMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  switch (message) {
  case WM_ASSIST_SHOW_CHAT:
  {
    std::wstring *text = reinterpret_cast<std::wstring *>(lParam);
    if (m_chat != 0) {
      m_chat->showTechnicianMessage(*text);
    }
    delete text;
    return 0;
  }
  case WM_ASSIST_RESET_CHAT:
    if (m_chat != 0) {
      m_chat->reset();
    }
    return 0;
  }
  return DefWindowProcW(hwnd, message, wParam, lParam);
}
