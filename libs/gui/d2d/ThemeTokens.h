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
  // Home page (v1.9.0) and window chrome.
  ThemeColor titleBar;     // Background of the title bar (the tab strip).
  ThemeColor sidebar;      // Navigation panel of the Home page.
  ThemeColor sidebarBorder; // Its right edge and the dividers in it.
  ThemeColor statusBar;    // Footer of the Home page, under the panel and the content.
  ThemeColor card;         // Favorite cards and the rows of the Recent table.
  ThemeColor tableHeader;  // Header row of the Recent table.
  ThemeColor rowHover;     // A hovered row of the Recent table.
  ThemeColor control;      // Small icon buttons on a card or a section header.
  ThemeColor navSelected;  // Selected entry of the navigation panel.
  ThemeColor navSelectedText;
  ThemeColor offlineSurface; // Background of an "Offline" chip.
  ThemeColor offlineDot;   // Its dot, and the dot of an offline row.
  ThemeColor link;         // Text links ("See All").
  ThemeColor switchOff;    // Track of a switch that is off.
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

// Light palette: cool slate grays (the v1.9.0 reference design) with the
// FarSight brand blue as the accent (white on accent 5.8:1). The text
// pairs of the pages are at least 4.5:1 (ThemeContrastTest.cpp).
inline constexpr ThemeTokens kLightTheme = {
  .background     = 0xF6F8FB,
  .surface        = 0xEBEFF5,
  .field          = 0xFBFCFE,
  .border         = 0xDCE2EA,
  .text           = 0x111827,
  .mutedText      = 0x5B6472,
  .accent         = 0x015BE5,
  .accentHover    = 0x014FCB,
  .accentPressed  = 0x0130A1,
  .accentText     = 0xFFFFFF,
  .hover          = 0xE3E8EF,
  .closeHover     = 0xE81123,
  .closeHoverText = 0xFFFFFF,
  .pressed        = 0xD5DCE5,
  .closePressed   = 0xF1707A,
  .selected       = 0xDCE8FF,
  .selectedHover  = 0xC9DBFF,
  .selectedPressed = 0xB0CBFF,
  .selectedText   = 0x014FCB,
  .disabledText   = 0x9CA3AF,
  .accentDisabled     = 0xB3CDF8,
  .accentDisabledText = 0xFFFFFF,
  .headerWash     = 0xEAF1FF,
  .success        = 0x157A3A,
  .successSurface = 0xDCF3E3,
  .danger         = 0xDC2626,
  .dangerSurface  = 0xFEE2E2,
  .tabInactive      = 0xD9DFE8,
  .tabInactiveHover = 0xCED6E1,
  .tabInactiveText  = 0x4B5563,
  .titleBar        = 0xE5EAF2,
  .sidebar         = 0xEBEFF6,
  .sidebarBorder   = 0xDCE2EA,
  .statusBar       = 0xE8EDF4,
  .card            = 0xFCFDFE,
  .tableHeader     = 0xEDF1F7,
  .rowHover        = 0xF1F5FA,
  .control         = 0xF3F6FA,
  .navSelected     = 0xC8DBFB,
  .navSelectedText = 0x0A4CC4,
  .offlineSurface  = 0xE4E9EF,
  .offlineDot      = 0x8A94A3,
  .link            = 0x015BE5,
  .switchOff       = 0xC3CAD4,
  .cardShadowOpacity = 0.06f,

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

// Dark palette: blue-tinted slate (the v1.9.0 reference design), the same
// sizes and typography. The accent is a lighter brand blue: white on it
// 4.6:1. The text pairs of the pages are at least 4.5:1.
inline constexpr ThemeTokens kDarkTheme = {
  .background     = 0x161B23,
  .surface        = 0x1F2430,
  .field          = 0x1B202A,
  .border         = 0x313844,
  .text           = 0xE9ECF1,
  .mutedText      = 0x9BA5B4,
  .accent         = 0x1F6FEB,
  .accentHover    = 0x1863DC,
  .accentPressed  = 0x0F55C8,
  .accentText     = 0xFFFFFF,
  .hover          = 0x2A303C,
  .closeHover     = 0xE81123,
  .closeHoverText = 0xFFFFFF,
  .pressed        = 0x353C49,
  .closePressed   = 0xF1707A,
  .selected       = 0x15325F,
  .selectedHover  = 0x1B3D72,
  .selectedPressed = 0x224887,
  .selectedText   = 0x9CC2FF,
  .disabledText   = 0x586172,
  .accentDisabled     = 0x172C4F,
  .accentDisabledText = 0x6F86AD,
  .headerWash     = 0x14203A,
  .success        = 0x4ADE80,
  .successSurface = 0x1C3A2A,
  .danger         = 0xF87171,
  .dangerSurface  = 0x3B1C1C,
  .tabInactive      = 0x232934,
  .tabInactiveHover = 0x2C3340,
  .tabInactiveText  = 0xA3ACBA,
  .titleBar        = 0x12161E,
  .sidebar         = 0x0F141D,
  .sidebarBorder   = 0x222833,
  .statusBar       = 0x1A1F29,
  .card            = 0x1E232D,
  .tableHeader     = 0x212731,
  .rowHover        = 0x1E2430,
  .control         = 0x2A303B,
  .navSelected     = 0x123D82,
  .navSelectedText = 0xFFFFFF,
  .offlineSurface  = 0x2F3641,
  .offlineDot      = 0x7D8697,
  .link            = 0x4C8DFF,
  .switchOff       = 0x3A414D,
  .cardShadowOpacity = 0.35f,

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
