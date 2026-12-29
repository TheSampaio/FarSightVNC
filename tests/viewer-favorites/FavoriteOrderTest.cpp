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

// Deterministic test of the custom order of the favorites
// (viewer/shell/FavoriteOrder.h): applying a stored order, moving a card by
// drag and drop or by the keyboard, the drop slot under the pointer and the
// stored REG_MULTI_SZ list.

#include "viewer/shell/FavoriteOrder.h"

#include <string>
#include <vector>

namespace {

typedef std::vector<std::wstring> Keys;

Keys keys(const wchar_t *a, const wchar_t *b = 0, const wchar_t *c = 0, const wchar_t *d = 0,
          const wchar_t *e = 0)
{
  Keys list;
  const wchar_t *all[5] = { a, b, c, d, e };
  for (int i = 0; i < 5; i++) {
    if (all[i] != 0) {
      list.push_back(all[i]);
    }
  }
  return list;
}

std::wstring joined(const Keys &list)
{
  std::wstring text;
  for (size_t i = 0; i < list.size(); i++) {
    text += (i == 0 ? L"" : L" ") + list[i];
  }
  return text;
}

std::wstring ordered(const Keys &stored, const Keys &order)
{
  std::vector<size_t> indices = fsv::shell::applyFavoriteOrder(stored, order);
  Keys result;
  for (size_t i = 0; i < indices.size(); i++) {
    result.push_back(stored[indices[i]]);
  }
  return joined(result);
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testFavoriteOrder(void (*check)(bool, const char *))
{
  using namespace fsv::shell;
  Keys stored = keys(L"a", L"b", L"c", L"d");
  check(ordered(stored, Keys()) == L"a b c d", "no stored order: the order the favorites were added");
  check(ordered(stored, keys(L"c", L"a", L"d", L"b")) == L"c a d b", "the stored order is applied");
  check(ordered(keys(L"a", L"b", L"c", L"d", L"e"), keys(L"c", L"a")) == L"c a b d e",
        "favorites missing from the order (new ones) go to the end, in the order added");
  check(ordered(stored, keys(L"x", L"b", L"b", L"a")) == L"b a c d",
        "keys that are no favorite and repeated keys are skipped");
  check(ordered(Keys(), keys(L"a")) == L"", "no favorite, nothing to order");

  // Drag and drop with every card shown.
  Keys all = keys(L"a", L"b", L"c", L"d");
  check(joined(moveFavorite(all, all, 0, 2)) == L"b a c d", "a dropped before c goes after b");
  check(joined(moveFavorite(all, all, 3, 0)) == L"d a b c", "the last card dropped first");
  check(joined(moveFavorite(all, all, 0, 4)) == L"b c d a", "the first card dropped after the last");
  check(joined(moveFavorite(all, all, 2, 1)) == L"a c b d", "a card dropped one place back");
  check(joined(moveFavorite(all, all, 1, 1)) == L"a b c d" &&
        joined(moveFavorite(all, all, 1, 2)) == L"a b c d",
        "dropped on its own place, nothing moves");
  check(joined(moveFavorite(all, all, 4, 0)) == L"a b c d" &&
        joined(moveFavorite(all, all, 0, 5)) == L"a b c d", "indices out of range change nothing");

  // A search shows b and d only: the hidden favorites keep their places.
  Keys shown = keys(L"b", L"d");
  check(joined(moveFavorite(all, shown, 1, 0)) == L"a d b c", "a filtered card moves before the shown card");
  check(joined(moveFavorite(all, shown, 0, 2)) == L"a c d b", "a filtered card moves after the last shown card");

  // The keyboard (Alt+arrows) in a grid of 3 columns and 5 cards:
  //   0 1 2
  //   3 4
  check(keyboardMoveSlot(1, 5, 3, -1, 0) == 0, "left: before the previous card");
  check(keyboardMoveSlot(1, 5, 3, 1, 0) == 3, "right: after the next card");
  check(keyboardMoveSlot(0, 5, 3, -1, 0) == 0, "left from the first card: no move");
  check(keyboardMoveSlot(4, 5, 3, 1, 0) == 4, "right from the last card: no move");
  check(keyboardMoveSlot(4, 5, 3, 0, -1) == 1, "up: before the card above");
  check(keyboardMoveSlot(1, 5, 3, 0, 1) == 5, "down: after the card below");
  check(keyboardMoveSlot(2, 5, 3, 0, 1) == 5, "down with no card below: after the last card");
  check(keyboardMoveSlot(3, 5, 3, 0, 1) == 3, "down from the last row: no move");
  check(keyboardMoveSlot(1, 5, 3, 0, -1) == 1, "up from the first row: no move");
  check(joined(moveFavorite(keys(L"a", L"b", L"c", L"d", L"e"), keys(L"a", L"b", L"c", L"d", L"e"), 4,
                            keyboardMoveSlot(4, 5, 3, 0, -1))) == L"a e b c d",
        "Alt+Up moves the card into the row above");

  // The drop slot under the pointer: cards 100 wide and 50 high, gap 10,
  // 3 columns, 5 cards.
  check(gridDropSlot(10.0f, 10.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 0, "left half of the first card: slot 0");
  check(gridDropSlot(90.0f, 10.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 1, "right half of the first card: slot 1");
  check(gridDropSlot(330.0f, 10.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 3, "past the end of a row: after its last card");
  check(gridDropSlot(170.0f, 70.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 5, "right half of the last card: the last slot");
  check(gridDropSlot(300.0f, 70.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 5, "the empty end of the last row: the last slot");
  check(gridDropSlot(10.0f, -5.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 0, "above the grid: the first slot");
  check(gridDropSlot(10.0f, 500.0f, 5, 3, 100.0f, 50.0f, 10.0f) == 5, "below the grid: the last slot");
  check(gridDropSlot(10.0f, 10.0f, 0, 3, 100.0f, 50.0f, 10.0f) == 0, "an empty grid has one slot");

  // The stored list (REG_MULTI_SZ FavoriteOrder).
  std::wstring value = formatKeyList(keys(L"nds-004:5900", L"", L"127.0.0.1:5921"));
  check(value == std::wstring(L"nds-004:5900\0" L"127.0.0.1:5921\0\0", 29),
        "each key and a NUL, a final NUL, no empty key");
  Keys back = parseKeyList(value.c_str(), value.size());
  check(joined(back) == L"nds-004:5900 127.0.0.1:5921", "the stored list reads back");
  check(parseKeyList(L"a\0b", 3).size() == 2, "a list without its final NUL still reads");
  check(parseKeyList(0, 0).empty() && parseKeyList(L"", 0).empty(), "no value, no key");
  check(formatKeyList(Keys()) == std::wstring(L"\0", 1), "no key: an empty list");
}
