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

// Deterministic test of which host strings name the same computer
// (config-lib/HostKey.h) and of what the favorites and the history do with
// it. No registry is touched: load() and save() are not called.

#include "client-config-lib/ConnectionFavorites.h"
#include "client-config-lib/HostMetadata.h"
#include "config-lib/ConnectionHistory.h"
#include "config-lib/HostKey.h"

#include <string>
#include <vector>

namespace {

std::wstring key(const wchar_t *host)
{
  return fsv::hostKey(std::wstring(host));
}

bool same(const wchar_t *a, const wchar_t *b)
{
  return fsv::isSameComputer(std::wstring(a), std::wstring(b));
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testHostKey(void (*check)(bool, const char *))
{
  // The computer from the report: four spellings, one key.
  check(key(L"nds-004") == L"nds-004:5900", "no port is the default port");
  check(key(L"nds-004::5900") == L"nds-004:5900", "explicit default port");
  check(key(L"NDS-004:0") == L"nds-004:5900", "display 0 is port 5900");
  check(key(L"nds-004:5900") == L"nds-004:5900", "port 5900");
  check(key(L"NDS-004:5900") == L"nds-004:5900", "upper case host");
  check(key(L"host:1") == L"host:5901", "display 1 is port 5901");
  check(key(L"host:99") == L"host:5999", "display 99 is port 5999");
  check(key(L"host:100") == L"host:100", "100 and more is a port");
  check(key(L"host::1") == L"host:1", "double colon is always a port");
  check(key(L"host::5901") == key(L"Host:1"), "port and display of the same computer");
  check(key(L"  host : 5901 ") == L"host:5901", "white space dropped");
  check(key(L"10.0.0.2") == L"10.0.0.2:5900", "IPv4 literal");
  check(key(L":1") == L"localhost:5901", "no host is localhost");
  // Same key as HostMetadata uses for the labels and the last connection.
  check(key(L"Host.Example:1") == std::wstring(HostMetadata::canonicalAddress(_T("Host.Example"), 5901).getString()),
        "same key as HostMetadata");
  // Not collapsed: different computers or ports, and whatever the parser does
  // not take as host[:port].
  check(!same(L"nds-004", L"nds-005"), "different hosts");
  check(!same(L"nds-004", L"nds-004:5901"), "different ports");
  check(!same(L"nds-004:100", L"nds-004:101"), "different high ports");
  check(key(L"FE80::1:2:3") == L"fe80::1:2:3", "long IPv6 literal only lowered");
  check(key(L"fe80::1") == L"fe80:1", "short bare IPv6 read like the parser does");
  check(key(L"[::1]:5901") == L"[::1]:5901", "bracketed IPv6 unchanged");
  check(key(L"::1") == L"::1", "IPv6 loopback unchanged");
  check(same(L"[::1]:5901", L"[::1]:5901"), "an IPv6 literal matches itself");
  check(!same(L"[::1]:5901", L"[::1]:5902"), "IPv6 literals with other ports differ");
  check(key(L"Gw/Host:5901") == L"gw/host:5901", "SSH path only lowered");
  check(!same(L"gw/host", L"host"), "an SSH path is not the direct computer");
  check(key(L"host:65536") == L"host:65536", "port past 65535 left alone");
  check(key(L"host:12a") == L"host:12a", "non-digit port left alone");
  check(key(L"host:123456") == L"host:123456", "six digits left alone");
  check(key(L"host name") == L"hostname:5900", "inner white space dropped like the parser");
  check(key(L"").empty() && key(L"  ").empty(), "blank has no key");
  check(!same(L"", L""), "blank never matches");

  // A list with variants: the first spelling and position win.
  std::vector<std::wstring> list;
  list.push_back(L"nds-004:5900");
  list.push_back(L"other");
  list.push_back(L"NDS-004:5900");
  list.push_back(L"NDS-004");
  list.push_back(L"nds-004:0");
  list.push_back(L"[::1]:5901");
  list.push_back(L"[::1]:5901");
  list.push_back(L"Other::5900");
  list.push_back(L"");
  list.push_back(L"fe80::1");
  std::vector<std::wstring> collapsed = fsv::collapseSameComputer(list);
  check(collapsed.size() == 4, "variants collapse to four entries");
  check(collapsed.size() == 4 && collapsed[0] == L"nds-004:5900" && collapsed[1] == L"other" &&
        collapsed[2] == L"[::1]:5901" && collapsed[3] == L"fe80::1",
        "first spelling and position kept, IPv6 literals kept");

  // The favorites follow the same key.
  ConnectionFavorites favorites;
  check(favorites.add(_T("nds-004")), "favorite added");
  check(favorites.contains(_T("NDS-004:5900")), "found by another spelling");
  check(!favorites.add(_T("nds-004::5900")), "another spelling is not a second favorite");
  check(favorites.getCount() == 1, "one favorite");
  check(ConnectionFavorites::isSameHost(_T("nds-004:0"), _T("NDS-004")), "isSameHost uses the key");
  check(!ConnectionFavorites::isSameHost(_T(""), _T("")), "isSameHost: blank never matches");
  check(favorites.remove(_T("NDS-004:5900")) && favorites.getCount() == 0, "removed by another spelling");

  // The history replaces a variant instead of listing it twice.
  ConnectionHistory history(0, 32);
  history.addHost(_T("other"));
  history.addHost(_T("NDS-004:5900"));
  history.addHost(_T("nds-004:5900"));
  check(history.getHostCount() == 2, "a case variant replaces the entry");
  check(history.getHostCount() == 2 && ConnectionFavorites::isSameHost(history.getHost(0), _T("nds-004")) &&
        std::wstring(history.getHost(0)) == L"nds-004:5900", "the new spelling is on top");
  history.addHost(_T("nds-004"));
  check(history.getHostCount() == 2 && std::wstring(history.getHost(0)) == L"nds-004" &&
        std::wstring(history.getHost(1)) == L"other", "default port written or not: still one entry");
  history.addHost(_T("nds-004:5901"));
  check(history.getHostCount() == 3, "another port is another entry");
}
