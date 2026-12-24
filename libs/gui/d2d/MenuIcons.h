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
// Added for FarSightVNC on 2026-12-24: Lucide icons in the native popup
// menus of the viewer.
//

#ifndef _MENU_ICONS_H_
#define _MENU_ICONS_H_

#include "util/winhdr.h"

#include <d2d1.h>
#include <vector>

#include "ThemeTokens.h"

class SvgIconCache;

// Icons of the items of one native popup menu: each Lucide icon (an RCDATA
// resource, third_party/lucide/) is drawn with Direct2D into a 32-bit DIB
// section with premultiplied alpha, at the small icon size of the DPI of the
// menu, in the text color of the theme (the menus follow the theme through
// the process dark mode, Theme.h), and set as the hbmpItem of the item. The
// menu stays a native menu: keyboard navigation, mnemonics, accelerators and
// screen readers work as before. A disabled item gets the disabled color.
//
// The bitmaps belong to this object: keep it alive while the menu is shown
// (TrackPopupMenu) and destroy it after. Without SVG support (before
// Windows 10 1703) set() does nothing and the items stay text only.
class MenuIcons
{
public:
  // dpi: DPI of the window that shows the menu.
  explicit MenuIcons(UINT dpi);
  ~MenuIcons();

  // Gives the item commandId of menu (searched in its submenus too) the
  // icon of resource resourceId. Returns false when it could not.
  bool set(HMENU menu, UINT commandId, int resourceId);

  // Size of the icons in pixels.
  int size() const { return m_size; }

private:
  MenuIcons(const MenuIcons &);
  MenuIcons &operator=(const MenuIcons &);

  // A new bitmap with the icon in color, or 0.
  HBITMAP render(int resourceId, ThemeColor color);
  bool prepare();

  int m_size;
  // -1: not tried yet, 0: no Direct2D or no SVG, 1: ready.
  int m_ready;
  ID2D1DCRenderTarget *m_target;
  SvgIconCache *m_icons;
  std::vector<HBITMAP> m_bitmaps;
};

#endif
