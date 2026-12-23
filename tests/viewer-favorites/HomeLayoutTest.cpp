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


// Deterministic test for the geometry of the scrolling host list of the Home
// page (viewer/shell/HomeLayout.h): scroll clamping, the viewport height
// in short windows, list coordinates at a scroll offset, keeping a row
// visible and the scrollbar thumb. No window is created.

#include "viewer/shell/HomeLayout.h"
#include "viewer/shell/TabStripLayout.h"

using fsv::shell::HomeListGeometry;

namespace {

bool closeTo(float a, float b)
{
  float d = a - b;
  return d < 0.001f && d > -0.001f;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testHomeLayout(void (*check)(bool, const char *))
{
  // Clamp: content 500 in a viewport of 200 scrolls from 0 to 300.
  check(closeTo(fsv::shell::clampScroll(-40.0f, 500.0f, 200.0f), 0.0f), "scroll clamps at 0");
  check(closeTo(fsv::shell::clampScroll(120.0f, 500.0f, 200.0f), 120.0f), "scroll inside range kept");
  check(closeTo(fsv::shell::clampScroll(900.0f, 500.0f, 200.0f), 300.0f), "scroll clamps at max");
  check(closeTo(fsv::shell::clampScroll(50.0f, 150.0f, 200.0f), 0.0f),
        "content shorter than viewport never scrolls");
  check(closeTo(fsv::shell::clampScroll(50.0f, 200.0f, 200.0f), 0.0f),
        "content equal to viewport never scrolls");

  // Viewport height: client 600, list from 250, bottom margin 32.
  check(closeTo(fsv::shell::listHeight(600.0f, 250.0f, 32.0f, 140.0f), 318.0f),
        "list fills down to the bottom margin");
  check(closeTo(fsv::shell::listHeight(300.0f, 250.0f, 32.0f, 140.0f), 140.0f),
        "short window keeps the minimum list height");
  check(closeTo(fsv::shell::listHeight(100.0f, 250.0f, 32.0f, 140.0f), 140.0f),
        "window shorter than the fixed part keeps the minimum");

  // Inline connection options: a 900 DIP form, at most 420, at least 160.
  check(closeTo(fsv::shell::optionsPanelHeight(900.0f, 1200.0f, 300.0f, 200.0f, 160.0f, 420.0f),
                420.0f), "tall window: the options panel stops at its maximum");
  check(closeTo(fsv::shell::optionsPanelHeight(300.0f, 1200.0f, 300.0f, 200.0f, 160.0f, 420.0f),
                300.0f), "a short form is shown whole");
  check(closeTo(fsv::shell::optionsPanelHeight(900.0f, 800.0f, 300.0f, 200.0f, 160.0f, 420.0f),
                300.0f), "a shorter window keeps the tabs in view, the form scrolls");
  check(closeTo(fsv::shell::optionsPanelHeight(900.0f, 500.0f, 300.0f, 200.0f, 160.0f, 420.0f),
                160.0f), "a very short window keeps the minimum panel");
  check(closeTo(fsv::shell::optionsPanelHeight(100.0f, 500.0f, 300.0f, 200.0f, 160.0f, 420.0f),
                100.0f), "never taller than the form");
  check(closeTo(fsv::shell::optionsPanelHeight(0.0f, 500.0f, 300.0f, 200.0f, 160.0f, 420.0f),
                0.0f), "an empty form has no panel");

  // Visible viewport: the minimum height is cut at the bottom of the client.
  check(closeTo(fsv::shell::visibleListHeight(600.0f, 250.0f, 32.0f, 140.0f), 318.0f),
        "visible list fills down to the bottom margin");
  check(closeTo(fsv::shell::visibleListHeight(300.0f, 250.0f, 32.0f, 140.0f), 50.0f),
        "short window: visible list ends at the client bottom");
  check(closeTo(fsv::shell::visibleListHeight(400.0f, 250.0f, 32.0f, 140.0f), 140.0f),
        "minimum height kept while it fits in the client");
  check(closeTo(fsv::shell::visibleListHeight(100.0f, 250.0f, 32.0f, 140.0f), 0.0f),
        "window shorter than the fixed part has no visible list");
  {
    // Short window, content 500: the last row must be reachable, so the
    // scroll range follows the visible 50, not the minimum 140.
    float visible = fsv::shell::visibleListHeight(300.0f, 250.0f, 32.0f, 140.0f);
    check(closeTo(fsv::shell::clampScroll(1000.0f, 500.0f, visible), 450.0f),
          "short window scrolls to the last row");
    float top = -1.0f;
    float height = -1.0f;
    check(fsv::shell::scrollThumb(450.0f, 500.0f, visible, 24.0f, &top, &height) &&
          closeTo(height, 24.0f) && closeTo(top + height, visible),
          "short window thumb ends at the visible bottom");
    check(!fsv::shell::scrollThumb(0.0f, 500.0f, 0.0f, 24.0f, &top, &height),
          "no thumb without a visible list");
  }

  // The list viewport spans 250-400 in client coordinates.
  HomeListGeometry list = { 250.0f, 400.0f };
  check(closeTo(list.height(), 150.0f), "list height");
  float listY = -1.0f;
  check(fsv::shell::listPoint(list, 40.0f, 260.0f, &listY) && closeTo(listY, 50.0f),
        "list coordinate of a client point");
  check(!fsv::shell::listPoint(list, 40.0f, 401.0f, &listY), "client point outside the list");

  // Keeping a row visible in a viewport of 150 with a margin of 8.
  check(closeTo(fsv::shell::scrollToShow(0.0f, 28.0f, 84.0f, 150.0f, 8.0f), 0.0f),
        "visible row does not scroll");
  check(closeTo(fsv::shell::scrollToShow(0.0f, 144.0f, 200.0f, 150.0f, 8.0f), 58.0f),
        "row below scrolls down to its bottom");
  check(closeTo(fsv::shell::scrollToShow(100.0f, 28.0f, 84.0f, 150.0f, 8.0f), 20.0f),
        "row above scrolls up to its top");

  // Scrollbar thumb.
  float thumbTop = -1.0f;
  float thumbHeight = -1.0f;
  check(!fsv::shell::scrollThumb(0.0f, 150.0f, 200.0f, 24.0f, &thumbTop, &thumbHeight),
        "no thumb when the content fits");
  check(fsv::shell::scrollThumb(0.0f, 400.0f, 200.0f, 24.0f, &thumbTop, &thumbHeight) &&
        closeTo(thumbTop, 0.0f) && closeTo(thumbHeight, 100.0f), "thumb at the top");
  check(fsv::shell::scrollThumb(200.0f, 400.0f, 200.0f, 24.0f, &thumbTop, &thumbHeight) &&
        closeTo(thumbTop, 100.0f) && closeTo(thumbHeight, 100.0f), "thumb at the bottom");
  check(fsv::shell::scrollThumb(0.0f, 100000.0f, 200.0f, 24.0f, &thumbTop, &thumbHeight) &&
        closeTo(thumbHeight, 24.0f), "thumb keeps its minimum height");

}

// Called by main() of FavoritesTest.cpp with its check(): the card grid of
// the Home page.
void testHomeCardGrid(void (*check)(bool, const char *))
{
  // The navigation panel is about 255 DIPs and wider than the Home tab of
  // the title bar at its widest.
  check(closeTo(fsv::shell::kHomeSidebarWidth, 255.0f), "the Home panel is 255 DIPs wide");
  check(fsv::shell::kHomeSidebarWidth > TabStripLayout::kStripInset + TabStripLayout::kTabMaxWidth,
        "the Home panel is wider than the Home tab");

  const float minCard = 180.0f;
  const float gap = 16.0f;
  const float height = 120.0f;

  // Columns by width: (width + gap) / (minCard + gap), at least one.
  check(fsv::shell::gridColumns(100.0f, minCard, gap) == 1, "narrow width keeps one column");
  check(fsv::shell::gridColumns(180.0f, minCard, gap) == 1, "exactly one card wide");
  check(fsv::shell::gridColumns(375.0f, minCard, gap) == 1, "one gap short of two columns");
  check(fsv::shell::gridColumns(376.0f, minCard, gap) == 2, "two columns at 2 * 180 + 16");
  check(fsv::shell::gridColumns(504.0f, minCard, gap) == 2, "narrow window: two columns");
  check(fsv::shell::gridColumns(988.0f, minCard, gap) == 5, "wide window: five columns");
  check(fsv::shell::gridColumns(500.0f, 0.0f, gap) == 1, "no minimum width: one column");

  // Card width fills the row.
  check(closeTo(fsv::shell::gridCardWidth(504.0f, 2, gap), 244.0f), "two cards fill 504");
  check(closeTo(fsv::shell::gridCardWidth(200.0f, 1, gap), 200.0f), "one card takes the width");
  check(closeTo(fsv::shell::gridCardWidth(10.0f, 3, gap), 0.0f), "card width never negative");

  // Rows and content height.
  check(fsv::shell::gridRows(0, 3) == 0, "no card, no row");
  check(fsv::shell::gridRows(3, 3) == 1, "a full row");
  check(fsv::shell::gridRows(4, 3) == 2, "one more card starts a row");
  check(closeTo(fsv::shell::gridContentHeight(0, 3, height, gap), 0.0f), "empty grid has no height");
  check(closeTo(fsv::shell::gridContentHeight(3, 3, height, gap), 120.0f), "one row, no gap");
  check(closeTo(fsv::shell::gridContentHeight(7, 3, height, gap), 392.0f), "three rows, two gaps");

  // Row and column of an index.
  fsv::shell::GridCell cell = fsv::shell::gridCell(4, 3);
  check(cell.row == 1 && cell.column == 1, "index 4 of 3 columns is row 1 column 1");
  cell = fsv::shell::gridCell(2, 1);
  check(cell.row == 2 && cell.column == 0, "one column: the index is the row");

  // Rectangle of a card.
  fsv::shell::GridRect rect = fsv::shell::gridCardRect(4, 3, 200.0f, height, gap);
  check(closeTo(rect.left, 216.0f) && closeTo(rect.top, 136.0f) &&
        closeTo(rect.right, 416.0f) && closeTo(rect.bottom, 256.0f), "rectangle of card 4");

  // Hit test: cards, gaps, past the end.
  check(fsv::shell::gridCardAt(10.0f, 10.0f, 5, 3, 200.0f, height, gap) == 0, "first card");
  check(fsv::shell::gridCardAt(300.0f, 200.0f, 5, 3, 200.0f, height, gap) == 4, "card 4");
  check(fsv::shell::gridCardAt(208.0f, 10.0f, 5, 3, 200.0f, height, gap) == -1, "column gap");
  check(fsv::shell::gridCardAt(10.0f, 125.0f, 5, 3, 200.0f, height, gap) == -1, "row gap");
  check(fsv::shell::gridCardAt(450.0f, 200.0f, 5, 3, 200.0f, height, gap) == -1,
        "past the last card of a partial row");
  check(fsv::shell::gridCardAt(700.0f, 10.0f, 5, 3, 200.0f, height, gap) == -1,
        "right of the last column");
  check(fsv::shell::gridCardAt(-1.0f, 10.0f, 5, 3, 200.0f, height, gap) == -1, "left of the grid");
  check(fsv::shell::gridCardAt(10.0f, 10.0f, 0, 3, 200.0f, height, gap) == -1, "empty grid");

  // Arrow keys.
  check(fsv::shell::gridMove(0, 5, 3, 1, 0) == 1, "Right moves to the next card");
  check(fsv::shell::gridMove(2, 5, 3, 1, 0) == 3, "Right wraps to the next row");
  check(fsv::shell::gridMove(4, 5, 3, 1, 0) == 4, "Right stops at the last card");
  check(fsv::shell::gridMove(0, 5, 3, -1, 0) == 0, "Left stops at the first card");
  check(fsv::shell::gridMove(1, 5, 3, 0, 1) == 4, "Down moves a row");
  check(fsv::shell::gridMove(2, 5, 3, 0, 1) == 4, "Down without a card below goes to the last");
  check(fsv::shell::gridMove(4, 5, 3, 0, 1) == 4, "Down from the last row stays");
  check(fsv::shell::gridMove(4, 5, 3, 0, -1) == 1, "Up moves a row");
  check(fsv::shell::gridMove(1, 5, 3, 0, -1) == -1, "Up from the first row leaves the grid");
  check(fsv::shell::gridMove(0, 0, 3, 1, 0) == -1, "no card to move to");

  // Scrolling the grid uses clampScroll(): 3 rows (392) in a 300 viewport.
  float content = fsv::shell::gridContentHeight(7, 3, height, gap);
  check(closeTo(fsv::shell::clampScroll(500.0f, content, 300.0f), 92.0f), "grid scroll clamps");
  fsv::shell::GridRect last = fsv::shell::gridCardRect(6, 3, 200.0f, height, gap);
  check(closeTo(fsv::shell::scrollToShow(0.0f, last.top, last.bottom, 300.0f, 0.0f), 92.0f),
        "showing the last row scrolls to the end");
}
