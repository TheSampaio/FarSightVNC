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

// Deterministic test of the text colors of both palettes
// (gui/d2d/ThemeTokens.h): every text drawn on a background of the Home
// page, the title bar and the pages reaches the WCAG contrast of 4.5:1. No
// window is created.

#include "gui/d2d/ThemeTokens.h"

#include <cmath>
#include <cstdio>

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

void readable(ThemeColor text, ThemeColor background, const char *theme, const char *pair,
              void (*check)(bool, const char *))
{
  char name[160];
  sprintf_s(name, "%s: %s at least 4.5:1", theme, pair);
  check(contrast(text, background) >= 4.5, name);
}

void checkTheme(const ThemeTokens &t, const char *name, void (*check)(bool, const char *))
{
  // Body text and secondary text on every surface of the Home page.
  const ThemeColor surfaces[] = { t.background, t.surface, t.field, t.card, t.sidebar,
                                  t.statusBar, t.tableHeader, t.rowHover, t.titleBar };
  const char *surfaceNames[] = { "background", "surface", "field", "card", "sidebar",
                                 "statusBar", "tableHeader", "rowHover", "titleBar" };
  for (size_t i = 0; i < sizeof(surfaces) / sizeof(surfaces[0]); i++) {
    char pair[96];
    sprintf_s(pair, "text on %s", surfaceNames[i]);
    readable(t.text, surfaces[i], name, pair, check);
    sprintf_s(pair, "mutedText on %s", surfaceNames[i]);
    readable(t.mutedText, surfaces[i], name, pair, check);
  }
  readable(t.accentText, t.accent, name, "accentText on accent (Connect)", check);
  readable(t.accentText, t.accentHover, name, "accentText on accentHover", check);
  readable(t.navSelectedText, t.navSelected, name, "navSelectedText on navSelected", check);
  readable(t.success, t.successSurface, name, "success on successSurface (Online chip)", check);
  readable(t.success, t.card, name, "success on card (Online row)", check);
  readable(t.success, t.rowHover, name, "success on rowHover", check);
  readable(t.mutedText, t.offlineSurface, name, "mutedText on offlineSurface (Offline chip)", check);
  readable(t.link, t.background, name, "link on background (See All)", check);
  readable(t.text, t.control, name, "text on control", check);
  readable(t.tabInactiveText, t.tabInactive, name, "tabInactiveText on tabInactive", check);
  readable(t.text, t.background, name, "text on the active tab", check);
  // The latency counter of the session toolbar (its background).
  readable(t.success, t.background, name, "success on background (good latency)", check);
  readable(t.warning, t.background, name, "warning on background (slow latency)", check);
  readable(t.danger, t.background, name, "danger on background (bad latency)", check);
  // The panel, the status bar and the title bar stand out from the content.
  check(t.sidebar != t.background && t.statusBar != t.background && t.titleBar != t.background,
        name);
  check(t.tabInactive != t.titleBar, name);
}

}

// Called by main() of FavoritesTest.cpp with its check().
void testThemeContrast(void (*check)(bool, const char *))
{
  checkTheme(kLightTheme, "light theme", check);
  checkTheme(kDarkTheme, "dark theme", check);
}
