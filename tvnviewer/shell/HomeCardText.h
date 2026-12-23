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

#ifndef _HOME_CARD_TEXT_H_
#define _HOME_CARD_TEXT_H_

#include <string>

// Texts of the host cards of the Home page, without any window type so that
// they can be tested (the viewer UI is in English).
namespace fsv::shell {

// Time since the last connection as the chip of a recent card shows it:
// "Just now", "N min ago", "1 hour ago", "N hours ago", "Yesterday",
// "N days ago", "1 week ago", "N weeks ago", "1 month ago", "N months ago",
// "1 year ago", "N years ago". now and then are Unix times in seconds; a
// time in the future (the clock went back) reads "Just now".
inline std::wstring relativeTimeText(unsigned long long now, unsigned long long then)
{
  if (then >= now) {
    return L"Just now";
  }
  unsigned long long seconds = now - then;
  const unsigned long long minute = 60;
  const unsigned long long hour = 60 * minute;
  const unsigned long long day = 24 * hour;
  if (seconds < minute) {
    return L"Just now";
  }
  if (seconds < hour) {
    return std::to_wstring(seconds / minute) + L" min ago";
  }
  auto plural = [](unsigned long long count, const wchar_t *one, const wchar_t *many) {
    return count == 1 ? std::wstring(L"1 ") + one + L" ago"
                      : std::to_wstring(count) + L" " + many + L" ago";
  };
  if (seconds < day) {
    return plural(seconds / hour, L"hour", L"hours");
  }
  if (seconds < 2 * day) {
    return L"Yesterday";
  }
  if (seconds < 7 * day) {
    return plural(seconds / day, L"day", L"days");
  }
  if (seconds < 30 * day) {
    return plural(seconds / (7 * day), L"week", L"weeks");
  }
  if (seconds < 365 * day) {
    return plural(seconds / (30 * day), L"month", L"months");
  }
  return plural(seconds / (365 * day), L"year", L"years");
}

} // namespace fsv::shell

#endif
