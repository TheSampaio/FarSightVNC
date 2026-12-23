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

#ifndef _FRAME_GEOMETRY_H_
#define _FRAME_GEOMETRY_H_

#include "util/winhdr.h"

// Where the framed ("maximized-like") window of the shell sits on a monitor,
// without any window handle so that it can be tested.
namespace fsv::shell {

// Edges of a monitor that hold an auto-hide taskbar (bit mask).
enum FrameEdge : unsigned
{
  FRAME_EDGE_LEFT = 1,
  FRAME_EDGE_TOP = 2,
  FRAME_EDGE_RIGHT = 4,
  FRAME_EDGE_BOTTOM = 8
};

// Rectangle of the framed window: the work area of the monitor, so that the
// taskbar stays visible. An auto-hide taskbar takes no room from the work
// area, and Windows treats a window that covers the whole monitor as a full
// screen app and keeps the taskbar from showing; so on each edge in
// autoHideEdges where the work area touches the monitor, the rectangle stops
// revealPx short of that edge and the taskbar can pop up there. An edge in
// autoHideEdges where the work area does not touch the monitor (a taskbar
// that is not hidden took the room) is left as it is.
inline RECT framedRect(const RECT &monitor, const RECT &work, unsigned autoHideEdges, int revealPx)
{
  RECT rect = work;
  if ((autoHideEdges & FRAME_EDGE_LEFT) != 0 && work.left == monitor.left) {
    rect.left += revealPx;
  }
  if ((autoHideEdges & FRAME_EDGE_TOP) != 0 && work.top == monitor.top) {
    rect.top += revealPx;
  }
  if ((autoHideEdges & FRAME_EDGE_RIGHT) != 0 && work.right == monitor.right) {
    rect.right -= revealPx;
  }
  if ((autoHideEdges & FRAME_EDGE_BOTTOM) != 0 && work.bottom == monitor.bottom) {
    rect.bottom -= revealPx;
  }
  return rect;
}

} // namespace fsv::shell

#endif // _FRAME_GEOMETRY_H_
