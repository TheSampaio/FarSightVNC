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

#ifndef _HOST_DISPLAY_H_
#define _HOST_DISPLAY_H_

#include <string>

// How a computer is named on the Home cards, in the tab and window titles and
// in the connecting, password and reconnect panels, without any window or
// registry type so that it can be tested. A computer has up to three names:
// the label the user gave it, the machine name (the desktop name that the
// server sends in ServerInit, which TightVNC fills with the computer name, or
// else the name that the reverse DNS lookup of an IP address gave) and the
// host the user typed.
namespace fsv::shell {

namespace hostdisplay_detail {

inline wchar_t lowerOf(wchar_t c)
{
  return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c - L'A' + L'a') : c;
}

inline std::wstring trimmed(const std::wstring &text)
{
  size_t first = text.find_first_not_of(L" \t\r\n");
  if (first == std::wstring::npos) {
    return std::wstring();
  }
  size_t last = text.find_last_not_of(L" \t\r\n");
  return text.substr(first, last - first + 1);
}

} // namespace hostdisplay_detail

// The same text, ignoring the case of ASCII letters (host names are ASCII).
inline bool sameName(const std::wstring &a, const std::wstring &b)
{
  if (a.size() != b.size()) {
    return false;
  }
  for (size_t i = 0; i < a.size(); i++) {
    if (hostdisplay_detail::lowerOf(a[i]) != hostdisplay_detail::lowerOf(b[i])) {
      return false;
    }
  }
  return true;
}

// The host is an IP address: four decimal numbers of 0..255 separated by
// dots, or an IPv6 literal (it has a colon).
inline bool isIpLiteral(const std::wstring &host)
{
  if (host.find(L':') != std::wstring::npos) {
    return true;
  }
  int parts = 0;
  size_t i = 0;
  while (i <= host.size()) {
    size_t end = host.find(L'.', i);
    if (end == std::wstring::npos) {
      end = host.size();
    }
    if (end == i || end - i > 3) {
      return false;
    }
    int value = 0;
    for (size_t k = i; k < end; k++) {
      if (host[k] < L'0' || host[k] > L'9') {
        return false;
      }
      value = value * 10 + (host[k] - L'0');
    }
    if (value > 255) {
      return false;
    }
    parts++;
    if (end == host.size()) {
      break;
    }
    i = end + 1;
  }
  return parts == 4;
}

// The machine name to keep: the one from ServerInit wins over the one from
// DNS; either may be empty.
inline std::wstring chooseMachineName(const std::wstring &serverName, const std::wstring &dnsName)
{
  std::wstring server = hostdisplay_detail::trimmed(serverName);
  return server.empty() ? hostdisplay_detail::trimmed(dnsName) : server;
}

// Short name of a name that the reverse DNS gave: the part before the first
// dot, case as returned. An address ("10.0.0.1") has no short name.
inline std::wstring shortDnsName(const std::wstring &name)
{
  std::wstring text = hostdisplay_detail::trimmed(name);
  size_t dot = text.find(L'.');
  std::wstring first = dot == std::wstring::npos ? text : text.substr(0, dot);
  return isIpLiteral(text) ? std::wstring() : first;
}

// Whether the reverse DNS lookup of a host should run: only for an IP
// literal that has no name from ServerInit, and when none ran in the last
// day (checkedAt is a Unix time in seconds, 0 = never). A lookup that found
// nothing counts as a lookup that ran.
inline bool dnsLookupDue(const std::wstring &host, bool hasServerName, unsigned long long checkedAt,
                         unsigned long long now)
{
  const unsigned long long day = 24ull * 60 * 60;
  if (hasServerName || !isIpLiteral(host)) {
    return false;
  }
  return checkedAt == 0 || now < checkedAt || now - checkedAt >= day;
}

// The machine name is worth showing next to the host: it is known and the
// host is not already that name.
inline bool showsMachine(const std::wstring &machine, const std::wstring &host)
{
  return !machine.empty() && !sameName(machine, host);
}

// Title of a card: the label, else the machine name, else the host.
inline std::wstring cardTitle(const std::wstring &label, const std::wstring &machine,
                              const std::wstring &host)
{
  if (!label.empty()) {
    return label;
  }
  return showsMachine(machine, host) ? machine : host;
}

// Second line of a card: "host:port", with the machine name before it when
// the host is an IP address and the title is the label.
inline std::wstring cardAddress(const std::wstring &label, const std::wstring &machine,
                                const std::wstring &host, int port)
{
  std::wstring address = host + L":" + std::to_wstring(port);
  if (!label.empty() && isIpLiteral(host) && showsMachine(machine, host)) {
    return machine + L" \x00B7 " + address;
  }
  return address;
}

// Title of a session tab and of the window: the label; else the machine name
// ("NDS-004 (192.168.0.10)" when the host is an IP address); else fallback
// (what the session showed before: the desktop name or "host:port").
inline std::wstring sessionTitle(const std::wstring &label, const std::wstring &machine,
                                 const std::wstring &host, const std::wstring &fallback)
{
  if (!label.empty()) {
    return label;
  }
  if (!showsMachine(machine, host)) {
    return fallback;
  }
  return isIpLiteral(host) ? machine + L" (" + host + L")" : machine;
}

// The computer as the connecting, password and reconnect panels name it:
// "NDS-004 \x00B7 192.168.0.10:5900" when the machine name is known, else
// "host:port".
inline std::wstring panelAddress(const std::wstring &machine, const std::wstring &host, int port)
{
  std::wstring address = host + L":" + std::to_wstring(port);
  return showsMachine(machine, host) ? machine + L" \x00B7 " + address : address;
}

} // namespace fsv::shell

#endif // _HOST_DISPLAY_H_
