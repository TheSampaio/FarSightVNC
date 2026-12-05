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

#include "OnlineProbe.h"
#include "OnlineProbeSchedule.h"

#include <mutex>
#include <thread>

struct OnlineProbe::Channel
{
  std::mutex lock;
  HWND window;
  UINT message;
};

OnlineProbe::OnlineProbe(HWND window, UINT message)
: m_channel(new Channel)
{
  m_channel->window = window;
  m_channel->message = message;
}

OnlineProbe::~OnlineProbe()
{
  detach();
}

void OnlineProbe::detach()
{
  std::lock_guard<std::mutex> guard(m_channel->lock);
  m_channel->window = 0;
}

void OnlineProbe::probe(const std::wstring &address, const std::wstring &host, int port)
{
  std::shared_ptr<Channel> channel = m_channel;
  try {
    std::thread([channel, address, host, port]() {
      bool online = connects(host, port);
      std::lock_guard<std::mutex> guard(channel->lock);
      if (channel->window == 0) {
        return;
      }
      OnlineProbeResult *result = new OnlineProbeResult;
      result->address = address;
      result->online = online;
      if (!PostMessage(channel->window, channel->message, 0, reinterpret_cast<LPARAM>(result))) {
        delete result;
      }
    }).detach();
  } catch (...) {
    // No thread: the status stays unknown.
  }
}

bool OnlineProbe::connects(const std::wstring &host, int port)
{
  if (host.empty() || port < 1 || port > 65535) {
    return false;
  }
  // Host names of the parser are ASCII (rfb/HostPath.cpp).
  std::string name;
  for (wchar_t c : host) {
    if (c > 0x7F) {
      return false;
    }
    name += static_cast<char>(c);
  }
  WSADATA data;
  if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
    return false;
  }
  DWORD start = GetTickCount();
  addrinfo hints;
  ZeroMemory(&hints, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  std::string service = std::to_string(port);
  addrinfo *addresses = 0;
  bool online = false;
  if (getaddrinfo(name.c_str(), service.c_str(), &hints, &addresses) == 0) {
    // Every address of the name at once ("localhost" gives ::1 and
    // 127.0.0.1): Windows retries a refused connect for about a second, so
    // trying them one after the other could spend the whole timeout on the
    // first one.
    const size_t maxSockets = 8;
    SOCKET sockets[maxSockets];
    size_t count = 0;
    for (addrinfo *entry = addresses; entry != 0 && count < maxSockets && !online;
         entry = entry->ai_next) {
      SOCKET s = socket(entry->ai_family, entry->ai_socktype, entry->ai_protocol);
      if (s == INVALID_SOCKET) {
        continue;
      }
      u_long nonBlocking = 1;
      if (ioctlsocket(s, FIONBIO, &nonBlocking) != 0) {
        closesocket(s);
        continue;
      }
      if (connect(s, entry->ai_addr, static_cast<int>(entry->ai_addrlen)) == 0) {
        online = true;
      } else if (WSAGetLastError() != WSAEWOULDBLOCK) {
        closesocket(s);
        continue;
      }
      sockets[count++] = s;
    }
    while (!online && count > 0) {
      DWORD elapsed = GetTickCount() - start;
      if (elapsed >= fsv::shell::kProbeTimeoutMs) {
        break;
      }
      DWORD left = fsv::shell::kProbeTimeoutMs - elapsed;
      fd_set writable;
      fd_set failed;
      FD_ZERO(&writable);
      FD_ZERO(&failed);
      for (size_t i = 0; i < count; i++) {
        FD_SET(sockets[i], &writable);
        FD_SET(sockets[i], &failed);
      }
      timeval timeout;
      timeout.tv_sec = static_cast<long>(left / 1000);
      timeout.tv_usec = static_cast<long>((left % 1000) * 1000);
      if (select(0, 0, &writable, &failed, &timeout) <= 0) {
        break;
      }
      // A refused or failed address drops out; one established is enough.
      size_t kept = 0;
      for (size_t i = 0; i < count; i++) {
        if (FD_ISSET(sockets[i], &writable)) {
          int error = 0;
          int length = sizeof(error);
          if (getsockopt(sockets[i], SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&error),
                         &length) == 0 && error == 0) {
            online = true;
          }
        }
        if (FD_ISSET(sockets[i], &failed)) {
          closesocket(sockets[i]);
        } else {
          sockets[kept++] = sockets[i];
        }
      }
      count = kept;
    }
    // Closed at once: nothing was sent.
    for (size_t i = 0; i < count; i++) {
      closesocket(sockets[i]);
    }
    freeaddrinfo(addresses);
  }
  WSACleanup();
  return online;
}
