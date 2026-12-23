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

#ifndef _HOST_KEY_H_
#define _HOST_KEY_H_

#include <cstddef>
#include <string>
#include <vector>

// Which host strings name the same computer, without any window or registry
// type so that it can be tested. The strings stored in the history, the
// favorites and .vnc files keep the TightVNC syntax (rfb/HostPath.cpp):
// "host", "host:display" (display 0..99 is port 5900 + display), "host:port"
// and "host::port". Host names are case-insensitive (DNS), so "NDS-004:5900"
// and "nds-004" are the same computer.
namespace fsv {

namespace hostkey_detail {

template <class Ch>
Ch lowerOf(Ch c)
{
  return (c >= Ch('A') && c <= Ch('Z')) ? static_cast<Ch>(c - Ch('A') + Ch('a')) : c;
}

template <class Ch>
bool isHostChar(Ch c)
{
  return (c >= Ch('a') && c <= Ch('z')) || (c >= Ch('A') && c <= Ch('Z')) ||
         (c >= Ch('0') && c <= Ch('9')) || c == Ch('.') || c == Ch('-') || c == Ch('_');
}

} // namespace hostkey_detail

// The key of the computer a host string names: "name:port" with the name in
// lower case, as HostMetadata::canonicalAddress() writes it, so "nds-004",
// "nds-004::5900", "NDS-004:0" and "nds-004:5900" share the key
// "nds-004:5900". White space is dropped (ConnectionData::setHost() does the
// same). Anything the TightVNC parser would not take as a plain "host[:port]"
// (an SSH path with '/', a bracketed or "::" IPv6 literal, an odd port,
// characters not allowed in a host name) is returned in lower case and
// otherwise unchanged, so it only matches itself. A bare IPv6 address such as
// "fe80::1" is read like the parser does ("fe80", port 1). Empty for a blank
// string.
template <class Ch>
std::basic_string<Ch> hostKey(const std::basic_string<Ch> &text)
{
  using hostkey_detail::lowerOf;
  std::basic_string<Ch> host;
  for (size_t i = 0; i < text.size(); i++) {
    Ch c = text[i];
    if (c != Ch(' ') && c != Ch('\t') && c != Ch('\r') && c != Ch('\n')) {
      host += lowerOf(c);
    }
  }
  if (host.empty() || host.find(Ch('/')) != std::basic_string<Ch>::npos) {
    return host;
  }
  size_t colon = host.find(Ch(':'));
  std::basic_string<Ch> name = colon == std::basic_string<Ch>::npos ? host : host.substr(0, colon);
  unsigned long port = 5900;
  if (colon != std::basic_string<Ch>::npos) {
    size_t start = colon + 1;
    bool twoColons = start < host.size() && host[start] == Ch(':');
    if (twoColons) {
      start++;
    }
    size_t digits = host.size() - start;
    if (digits < 1 || digits > 5) {
      return host;
    }
    port = 0;
    for (size_t i = start; i < host.size(); i++) {
      if (host[i] < Ch('0') || host[i] > Ch('9')) {
        return host;
      }
      port = port * 10 + static_cast<unsigned long>(host[i] - Ch('0'));
    }
    if (!twoColons && port <= 99) {
      port += 5900;
    }
    if (port < 1 || port > 65535) {
      return host;
    }
  }
  if (name.empty()) {
    if (colon != std::basic_string<Ch>::npos && host.size() > colon + 1 && host[colon + 1] == Ch(':')) {
      // "::1": an IPv6 literal, not a port of localhost.
      return host;
    }
    // ":1": the parser takes localhost.
    for (const char *p = "localhost"; *p != '\0'; p++) {
      name += static_cast<Ch>(*p);
    }
  }
  for (size_t i = 0; i < name.size(); i++) {
    if (!hostkey_detail::isHostChar(name[i])) {
      return host;
    }
  }
  std::string number = std::to_string(port);
  name += Ch(':');
  for (size_t i = 0; i < number.size(); i++) {
    name += static_cast<Ch>(number[i]);
  }
  return name;
}

// True when both strings name the same computer; a blank one never matches.
template <class Ch>
bool isSameComputer(const std::basic_string<Ch> &a, const std::basic_string<Ch> &b)
{
  std::basic_string<Ch> keyA = hostKey(a);
  return !keyA.empty() && keyA == hostKey(b);
}

// The list without the entries that name a computer already listed before
// them: the first spelling and position win (the lists are most recent
// first). Blank entries are dropped.
template <class Ch>
std::vector<std::basic_string<Ch>> collapseSameComputer(const std::vector<std::basic_string<Ch>> &hosts)
{
  std::vector<std::basic_string<Ch>> result;
  std::vector<std::basic_string<Ch>> keys;
  for (size_t i = 0; i < hosts.size(); i++) {
    std::basic_string<Ch> key = hostKey(hosts[i]);
    bool listed = key.empty();
    for (size_t j = 0; j < keys.size() && !listed; j++) {
      listed = keys[j] == key;
    }
    if (!listed) {
      keys.push_back(key);
      result.push_back(hosts[i]);
    }
  }
  return result;
}

} // namespace fsv

#endif
