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

#ifndef _HOME_LAYOUT_H_
#define _HOME_LAYOUT_H_

#include <algorithm>

// Geometry of the scrolling host list of the Home page (HomePage), without
// any window or Direct2D type so that it can be tested. The heading, the
// address field, the action buttons and the segmented control stay fixed;
// only the host cards scroll, inside the list viewport. Values are DIPs;
// client coordinates are those of the page window, list coordinates start at
// the top of the list content (unscrolled). The pinned-rows and rowAt()
// helpers date from the former row list and are kept with their tests.
namespace fsv::shell {

// Vertical span of the list viewport in client coordinates.
struct HomeListGeometry
{
  float top;
  float bottom;

  float height() const { return bottom - top; }
};

// Scroll offset kept in [0, max(0, content - viewport)].
inline float clampScroll(float offset, float content, float viewport)
{
  float maximum = (std::max)(0.0f, content - viewport);
  return (std::max)(0.0f, (std::min)(offset, maximum));
}

// Height of the list viewport: from listTop down to bottomMargin above the
// bottom of the client area, never below minHeight (a short window then
// clips the list instead of moving the fixed part).
inline float listHeight(float clientDips, float listTop, float bottomMargin, float minHeight)
{
  return (std::max)(minHeight, clientDips - bottomMargin - listTop);
}

// Height of the list viewport that is actually visible: listHeight(), but
// never past the bottom of the client area (and never negative). The scroll
// range, the thumb and Page Up/Down use it: with the taller minimum height
// the last rows of a short window could never be scrolled into view.
inline float visibleListHeight(float clientDips, float listTop, float bottomMargin,
                               float minHeight)
{
  float height = listHeight(clientDips, listTop, bottomMargin, minHeight);
  return (std::max)(0.0f, (std::min)(height, clientDips - listTop));
}

// Room for the pinned favorites block (header and rows): from pinnedTop down
// to bottomMargin above the bottom of the client area, minus what the recent
// list keeps (minListHeight) and the gap between the block and the list
// (gapAfter). Negative in a window too short for any pinned row.
inline float pinnedBudget(float clientDips, float pinnedTop, float gapAfter, float bottomMargin,
                          float minListHeight)
{
  return clientDips - bottomMargin - minListHeight - gapAfter - pinnedTop;
}

// How many of the favorites stay pinned: a header and rows of rowStep each
// (row height plus gap) inside budget, at most count; 0 when not even the
// header and one row fit (the favorites then scroll with the list, so no
// favorite is ever out of reach).
inline int pinnedRowCount(float budget, int count, float headerHeight, float rowStep)
{
  if (count <= 0 || rowStep <= 0.0f || budget < headerHeight + rowStep) {
    return 0;
  }
  int fit = static_cast<int>((budget - headerHeight) / rowStep);
  return (std::min)(count, fit);
}

// Height of a pinned block of rows rows (header included), 0 without rows.
inline float pinnedHeight(int rows, float headerHeight, float rowStep)
{
  return rows > 0 ? headerHeight + static_cast<float>(rows) * rowStep : 0.0f;
}

// True when client y is inside the list viewport; *listY then receives the
// matching list coordinate at the scroll offset.
inline bool listPoint(const HomeListGeometry &list, float scroll, float clientY, float *listY)
{
  if (clientY < list.top || clientY >= list.bottom) {
    return false;
  }
  *listY = clientY - list.top + scroll;
  return true;
}

// Index of the row (list coordinates, rows[i] = {top, bottom}) under client
// y, or -1 when y is outside the viewport or between rows.
struct HomeRowSpan
{
  float top;
  float bottom;
};

inline int rowAt(const HomeListGeometry &list, float scroll, float clientY,
                 const HomeRowSpan *rows, int count)
{
  float y;
  if (!listPoint(list, scroll, clientY, &y)) {
    return -1;
  }
  for (int i = 0; i < count; i++) {
    if (y >= rows[i].top && y < rows[i].bottom) {
      return i;
    }
  }
  return -1;
}

// Offset that shows the span [top, bottom] (list coordinates) with margin
// around it in a viewport of the given height, moving as little as possible
// from scroll (not clamped: see clampScroll()).
inline float scrollToShow(float scroll, float top, float bottom, float viewport, float margin)
{
  if (top - margin < scroll) {
    return top - margin;
  }
  if (bottom + margin > scroll + viewport) {
    return bottom + margin - viewport;
  }
  return scroll;
}

// Scrollbar thumb along the viewport: false when the content fits (no
// thumb); otherwise *thumbTop (relative to the viewport top) and
// *thumbHeight, at least minThumb.
inline bool scrollThumb(float scroll, float content, float viewport, float minThumb,
                        float *thumbTop, float *thumbHeight)
{
  if (content <= viewport || viewport <= 0.0f) {
    return false;
  }
  float height = (std::max)(minThumb, viewport * viewport / content);
  height = (std::min)(height, viewport);
  float range = content - viewport;
  *thumbHeight = height;
  *thumbTop = (viewport - height) * (clampScroll(scroll, content, viewport) / range);
  return true;
}

// ---------------------------------------------------------------- Card grid
//
// The hosts of the Home page as a responsive grid of cards: as many columns
// of at least minCard as fit in the width (gap between them), the cards
// stretched to fill the row. Grid coordinates start at the top left corner of
// the first card (unscrolled).

// Columns of cards of at least minCard (plus gap between them) in width;
// never fewer than one, so a narrow window shows one squeezed column.
inline int gridColumns(float width, float minCard, float gap)
{
  if (minCard <= 0.0f || width <= minCard) {
    return 1;
  }
  return (std::max)(1, static_cast<int>((width + gap) / (minCard + gap)));
}

// Width of one card when columns cards and their gaps fill width.
inline float gridCardWidth(float width, int columns, float gap)
{
  columns = (std::max)(1, columns);
  return (std::max)(0.0f, (width - gap * static_cast<float>(columns - 1)) /
                              static_cast<float>(columns));
}

// Rows needed for count cards.
inline int gridRows(int count, int columns)
{
  columns = (std::max)(1, columns);
  return count <= 0 ? 0 : (count + columns - 1) / columns;
}

// Height of the grid content: the rows and the gaps between them, 0 without
// cards.
inline float gridContentHeight(int count, int columns, float cardHeight, float gap)
{
  int rows = gridRows(count, columns);
  return rows == 0 ? 0.0f : static_cast<float>(rows) * cardHeight +
                                static_cast<float>(rows - 1) * gap;
}

// Row and column of the card index (row major).
struct GridCell
{
  int row;
  int column;
};

inline GridCell gridCell(int index, int columns)
{
  columns = (std::max)(1, columns);
  GridCell cell = { index / columns, index % columns };
  return cell;
}

// Rectangle of the card index in grid coordinates.
struct GridRect
{
  float left;
  float top;
  float right;
  float bottom;
};

inline GridRect gridCardRect(int index, int columns, float cardWidth, float cardHeight, float gap)
{
  GridCell cell = gridCell(index, columns);
  float left = static_cast<float>(cell.column) * (cardWidth + gap);
  float top = static_cast<float>(cell.row) * (cardHeight + gap);
  GridRect rect = { left, top, left + cardWidth, top + cardHeight };
  return rect;
}

// Index of the card under the point (grid coordinates), or -1 outside the
// cards, in a gap or past the last card.
inline int gridCardAt(float x, float y, int count, int columns, float cardWidth,
                      float cardHeight, float gap)
{
  if (count <= 0 || x < 0.0f || y < 0.0f || cardWidth <= 0.0f || cardHeight <= 0.0f) {
    return -1;
  }
  columns = (std::max)(1, columns);
  int column = static_cast<int>(x / (cardWidth + gap));
  int row = static_cast<int>(y / (cardHeight + gap));
  if (column >= columns ||
      x - static_cast<float>(column) * (cardWidth + gap) >= cardWidth ||
      y - static_cast<float>(row) * (cardHeight + gap) >= cardHeight) {
    return -1;
  }
  int index = row * columns + column;
  return index < count ? index : -1;
}

// Card reached from index with the arrow keys: dx moves along the row order
// (Left/Right, wrapping to the previous or next row), dy by whole rows
// (Up/Down). The result stays inside [0, count): Down from a row that has no
// card below goes to the last card. Up from the first row gives -1, so the
// caller can move the focus out of the grid (above it).
inline int gridMove(int index, int count, int columns, int dx, int dy)
{
  if (count <= 0) {
    return -1;
  }
  columns = (std::max)(1, columns);
  index = (std::max)(0, (std::min)(index, count - 1));
  if (dy < 0 && index + dy * columns < 0) {
    return -1;
  }
  int target = index + dx + dy * columns;
  return (std::max)(0, (std::min)(target, count - 1));
}

} // namespace fsv::shell

#endif
