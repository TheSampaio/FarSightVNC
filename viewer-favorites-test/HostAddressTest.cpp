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

// Deterministic test of the host addresses of the Home page
// (tvnviewer/shell/HostAddress.h). No window or registry is used.

#include "tvnviewer/shell/HostAddress.h"

using fsv::shell::homeFieldHost;

// Called by main() of FavoritesTest.cpp with its check().
void testHostAddress(void (*check)(bool, const char *))
{
  // Display numbers below 100 stay displays (port 5900 + N in the parser).
  check(homeFieldHost(L"host:1") == L"host:1", "host:1 stays a display");
  check(homeFieldHost(L"host:0") == L"host:0", "host:0 stays a display");
  check(homeFieldHost(L"host:99") == L"host:99", "host:99 stays a display");
  // From 100 on the number is a TCP port, in the explicit TightVNC form.
  check(homeFieldHost(L"host:100") == L"host::100", "host:100 is a port");
  check(homeFieldHost(L"host:5901") == L"host::5901", "host:5901 is a port");
  check(homeFieldHost(L"192.168.0.10:5900") == L"192.168.0.10::5900", "IPv4 with port");
  check(homeFieldHost(L"host:65535") == L"host::65535", "highest port");
  check(homeFieldHost(L"host:0100") == L"host::100", "leading zero of a port");
  // Unchanged: no port, an explicit port, out of range, not a number.
  check(homeFieldHost(L"host") == L"host", "host alone unchanged");
  check(homeFieldHost(L"host::5901") == L"host::5901", "host::port unchanged");
  check(homeFieldHost(L"host::1") == L"host::1", "host::1 unchanged");
  check(homeFieldHost(L"host:65536") == L"host:65536", "port past 65535 left to the parser");
  check(homeFieldHost(L"host:123456") == L"host:123456", "six digits left to the parser");
  check(homeFieldHost(L"host:59a") == L"host:59a", "non-digit port left to the parser");
  check(homeFieldHost(L"host:") == L"host:", "empty port left to the parser");
  check(homeFieldHost(L":5901") == L":5901", "no host name left to the parser");
  check(homeFieldHost(L"").empty(), "empty field");
  // IPv6 literals and SSH paths: whatever the parser does today.
  check(homeFieldHost(L"fe80::1") == L"fe80::1", "bare IPv6 unchanged");
  check(homeFieldHost(L"[::1]:5901") == L"[::1]:5901", "bracketed IPv6 unchanged");
  check(homeFieldHost(L"::1") == L"::1", "IPv6 loopback unchanged");
  check(homeFieldHost(L"gw/host:5901") == L"gw/host:5901", "SSH path unchanged");
  // White space is dropped, as ConnectionData::setHost() does.
  check(homeFieldHost(L"  host : 5901 ") == L"host::5901", "spaces dropped");
  check(homeFieldHost(L"\thost:2\r\n") == L"host:2", "tabs and newlines dropped");
}
