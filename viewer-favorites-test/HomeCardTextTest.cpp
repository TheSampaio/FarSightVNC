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

// Deterministic test of the texts of the Home host cards
// (tvnviewer/shell/HomeCardText.h).

#include "tvnviewer/shell/HomeCardText.h"

using fsv::shell::relativeTimeText;

// Called by main() of FavoritesTest.cpp with its check().
void testHomeCardText(void (*check)(bool, const char *))
{
  const unsigned long long now = 1800000000ULL;
  const unsigned long long minute = 60;
  const unsigned long long hour = 3600;
  const unsigned long long day = 86400;
  check(relativeTimeText(now, now) == L"Just now", "same second");
  check(relativeTimeText(now, now - 59) == L"Just now", "under a minute");
  check(relativeTimeText(now, now + 300) == L"Just now", "future time reads just now");
  check(relativeTimeText(now, now - minute) == L"1 min ago", "one minute");
  check(relativeTimeText(now, now - 2 * minute - 30) == L"2 min ago", "two minutes, rounded down");
  check(relativeTimeText(now, now - 59 * minute) == L"59 min ago", "59 minutes");
  check(relativeTimeText(now, now - hour) == L"1 hour ago", "one hour");
  check(relativeTimeText(now, now - 5 * hour - 59 * minute) == L"5 hours ago", "five hours");
  check(relativeTimeText(now, now - 23 * hour) == L"23 hours ago", "23 hours");
  check(relativeTimeText(now, now - day) == L"Yesterday", "one day");
  check(relativeTimeText(now, now - 2 * day) == L"2 days ago", "two days");
  check(relativeTimeText(now, now - 6 * day) == L"6 days ago", "six days");
  check(relativeTimeText(now, now - 7 * day) == L"1 week ago", "one week");
  check(relativeTimeText(now, now - 29 * day) == L"4 weeks ago", "four weeks");
  check(relativeTimeText(now, now - 30 * day) == L"1 month ago", "one month");
  check(relativeTimeText(now, now - 200 * day) == L"6 months ago", "six months");
  check(relativeTimeText(now, now - 365 * day) == L"1 year ago", "one year");
  check(relativeTimeText(now, now - 3 * 365 * day) == L"3 years ago", "three years");
  check(relativeTimeText(now, 0) == L"57 years ago", "epoch");
}
