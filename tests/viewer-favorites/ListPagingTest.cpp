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
//

// Deterministic test of the pages of the Favorites and Recent views
// (viewer/shell/ListPaging.h), with the search applied to the whole list
// before the pages (viewer/shell/HomeLists.h). No window is created.

#include "viewer/shell/FavoriteOrder.h"
#include "viewer/shell/HomeLists.h"
#include "viewer/shell/ListPaging.h"

#include <string>
#include <vector>

using namespace fsv::shell;

namespace {

std::string buttons(const std::vector<size_t> &list)
{
  std::string text;
  for (size_t page : list) {
    if (!text.empty()) {
      text += ' ';
    }
    text += page == kPageGap ? std::string("_") : std::to_string(page);
  }
  return text;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testListPaging(void (*check)(bool, const char *))
{
  check(pageCount(0, 24) == 1 && pageCount(1, 24) == 1 && pageCount(24, 24) == 1, "one page up to 24 cards");
  check(pageCount(25, 24) == 2 && pageCount(48, 24) == 2 && pageCount(49, 24) == 3, "a new page every 24 cards");
  check(pageCount(130, kRecentPerPage) == 6, "130 recent computers make six pages of 25");
  check(clampPage(9, 130, 25) == 5 && clampPage(2, 30, 25) == 1 && clampPage(3, 0, 25) == 0,
        "a page past the end becomes the last page");

  PageRange first = pageRange(0, 130, 25);
  check(first.first == 0 && first.count == 25, "the first page holds rows 0-24");
  PageRange last = pageRange(5, 130, 25);
  check(last.first == 125 && last.count == 5, "the last page holds what is left");
  PageRange beyond = pageRange(8, 130, 25);
  check(beyond.first == 125 && beyond.count == 5, "a page past the end shows the last page");
  PageRange empty = pageRange(0, 0, 24);
  check(empty.first == 0 && empty.count == 0, "an empty list has an empty page");
  check(pageOf(0, 24) == 0 && pageOf(23, 24) == 0 && pageOf(24, 24) == 1 && pageOf(71, 24) == 2,
        "the page of an item");

  check(buttons(pageButtons(0, 1)) == "0", "one page, one button");
  check(buttons(pageButtons(2, 7)) == "0 1 2 3 4 5 6", "up to seven pages, every number");
  check(buttons(pageButtons(1, 12)) == "0 1 2 3 4 _ 11", "near the start: the first five and the last");
  check(buttons(pageButtons(5, 12)) == "0 _ 4 5 6 _ 11", "in the middle: the neighbours of the page");
  check(buttons(pageButtons(10, 12)) == "0 _ 7 8 9 10 11", "near the end: the first and the last five");
  check(buttons(pageButtons(40, 12)) == "0 _ 7 8 9 10 11", "a page past the end counts as the last");

  // The search applies to the whole list, then the pages cut the result:
  // 60 computers, the ones whose name has "lab" are every third one (20).
  std::vector<HostListEntry> entries;
  for (int i = 0; i < 60; i++) {
    HostListEntry entry;
    entry.title = (i % 3 == 0 ? L"Lab " : L"Office ") + std::to_wstring(i);
    entry.host = L"10.0.0." + std::to_wstring(i);
    entry.address = entry.host;
    entry.hasLastConnected = false;
    entry.lastConnected = 0;
    entry.status = HostStatus::Unknown;
    entries.push_back(entry);
  }
  std::vector<size_t> all = filterRows(entries, L"", StatusFilter::All);
  check(pageCount(all.size(), kFavoritesPerPage) == 3, "60 favorites make three pages");
  std::vector<size_t> labs = filterRows(entries, L"lab", StatusFilter::All);
  check(labs.size() == 20 && pageCount(labs.size(), kFavoritesPerPage) == 1,
        "a search over every page finds all 20 matches, one page of results");
  PageRange onFirst = pageRange(0, labs.size(), kFavoritesPerPage);
  check(onFirst.count == 20 && labs[19] == 57, "the matches on the last pages of the list are on the result page");
  check(clampPage(2, labs.size(), kFavoritesPerPage) == 0, "a search from page 3 shows its first page");

  // Reordering across pages (HomePage::moveCardBy()): the move is computed in
  // the whole list, so the first card of page 2 moved left lands on page 1,
  // and the last card of page 1 moved right lands on page 2.
  std::vector<std::wstring> keys;
  for (int i = 0; i < 60; i++) {
    keys.push_back(L"k" + std::to_wstring(i));
  }
  size_t columns = 3;
  size_t slot = keyboardMoveSlot(24, keys.size(), columns, -1, 0);
  std::vector<std::wstring> moved = moveFavorite(keys, keys, 24, slot);
  size_t at = std::find(moved.begin(), moved.end(), L"k24") - moved.begin();
  check(at == 23 && pageOf(at, kFavoritesPerPage) == 0, "Alt+Left on the first card of page 2 moves it to page 1");
  slot = keyboardMoveSlot(23, keys.size(), columns, 1, 0);
  moved = moveFavorite(keys, keys, 23, slot);
  at = std::find(moved.begin(), moved.end(), L"k23") - moved.begin();
  check(at == 24 && pageOf(at, kFavoritesPerPage) == 1, "Alt+Right on the last card of page 1 moves it to page 2");
  // A drop on page 2 (slot 0 of the page, before its first card) in the
  // whole list.
  moved = moveFavorite(keys, keys, 30, 24 + 0);
  check(moved[24] == L"k30" && moved[25] == L"k24", "a card dropped first on page 2 goes before its first card");
}
