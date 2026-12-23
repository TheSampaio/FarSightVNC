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

// Deterministic test of the colors of the inactive tabs of the title bar
// (gui/d2d/ThemeTokens.h): they differ from the title bar and their label is
// readable (WCAG contrast of at least 4.5:1). No window is created.

#include "gui/d2d/ThemeTokens.h"

#include <cmath>

namespace {

double channel(unsigned int value)
{
  double c = value / 255.0;
  return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double luminance(ThemeColor color)
{
  return 0.2126 * channel((color >> 16) & 0xFF) + 0.7152 * channel((color >> 8) & 0xFF) +
         0.0722 * channel(color & 0xFF);
}

double contrast(ThemeColor a, ThemeColor b)
{
  double la = luminance(a);
  double lb = luminance(b);
  if (la < lb) {
    double t = la;
    la = lb;
    lb = t;
  }
  return (la + 0.05) / (lb + 0.05);
}

void checkTheme(const ThemeTokens &theme, const char *name, void (*check)(bool, const char *))
{
  check(theme.tabInactive != theme.surface, name);
  check(theme.tabInactiveHover != theme.tabInactive, name);
  check(contrast(theme.tabInactiveText, theme.tabInactive) >= 4.5, name);
  check(contrast(theme.text, theme.tabInactiveHover) >= 4.5, name);
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testTabColors(void (*check)(bool, const char *))
{
  checkTheme(kLightTheme, "light theme: inactive tabs differ from the title bar and are readable", check);
  checkTheme(kDarkTheme, "dark theme: inactive tabs differ from the title bar and are readable", check);
}
