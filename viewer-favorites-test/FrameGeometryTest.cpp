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

// Deterministic test of the rectangle of the framed window
// (tvnviewer/shell/FrameGeometry.h): the work area, inset on the edges that
// hold an auto-hide taskbar. No window is created.

#include "tvnviewer/shell/FrameGeometry.h"

using fsv::shell::framedRect;

namespace {

bool same(const RECT &a, LONG left, LONG top, LONG right, LONG bottom)
{
  return a.left == left && a.top == top && a.right == right && a.bottom == bottom;
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testFrameGeometry(void (*check)(bool, const char *))
{
  const RECT monitor = { 0, 0, 1920, 1080 };

  // A taskbar that stays visible took room from the work area.
  RECT bottom = { 0, 0, 1920, 1040 };
  check(same(framedRect(monitor, bottom, 0, 2), 0, 0, 1920, 1040), "bottom taskbar: the work area");
  RECT top = { 0, 40, 1920, 1080 };
  check(same(framedRect(monitor, top, 0, 2), 0, 40, 1920, 1080), "top taskbar: the work area");
  RECT left = { 48, 0, 1920, 1080 };
  check(same(framedRect(monitor, left, 0, 2), 48, 0, 1920, 1080), "left taskbar: the work area");
  RECT right = { 0, 0, 1872, 1080 };
  check(same(framedRect(monitor, right, 0, 2), 0, 0, 1872, 1080), "right taskbar: the work area");

  // No taskbar on this monitor: work == monitor, nothing to reveal.
  check(same(framedRect(monitor, monitor, 0, 2), 0, 0, 1920, 1080), "no taskbar: the whole monitor");

  // Auto-hide taskbar: work == monitor, so the edge is inset to let it pop up.
  check(same(framedRect(monitor, monitor, fsv::shell::FRAME_EDGE_BOTTOM, 2), 0, 0, 1920, 1078),
        "auto-hide at the bottom");
  check(same(framedRect(monitor, monitor, fsv::shell::FRAME_EDGE_TOP, 2), 0, 2, 1920, 1080),
        "auto-hide at the top");
  check(same(framedRect(monitor, monitor, fsv::shell::FRAME_EDGE_LEFT, 2), 2, 0, 1920, 1080),
        "auto-hide at the left");
  check(same(framedRect(monitor, monitor, fsv::shell::FRAME_EDGE_RIGHT, 2), 0, 0, 1918, 1080),
        "auto-hide at the right");
  check(same(framedRect(monitor, monitor, fsv::shell::FRAME_EDGE_BOTTOM | fsv::shell::FRAME_EDGE_LEFT, 2),
             2, 0, 1920, 1078), "two auto-hide edges");

  // A visible taskbar on one edge, an auto-hide one on another: only the
  // auto-hide edge, which the work area still touches, is inset.
  check(same(framedRect(monitor, bottom, fsv::shell::FRAME_EDGE_TOP, 2), 0, 2, 1920, 1040),
        "visible bottom taskbar, auto-hide top");
  // An auto-hide edge that the work area does not touch is left alone.
  check(same(framedRect(monitor, bottom, fsv::shell::FRAME_EDGE_BOTTOM, 2), 0, 0, 1920, 1040),
        "no inset where the work area is away from the monitor edge");

  // Secondary monitor on the left of the primary one (negative coordinates).
  const RECT second = { -1280, -100, 0, 924 };
  RECT secondWork = { -1280, -100, 0, 884 };
  check(same(framedRect(second, secondWork, 0, 2), -1280, -100, 0, 884), "secondary monitor, bottom taskbar");
  check(same(framedRect(second, second, fsv::shell::FRAME_EDGE_BOTTOM | fsv::shell::FRAME_EDGE_RIGHT, 2),
             -1280, -100, -2, 922), "secondary monitor, auto-hide taskbar");
  check(same(framedRect(second, second, fsv::shell::FRAME_EDGE_LEFT | fsv::shell::FRAME_EDGE_TOP, 2),
             -1278, -98, 0, 924), "secondary monitor, auto-hide at the left and top");

  // A zero inset leaves the work area as it is.
  check(same(framedRect(monitor, monitor, fsv::shell::FRAME_EDGE_BOTTOM, 0), 0, 0, 1920, 1080), "zero inset");
}
