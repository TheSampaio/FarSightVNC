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

#ifndef _PANEL_CHROME_H_
#define _PANEL_CHROME_H_

#include "gui/d2d/ChromeRenderer.h"
#include "gui/d2d/Theme.h"

// Colors and buttons shared by the panels drawn inside a session tab (the
// password panel, the connection status and reconnect panel, the options
// drawer), so that they look the same.
namespace PanelChrome {

const float kButtonRadius = 8.0f;

// Background around a card: one step below the card in both palettes, so
// the card stands out (light: zinc-100 under white; dark: the page color
// under the raised surface).
inline ThemeColor backdropColor(const ThemeTokens &theme)
{
  return Theme::isDark() ? theme.background : theme.surface;
}

inline ThemeColor cardColor(const ThemeTokens &theme)
{
  return Theme::isDark() ? theme.surface : theme.background;
}

inline D2D1_RECT_F inflate(const D2D1_RECT_F &rect, float amount)
{
  return D2D1::RectF(rect.left - amount, rect.top - amount,
                     rect.right + amount, rect.bottom + amount);
}

// A push button: primary (brand fill) or secondary (card color with a
// border), tinted when hovered or pressed, with a focus ring around it.
inline void paintButton(ChromeRenderer *chrome, const D2D1_RECT_F &rect, const wchar_t *label,
                        bool primary, bool hover, bool pressed, bool focused)
{
  const ThemeTokens &theme = currentTheme();
  if (primary) {
    ThemeColor fill = theme.accent;
    if (pressed) {
      fill = theme.accentPressed;
    } else if (hover) {
      fill = theme.accentHover;
    }
    chrome->fillRoundRect(rect, kButtonRadius, fill);
    chrome->drawText(label, rect, theme.accentText, theme.fontSizeBody,
                     DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  } else {
    ThemeColor fill = cardColor(theme);
    if (pressed) {
      fill = theme.pressed;
    } else if (hover) {
      fill = theme.hover;
    }
    chrome->fillRoundRect(rect, kButtonRadius, fill);
    chrome->drawRoundRect(inflate(rect, -0.5f), kButtonRadius, theme.border, 1.0f);
    chrome->drawText(label, rect, theme.text, theme.fontSizeBody,
                     DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  if (focused) {
    chrome->drawRoundRect(inflate(rect, 2.5f), kButtonRadius + 2.5f, theme.accent, 2.0f);
  }
}

}

#endif
