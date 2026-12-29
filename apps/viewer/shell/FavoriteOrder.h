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
// Added for FarSightVNC on 2026-12-28: the order the user gives the
// favorites (drag and drop, Alt+arrows, the menu of a card).
//

#ifndef _FAVORITE_ORDER_H_
#define _FAVORITE_ORDER_H_

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

// The custom order of the favorites, without any window or registry type so
// that it can be tested. The favorites themselves stay as they are stored
// (their key, in the order they were added); the order is a separate list of
// computer keys (fsv::hostKey(), "nds-004:5900"), kept by ShellPreferences
// as the REG_MULTI_SZ FavoriteOrder.
namespace fsv::shell {

// How the favorites are sorted (the filter menu of the Favorites section).
// Custom is the order the user gave them, the default.
enum class FavoriteSort
{
  Custom,
  Name,
  LastConnected
};

// Indices into keys (the favorites as stored) in the custom order: first
// the favorites listed in order, as listed, then the others (favorites added
// since, a list from another version) in their stored order, so a new
// favorite goes to the end. Keys of order that are no favorite any more, and
// repeated keys, are skipped.
inline std::vector<size_t> applyFavoriteOrder(const std::vector<std::wstring> &keys,
                                              const std::vector<std::wstring> &order)
{
  std::vector<size_t> result;
  std::vector<bool> used(keys.size(), false);
  for (size_t i = 0; i < order.size(); i++) {
    for (size_t k = 0; k < keys.size(); k++) {
      if (!used[k] && !keys[k].empty() && keys[k] == order[i]) {
        used[k] = true;
        result.push_back(k);
        break;
      }
    }
  }
  for (size_t k = 0; k < keys.size(); k++) {
    if (!used[k]) {
      result.push_back(k);
    }
  }
  return result;
}

// The keys of every favorite (all, in the custom order) after the user moved
// the shown card from (an index into shown, the keys of the cards on screen,
// which a search or a filter may make fewer than all) to the drop slot slot
// (0..shown.size(): before shown[slot], or after the last card). The hidden
// favorites keep their places. Nothing changes (all comes back) when the
// card is dropped where it is (slot from or from + 1) or an index is out of
// range.
inline std::vector<std::wstring> moveFavorite(const std::vector<std::wstring> &all,
                                              const std::vector<std::wstring> &shown, size_t from,
                                              size_t slot)
{
  if (from >= shown.size() || slot > shown.size() || slot == from || slot == from + 1) {
    return all;
  }
  const std::wstring key = shown[from];
  std::vector<std::wstring> result = all;
  std::vector<std::wstring>::iterator moved = std::find(result.begin(), result.end(), key);
  if (moved == result.end()) {
    return all;
  }
  result.erase(moved);
  std::vector<std::wstring>::iterator at;
  if (slot < shown.size()) {
    // Before the card that is at the slot.
    at = std::find(result.begin(), result.end(), shown[slot]);
  } else {
    // After the last card shown.
    at = std::find(result.begin(), result.end(), shown[shown.size() - 1]);
    if (at != result.end()) {
      ++at;
    }
  }
  result.insert(at, key);
  return result;
}

// The drop slot of a move of the card at index by the keyboard (Alt+arrows,
// the menu of a card) in a grid of count cards and columns columns: dx -1/1
// one card to the left/right, dy -1/1 one row up/down (the last card when a
// row down has no card below). Returns index when the card cannot move that
// way, else the slot for moveFavorite().
inline size_t keyboardMoveSlot(size_t index, size_t count, size_t columns, int dx, int dy)
{
  if (index >= count || columns == 0) {
    return index;
  }
  long long i = static_cast<long long>(index);
  long long n = static_cast<long long>(count);
  long long c = static_cast<long long>(columns);
  long long target = i;
  if (dx != 0) {
    target = i + (dx < 0 ? -1 : 1);
  } else if (dy < 0) {
    target = i - c;
  } else if (dy > 0 && i / c < (n - 1) / c) {
    target = (std::min)(i + c, n - 1);
  }
  if (target < 0 || target >= n || target == i) {
    return index;
  }
  // Before the card at target when it moves back, after it when it moves on.
  return static_cast<size_t>(target < i ? target : target + 1);
}

// The drop slot (0..count) under a point of a grid of cards (from the top
// left corner of the grid, in its units): the slot before the card under the
// point when the point is on its left half, after it on its right half;
// above the grid the first slot, below it or after the last card the last
// slot. The drop indicator is drawn in the gap before the card of the slot.
inline size_t gridDropSlot(float x, float y, size_t count, size_t columns, float cardWidth,
                           float cardHeight, float gap)
{
  if (count == 0 || columns == 0) {
    return 0;
  }
  if (y < 0.0f) {
    return 0;
  }
  size_t rows = (count + columns - 1) / columns;
  size_t row = static_cast<size_t>(y / (cardHeight + gap));
  if (row >= rows) {
    return count;
  }
  float pitch = cardWidth + gap;
  size_t column = x <= 0.0f ? 0 : static_cast<size_t>(x / pitch);
  if (column >= columns) {
    column = columns - 1;
  }
  float within = x - static_cast<float>(column) * pitch;
  size_t slot = row * columns + column + (within > cardWidth / 2.0f ? 1 : 0);
  return (std::min)(slot, count);
}

// The REG_MULTI_SZ value of a list of keys: each key and a NUL, then a final
// NUL. Empty keys are left out.
inline std::wstring formatKeyList(const std::vector<std::wstring> &keys)
{
  std::wstring value;
  for (size_t i = 0; i < keys.size(); i++) {
    if (!keys[i].empty() && keys[i].find(L'\0') == std::wstring::npos) {
      value += keys[i];
      value += L'\0';
    }
  }
  value += L'\0';
  return value;
}

// The keys of a REG_MULTI_SZ value of length characters (a value without its
// final NUL still reads; empty strings are skipped).
inline std::vector<std::wstring> parseKeyList(const wchar_t *value, size_t length)
{
  std::vector<std::wstring> keys;
  if (value == 0) {
    return keys;
  }
  size_t start = 0;
  for (size_t i = 0; i <= length; i++) {
    if (i == length || value[i] == L'\0') {
      if (i > start) {
        keys.push_back(std::wstring(value + start, i - start));
      }
      start = i + 1;
    }
  }
  return keys;
}

} // namespace fsv::shell

#endif // _FAVORITE_ORDER_H_
