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
// Added for FarSightVNC on 2026-12-30: the pages of the Favorites and Recent
// views (only one page of cards or rows is laid out, painted and probed).
//

#ifndef _LIST_PAGING_H_
#define _LIST_PAGING_H_

#include <cstddef>
#include <vector>

// The pages of a long list, without any window so that they can be tested.
// The search, the filter and the sort apply to the whole list first; the
// pages cut what is left. Pages count from 0.
namespace fsv::shell {

// Cards of the Favorites view per page (a multiple of 2, 3, 4 and 6, the
// usual numbers of columns) and rows of the Recent view per page.
const size_t kFavoritesPerPage = 24;
const size_t kRecentPerPage = 25;

// A page button that is no page: the gap between two runs of numbers.
const size_t kPageGap = static_cast<size_t>(-1);

// Number of pages of total items, at least 1 (an empty list has one page).
inline size_t pageCount(size_t total, size_t perPage)
{
  if (perPage == 0 || total == 0) {
    return 1;
  }
  return (total + perPage - 1) / perPage;
}

// page, or the last page when the list became shorter.
inline size_t clampPage(size_t page, size_t total, size_t perPage)
{
  size_t pages = pageCount(total, perPage);
  return page < pages ? page : pages - 1;
}

// The page that holds the item at index.
inline size_t pageOf(size_t index, size_t perPage)
{
  return perPage == 0 ? 0 : index / perPage;
}

// The items of page: the index of the first one and how many there are.
struct PageRange
{
  size_t first;
  size_t count;
};

inline PageRange pageRange(size_t page, size_t total, size_t perPage)
{
  if (perPage == 0) {
    PageRange all = { 0, total };
    return all;
  }
  page = clampPage(page, total, perPage);
  size_t first = page * perPage;
  size_t count = total > first ? total - first : 0;
  PageRange range = { first, count < perPage ? count : perPage };
  return range;
}

// The page numbers of the page bar, at most seven entries: every page when
// there are seven or fewer; else the first and the last page, the current
// one with its neighbours, and kPageGap where pages are left out
// ("0 1 2 3 4 _ 11", "0 _ 4 5 6 _ 11", "0 _ 7 8 9 10 11").
inline std::vector<size_t> pageButtons(size_t page, size_t pages)
{
  std::vector<size_t> buttons;
  if (pages <= 7) {
    for (size_t i = 0; i < pages; i++) {
      buttons.push_back(i);
    }
    return buttons;
  }
  if (page >= pages) {
    page = pages - 1;
  }
  if (page < 4) {
    for (size_t i = 0; i < 5; i++) {
      buttons.push_back(i);
    }
    buttons.push_back(kPageGap);
    buttons.push_back(pages - 1);
  } else if (page + 4 >= pages) {
    buttons.push_back(0);
    buttons.push_back(kPageGap);
    for (size_t i = pages - 5; i < pages; i++) {
      buttons.push_back(i);
    }
  } else {
    buttons.push_back(0);
    buttons.push_back(kPageGap);
    buttons.push_back(page - 1);
    buttons.push_back(page);
    buttons.push_back(page + 1);
    buttons.push_back(kPageGap);
    buttons.push_back(pages - 1);
  }
  return buttons;
}

} // namespace fsv::shell

#endif // _LIST_PAGING_H_
