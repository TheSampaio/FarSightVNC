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

#include "NameLookup.h"
#include "HostDisplay.h"

#include <mutex>
#include <thread>

struct NameLookup::Channel
{
  std::mutex lock;
  HWND window;
  UINT message;
};

NameLookup::NameLookup(HWND window, UINT message)
: m_channel(new Channel)
{
  m_channel->window = window;
  m_channel->message = message;
}

NameLookup::~NameLookup()
{
  detach();
}

void NameLookup::detach()
{
  std::lock_guard<std::mutex> guard(m_channel->lock);
  m_channel->window = 0;
}

void NameLookup::lookup(const std::wstring &address, const std::wstring &host)
{
  std::shared_ptr<Channel> channel = m_channel;
  try {
    std::thread([channel, address, host]() {
      std::wstring name = reverseName(host);
      std::lock_guard<std::mutex> guard(channel->lock);
      if (channel->window == 0) {
        return;
      }
      NameLookupResult *result = new NameLookupResult;
      result->address = address;
      result->name = name;
      if (!PostMessage(channel->window, channel->message, 0, reinterpret_cast<LPARAM>(result))) {
        delete result;
      }
    }).detach();
  } catch (...) {
    // No thread: the name stays unknown.
  }
}

std::wstring NameLookup::reverseName(const std::wstring &host)
{
  // An IP literal is ASCII.
  std::string text;
  for (wchar_t c : host) {
    if (c == 0 || c > 0x7F) {
      return std::wstring();
    }
    text += static_cast<char>(c);
  }
  if (text.empty()) {
    return std::wstring();
  }
  WSADATA data;
  if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
    return std::wstring();
  }
  std::wstring name;
  addrinfo hints;
  ZeroMemory(&hints, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_flags = AI_NUMERICHOST;
  addrinfo *addresses = 0;
  if (getaddrinfo(text.c_str(), 0, &hints, &addresses) == 0 && addresses != 0) {
    char fullName[NI_MAXHOST];
    // NI_NAMEREQD: an address without a name fails instead of giving the
    // address back as text.
    if (getnameinfo(addresses->ai_addr, static_cast<int>(addresses->ai_addrlen), fullName,
                    sizeof(fullName), 0, 0, NI_NAMEREQD) == 0) {
      name = fsv::shell::shortDnsName(std::wstring(fullName, fullName + strlen(fullName)));
    }
    freeaddrinfo(addresses);
  }
  WSACleanup();
  return name;
}
