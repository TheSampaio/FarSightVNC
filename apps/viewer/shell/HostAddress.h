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

#ifndef _HOST_ADDRESS_H_
#define _HOST_ADDRESS_H_

#include <string>

// Host addresses as the Home page reads and shows them, without any window
// or registry type so that they can be tested. The host strings saved in the
// history, the favorites, .vnc files and the command line keep the TightVNC
// syntax (rfb/HostPath.cpp): "host", "host:display" and "host::port".
namespace fsv::shell {

// Host string to connect to for the text typed in the address field of the
// Home page. White space is dropped (ConnectionData::setHost() does the
// same). In the field "host:N" is a display number when N is below 100 (port
// 5900 + N, as in TightVNC) and a TCP port from 100 on: the cards show
// "host:port" with one colon, so an address copied from a card connects to
// the same computer. Such a port is returned in the explicit TightVNC form
// "host::port"; everything else ("host", "host:N" with N < 100, "host::port",
// an SSH path with '/', bracketed or bare IPv6 literals, ports past 65535, any
// text the parser rejects) is returned unchanged for the parser to handle as
// before.
inline std::wstring homeFieldHost(const std::wstring &text)
{
  std::wstring host;
  for (wchar_t c : text) {
    if (c != L' ' && c != L'\t' && c != L'\r' && c != L'\n') {
      host += c;
    }
  }
  if (host.find_first_of(L"/[]") != std::wstring::npos) {
    return host;
  }
  size_t colon = host.find(L':');
  if (colon == std::wstring::npos || colon == 0 || host.find(L':', colon + 1) != std::wstring::npos) {
    // No port, no host name, or "::" (port) or more colons (IPv6).
    return host;
  }
  std::wstring digits = host.substr(colon + 1);
  if (digits.empty() || digits.size() > 5) {
    return host;
  }
  unsigned long value = 0;
  for (wchar_t c : digits) {
    if (c < L'0' || c > L'9') {
      return host;
    }
    value = value * 10 + static_cast<unsigned long>(c - L'0');
  }
  if (value < 100 || value > 65535) {
    return host;
  }
  return host.substr(0, colon) + L"::" + std::to_wstring(value);
}

} // namespace fsv::shell

#endif
