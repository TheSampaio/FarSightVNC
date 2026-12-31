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
// Modified for FarSightVNC on 2026-11-12: "+" button (new connection, Lucide icon) right after the tab.
// Modified for FarSightVNC on 2026-11-22: any number of tabs, each with a close button; hit tests return the tab index.
// Modified for FarSightVNC on 2026-12-23: an icon in every tab (the logo on Home), every tab shows its close button, no logo at the left.
// Modified for FarSightVNC on 2026-12-24: theme button (sun/moon) before the minimize button.
// Modified for FarSightVNC on 2026-12-24: pinned tabs are compact (icon only, no close button).
// Modified for FarSightVNC on 2026-12-28: locked tabs (the pinned Home) show a pin instead of the close button.
// Modified for FarSightVNC on 2026-12-30: no locked tabs any more (no pinned Home).
// Modified for FarSightVNC on 2026-12-29: the drop line of a dragged tab (insertionIndex(), setDropIndicator()).
// Modified for FarSightVNC on 2026-12-29: tab groups (a label chip before the first tab, a colored line under the tabs, collapsed groups).
//

#ifndef _TITLE_BAR_H_
#define _TITLE_BAR_H_

#include "TabStripLayout.h"
#include "gui/d2d/ChromeRenderer.h"

#include <string>
#include <vector>

// Parts of the title bar, for hit testing and the hover/pressed state.
enum TitleBarPart
{
  TITLE_BAR_NONE,
  TITLE_BAR_CAPTION,   // Empty space: drags the window.
  TITLE_BAR_TAB,
  TITLE_BAR_TAB_CLOSE, // "x" button of a tab.
  TITLE_BAR_NEW_TAB,   // "+" button: a new Home tab.
  TITLE_BAR_TAB_LIST,  // All tabs, when some are outside the strip.
  TITLE_BAR_THEME,     // Sun/moon button: switches between light and dark.
  TITLE_BAR_GROUP,     // The label chip of a tab group (the tab index is the group's).
  TITLE_BAR_MINIMIZE,
  TITLE_BAR_MAXIMIZE,
  TITLE_BAR_CLOSE
};

// Icon at the left of a tab, before its title.
enum TitleBarTabIcon
{
  TAB_ICON_APP,       // The application logo: the Home tab.
  TAB_ICON_SESSION,   // A Lucide monitor: a session.
  TAB_ICON_SETTINGS,  // A Lucide gear: the Settings tab.
  TAB_ICON_IDLE       // A muted monitor: a pinned tab that is not connected.
};

// A tab group as the title bar shows it: its label chip (label, colors and
// width in DIPs, measured by the shell) and whether it is collapsed.
struct TitleBarGroup
{
  std::wstring label;
  ThemeColor fill;
  ThemeColor text;
  float width;
  bool collapsed;
};

// Title bar drawn by the shell in the top of its client area (custom
// caption): the tab strip (each tab with its icon, title and close button,
// then "+") and the window buttons. It
// keeps the layout, the hover/pressed state and the titles of the tabs; the
// shell turns its parts into hit test codes and commands. Coordinates are in
// DIPs, relative to the client area.
class TitleBar
{
public:
  // No tab: the tab index of the parts that are not a tab.
  static constexpr size_t kNoTab = TabStripLayout::npos;

  TitleBar();

  // Height of the bar in DIPs.
  float height() const;

  // Lays the bar out for a client area width in DIPs.
  void layout(float width);
  // Part under the point. tab, when given, gets the index of the tab for
  // TITLE_BAR_TAB and TITLE_BAR_TAB_CLOSE, else kNoTab.
  TitleBarPart hitTest(float x, float y, size_t *tab = 0) const;
  // Rectangle of the "+" button (DIPs), for its tooltip.
  const D2D1_RECT_F &newTabRect() const { return m_tabs.newTabSlot(); }
  // The theme button: shown or not (it takes no room when hidden), and the
  // effective theme, which picks its icon (the moon switches a light window
  // to dark, the sun a dark one to light). Lays the bar out again.
  void setThemeButton(bool visible, bool dark);
  bool themeButtonVisible() const { return m_showTheme; }
  // Rectangle of the theme button (DIPs; empty when hidden), for its tooltip.
  const D2D1_RECT_F &themeRect() const { return m_theme; }
  // Rectangle of a tab (DIPs; empty when it is not laid out) and the width
  // available to its title.
  const D2D1_RECT_F &tabRect(size_t index) const { return m_tabs.tab(index); }
  float tabLabelWidth(size_t index) const;
  size_t tabCount() const { return m_titles.size(); }
  const std::wstring &tabTitle(size_t index) const { return m_titles[index]; }

  // The tabs (their titles and icons, one TitleBarTabIcon each), which ones
  // are pinned (compact: the icon only, no close button; the title is the
  // tooltip) and the active one; lays the strip out again.
  // Modified for FarSightVNC on 2026-12-30: the tabs with a badge (unseen
  // chat messages), before setTabs().
  void setAttention(const std::vector<bool> &attention) { m_attention = attention; }
  void setTabs(const std::vector<std::wstring> &titles, const std::vector<int> &icons,
               const std::vector<bool> &pinned, size_t active);
  // The groups (before setTabs()): the group of each tab (an index of
  // groups, -1 for none; the tabs of a group are next to each other).
  void setGroups(const std::vector<int> &groupOfTab, const std::vector<TitleBarGroup> &groups);
  // Rectangle of the chip of group (DIPs; empty when it is not shown).
  D2D1_RECT_F groupChipRect(size_t group) const;
  // Hover and pressed parts (tab: the tab of a TITLE_BAR_TAB or
  // TITLE_BAR_TAB_CLOSE part); the setters return true when the state
  // changed (the bar must be repainted).
  bool setHover(TitleBarPart part, size_t tab = kNoTab);
  // Where a tab dragged to x (DIPs) would land: the index of the first
  // visible tab whose middle is right of x, else the count of tabs. hovered,
  // when given, gets the tab under x (kNoTab in a gap or past the tabs).
  size_t insertionIndex(float x, size_t *hovered = 0) const;
  // The tab strip spans from stripLeft() to stripRight() (DIPs).
  float stripLeft() const { return m_stripLeft; }
  float stripRight() const { return m_stripRight; }
  // A line in the strip shows where a dragged tab will land (kNoTab: none).
  // Returns true when it changed.
  bool setDropIndicator(size_t insertion);
  size_t dropIndicator() const { return m_drop; }
  bool setPressed(TitleBarPart part, size_t tab = kNoTab);
  TitleBarPart hover() const { return m_hover; }
  TitleBarPart pressed() const { return m_pressed; }
  size_t hoverTab() const { return m_hoverTab; }
  size_t pressedTab() const { return m_pressedTab; }

  // Paints the whole bar. active: the window is active (inactive bars use
  // muted text); maximized selects the restore glyph.
  void paint(ChromeRenderer *renderer, bool active, bool maximized) const;

private:
  void paintCaptionButton(ChromeRenderer *renderer, TitleBarPart part, wchar_t icon,
                          const wchar_t *placeholder, bool active) const;
  void paintStripButton(ChromeRenderer *renderer, TitleBarPart part, int iconId,
                        wchar_t iconGlyph, const wchar_t *fallback, bool active) const;
  void paintThemeButton(ChromeRenderer *renderer, bool active) const;
  void paintTab(ChromeRenderer *renderer, size_t index, bool active, float line) const;
  // The chips of the groups and the line under their tabs.
  void paintGroups(ChromeRenderer *renderer) const;
  // The label of a tab ends before its close button.
  D2D1_RECT_F tabLabelRect(size_t index) const;
  void layoutTabs();
  // Background of a button for its hover/pressed state, or false (none).
  bool buttonBackground(TitleBarPart part, ThemeColor *color) const;
  const D2D1_RECT_F &partRect(TitleBarPart part) const;

  float m_width;
  // Horizontal extent of the tab strip, from layout().
  float m_stripLeft;
  float m_stripRight;
  TabStripLayout m_tabs;
  D2D1_RECT_F m_tabList = {};
  D2D1_RECT_F m_theme;
  bool m_showTheme;
  bool m_dark;
  D2D1_RECT_F m_minimize;
  D2D1_RECT_F m_maximize;
  D2D1_RECT_F m_close;
  D2D1_RECT_F m_empty;
  std::vector<std::wstring> m_titles;
  std::vector<int> m_icons;
  std::vector<bool> m_pinned;
  std::vector<bool> m_attention;
  std::vector<int> m_groupOf;
  std::vector<TitleBarGroup> m_groups;
  size_t m_activeTab;
  TitleBarPart m_hover;
  size_t m_hoverTab;
  TitleBarPart m_pressed;
  size_t m_pressedTab;
  size_t m_drop;
};

#endif
