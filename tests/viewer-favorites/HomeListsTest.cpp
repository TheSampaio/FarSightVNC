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

// Deterministic test of the host lists of the Home page
// (viewer/shell/HomeLists.h): search, status filter, sorting, the rows of
// the Home table, the "Last Connected" text and the table geometry, plus the
// Favorites card grid at the widths of the reference window
// (viewer/shell/HomeLayout.h). No window is created.
// Modified for FarSightVNC on 2026-12-30: what a new user's Home shows
// (ShellPreferences::showByDefault()).

#include "viewer/shell/HomeLayout.h"
#include "viewer/shell/HomeLists.h"
#include "viewer/shell/ShellPreferences.h"

using namespace fsv::shell;

namespace {

bool closeTo(float a, float b)
{
  float d = a - b;
  return d < 0.001f && d > -0.001f;
}

HostListEntry entry(const wchar_t *title, const wchar_t *label, const wchar_t *machine,
                    const wchar_t *host, unsigned long long last, HostStatus status)
{
  HostListEntry e;
  e.title = title;
  e.label = label;
  e.machine = machine;
  e.host = host;
  e.address = std::wstring(host) + L":5900";
  e.hasLastConnected = last != 0;
  e.lastConnected = last;
  e.status = status;
  return e;
}

// History order (newest first), like ConnectionHistory.
std::vector<HostListEntry> sample()
{
  std::vector<HostListEntry> list;
  list.push_back(entry(L"Kellvyn (DT1)", L"Kellvyn (DT1)", L"NDS-004", L"192.168.0.50", 900,
                       HostStatus::Online));
  list.push_back(entry(L"Build Server", L"", L"Build Server", L"192.168.0.62", 800,
                       HostStatus::Online));
  list.push_back(entry(L"office-pc", L"", L"", L"office-pc", 700, HostStatus::Offline));
  list.push_back(entry(L"Lab Machine", L"Lab Machine", L"", L"192.168.1.77", 0,
                       HostStatus::Unknown));
  list.push_back(entry(L"Test VM", L"", L"Test VM", L"192.168.56.101", 500, HostStatus::Offline));
  list.push_back(entry(L"alpha", L"", L"", L"alpha", 400, HostStatus::Online));
  list.push_back(entry(L"\x00C1rea Sul", L"\x00C1rea Sul", L"", L"10.0.0.9", 300,
                       HostStatus::Online));
  return list;
}

bool same(const std::vector<size_t> &rows, std::initializer_list<size_t> expected)
{
  return rows == std::vector<size_t>(expected);
}

void testSearch(void (*check)(bool, const char *))
{
  std::vector<HostListEntry> list = sample();
  check(matchesSearch(list[0], L""), "empty search matches");
  check(matchesSearch(list[0], L"   "), "blank search matches");
  check(matchesSearch(list[0], L"kellvyn"), "search by label, any case");
  check(matchesSearch(list[0], L"nds-0"), "search by machine name");
  check(matchesSearch(list[0], L"168.0.50"), "search by host");
  check(matchesSearch(list[0], L":5900"), "search by address");
  check(matchesSearch(list[0], L"  DT1 "), "search is trimmed");
  check(!matchesSearch(list[0], L"server"), "no match");
  check(!matchesSearch(list[2], L"office-pc-2"), "query longer than every field");
  check(matchesSearch(list[6], L"\x00E1rea"), "Latin-1 letters ignore case");
  check(searchQuery(L"  a b  ") == L"a b", "query trimmed, inner space kept");
  check(same(filterRows(list, L"192.168.0", StatusFilter::All), { 0, 1 }), "search filters rows");
}

void testStatusFilter(void (*check)(bool, const char *))
{
  std::vector<HostListEntry> list = sample();
  check(matchesStatus(HostStatus::Unknown, StatusFilter::All), "All shows unknown");
  check(!matchesStatus(HostStatus::Unknown, StatusFilter::Online), "Online hides unknown");
  check(!matchesStatus(HostStatus::Unknown, StatusFilter::Offline), "Offline hides unknown");
  check(matchesStatus(HostStatus::Online, StatusFilter::Online), "Online shows online");
  check(!matchesStatus(HostStatus::Offline, StatusFilter::Online), "Online hides offline");
  check(matchesStatus(HostStatus::Offline, StatusFilter::Offline), "Offline shows offline");
  check(same(filterRows(list, L"", StatusFilter::Online), { 0, 1, 5, 6 }), "online rows");
  check(same(filterRows(list, L"", StatusFilter::Offline), { 2, 4 }), "offline rows");
  check(same(filterRows(list, L"192", StatusFilter::Offline), { 4 }), "search and filter together");
  check(filterRows(list, L"zzz", StatusFilter::All).empty(), "no row matches");
}

void testSorting(void (*check)(bool, const char *))
{
  std::vector<HostListEntry> list = sample();
  SortOrder initial = defaultSort();
  check(initial.column == SortColumn::LastConnected && initial.descending,
        "tables start with the newest connection first");
  SortOrder flipped = clickSort(initial, SortColumn::LastConnected);
  check(flipped.column == SortColumn::LastConnected && !flipped.descending,
        "clicking the sort column flips it");
  SortOrder byName = clickSort(initial, SortColumn::Name);
  check(byName.column == SortColumn::Name && !byName.descending, "Name starts A to Z");
  SortOrder byNameDown = clickSort(byName, SortColumn::Name);
  check(byNameDown.column == SortColumn::Name && byNameDown.descending, "Name flips to Z to A");
  check(clickSort(byNameDown, SortColumn::LastConnected).descending,
        "Last Connected starts newest first");

  std::vector<size_t> all = { 0, 1, 2, 3, 4, 5, 6 };
  check(same(sortRows(list, all, initial), { 0, 1, 2, 4, 5, 6, 3 }),
        "newest first, never connected last");
  check(same(sortRows(list, all, flipped), { 6, 5, 4, 2, 1, 0, 3 }),
        "oldest first, never connected still last");
  check(same(sortRows(list, all, byName), { 5, 1, 0, 3, 2, 4, 6 }), "names A to Z, any case");
  check(same(sortRows(list, all, byNameDown), { 6, 4, 2, 3, 0, 1, 5 }), "names Z to A");

  std::vector<HostListEntry> ties;
  ties.push_back(entry(L"b", L"", L"", L"b", 5, HostStatus::Unknown));
  ties.push_back(entry(L"B", L"", L"", L"B", 5, HostStatus::Unknown));
  ties.push_back(entry(L"a", L"", L"", L"a", 0, HostStatus::Unknown));
  ties.push_back(entry(L"c", L"", L"", L"c", 0, HostStatus::Unknown));
  check(same(sortRows(ties, { 0, 1, 2, 3 }, byName), { 2, 0, 1, 3 }), "equal names keep their order");
  check(same(sortRows(ties, { 0, 1, 2, 3 }, initial), { 0, 1, 2, 3 }), "equal times keep their order");
  check(sortRows(ties, {}, initial).empty(), "no rows to sort");
}

void testHomeRows(void (*check)(bool, const char *))
{
  std::vector<HostListEntry> list = sample();
  check(kHomeRecentRows == 5, "Home shows five recent connections");
  check(same(homeRecentRows(list, defaultSort()), { 0, 1, 2, 4, 3 }),
        "Home takes the five newest of the history, newest first");
  check(same(homeRecentRows(list, clickSort(defaultSort(), SortColumn::Name)), { 1, 0, 3, 2, 4 }),
        "Home sorts its five rows by name");
  check(same(homeRecentRows(list, defaultSort(), 2), { 0, 1 }), "a smaller limit");
  std::vector<HostListEntry> few(list.begin(), list.begin() + 3);
  check(same(homeRecentRows(few, defaultSort()), { 0, 1, 2 }), "fewer hosts than the limit");
  check(homeRecentRows(std::vector<HostListEntry>(), defaultSort()).empty(), "empty history");
  // The search box of Home searches the Recent table too, by nickname,
  // including the hosts past the five most recent.
  check(same(homeRecentRows(list, L"", defaultSort()), { 0, 1, 2, 4, 3 }),
        "no search: the five newest");
  check(same(homeRecentRows(list, L"  ", defaultSort()), { 0, 1, 2, 4, 3 }),
        "a blank search is no search");
  check(same(homeRecentRows(list, L"sul", defaultSort()), { 6 }),
        "the nickname of an older host is found from Home");
  check(same(homeRecentRows(list, L"KELLVYN", defaultSort()), { 0 }), "nickname in any case");
  check(same(homeRecentRows(list, L"nds-004", defaultSort()), { 0 }),
        "the machine name behind a nickname");
  check(same(homeRecentRows(list, L"192.168.0", defaultSort()), { 0, 1 }), "an address");
  check(homeRecentRows(list, L"nothing", defaultSort()).empty(), "no match, no rows");
  check(same(recentPageRows(list, L"", StatusFilter::All, defaultSort()), { 0, 1, 2, 4, 5, 6, 3 }),
        "Recent page lists every host");
  check(same(recentPageRows(list, L"a", StatusFilter::Online, clickSort(defaultSort(), SortColumn::Name)),
             { 5, 6 }),
        "Recent page searches, filters and sorts");
}

void testLastConnectedText(void (*check)(bool, const char *))
{
  LocalDay today = { 2026, 12, 23 };
  LocalDay sameDay = { 2026, 12, 23 };
  LocalDay earlier = { 2026, 1, 21 };
  LocalDay lastYear = { 2025, 12, 23 };
  LocalDay nextYear = { 2027, 1, 2 };
  check(lastConnectedText(today, sameDay, L"23:37", L"Dec 23", L"23/12/2026") == L"Today, 23:37",
        "a connection of today");
  check(lastConnectedText(today, earlier, L"18:09", L"Jan 21", L"21/01/2026") == L"Jan 21, 18:09",
        "another day of this year");
  check(lastConnectedText(today, lastYear, L"9:05 AM", L"Dec 23", L"12/23/2025") ==
          L"12/23/2025, 9:05 AM",
        "same day of another year shows the year");
  check(lastConnectedText(today, nextYear, L"10:00", L"Jan 2", L"02/01/2027") == L"02/01/2027, 10:00",
        "a date in the future shows the year");
  check(abbreviatedMonthDayPattern(L"MMMM d") == L"MMM d", "en-US day and month pattern");
  check(abbreviatedMonthDayPattern(L"d' de 'MMMM") == L"d' de 'MMM", "pt-BR pattern keeps quotes");
  check(abbreviatedMonthDayPattern(L"d 'MMMM' MMMM") == L"d 'MMMM' MMM", "quoted MMMM is text");
  check(abbreviatedMonthDayPattern(L"MMM d") == L"MMM d", "already abbreviated");
  check(englishMonthDay(1, 21) == L"Jan 21", "fallback January");
  check(englishMonthDay(12, 3) == L"Dec 3", "fallback December");
  check(englishMonthDay(13, 3) == L"3", "fallback bad month");
  check(twentyFourHourTime(23, 37) == L"23:37", "fallback time");
  check(twentyFourHourTime(9, 5) == L"09:05", "fallback time with zeros");
}

void testTableGeometry(void (*check)(bool, const char *))
{
  TableColumns columns = tableColumns(800.0f);
  check(!columns.compact, "a wide table has every column");
  check(closeTo(columns.name, kTablePadding), "Name column after the padding");
  check(columns.name < columns.address && columns.address < columns.lastConnected &&
          columns.lastConnected < columns.status && columns.status < columns.menu,
        "columns from left to right");
  check(closeTo(columns.menu, 800.0f - kTableMenuWidth), "menu column at the right edge");
  check(closeTo(columns.address, 240.0f) && closeTo(columns.lastConnected, 432.0f) &&
          closeTo(columns.status, 616.0f),
        "columns of a wide table");
  // The table of an 800 DIP window (489 DIPs) is compact.
  TableColumns compact = tableColumns(489.0f);
  check(compact.compact, "a narrow table is compact");
  check(closeTo(compact.address, compact.lastConnected), "a compact table has no Address column");
  check(compact.lastConnected - compact.name >= 230.0f, "the name keeps room in a compact table");
  check(compact.status - compact.lastConnected >= 140.0f, "a full date fits in a compact table");
  check(compact.menu > compact.status, "compact table keeps the menu after the status");
  TableColumns narrow = tableColumns(100.0f);
  check(narrow.menu >= narrow.status, "narrow table keeps the menu after the status");

  check(closeTo(tableHeight(0), kTableHeaderHeight), "empty table is its header");
  check(closeTo(tableHeight(5), kTableHeaderHeight + 5.0f * kTableRowHeight), "five rows");
  check(tableRowAt(0.0f, 5) == -1 && tableRowAt(kTableHeaderHeight - 0.5f, 5) == -1,
        "header is not a row");
  check(tableRowAt(kTableHeaderHeight, 5) == 0, "first row starts under the header");
  check(tableRowAt(kTableHeaderHeight + kTableRowHeight * 4.5f, 5) == 4, "last row");
  check(tableRowAt(kTableHeaderHeight + kTableRowHeight * 5.0f, 5) == -1, "below the last row");
  check(tableRowAt(kTableHeaderHeight + 1.0f, 0) == -1, "no rows");

  check(tableMove(0, 5, 1) == 1, "Down");
  check(tableMove(4, 5, 1) == 4, "Down stays on the last row");
  check(tableMove(2, 5, -1) == 1, "Up");
  check(tableMove(0, 5, -1) == -1, "Up from the first row leaves the table");
  check(tableMove(1, 5, -10) == 0, "Home or Page Up stops at the first row");
  check(tableMove(1, 5, 100) == 4, "End or Page Down stops at the last row");
  check(tableMove(9, 5, 0) == 4, "index past the end is clamped");
  check(tableMove(0, 0, 1) == -1, "empty table");
}

void testFavoriteGrid(void (*check)(bool, const char *))
{
  // The content column of an 800 DIP window is 489 DIPs wide (255 DIP panel,
  // 28 DIP margins): two cards per row.
  int columns = gridColumns(489.0f, kFavoriteCardMinWidth, kFavoriteCardGap);
  check(columns == 2, "two favorite cards per row in an 800 DIP window");
  float width = gridCardWidth(489.0f, columns, kFavoriteCardGap);
  check(closeTo(width, (489.0f - kFavoriteCardGap) / 2.0f), "cards fill the row");
  check(width >= 1.3f * 168.0f, "cards are about 1.3 times the v1.9.0 minimum");
  check(gridColumns(450.0f, kFavoriteCardMinWidth, kFavoriteCardGap) == 1,
        "a narrower column reflows to one card");
  check(gridColumns(1339.0f, kFavoriteCardMinWidth, kFavoriteCardGap) == 5,
        "a 1650 DIP window shows five cards per row");
  check(gridColumns(120.0f, kFavoriteCardMinWidth, kFavoriteCardGap) == 1,
        "a very narrow column keeps one card");
  check(closeTo(gridContentHeight(3, 3, kFavoriteCardHeight, kFavoriteCardGap), kFavoriteCardHeight),
        "three favorites are one row");
  check(closeTo(gridContentHeight(4, 3, kFavoriteCardHeight, kFavoriteCardGap),
                2.0f * kFavoriteCardHeight + kFavoriteCardGap),
        "a fourth favorite starts a second row");
}

void testHomeDefaults(void (*check)(bool, const char *))
{
  using ShellPreferences::HomePart;
  using ShellPreferences::showByDefault;
  check(!showByDefault(HomePart::Favorites) && !showByDefault(HomePart::Recent),
        "a new user's Home hides the Favorites and Recent sections");
  check(!showByDefault(HomePart::StatusBar), "a new user's Home hides the status bar");
  check(!ShellPreferences::kShowConnectionOptionsByDefault, "a new user's Home hides the Connection options row");
  check(showByDefault(HomePart::SideFavorites) && showByDefault(HomePart::SideRecent) &&
          showByDefault(HomePart::SideListening),
        "the side panel entries stay by default");
  check(ShellPreferences::kShowThemeButtonByDefault, "the theme button stays by default");
}

void testHomeSections(void (*check)(bool, const char *))
{
  HomeSections layout = homeSections(true, false, false, 3, 9);
  check(layout.favorites && !layout.recent, "without search text Home shows the sections the user chose");
  HomeSections none = homeSections(false, false, false, 3, 9);
  check(!none.favorites && !none.recent, "without search text and sections, only the address field");
  HomeSections both = homeSections(false, false, true, 2, 4);
  check(both.favorites && both.recent, "search text shows the results of both lists even when they are hidden");
  HomeSections recentOnly = homeSections(false, false, true, 0, 4);
  check(!recentOnly.favorites && recentOnly.recent, "a hidden section without matches stays hidden");
  HomeSections nothing = homeSections(false, false, true, 0, 0);
  check(nothing.favorites && !nothing.recent, "no match at all: the Favorites section says so");
  HomeSections kept = homeSections(true, true, true, 0, 0);
  check(kept.favorites && kept.recent, "sections the user shows stay while searching");
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testHomeLists(void (*check)(bool, const char *))
{
  testSearch(check);
  testStatusFilter(check);
  testSorting(check);
  testHomeRows(check);
  testLastConnectedText(check);
  testTableGeometry(check);
  testFavoriteGrid(check);
  testHomeDefaults(check);
  testHomeSections(check);
}
