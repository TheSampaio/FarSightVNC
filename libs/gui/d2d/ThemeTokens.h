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

#ifndef _THEME_TOKENS_H_
#define _THEME_TOKENS_H_

// Color as 0xRRGGBB (the layout of D2D1::ColorF(UINT32)), always opaque.
typedef unsigned int ThemeColor;

// Design tokens of the window chrome drawn with Direct2D (title bar, toolbar,
// pages). Sizes are in DIPs (1/96 inch); the renderer scales them to the DPI
// of the window. There is a light and a dark palette; Theme::tokens()
// (gui/d2d/Theme.h) gives the one in use.
struct ThemeTokens
{
  // Colors.
  ThemeColor background;   // Window and page background.
  ThemeColor surface;      // Title bar, toolbar, cards.
  ThemeColor field;        // Background of a native input or a drawn field box.
  ThemeColor border;       // Separators and outlines.
  ThemeColor text;         // Primary text and glyphs.
  ThemeColor mutedText;    // Secondary text, disabled glyphs.
  ThemeColor accent;       // Selection, focus, primary button.
  ThemeColor accentHover;  // Primary button hovered.
  ThemeColor accentPressed; // Primary button pressed.
  ThemeColor accentText;   // Text on the accent color.
  ThemeColor hover;        // Background of a hovered button.
  ThemeColor closeHover;   // Background of the hovered close button.
  ThemeColor closeHoverText;
  ThemeColor pressed;      // Background of a pressed button.
  ThemeColor closePressed; // Background of the pressed close button.
  ThemeColor selected;     // Subtle background of a toggle that is on.
  ThemeColor selectedHover;
  ThemeColor selectedPressed;
  ThemeColor selectedText; // Glyph of a toggle that is on.
  ThemeColor disabledText; // Glyph of a disabled button.
  ThemeColor accentDisabled;     // Primary button disabled: a pale brand tint, not gray.
  ThemeColor accentDisabledText; // Its label.
  ThemeColor headerWash;   // Top of the header band of a page, fading to background.
  ThemeColor success;      // "Online": text and dot.
  ThemeColor successSurface; // Background of an "Online" chip.
  ThemeColor danger;       // Error text (wrong password) and error icons.
  ThemeColor dangerSurface; // Tile behind an error icon.
  ThemeColor tabInactive;      // Tab of the title bar that is not the active one.
  ThemeColor tabInactiveHover; // The same, hovered.
  ThemeColor tabInactiveText;  // Its label (4.5:1 on tabInactive).
  float cardShadowOpacity; // Soft shadow under the cards of a page.

  // FarSight brand: the blues of the logo (assets/images/logo-far-sigh-vnc.png),
  // the same in both palettes. The brand panel of the Home page is a vertical
  // gradient from brandGradientTop to brandGradientBottom with brandText (and
  // brandMutedText, at least 4.5:1 on the lightest end) on it; a hovered or
  // pressed part of the panel is brandHover drawn over it at the opacity
  // given, so the gradient shows through.
  ThemeColor brandGradientTop;
  ThemeColor brandGradientBottom;
  ThemeColor brandText;
  ThemeColor brandMutedText;
  ThemeColor brandHover;
  float brandHoverOpacity;
  float brandPressedOpacity;

  // Shapes and sizes, in DIPs.
  float cornerRadius;
  float titleBarHeight;
  float toolbarHeight;
  float buttonSize;        // Square buttons of the title bar and toolbar.
  float glyphSize;
  float spacingSmall;
  float spacing;
  float spacingLarge;

  // Typography (sizes in DIPs).
  const wchar_t *fontFamily;
  float fontSizeSmall;
  float fontSizeBody;
  float fontSizeTitle;
};

// Neutral, modern light palette with the FarSight brand blue as the accent
// (white on accent 5.8:1, accent on white 5.8:1).
inline constexpr ThemeTokens kLightTheme = {
  .background     = 0xFFFFFF,
  .surface        = 0xF4F4F5,
  .field          = 0xFFFFFF,
  .border         = 0xE4E4E7,
  .text           = 0x18181B,
  .mutedText      = 0x71717A,
  .accent         = 0x015BE5,
  .accentHover    = 0x014FCB,
  .accentPressed  = 0x0130A1,
  .accentText     = 0xFFFFFF,
  .hover          = 0xE4E4E7,
  .closeHover     = 0xE81123,
  .closeHoverText = 0xFFFFFF,
  .pressed        = 0xD4D4D8,
  .closePressed   = 0xF1707A,
  .selected       = 0xDCE8FF,
  .selectedHover  = 0xC3D7FF,
  .selectedPressed = 0xA3C2FF,
  .selectedText   = 0x014FCB,
  .disabledText   = 0xA1A1AA,
  .accentDisabled     = 0xB3CDF8,
  .accentDisabledText = 0xFFFFFF,
  .headerWash     = 0xEAF1FF,
  .success        = 0x15803D,
  .successSurface = 0xDCFCE7,
  .danger         = 0xDC2626,
  .dangerSurface  = 0xFEE2E2,
  .tabInactive      = 0xE9E9EC,
  .tabInactiveHover = 0xDEDEE2,
  .tabInactiveText  = 0x606068,
  .cardShadowOpacity = 0.10f,

  .brandGradientTop    = 0x015BE5,
  .brandGradientBottom = 0x011064,
  .brandText           = 0xFFFFFF,
  .brandMutedText      = 0xDCE6FF,
  .brandHover          = 0xFFFFFF,
  .brandHoverOpacity   = 0.12f,
  .brandPressedOpacity = 0.20f,

  .cornerRadius   = 6.0f,
  .titleBarHeight = 40.0f,
  .toolbarHeight  = 36.0f,
  .buttonSize     = 28.0f,
  .glyphSize      = 16.0f,
  .spacingSmall   = 4.0f,
  .spacing        = 8.0f,
  .spacingLarge   = 16.0f,

  .fontFamily     = L"Segoe UI",
  .fontSizeSmall  = 12.0f,
  .fontSizeBody   = 14.0f,
  .fontSizeTitle  = 16.0f,
};

// Neutral, modern dark palette: the same sizes and typography, other colors.
// The accent is a lighter brand blue: white on it 4.6:1, as a focus ring
// 3.8:1 on the background and 3.2:1 on surfaces.
inline constexpr ThemeTokens kDarkTheme = {
  .background     = 0x18181B,
  .surface        = 0x27272A,
  .field          = 0x27272A,
  .border         = 0x3F3F46,
  .text           = 0xFAFAFA,
  .mutedText      = 0xA1A1AA,
  .accent         = 0x1F6FEB,
  .accentHover    = 0x1863DC,
  .accentPressed  = 0x0F55C8,
  .accentText     = 0xFFFFFF,
  .hover          = 0x3F3F46,
  .closeHover     = 0xE81123,
  .closeHoverText = 0xFFFFFF,
  .pressed        = 0x52525B,
  .closePressed   = 0xF1707A,
  .selected       = 0x0B2E73,
  .selectedHover  = 0x123B8A,
  .selectedPressed = 0x1A4AA8,
  .selectedText   = 0x9CC2FF,
  .disabledText   = 0x52525B,
  .accentDisabled     = 0x172C4F,
  .accentDisabledText = 0x6F86AD,
  .headerWash     = 0x14203A,
  .success        = 0x4ADE80,
  .successSurface = 0x12321F,
  .danger         = 0xF87171,
  .dangerSurface  = 0x3B1C1C,
  .tabInactive      = 0x303036,
  .tabInactiveHover = 0x3A3A41,
  .tabInactiveText  = 0xA1A1AA,
  .cardShadowOpacity = 0.45f,

  .brandGradientTop    = 0x015BE5,
  .brandGradientBottom = 0x011064,
  .brandText           = 0xFFFFFF,
  .brandMutedText      = 0xDCE6FF,
  .brandHover          = 0xFFFFFF,
  .brandHoverOpacity   = 0.12f,
  .brandPressedOpacity = 0.20f,

  .cornerRadius   = 6.0f,
  .titleBarHeight = 40.0f,
  .toolbarHeight  = 36.0f,
  .buttonSize     = 28.0f,
  .glyphSize      = 16.0f,
  .spacingSmall   = 4.0f,
  .spacing        = 8.0f,
  .spacingLarge   = 16.0f,

  .fontFamily     = L"Segoe UI",
  .fontSizeSmall  = 12.0f,
  .fontSizeBody   = 14.0f,
  .fontSizeTitle  = 16.0f,
};

#endif
