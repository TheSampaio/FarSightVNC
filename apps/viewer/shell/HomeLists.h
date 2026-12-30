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

#ifndef _HOME_LISTS_H_
#define _HOME_LISTS_H_

#include "UiText.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

// The host lists of the Home page (the Favorites cards and the Recent
// Connections table, on Home and on their own pages), without any window or
// registry type so that they can be tested: search, status filter, sorting,
// the rows Home shows, the "Last Connected" text and the geometry of the
// table. The texts come from UiText.h; dates and times come formatted in the
// user's locale.
namespace fsv::shell {

// Online status of a host as the lists show it: unknown until a probe
// answered (or while the setting is off), then online or offline.
enum class HostStatus
{
  Unknown,
  Online,
  Offline
};

// Choice of the filter button of a list.
enum class StatusFilter
{
  All,
  Online,
  Offline
};

// What the search, the filter and the sorting look at in one host.
struct HostListEntry
{
  std::wstring title;    // What the list shows first (label, machine name or host).
  std::wstring label;    // The nickname the user gave it, maybe empty.
  std::wstring machine;  // The computer's own name, maybe empty.
  std::wstring host;     // The host as saved ("nds-004", "10.0.0.5::5901").
  std::wstring address;  // "host:port" as the list shows it.
  bool hasLastConnected;
  unsigned long long lastConnected;  // Unix time in seconds.
  HostStatus status;
};

namespace homelists_detail {

inline wchar_t foldCase(wchar_t c)
{
  if (c >= L'A' && c <= L'Z') {
    return static_cast<wchar_t>(c - L'A' + L'a');
  }
  // Latin-1 capitals (labels may be in Portuguese): A grave .. Thorn, not
  // the multiplication sign.
  if (c >= 0xC0 && c <= 0xDE && c != 0xD7) {
    return static_cast<wchar_t>(c + 0x20);
  }
  return c;
}

inline bool containsNoCase(const std::wstring &text, const std::wstring &query)
{
  if (query.empty()) {
    return true;
  }
  if (query.size() > text.size()) {
    return false;
  }
  for (size_t i = 0; i + query.size() <= text.size(); i++) {
    size_t k = 0;
    while (k < query.size() && foldCase(text[i + k]) == foldCase(query[k])) {
      k++;
    }
    if (k == query.size()) {
      return true;
    }
  }
  return false;
}

// a before b, ignoring case; 0 when equal.
inline int compareNoCase(const std::wstring &a, const std::wstring &b)
{
  size_t n = (std::min)(a.size(), b.size());
  for (size_t i = 0; i < n; i++) {
    wchar_t x = foldCase(a[i]);
    wchar_t y = foldCase(b[i]);
    if (x != y) {
      return x < y ? -1 : 1;
    }
  }
  if (a.size() == b.size()) {
    return 0;
  }
  return a.size() < b.size() ? -1 : 1;
}

} // namespace homelists_detail

// The search text without the spaces around it.
inline std::wstring searchQuery(const std::wstring &text)
{
  size_t first = text.find_first_not_of(L" \t");
  if (first == std::wstring::npos) {
    return std::wstring();
  }
  size_t last = text.find_last_not_of(L" \t");
  return text.substr(first, last - first + 1);
}

// The host matches the search: the query (trimmed, any case) is part of its
// title, label, machine name, host or address. An empty query matches all.
inline bool matchesSearch(const HostListEntry &entry, const std::wstring &text)
{
  std::wstring query = searchQuery(text);
  using homelists_detail::containsNoCase;
  return containsNoCase(entry.title, query) || containsNoCase(entry.label, query) ||
         containsNoCase(entry.machine, query) || containsNoCase(entry.host, query) ||
         containsNoCase(entry.address, query);
}

// The host passes the filter. A host whose status is unknown is neither
// online nor offline: only "All" shows it.
inline bool matchesStatus(HostStatus status, StatusFilter filter)
{
  switch (filter) {
  case StatusFilter::Online:
    return status == HostStatus::Online;
  case StatusFilter::Offline:
    return status == HostStatus::Offline;
  default:
    return true;
  }
}

// Columns of the Recent table that sort.
enum class SortColumn
{
  Name,
  LastConnected
};

struct SortOrder
{
  SortColumn column;
  bool descending;
};

// The order a table starts with: the most recent connection first.
inline SortOrder defaultSort()
{
  SortOrder order = { SortColumn::LastConnected, true };
  return order;
}

// A click on a column header: the same column flips its direction; another
// column starts in its natural direction (names A to Z, newest first).
inline SortOrder clickSort(SortOrder current, SortColumn clicked)
{
  if (current.column == clicked) {
    current.descending = !current.descending;
    return current;
  }
  SortOrder order = { clicked, clicked == SortColumn::LastConnected };
  return order;
}

// rows (indices into entries) in the order given. Stable: equal keys keep
// their order. Hosts that never connected go last in both directions.
inline std::vector<size_t> sortRows(const std::vector<HostListEntry> &entries,
                                    std::vector<size_t> rows, SortOrder order)
{
  std::stable_sort(rows.begin(), rows.end(), [&](size_t a, size_t b) {
    const HostListEntry &x = entries[a];
    const HostListEntry &y = entries[b];
    if (order.column == SortColumn::Name) {
      int compared = homelists_detail::compareNoCase(x.title, y.title);
      return order.descending ? compared > 0 : compared < 0;
    }
    if (x.hasLastConnected != y.hasLastConnected) {
      return x.hasLastConnected;
    }
    if (!x.hasLastConnected || x.lastConnected == y.lastConnected) {
      return false;
    }
    return order.descending ? x.lastConnected > y.lastConnected
                            : x.lastConnected < y.lastConnected;
  });
  return rows;
}

// Indices of the entries that match the search and the filter, in their
// order.
inline std::vector<size_t> filterRows(const std::vector<HostListEntry> &entries,
                                      const std::wstring &search, StatusFilter filter)
{
  std::vector<size_t> rows;
  for (size_t i = 0; i < entries.size(); i++) {
    if (matchesSearch(entries[i], search) && matchesStatus(entries[i].status, filter)) {
      rows.push_back(i);
    }
  }
  return rows;
}

// Rows of the Recent table of Home.
const size_t kHomeRecentRows = 5;

// The Recent table of Home: the limit most recent hosts (entries are in the
// order of the history, newest first), in the order chosen.
inline std::vector<size_t> homeRecentRows(const std::vector<HostListEntry> &entries,
                                          SortOrder order, size_t limit = kHomeRecentRows)
{
  std::vector<size_t> rows;
  for (size_t i = 0; i < entries.size() && i < limit; i++) {
    rows.push_back(i);
  }
  return sortRows(entries, rows, order);
}

// The Recent table of Home while its address field (the search of Home) has
// text: every host of the history that matches it (by nickname, machine name, host or
// address), not only the five most recent, in the order chosen. Without
// text, the five most recent as above.
inline std::vector<size_t> homeRecentRows(const std::vector<HostListEntry> &entries,
                                          const std::wstring &search, SortOrder order)
{
  if (searchQuery(search).empty()) {
    return homeRecentRows(entries, order);
  }
  return sortRows(entries, filterRows(entries, search, StatusFilter::All), order);
}

// The sections the Home view shows.
struct HomeSections
{
  bool favorites;
  bool recent;
};

// Which sections the Home view shows: the ones the user shows; while the
// address field has search text, also a hidden one that has matches (the
// results of the search), and the Favorites section with its "no match"
// line when nothing matches in a hidden section and no section would show.
// Without search text, the layout the user chose.
inline HomeSections homeSections(bool showFavorites, bool showRecent, bool searching,
                                 size_t favoriteMatches, size_t recentMatches)
{
  HomeSections sections = { showFavorites, showRecent };
  if (!searching) {
    return sections;
  }
  sections.favorites = sections.favorites || favoriteMatches > 0;
  sections.recent = sections.recent || recentMatches > 0;
  if (!sections.favorites && !sections.recent) {
    sections.favorites = true;
  }
  return sections;
}

// The Recent page: every host that matches, in the order chosen.
inline std::vector<size_t> recentPageRows(const std::vector<HostListEntry> &entries,
                                          const std::wstring &search, StatusFilter filter,
                                          SortOrder order)
{
  return sortRows(entries, filterRows(entries, search, filter), order);
}

// ------------------------------------------------------ Last Connected text

// A calendar day in local time.
struct LocalDay
{
  int year;
  int month;  // 1..12
  int day;    // 1..31
};

inline bool sameDay(const LocalDay &a, const LocalDay &b)
{
  return a.year == b.year && a.month == b.month && a.day == b.day;
}

// "Last Connected" of a row: "Today, 23:37" for a connection of today,
// "Jan 21, 18:09" for another day of this year and "21/01/2025, 18:09" for
// an older one. time, monthDay and fullDate come formatted in the user's
// locale (the short time, the day and month, the short date).
inline std::wstring lastConnectedText(const LocalDay &today, const LocalDay &then,
                                      const std::wstring &time, const std::wstring &monthDay,
                                      const std::wstring &fullDate)
{
  if (sameDay(today, then)) {
    return fsv::i18n::tr(fsv::i18n::T::HomeToday) + time;
  }
  return (then.year == today.year ? monthDay : fullDate) + L", " + time;
}

// The day-and-month pattern of a locale (LOCALE_SMONTHDAY, for example
// "MMMM d" or "d' de 'MMMM") with the abbreviated month name, as the table
// is narrow: "MMMM" becomes "MMM". Quoted text is kept as it is.
inline std::wstring abbreviatedMonthDayPattern(const std::wstring &pattern)
{
  std::wstring result;
  bool quoted = false;
  for (size_t i = 0; i < pattern.size(); i++) {
    if (pattern[i] == L'\'') {
      quoted = !quoted;
    }
    if (!quoted && pattern.compare(i, 4, L"MMMM") == 0) {
      result += L"MMM";
      i += 3;
      continue;
    }
    result += pattern[i];
  }
  return result;
}

// "Jan 21": the day and month when the locale cannot format them.
inline std::wstring englishMonthDay(int month, int day)
{
  static const wchar_t *const kMonths[12] = { L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun",
                                              L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec" };
  if (month < 1 || month > 12) {
    return std::to_wstring(day);
  }
  return std::wstring(kMonths[month - 1]) + L" " + std::to_wstring(day);
}

// "09:05": the time when the locale cannot format it.
inline std::wstring twentyFourHourTime(int hour, int minute)
{
  wchar_t text[6] = { static_cast<wchar_t>(L'0' + hour / 10 % 10),
                      static_cast<wchar_t>(L'0' + hour % 10), L':',
                      static_cast<wchar_t>(L'0' + minute / 10 % 10),
                      static_cast<wchar_t>(L'0' + minute % 10), 0 };
  return text;
}

// ------------------------------------------------------------ Table geometry
//
// The Recent Connections table: a header row and one row per host, in DIPs
// from the top left corner of the table.

const float kTableHeaderHeight = 40.0f;
const float kTableRowHeight = 44.0f;
// Room at the right of a row for its menu button.
const float kTableMenuWidth = 52.0f;
// Space before the monitor icon of the Name column.
const float kTablePadding = 18.0f;

// A table narrower than this is compact: no Address column (the address
// goes under the name, on a second line) and the status as a dot only.
const float kTableCompactWidth = 640.0f;

// Left edges of the columns of a table width wide, from its left edge; the
// menu column is the last kTableMenuWidth DIPs. In a compact table the
// Address column is empty (address == lastConnected).
struct TableColumns
{
  float name;
  float address;
  float lastConnected;
  float status;
  float menu;
  bool compact;
};

inline TableColumns tableColumns(float width)
{
  TableColumns columns;
  columns.name = kTablePadding;
  columns.compact = width < kTableCompactWidth;
  if (columns.compact) {
    columns.address = width * 0.52f;
    columns.lastConnected = columns.address;
    columns.status = width * 0.82f;
  } else {
    columns.address = width * 0.30f;
    columns.lastConnected = width * 0.54f;
    columns.status = width * 0.77f;
  }
  columns.menu = (std::max)(columns.status, width - kTableMenuWidth);
  return columns;
}

// Height of a table of rows rows (just the header without rows).
inline float tableHeight(size_t rows)
{
  return kTableHeaderHeight + static_cast<float>(rows) * kTableRowHeight;
}

// Row under y (from the top of the table): -1 on the header or outside.
inline int tableRowAt(float y, size_t rows)
{
  if (y < kTableHeaderHeight) {
    return -1;
  }
  size_t row = static_cast<size_t>((y - kTableHeaderHeight) / kTableRowHeight);
  return row < rows ? static_cast<int>(row) : -1;
}

// Row reached from index with Up/Down (delta -1/+1), Page Up/Down (a page)
// or Home/End (a large delta): kept inside [0, count). Up from the first
// row gives -1, so the caller can move the focus to the header above.
inline int tableMove(int index, int count, int delta)
{
  if (count <= 0) {
    return -1;
  }
  index = (std::max)(0, (std::min)(index, count - 1));
  if (delta < 0 && index == 0) {
    return -1;
  }
  return (std::max)(0, (std::min)(index + delta, count - 1));
}

} // namespace fsv::shell

#endif
