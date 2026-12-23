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

// Deterministic test of how a computer is named on the Home cards, in the
// titles and in the panels (tvnviewer/shell/HostDisplay.h): label, machine
// name (ServerInit or reverse DNS) and host. No window or registry is used.

#include "tvnviewer/shell/HostDisplay.h"

using namespace fsv::shell;

namespace {

bool is(const std::wstring &actual, const std::wstring &expected)
{
  return actual == expected;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testHostDisplay(void (*check)(bool, const char *))
{
  const std::wstring ip = L"192.168.0.10";
  const std::wstring dot = L" \x00B7 ";

  // IP literals and names.
  check(isIpLiteral(L"192.168.0.10"), "IPv4 literal");
  check(isIpLiteral(L"127.0.0.1"), "loopback literal");
  check(isIpLiteral(L"fe80::1"), "IPv6 literal");
  check(!isIpLiteral(L"nds-004"), "a name is not an address");
  check(!isIpLiteral(L"nds-004.example.com"), "a domain name is not an address");
  check(!isIpLiteral(L"192.168.0"), "three numbers are not an address");
  check(!isIpLiteral(L"192.168.0.256"), "a number past 255 is not an address");
  check(!isIpLiteral(L"1.2.3.4.5"), "five numbers are not an address");
  check(!isIpLiteral(L"10.0.0.x"), "a letter is not an address");
  check(!isIpLiteral(L""), "empty is not an address");
  check(!isIpLiteral(L"4chan.org"), "a name that starts with digits is not an address");

  // Case-insensitive comparison.
  check(sameName(L"NDS-004", L"nds-004"), "names differing in case are the same");
  check(!sameName(L"NDS-004", L"nds-005"), "other names differ");
  check(!sameName(L"nds", L"nds-004"), "a prefix differs");

  // Machine name: ServerInit wins over DNS.
  check(is(chooseMachineName(L"NDS-004", L"other"), L"NDS-004"), "ServerInit name wins");
  check(is(chooseMachineName(L"", L"nds-004"), L"nds-004"), "DNS name when there is no ServerInit name");
  check(is(chooseMachineName(L"  NDS-004 ", L""), L"NDS-004"), "name is trimmed");
  check(chooseMachineName(L"", L"").empty(), "no name");
  check(chooseMachineName(L"   ", L"  ").empty(), "blank names are no name");

  // Short name from the reverse DNS.
  check(is(shortDnsName(L"NDS-004.corp.example.com"), L"NDS-004"), "short name keeps the case");
  check(is(shortDnsName(L"nds-004"), L"nds-004"), "a name without dots is already short");
  check(shortDnsName(L"192.168.0.10").empty(), "an address is no name");
  check(shortDnsName(L"").empty(), "empty is no name");

  // When the reverse DNS runs: IP literal, no ServerInit name, once a day.
  const unsigned long long day = 24ull * 60 * 60;
  const unsigned long long now = 1800000000ull;
  check(dnsLookupDue(ip, false, 0, now), "never looked up: due");
  check(!dnsLookupDue(ip, true, 0, now), "a ServerInit name makes the lookup useless");
  check(!dnsLookupDue(L"nds-004", false, 0, now), "a name needs no reverse lookup");
  check(!dnsLookupDue(ip, false, now - 3600, now), "looked up an hour ago: not due");
  check(!dnsLookupDue(ip, false, now - day + 1, now), "just under a day: not due");
  check(dnsLookupDue(ip, false, now - day, now), "a day: due");
  check(dnsLookupDue(ip, false, now - 3 * day, now), "days ago: due");
  check(dnsLookupDue(ip, false, now + 3600, now), "a clock that went back: due");

  // Card title.
  check(is(cardTitle(L"Kellvyn (DTI)", L"NDS-004", ip), L"Kellvyn (DTI)"), "the label is the title");
  check(is(cardTitle(L"", L"NDS-004", ip), L"NDS-004"), "no label: the machine name");
  check(is(cardTitle(L"", L"", ip), L"192.168.0.10"), "no label, no machine name: the host");
  check(is(cardTitle(L"", L"NDS-004", L"nds-004"), L"nds-004"), "the host that is the machine name stays as typed");
  check(is(cardTitle(L"", L"NDS-004", L"nds-004.corp"), L"NDS-004"), "a domain name gets the machine name");

  // Second line of a card.
  check(is(cardAddress(L"Kellvyn (DTI)", L"NDS-004", ip, 5900), L"NDS-004" + dot + L"192.168.0.10:5900"),
        "label and IP host: the machine name before the address");
  check(is(cardAddress(L"", L"NDS-004", ip, 5900), L"192.168.0.10:5900"),
        "no label: the machine name is the title, the address alone follows");
  check(is(cardAddress(L"Kellvyn (DTI)", L"", ip, 5900), L"192.168.0.10:5900"),
        "label without machine name: the address");
  check(is(cardAddress(L"Kellvyn (DTI)", L"NDS-004", L"nds-004", 5900), L"nds-004:5900"),
        "label and a host that is the machine name: no repeat");
  check(is(cardAddress(L"Kellvyn (DTI)", L"nds-004", L"NDS-004", 5901), L"NDS-004:5901"),
        "the repeat is detected whatever the case");
  check(is(cardAddress(L"Kellvyn (DTI)", L"NDS-004", L"nds-004.corp", 5900), L"nds-004.corp:5900"),
        "a name host with a label: as today");
  check(is(cardAddress(L"", L"", L"nds-005", 5900), L"nds-005:5900"), "nothing known: as today");

  // Title of a session tab and of the window.
  check(is(sessionTitle(L"Kellvyn (DTI)", L"NDS-004", ip, L"fallback"), L"Kellvyn (DTI)"), "the label names the session");
  check(is(sessionTitle(L"", L"NDS-004", ip, L"fallback"), L"NDS-004 (192.168.0.10)"),
        "an IP session: machine name and address");
  check(is(sessionTitle(L"", L"NDS-004", L"nds-004.corp", L"fallback"), L"NDS-004"),
        "a name session: the machine name");
  check(is(sessionTitle(L"", L"NDS-004", L"nds-004", L"fallback"), L"fallback"),
        "the host that is the machine name: what the session showed before");
  check(is(sessionTitle(L"", L"", ip, L"192.168.0.10:5900"), L"192.168.0.10:5900"),
        "unknown machine name: what the session showed before");

  // Panels.
  check(is(panelAddress(L"NDS-004", ip, 5900), L"NDS-004" + dot + L"192.168.0.10:5900"),
        "panel: machine name and address");
  check(is(panelAddress(L"", ip, 5900), L"192.168.0.10:5900"), "panel: unknown machine name");
  check(is(panelAddress(L"nds-004", L"NDS-004", 5900), L"NDS-004:5900"), "panel: no repeat of the host");
}
