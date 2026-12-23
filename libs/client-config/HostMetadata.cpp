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

#include "HostMetadata.h"

#include <vector>

const TCHAR HostMetadata::REGISTRY_PATH[] = _T("Software\\FarSightVNC\\Viewer");

namespace {

const TCHAR kHostsKey[] = _T("Hosts");
const TCHAR kLabelValue[] = _T("Label");
const TCHAR kLastConnectedValue[] = _T("LastConnected");
const TCHAR kMachineNameValue[] = _T("MachineName");
const TCHAR kDnsNameValue[] = _T("MachineNameDns");
const TCHAR kDnsCheckedValue[] = _T("MachineNameDnsChecked");
const TCHAR kOnlineStatusValue[] = _T("ShowOnlineStatus");

// Opens (or creates) HKCU\path; 0 on failure. The caller closes it.
HKEY openKey(const TCHAR *path, bool create, REGSAM access)
{
  HKEY key = 0;
  LONG result;
  if (create) {
    result = RegCreateKeyEx(HKEY_CURRENT_USER, path, 0, 0, REG_OPTION_NON_VOLATILE, access, 0,
                            &key, 0);
  } else {
    result = RegOpenKeyEx(HKEY_CURRENT_USER, path, 0, access, &key);
  }
  return result == ERROR_SUCCESS ? key : 0;
}

}

HostMetadata::HostMetadata(const TCHAR *registryPath)
: m_registryPath(registryPath)
{
}

StringStorage HostMetadata::canonicalAddress(const TCHAR *name, int port)
{
  if (name == 0 || name[0] == _T('\0') || port < 1 || port > 65535) {
    return StringStorage();
  }
  StringStorage lower(name);
  std::vector<TCHAR> buffer(lower.getLength() + 1, _T('\0'));
  for (size_t i = 0; name[i] != _T('\0'); i++) {
    TCHAR c = name[i];
    buffer[i] = (c >= _T('A') && c <= _T('Z')) ? static_cast<TCHAR>(c - _T('A') + _T('a')) : c;
  }
  StringStorage address;
  address.format(_T("%s:%d"), &buffer[0], port);
  return address;
}

StringStorage HostMetadata::hostKeyPath(const TCHAR *address) const
{
  StringStorage path;
  path.format(_T("%s\\%s\\%s"), m_registryPath.getString(), kHostsKey, address);
  return path;
}

bool HostMetadata::readString(const TCHAR *address, const TCHAR *valueName, StringStorage *value) const
{
  if (address == 0 || address[0] == _T('\0')) {
    return false;
  }
  HKEY key = openKey(hostKeyPath(address).getString(), false, KEY_QUERY_VALUE);
  if (key == 0) {
    return false;
  }
  DWORD type = 0;
  DWORD size = 0;
  bool found = false;
  if (RegQueryValueEx(key, valueName, 0, &type, 0, &size) == ERROR_SUCCESS && type == REG_SZ &&
      size >= sizeof(TCHAR)) {
    std::vector<TCHAR> buffer(size / sizeof(TCHAR) + 1, _T('\0'));
    DWORD bufferSize = static_cast<DWORD>(buffer.size() * sizeof(TCHAR));
    if (RegQueryValueEx(key, valueName, 0, &type, reinterpret_cast<BYTE *>(&buffer[0]),
                        &bufferSize) == ERROR_SUCCESS && type == REG_SZ) {
      buffer.back() = _T('\0');
      value->setString(&buffer[0]);
      found = !value->isEmpty();
    }
  }
  RegCloseKey(key);
  return found;
}

void HostMetadata::writeString(const TCHAR *address, const TCHAR *valueName, const TCHAR *value) const
{
  if (address == 0 || address[0] == _T('\0')) {
    return;
  }
  bool remove = value == 0 || value[0] == _T('\0');
  HKEY key = openKey(hostKeyPath(address).getString(), !remove, KEY_SET_VALUE);
  if (key == 0) {
    return;
  }
  if (remove) {
    RegDeleteValue(key, valueName);
  } else {
    DWORD size = static_cast<DWORD>((_tcslen(value) + 1) * sizeof(TCHAR));
    RegSetValueEx(key, valueName, 0, REG_SZ, reinterpret_cast<const BYTE *>(value), size);
  }
  RegCloseKey(key);
}

bool HostMetadata::readQword(const TCHAR *address, const TCHAR *valueName, unsigned long long *value) const
{
  if (address == 0 || address[0] == _T('\0')) {
    return false;
  }
  HKEY key = openKey(hostKeyPath(address).getString(), false, KEY_QUERY_VALUE);
  if (key == 0) {
    return false;
  }
  unsigned long long read = 0;
  DWORD type = 0;
  DWORD size = sizeof(read);
  bool found = RegQueryValueEx(key, valueName, 0, &type, reinterpret_cast<BYTE *>(&read), &size) ==
                 ERROR_SUCCESS && type == REG_QWORD && size == sizeof(read);
  RegCloseKey(key);
  if (found) {
    *value = read;
  }
  return found;
}

void HostMetadata::writeQword(const TCHAR *address, const TCHAR *valueName, unsigned long long value) const
{
  if (address == 0 || address[0] == _T('\0')) {
    return;
  }
  HKEY key = openKey(hostKeyPath(address).getString(), true, KEY_SET_VALUE);
  if (key == 0) {
    return;
  }
  RegSetValueEx(key, valueName, 0, REG_QWORD, reinterpret_cast<const BYTE *>(&value), sizeof(value));
  RegCloseKey(key);
}

bool HostMetadata::getLabel(const TCHAR *address, StringStorage *label) const
{
  return readString(address, kLabelValue, label);
}

void HostMetadata::setLabel(const TCHAR *address, const TCHAR *label) const
{
  writeString(address, kLabelValue, label);
}

bool HostMetadata::getLastConnected(const TCHAR *address, unsigned long long *unixSeconds) const
{
  return readQword(address, kLastConnectedValue, unixSeconds);
}

void HostMetadata::setLastConnected(const TCHAR *address, unsigned long long unixSeconds) const
{
  writeQword(address, kLastConnectedValue, unixSeconds);
}

bool HostMetadata::getMachineName(const TCHAR *address, StringStorage *name) const
{
  return readString(address, kMachineNameValue, name);
}

void HostMetadata::setMachineName(const TCHAR *address, const TCHAR *name) const
{
  // An empty name never replaces one the server sent.
  if (name != 0 && name[0] != _T('\0')) {
    writeString(address, kMachineNameValue, name);
  }
}

bool HostMetadata::getDnsName(const TCHAR *address, StringStorage *name, unsigned long long *checkedAt) const
{
  if (!readQword(address, kDnsCheckedValue, checkedAt)) {
    return false;
  }
  name->setString(_T(""));
  readString(address, kDnsNameValue, name);
  return true;
}

void HostMetadata::setDnsName(const TCHAR *address, const TCHAR *name, unsigned long long checkedAt) const
{
  writeString(address, kDnsNameValue, name);
  writeQword(address, kDnsCheckedValue, checkedAt);
}

bool HostMetadata::isOnlineStatusShown() const
{
  HKEY key = openKey(m_registryPath.getString(), false, KEY_QUERY_VALUE);
  if (key == 0) {
    return true;
  }
  DWORD value = 1;
  DWORD type = 0;
  DWORD size = sizeof(value);
  bool found = RegQueryValueEx(key, kOnlineStatusValue, 0, &type, reinterpret_cast<BYTE *>(&value),
                               &size) == ERROR_SUCCESS && type == REG_DWORD;
  RegCloseKey(key);
  return !found || value != 0;
}

void HostMetadata::setOnlineStatusShown(bool shown) const
{
  HKEY key = openKey(m_registryPath.getString(), true, KEY_SET_VALUE);
  if (key == 0) {
    return;
  }
  DWORD value = shown ? 1 : 0;
  RegSetValueEx(key, kOnlineStatusValue, 0, REG_DWORD, reinterpret_cast<const BYTE *>(&value),
                sizeof(value));
  RegCloseKey(key);
}
