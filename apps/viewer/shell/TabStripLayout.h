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

#ifndef _TAB_STRIP_LAYOUT_H_
#define _TAB_STRIP_LAYOUT_H_

#include "util/winhdr.h"

#include <d2d1.h>

#include <cmath>
#include <cstddef>
#include <vector>

// Places the tabs of the title bar side by side, like the tabs of a browser:
// each one as wide as possible up to a maximum, all shrinking together when
// the strip is short, followed by the slot of the "+" button. When even the
// minimum width does not fit all of them, only as many tabs as fit are laid
// out (the others get an empty rectangle, so they are never drawn or hit),
// and they always include the active tab. Coordinates in DIPs. It has no
// window or drawing in it, so that it can be tested.
//
// Modified for FarSightVNC on 2026-12-24: compact tabs (pinned tabs, like a
// browser): an icon only, kCompactTabWidth wide, never shrunk and without a
// close button. They are laid out first in their place; the other tabs share
// what is left.
//
// Modified for FarSightVNC on 2026-12-29: tab groups. A group has a label
// chip before its first tab (chips, the width of the chip before each tab,
// 0 for none), laid out before everything else; the tabs of a collapsed
// group are hidden (an empty rectangle, never drawn or hit).
class TabStripLayout
{
public:
  // Space at the left of the first tab (the title bar starts the strip here).
  static constexpr float kStripInset = 8.0f;
  static constexpr float kTabMaxWidth = 240.0f;
  // A tab at this width still shows its close button and a few letters.
  static constexpr float kTabMinWidth = 64.0f;
  static constexpr float kTabGap = 4.0f;
  static constexpr float kNewTabWidth = 28.0f;
  static constexpr float kCloseSize = 18.0f;
  // Space between the close button and the right edge of its tab.
  static constexpr float kCloseMargin = 6.0f;
  // A compact (pinned) tab: room for its icon and padding.
  static constexpr float kCompactTabWidth = 40.0f;
  static constexpr size_t npos = static_cast<size_t>(-1);

  TabStripLayout() : m_newTab(D2D1::RectF()) {}

  // Lays count tabs out between left and right, from top to bottom; active
  // is the index of the tab that must stay visible (npos: none).
  // compact, when given, tells which tabs are compact (one flag per tab;
  // missing flags are false).
  void layout(float left, float right, float top, float bottom, size_t count, size_t active,
              const std::vector<bool> *compact = 0, const std::vector<float> *chips = 0,
              const std::vector<bool> *hidden = 0)
  {
    m_tabs.clear();
    m_chips.assign(count, D2D1::RectF());
    m_compact.assign(count, false);
    m_hidden.assign(count, false);
    std::vector<float> chipWidth(count, 0.0f);
    for (size_t i = 0; hidden != 0 && i < count && i < hidden->size(); i++) {
      m_hidden[i] = (*hidden)[i];
    }
    if (active != npos && active < count && m_hidden[active]) {
      active = npos;
    }
    size_t compactCount = 0;
    for (size_t i = 0; compact != 0 && i < count && i < compact->size(); i++) {
      if ((*compact)[i] && !m_hidden[i]) {
        m_compact[i] = true;
        compactCount++;
      }
    }
    float room = right - left - kNewTabWidth;
    // The chips of the groups first.
    for (size_t i = 0; chips != 0 && i < count && i < chips->size(); i++) {
      if ((*chips)[i] > 0.0f) {
        chipWidth[i] = (*chips)[i];
        room -= chipWidth[i] + kTabGap;
      }
    }
    // The compact tabs first: as many as fit, in their order.
    size_t compactShown = 0;
    float compactRoom = 0.0f;
    while (compactShown < compactCount &&
           compactRoom + kCompactTabWidth + kTabGap <= room + 0.001f) {
      compactRoom += kCompactTabWidth + kTabGap;
      compactShown++;
    }
    room -= compactRoom;
    // The others share the rest. Their positions among themselves:
    size_t normalCount = 0;
    for (size_t i = 0; i < count; i++) {
      normalCount += (!m_compact[i] && !m_hidden[i]) ? 1 : 0;
    }
    size_t normalActive = npos;
    if (active != npos && active < count && !m_compact[active]) {
      normalActive = 0;
      for (size_t i = 0; i < active; i++) {
        normalActive += (m_compact[i] || m_hidden[i]) ? 0 : 1;
      }
    }
    size_t capacity = 0;
    if (room > 0.0f) {
      capacity = static_cast<size_t>(std::floor(room / (kTabMinWidth + kTabGap)));
    }
    size_t shown = normalCount < capacity ? normalCount : capacity;
    // The window of visible tabs slides to the right just far enough to
    // include the active tab.
    size_t first = 0;
    if (shown < normalCount && normalActive != npos && normalActive >= shown) {
      first = normalActive + 1 - shown;
    }
    float width = 0.0f;
    if (shown > 0) {
      width = (room - kTabGap * shown) / shown;
      if (width > kTabMaxWidth) {
        width = kTabMaxWidth;
      }
    }
    float x = left;
    size_t normal = 0;
    size_t compactIndex = 0;
    for (size_t i = 0; i < count; i++) {
      if (chipWidth[i] > 0.0f) {
        m_chips[i] = D2D1::RectF(x, top, x + chipWidth[i], bottom);
        x += chipWidth[i] + kTabGap;
      }
      bool visible;
      float tabWidth;
      if (m_hidden[i]) {
        visible = false;
        tabWidth = 0.0f;
      } else if (m_compact[i]) {
        visible = compactIndex++ < compactShown;
        tabWidth = kCompactTabWidth;
      } else {
        visible = normal >= first && normal < first + shown;
        normal++;
        tabWidth = width;
      }
      if (visible) {
        m_tabs.push_back(D2D1::RectF(x, top, x + tabWidth, bottom));
        x += tabWidth + kTabGap;
      } else {
        m_tabs.push_back(D2D1::RectF(x, top, x, bottom));
      }
    }
    m_newTab = D2D1::RectF(x, top, x + kNewTabWidth, bottom);
    if (m_newTab.right > right) {
      m_newTab.right = m_newTab.left;
    }
  }

  size_t count() const { return m_tabs.size(); }
  const D2D1_RECT_F &tab(size_t index) const { return m_tabs[index]; }
  // False for a tab that is not laid out (no room).
  bool isVisible(size_t index) const { return m_tabs[index].right > m_tabs[index].left; }
  // The tab is compact (pinned): no title, no close button.
  bool isCompact(size_t index) const { return index < m_compact.size() && m_compact[index]; }
  // The chip of the group that starts with the tab at index (empty: none).
  const D2D1_RECT_F &chip(size_t index) const { return m_chips[index]; }
  bool hasChip(size_t index) const
  {
    return index < m_chips.size() && m_chips[index].right > m_chips[index].left;
  }
  // The tab whose group chip is under the point, or npos.
  size_t chipAt(float x, float y) const
  {
    for (size_t i = 0; i < m_chips.size(); i++) {
      if (hasChip(i) && contains(m_chips[i], x, y)) {
        return i;
      }
    }
    return npos;
  }
  // Close button of a tab, at its right edge, centered vertically; empty for
  // a compact tab.
  D2D1_RECT_F closeButton(size_t index) const
  {
    const D2D1_RECT_F &rect = m_tabs[index];
    if (isCompact(index)) {
      return D2D1::RectF(rect.right, rect.top, rect.right, rect.top);
    }
    float cy = (rect.top + rect.bottom) / 2.0f;
    return D2D1::RectF(rect.right - kCloseMargin - kCloseSize, cy - kCloseSize / 2.0f,
                       rect.right - kCloseMargin, cy + kCloseSize / 2.0f);
  }
  // "+" button; empty (zero width) when the strip is too short for it.
  const D2D1_RECT_F &newTabSlot() const { return m_newTab; }

  // Tab under the point, or npos.
  size_t tabAt(float x, float y) const
  {
    for (size_t i = 0; i < m_tabs.size(); i++) {
      if (contains(m_tabs[i], x, y)) {
        return i;
      }
    }
    return npos;
  }
  // The point is on the close button of tab index.
  bool isOnClose(size_t index, float x, float y) const
  {
    return index < m_tabs.size() && isVisible(index) && !isCompact(index) &&
           contains(closeButton(index), x, y);
  }

  static bool contains(const D2D1_RECT_F &rect, float x, float y)
  {
    return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
  }

private:
  std::vector<D2D1_RECT_F> m_tabs;
  std::vector<D2D1_RECT_F> m_chips;
  std::vector<bool> m_compact;
  std::vector<bool> m_hidden;
  D2D1_RECT_F m_newTab;
};

#endif
