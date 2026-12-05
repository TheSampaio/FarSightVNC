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

#ifndef _HOST_METADATA_H_
#define _HOST_METADATA_H_

#include "util/StringStorage.h"

/**
 * What FarSightVNC remembers about the computers of the Home page beyond the
 * TightVNC history: a label the user gives a computer, the time of its last
 * successful connection, and whether the Home page shows the online status
 * of saved computers.
 *
 * Everything is kept in FarSightVNC's own key (by default
 * HKCU\Software\FarSightVNC\Viewer), never in the TightVNC key shared with
 * TightVNC Viewer:
 *   Hosts\<address>\Label          REG_SZ, absent without a label
 *   Hosts\<address>\LastConnected  REG_QWORD, Unix time in seconds (UTC)
 *   ShowOnlineStatus               REG_DWORD, 1 or 0 (absent: shown)
 * where <address> is canonicalAddress() of the computer, so the hosts
 * "Host:1", "host:5901" and "host::5901" share their data.
 *
 * Missing or unreadable data is reported as absent; writes are best effort.
 */
class HostMetadata
{
public:
  static const TCHAR REGISTRY_PATH[];

  // registryPath is relative to HKEY_CURRENT_USER (tests use their own).
  explicit HostMetadata(const TCHAR *registryPath = REGISTRY_PATH);

  // "name:port" with the name in lower case (ASCII letters; host names of
  // the parser are ASCII): the key of a computer. Empty when name is empty
  // or port is out of 1..65535.
  static StringStorage canonicalAddress(const TCHAR *name, int port);

  // Label of the computer, false without one.
  bool getLabel(const TCHAR *address, StringStorage *label) const;
  // Sets the label; an empty label removes it.
  void setLabel(const TCHAR *address, const TCHAR *label) const;

  // Time of the last successful connection, false when never recorded.
  bool getLastConnected(const TCHAR *address, unsigned long long *unixSeconds) const;
  void setLastConnected(const TCHAR *address, unsigned long long unixSeconds) const;

  // "Show online status of saved computers" (Settings); on by default.
  bool isOnlineStatusShown() const;
  void setOnlineStatusShown(bool shown) const;

private:
  StringStorage hostKeyPath(const TCHAR *address) const;

  StringStorage m_registryPath;
};

#endif
