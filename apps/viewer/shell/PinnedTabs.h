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
// Added for FarSightVNC on 2026-12-24: the pinned tabs kept for the next
// start of the viewer.
//

#ifndef _PINNED_TABS_H_
#define _PINNED_TABS_H_

#include <cstddef>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

namespace fsv::shell {

// A pinned tab as it is stored: the address it connects to and the title it
// showed.
struct PinnedTab
{
  std::wstring host;
  std::wstring title;
  bool home = false;
};

// At most this many are kept; longer hosts or titles are not.
const size_t kMaxPinnedTabs = 16;
const size_t kMaxPinnedHost = 255;
const size_t kMaxPinnedTitle = 128;

namespace pinned_tabs_detail {

inline bool sameHost(const std::wstring &a, const std::wstring &b)
{
  return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

// The text without control characters (a tab would split the entry) and
// without spaces at either end.
inline std::wstring clean(const std::wstring &text)
{
  std::wstring result;
  for (wchar_t c : text) {
    result += (c < 0x20 || c == 0x7F) ? L' ' : c;
  }
  size_t begin = result.find_first_not_of(L' ');
  if (begin == std::wstring::npos) {
    return std::wstring();
  }
  size_t end = result.find_last_not_of(L' ');
  return result.substr(begin, end - begin + 1);
}

} // namespace pinned_tabs_detail

// The list as it is kept: hosts cleaned, empty, too long and repeated hosts
// (the same address in any letter case) dropped, titles cleaned and cut,
// at most kMaxPinnedTabs, in their order.
inline std::vector<PinnedTab> normalizePinnedTabs(const std::vector<PinnedTab> &tabs)
{
  std::vector<PinnedTab> result;
  for (const PinnedTab &tab : tabs) {
    if (tab.home) {
      result.push_back(PinnedTab{ {}, {}, true });
      if (result.size() == kMaxPinnedTabs) {
        break;
      }
      continue;
    }
    PinnedTab entry;
    entry.host = pinned_tabs_detail::clean(tab.host);
    entry.title = pinned_tabs_detail::clean(tab.title);
    if (entry.host.empty() || entry.host.size() > kMaxPinnedHost ||
        entry.host.find(L' ') != std::wstring::npos) {
      continue;
    }
    if (entry.title.size() > kMaxPinnedTitle) {
      entry.title.resize(kMaxPinnedTitle);
    }
    bool seen = false;
    for (const PinnedTab &kept : result) {
      seen = seen || (!kept.home && pinned_tabs_detail::sameHost(kept.host, entry.host));
    }
    if (!seen) {
      result.push_back(entry);
    }
    if (result.size() == kMaxPinnedTabs) {
      break;
    }
  }
  return result;
}

// The REG_MULTI_SZ value: one string per tab, "host<TAB>title", each ended
// by a NUL, and a NUL after the last one. A pinned Home is a single tab
// character, which older viewers skip as a session with an empty host.
inline std::wstring formatPinnedTabs(const std::vector<PinnedTab> &tabs)
{
  std::wstring value;
  for (const PinnedTab &tab : normalizePinnedTabs(tabs)) {
    value += tab.host;
    value += L'\t';
    value += tab.title;
    value += L'\0';
  }
  value += L'\0';
  return value;
}

// The tabs of a REG_MULTI_SZ value of chars characters (with or without its
// final NULs); an entry without a tab is a host with no title.
inline std::vector<PinnedTab> parsePinnedTabs(const wchar_t *value, size_t chars)
{
  std::vector<PinnedTab> tabs;
  size_t start = 0;
  for (size_t i = 0; value != 0 && i <= chars; i++) {
    if (i == chars || value[i] == L'\0') {
      std::wstring entry(value + start, value + i);
      start = i + 1;
      if (entry.empty()) {
        continue;
      }
      if (entry == L"\t") {
        tabs.push_back(PinnedTab{ {}, {}, true });
        continue;
      }
      PinnedTab tab;
      size_t separator = entry.find(L'\t');
      tab.host = entry.substr(0, separator);
      if (separator != std::wstring::npos) {
        tab.title = entry.substr(separator + 1);
      }
      tabs.push_back(tab);
    }
  }
  return normalizePinnedTabs(tabs);
}

} // namespace fsv::shell

#endif // _PINNED_TABS_H_
