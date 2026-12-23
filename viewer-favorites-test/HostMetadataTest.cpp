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

// Test of the host metadata of the Home page (client-config-lib/HostMetadata):
// the canonical address, and the labels, last connection times and online
// status setting round-tripped through a throwaway registry key of the test
// (HKCU\Software\FarSightVNC\Tests\HostMetadata-<process id>, deleted at the
// end). The viewer's own keys are never touched.

#include "client-config-lib/HostMetadata.h"

#include <tchar.h>

namespace {

// RegDeleteTree() needs Windows Vista headers; the test deletes its own key.
void deleteTree(HKEY parent, const TCHAR *path)
{
  HKEY key = 0;
  if (RegOpenKeyEx(parent, path, 0, KEY_READ | KEY_WRITE, &key) != ERROR_SUCCESS) {
    return;
  }
  TCHAR name[256];
  for (;;) {
    DWORD length = sizeof(name) / sizeof(name[0]);
    if (RegEnumKeyEx(key, 0, name, &length, 0, 0, 0, 0) != ERROR_SUCCESS) {
      break;
    }
    deleteTree(key, name);
  }
  RegCloseKey(key);
  RegDeleteKey(parent, path);
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testHostMetadata(void (*check)(bool, const char *))
{
  // Canonical address: lower case name, one colon, port in range.
  check(HostMetadata::canonicalAddress(_T("Host.Example"), 5901) ==
          StringStorage(_T("host.example:5901")), "canonical address is lower case host:port");
  check(HostMetadata::canonicalAddress(_T("10.0.0.2"), 5900) == StringStorage(_T("10.0.0.2:5900")),
        "canonical IPv4 address");
  check(HostMetadata::canonicalAddress(_T(""), 5900).isEmpty(), "no name, no address");
  check(HostMetadata::canonicalAddress(_T("host"), 0).isEmpty(), "port 0 has no address");
  check(HostMetadata::canonicalAddress(_T("host"), 70000).isEmpty(), "port past 65535 has no address");

  StringStorage root;
  root.format(_T("Software\\FarSightVNC\\Tests\\HostMetadata-%u"),
              static_cast<unsigned int>(GetCurrentProcessId()));
  deleteTree(HKEY_CURRENT_USER, root.getString());
  HostMetadata store(root.getString());
  const TCHAR *address = _T("host:5901");

  StringStorage label;
  unsigned long long when = 0;
  check(!store.getLabel(address, &label), "no label before one is set");
  check(!store.getLastConnected(address, &when), "no time before a connection");
  check(store.isOnlineStatusShown(), "online status shown by default");

  store.setLabel(address, _T("Office PC"));
  check(store.getLabel(address, &label) && label == StringStorage(_T("Office PC")), "label kept");
  store.setLabel(address, _T("Lab"));
  check(store.getLabel(address, &label) && label == StringStorage(_T("Lab")), "label replaced");
  store.setLabel(address, _T(""));
  check(!store.getLabel(address, &label), "empty label removes it");

  store.setLastConnected(address, 1764950000ULL);
  check(store.getLastConnected(address, &when) && when == 1764950000ULL, "last connection kept");
  store.setLastConnected(address, 0x123456789ULL);
  check(store.getLastConnected(address, &when) && when == 0x123456789ULL,
        "last connection keeps 64 bits");
  check(!store.getLastConnected(_T("other:5900"), &when), "other host has no time");

  // Machine name from ServerInit and from the reverse DNS.
  StringStorage machine;
  StringStorage dns;
  unsigned long long checked = 0;
  check(!store.getMachineName(address, &machine), "no machine name before a connection");
  check(!store.getDnsName(address, &dns, &checked), "no DNS lookup recorded yet");
  store.setMachineName(address, _T("NDS-004"));
  check(store.getMachineName(address, &machine) && machine == StringStorage(_T("NDS-004")),
        "machine name kept");
  store.setMachineName(address, _T(""));
  check(store.getMachineName(address, &machine) && machine == StringStorage(_T("NDS-004")),
        "an empty machine name does not replace the one kept");
  store.setMachineName(address, _T("NDS-004B"));
  check(store.getMachineName(address, &machine) && machine == StringStorage(_T("NDS-004B")),
        "machine name replaced");
  store.setDnsName(address, _T("nds-004"), 1764950000ULL);
  check(store.getDnsName(address, &dns, &checked) && dns == StringStorage(_T("nds-004")) &&
        checked == 1764950000ULL, "DNS name and time kept");
  store.setDnsName(address, _T(""), 1764960000ULL);
  check(store.getDnsName(address, &dns, &checked) && dns.isEmpty() && checked == 1764960000ULL,
        "a lookup that found nothing is recorded with its time");
  check(store.getMachineName(address, &machine) && machine == StringStorage(_T("NDS-004B")),
        "the DNS lookup leaves the ServerInit name alone");
  check(store.getLabel(address, &label) == false, "the machine names are not the label");
  check(!store.getMachineName(_T("other:5900"), &machine), "other host has no machine name");

  store.setOnlineStatusShown(false);
  check(!store.isOnlineStatusShown(), "online status can be hidden");
  store.setOnlineStatusShown(true);
  check(store.isOnlineStatusShown(), "online status shown again");

  check(!store.getLabel(_T(""), &label) && !store.getLastConnected(0, &when),
        "empty address has no data");

  deleteTree(HKEY_CURRENT_USER, root.getString());
  HKEY parent = 0;
  if (RegOpenKeyEx(HKEY_CURRENT_USER, _T("Software\\FarSightVNC\\Tests"), 0, KEY_READ, &parent) ==
      ERROR_SUCCESS) {
    DWORD subKeys = 0;
    DWORD values = 0;
    RegQueryInfoKey(parent, 0, 0, 0, &subKeys, 0, 0, &values, 0, 0, 0, 0);
    RegCloseKey(parent);
    if (subKeys == 0 && values == 0) {
      RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\FarSightVNC\\Tests"));
    }
  }
}
