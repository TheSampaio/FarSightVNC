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
// Modified for FarSightVNC on 2026-11-12: the application icon (IDI_APPICON) is the logo of the bar.
// Modified for FarSightVNC on 2026-11-23: any number of tabs, each with a close button; hit tests return the tab index.
// Modified for FarSightVNC on 2026-12-23: the logo moves into the Home tab; session and Settings tabs have a Lucide icon; every tab shows its close button.
// Modified for FarSightVNC on 2026-12-24: theme button (Lucide sun/moon) before the minimize button.
// Modified for FarSightVNC on 2026-12-24: pinned tabs are compact (icon only, no close button).
// Modified for FarSightVNC on 2026-12-28: locked tabs (the pinned Home) show a pin instead of the close button.
// Modified for FarSightVNC on 2026-12-30: no locked tabs any more (no pinned Home): every tab has its close button.
//

#include "TitleBar.h"

#include "gui/d2d/Theme.h"

#include "../resource.h"

namespace {

// Sizes in DIPs. The window buttons follow the Windows 11 caption buttons.
const float kCaptionButtonWidth = 46.0f;
// The theme button is narrower than the window buttons: it belongs to the
// application, not to the window.
const float kThemeButtonWidth = 40.0f;
const float kThemeIconSize = 16.0f;
// Icon of a tab and the space after it.
const float kTabIconSize = 16.0f;
const float kTabIconGap = 8.0f;
const float kTabPadding = 10.0f;
// Room left of the first tab.
const float kStripInset = TabStripLayout::kStripInset;
const float kTabVerticalMargin = 5.0f;
const float kCaptionGlyphSize = 10.0f;
const float kNewTabIconSize = 16.0f;
const float kCloseIconSize = 12.0f;

// Codepoints of Segoe Fluent Icons / Segoe MDL2 Assets. The icon phase
// replaces them with Lucide icons.
const wchar_t kGlyphMinimize = 0xE921;
const wchar_t kGlyphMaximize = 0xE922;
const wchar_t kGlyphRestore = 0xE923;
const wchar_t kGlyphClose = 0xE8BB;
// Fallback of the Lucide "plus" icon (Windows 10 before 1703).
const wchar_t kGlyphAdd = 0xE710;
// Fallback of the Lucide "x" icon of a tab: the glyph of the window close
// button.
const wchar_t kGlyphTabClose = 0xE8BB;
// Fallbacks of the Lucide icons of the tabs.
const wchar_t kGlyphMonitor = 0xE7F4;
const wchar_t kGlyphSettings = 0xE713;
// Fallbacks of the Lucide sun and moon (Brightness, QuietHours).
const wchar_t kGlyphSun = 0xE706;
const wchar_t kGlyphMoon = 0xE708;

bool contains(const D2D1_RECT_F &rect, float x, float y)
{
  return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

}

TitleBar::TitleBar()
: m_width(0.0f),
  m_stripLeft(0.0f),
  m_stripRight(0.0f),
  m_theme(D2D1::RectF()),
  m_showTheme(true),
  m_dark(false),
  m_minimize(D2D1::RectF()),
  m_maximize(D2D1::RectF()),
  m_close(D2D1::RectF()),
  m_empty(D2D1::RectF()),
  m_activeTab(0),
  m_hover(TITLE_BAR_NONE),
  m_hoverTab(kNoTab),
  m_pressed(TITLE_BAR_NONE),
  m_pressedTab(kNoTab),
  m_drop(kNoTab)
{
}

float TitleBar::height() const
{
  return currentTheme().titleBarHeight;
}

void TitleBar::layout(float width)
{
  const ThemeTokens &theme = currentTheme();
  float h = height();
  m_width = width;

  m_close = D2D1::RectF(width - kCaptionButtonWidth, 0.0f, width, h);
  m_maximize = D2D1::RectF(m_close.left - kCaptionButtonWidth, 0.0f, m_close.left, h);
  m_minimize = D2D1::RectF(m_maximize.left - kCaptionButtonWidth, 0.0f, m_maximize.left, h);
  float buttonsLeft = m_minimize.left;
  m_theme = D2D1::RectF();
  if (m_showTheme) {
    m_theme = D2D1::RectF(m_minimize.left - kThemeButtonWidth, 0.0f, m_minimize.left, h);
    buttonsLeft = m_theme.left;
  }

  m_stripLeft = kStripInset;
  m_stripRight = buttonsLeft - theme.spacing;
  if (m_stripRight < m_stripLeft) {
    m_stripRight = m_stripLeft;
  }
  layoutTabs();
}

void TitleBar::setThemeButton(bool visible, bool dark)
{
  m_dark = dark;
  if (visible == m_showTheme) {
    return;
  }
  m_showTheme = visible;
  if (!visible && (m_hover == TITLE_BAR_THEME || m_pressed == TITLE_BAR_THEME)) {
    m_hover = TITLE_BAR_NONE;
    m_pressed = TITLE_BAR_NONE;
  }
  layout(m_width);
}

void TitleBar::layoutTabs()
{
  // A chip before the first tab of each group; the tabs of a collapsed group
  // are hidden.
  size_t count = m_titles.size();
  std::vector<float> chips(count, 0.0f);
  std::vector<bool> hidden(count, false);
  for (size_t i = 0; i < count && i < m_groupOf.size(); i++) {
    int group = m_groupOf[i];
    if (group < 0 || static_cast<size_t>(group) >= m_groups.size()) {
      continue;
    }
    if (i == 0 || m_groupOf[i - 1] != group) {
      chips[i] = m_groups[group].width;
    }
    hidden[i] = m_groups[group].collapsed;
  }
  float bottom = height() - kTabVerticalMargin;
  auto layout = [&](float right) {
    m_tabs.layout(m_stripLeft, right, kTabVerticalMargin, bottom, count,
                  count == 0 ? TabStripLayout::npos : m_activeTab, &m_pinned, &chips, &hidden);
  };
  m_tabList = D2D1::RectF();
  layout(m_stripRight);
  constexpr float listWidth = 32.0f;
  for (size_t i = 0; i < count; ++i) {
    if (!hidden[i] && !m_tabs.isVisible(i)) {
      float left = (std::max)(m_stripLeft, m_stripRight - listWidth);
      m_tabList = D2D1::RectF(left, kTabVerticalMargin, m_stripRight, bottom);
      layout(left);
      break;
    }
  }
}

void TitleBar::setGroups(const std::vector<int> &groupOfTab, const std::vector<TitleBarGroup> &groups)
{
  m_groupOf = groupOfTab;
  m_groups = groups;
}

D2D1_RECT_F TitleBar::groupChipRect(size_t group) const
{
  for (size_t i = 0; i < m_tabs.count() && i < m_groupOf.size(); i++) {
    if (m_groupOf[i] == static_cast<int>(group) && m_tabs.hasChip(i)) {
      return m_tabs.chip(i);
    }
  }
  return D2D1::RectF();
}

void TitleBar::setTabs(const std::vector<std::wstring> &titles, const std::vector<int> &icons,
                      const std::vector<bool> &pinned, size_t active)
{
  m_titles = titles;
  m_icons = icons;
  m_icons.resize(m_titles.size(), TAB_ICON_SESSION);
  m_pinned = pinned;
  m_pinned.resize(m_titles.size(), false);
  m_activeTab = active;
  if (m_hoverTab != kNoTab && m_hoverTab >= m_titles.size()) {
    m_hoverTab = kNoTab;
    m_hover = TITLE_BAR_NONE;
  }
  if (m_pressedTab != kNoTab && m_pressedTab >= m_titles.size()) {
    m_pressedTab = kNoTab;
    m_pressed = TITLE_BAR_NONE;
  }
  layoutTabs();
}

float TitleBar::tabLabelWidth(size_t index) const
{
  // A pinned tab shows no title: its tooltip always does.
  if (index >= m_tabs.count() || !m_tabs.isVisible(index) || m_tabs.isCompact(index)) {
    return 0.0f;
  }
  D2D1_RECT_F label = tabLabelRect(index);
  return label.right > label.left ? label.right - label.left : 0.0f;
}

D2D1_RECT_F TitleBar::tabLabelRect(size_t index) const
{
  const ThemeTokens &theme = currentTheme();
  const D2D1_RECT_F &tab = m_tabs.tab(index);
  D2D1_RECT_F close = m_tabs.closeButton(index);
  return D2D1::RectF(tab.left + kTabPadding + kTabIconSize + kTabIconGap, tab.top,
                     close.left - theme.spacingSmall / 2.0f, tab.bottom);
}

TitleBarPart TitleBar::hitTest(float x, float y, size_t *tab) const
{
  if (tab != 0) {
    *tab = kNoTab;
  }
  if (y < 0.0f || y >= height() || x < 0.0f || x >= m_width) {
    return TITLE_BAR_NONE;
  }
  if (contains(m_close, x, y)) {
    return TITLE_BAR_CLOSE;
  }
  if (contains(m_maximize, x, y)) {
    return TITLE_BAR_MAXIMIZE;
  }
  if (contains(m_minimize, x, y)) {
    return TITLE_BAR_MINIMIZE;
  }
  if (m_showTheme && contains(m_theme, x, y)) {
    return TITLE_BAR_THEME;
  }
  size_t chipTab = m_tabs.chipAt(x, y);
  if (chipTab != TabStripLayout::npos && chipTab < m_groupOf.size() && m_groupOf[chipTab] >= 0) {
    if (tab != 0) {
      *tab = static_cast<size_t>(m_groupOf[chipTab]);
    }
    return TITLE_BAR_GROUP;
  }
  size_t index = m_tabs.tabAt(x, y);
  if (index != TabStripLayout::npos) {
    if (tab != 0) {
      *tab = index;
    }
    return m_tabs.isOnClose(index, x, y) ? TITLE_BAR_TAB_CLOSE : TITLE_BAR_TAB;
  }
  if (contains(m_tabList, x, y)) {
    return TITLE_BAR_TAB_LIST;
  }
  if (contains(m_tabs.newTabSlot(), x, y)) {
    return TITLE_BAR_NEW_TAB;
  }
  return TITLE_BAR_CAPTION;
}

namespace {

bool isTabPart(TitleBarPart part)
{
  return part == TITLE_BAR_TAB || part == TITLE_BAR_TAB_CLOSE || part == TITLE_BAR_GROUP;
}

}

bool TitleBar::setHover(TitleBarPart part, size_t tab)
{
  if (!isTabPart(part)) {
    tab = kNoTab;
  }
  if (part == m_hover && tab == m_hoverTab) {
    return false;
  }
  m_hover = part;
  m_hoverTab = tab;
  return true;
}

size_t TitleBar::insertionIndex(float x, size_t *hovered) const
{
  if (hovered != 0) {
    *hovered = kNoTab;
  }
  size_t count = m_tabs.count();
  for (size_t i = 0; i < count; i++) {
    if (!m_tabs.isVisible(i)) {
      continue;
    }
    const D2D1_RECT_F &rect = m_tabs.tab(i);
    if (hovered != 0 && x >= rect.left && x < rect.right) {
      *hovered = i;
    }
    if (x < (rect.left + rect.right) / 2.0f) {
      return i;
    }
  }
  return count;
}

bool TitleBar::setDropIndicator(size_t insertion)
{
  if (insertion == m_drop) {
    return false;
  }
  m_drop = insertion;
  return true;
}

bool TitleBar::setPressed(TitleBarPart part, size_t tab)
{
  if (!isTabPart(part)) {
    tab = kNoTab;
  }
  if (part == m_pressed && tab == m_pressedTab) {
    return false;
  }
  m_pressed = part;
  m_pressedTab = tab;
  return true;
}

const D2D1_RECT_F &TitleBar::partRect(TitleBarPart part) const
{
  switch (part) {
  case TITLE_BAR_MINIMIZE:
    return m_minimize;
  case TITLE_BAR_MAXIMIZE:
    return m_maximize;
  case TITLE_BAR_CLOSE:
    return m_close;
  case TITLE_BAR_NEW_TAB:
    return m_tabs.newTabSlot();
  case TITLE_BAR_TAB_LIST:
    return m_tabList;
  case TITLE_BAR_THEME:
    return m_theme;
  default:
    return m_empty;
  }
}

bool TitleBar::buttonBackground(TitleBarPart part, ThemeColor *color) const
{
  const ThemeTokens &theme = currentTheme();
  // A pressed button shows its pressed color only while the pointer is
  // still over it, like the native buttons.
  bool pressed = m_pressed == part && m_hover == part;
  bool hover = m_pressed == TITLE_BAR_NONE ? m_hover == part : pressed;
  if (part == TITLE_BAR_CLOSE) {
    if (pressed) {
      *color = theme.closePressed;
      return true;
    }
    if (hover) {
      *color = theme.closeHover;
      return true;
    }
    return false;
  }
  if (pressed) {
    *color = theme.pressed;
    return true;
  }
  if (hover) {
    *color = theme.hover;
    return true;
  }
  return false;
}

void TitleBar::paintCaptionButton(ChromeRenderer *renderer, TitleBarPart part, wchar_t icon,
                                  const wchar_t *placeholder, bool active) const
{
  const ThemeTokens &theme = currentTheme();
  const D2D1_RECT_F &rect = partRect(part);
  ThemeColor background;
  ThemeColor glyph = active ? theme.text : theme.mutedText;
  bool highlighted = buttonBackground(part, &background);
  if (highlighted) {
    renderer->fillRect(rect, background);
    if (part == TITLE_BAR_CLOSE) {
      glyph = theme.closeHoverText;
    }
  }
  if (!renderer->drawIconGlyph(icon, rect, glyph, kCaptionGlyphSize)) {
    renderer->drawText(placeholder, rect, glyph, theme.fontSizeSmall,
                       DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
}

void TitleBar::paintStripButton(ChromeRenderer *renderer, TitleBarPart part, int iconId,
                               wchar_t iconGlyph, const wchar_t *fallback, bool active) const
{
  const ThemeTokens &theme = currentTheme();
  const D2D1_RECT_F &rect = partRect(part);
  if (rect.right - rect.left <= 0.0f) {
    return;
  }
  ThemeColor background;
  if (buttonBackground(part, &background)) {
    renderer->fillRoundRect(rect, theme.cornerRadius, background);
  }
  ThemeColor glyph = active ? theme.text : theme.mutedText;
  float cx = (rect.left + rect.right) / 2.0f;
  float cy = (rect.top + rect.bottom) / 2.0f;
  float half = kNewTabIconSize / 2.0f;
  D2D1_RECT_F icon = D2D1::RectF(cx - half, cy - half, cx + half, cy + half);
  if (!renderer->drawSvgIcon(iconId, icon, glyph) &&
      !renderer->drawIconGlyph(iconGlyph, rect, glyph, kNewTabIconSize - 2.0f)) {
    renderer->drawGlyph(fallback, rect, glyph);
  }
}

void TitleBar::paintThemeButton(ChromeRenderer *renderer, bool active) const
{
  if (!m_showTheme) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  ThemeColor background;
  if (buttonBackground(TITLE_BAR_THEME, &background)) {
    renderer->fillRect(m_theme, background);
  }
  ThemeColor glyph = active ? theme.text : theme.mutedText;
  float cx = (m_theme.left + m_theme.right) / 2.0f;
  float cy = (m_theme.top + m_theme.bottom) / 2.0f;
  float half = kThemeIconSize / 2.0f;
  D2D1_RECT_F icon = D2D1::RectF(cx - half, cy - half, cx + half, cy + half);
  // The theme the click switches to: the sun in a dark window, the moon in
  // a light one.
  if (!renderer->drawSvgIcon(m_dark ? IDR_LUCIDE_SUN : IDR_LUCIDE_MOON, icon, glyph) &&
      !renderer->drawIconGlyph(m_dark ? kGlyphSun : kGlyphMoon, m_theme, glyph,
                               kThemeIconSize - 2.0f)) {
    renderer->drawGlyph(m_dark ? L"\x263C" : L"\x263E", m_theme, glyph);
  }
}

void TitleBar::paintTab(ChromeRenderer *renderer, size_t index, bool active, float line) const
{
  const ThemeTokens &theme = currentTheme();
  if (!m_tabs.isVisible(index)) {
    return;
  }
  const D2D1_RECT_F &tab = m_tabs.tab(index);
  bool selected = index == m_activeTab;
  bool hovered = m_hoverTab == index && (m_hover == TITLE_BAR_TAB || m_hover == TITLE_BAR_TAB_CLOSE);
  if (selected) {
    renderer->fillRoundRect(tab, theme.cornerRadius, theme.background);
    renderer->drawRoundRect(tab, theme.cornerRadius, theme.border, line);
  } else {
    // An inactive tab has a fill of its own, so it does not vanish into the
    // title bar.
    renderer->fillRoundRect(tab, theme.cornerRadius, hovered ? theme.tabInactiveHover : theme.tabInactive);
  }
  ThemeColor text = (selected && active) || hovered ? theme.text
                    : selected ? theme.mutedText : theme.tabInactiveText;
  // The icon: the logo on Home, a monitor on a session (brand blue while the
  // window is active; muted on a pinned tab that is not connected), a gear
  // on Settings. A pinned tab shows only its icon, centered.
  bool compact = m_tabs.isCompact(index);
  float cy = (tab.top + tab.bottom) / 2.0f;
  float iconLeft = compact ? (tab.left + tab.right - kTabIconSize) / 2.0f : tab.left + kTabPadding;
  D2D1_RECT_F iconBox = D2D1::RectF(iconLeft, cy - kTabIconSize / 2.0f, iconLeft + kTabIconSize,
                                    cy + kTabIconSize / 2.0f);
  if (compact || iconBox.right < m_tabs.closeButton(index).left) {
    int kind = index < m_icons.size() ? m_icons[index] : TAB_ICON_SESSION;
    if (kind == TAB_ICON_APP) {
      if (!renderer->drawIconResource(IDI_APPICON, iconBox)) {
        renderer->fillRoundRect(iconBox, theme.cornerRadius - 2.0f, theme.accent);
      }
    } else {
      bool session = kind == TAB_ICON_SESSION || kind == TAB_ICON_IDLE;
      ThemeColor color = kind == TAB_ICON_SESSION && active ? theme.accent
                         : kind == TAB_ICON_IDLE ? theme.mutedText : text;
      if (!renderer->drawSvgIcon(session ? IDR_LUCIDE_MONITOR : IDR_LUCIDE_SETTINGS, iconBox,
                                 color)) {
        renderer->drawIconGlyph(session ? kGlyphMonitor : kGlyphSettings, iconBox, color,
                                kTabIconSize - 2.0f);
      }
    }
  }
  // Modified for FarSightVNC on 2026-12-30: a red dot on the icon of a tab
  // with unseen chat messages.
  if (index < m_attention.size() && m_attention[index]) {
    D2D1_POINT_2F center = D2D1::Point2F(iconBox.right - 1.0f, iconBox.top + 1.0f);
    renderer->fillEllipse(center, 4.5f, 4.5f, selected ? theme.background : theme.tabInactive);
    renderer->fillEllipse(center, 3.5f, 3.5f, theme.danger);
  }
  if (compact) {
    return;
  }
  D2D1_RECT_F label = tabLabelRect(index);
  if (label.right > label.left) {
    renderer->drawText(m_titles[index].c_str(), label, text, theme.fontSizeSmall + 1.0f);
  }
  // Close button, on every tab: its background follows its own hover and
  // pressed state.
  D2D1_RECT_F close = m_tabs.closeButton(index);
  bool overClose = hovered && m_hover == TITLE_BAR_TAB_CLOSE;
  bool pressedClose = m_pressed == TITLE_BAR_TAB_CLOSE && m_pressedTab == index;
  if (pressedClose && overClose) {
    renderer->fillRoundRect(close, theme.cornerRadius - 2.0f, theme.pressed);
  } else if (overClose && m_pressed == TITLE_BAR_NONE) {
    renderer->fillRoundRect(close, theme.cornerRadius - 2.0f, theme.selectedHover);
  }
  float cx = (close.left + close.right) / 2.0f;
  float half = kCloseIconSize / 2.0f;
  D2D1_RECT_F icon = D2D1::RectF(cx - half, cy - half, cx + half, cy + half);
  if (!renderer->drawSvgIcon(IDR_LUCIDE_X, icon, text) &&
      !renderer->drawIconGlyph(kGlyphTabClose, close, text, kCloseIconSize - 2.0f)) {
    renderer->drawGlyph(L"\x2715", close, text);
  }
}

void TitleBar::paintGroups(ChromeRenderer *renderer) const
{
  const ThemeTokens &theme = currentTheme();
  float bottom = height() - kTabVerticalMargin;
  for (size_t i = 0; i < m_tabs.count() && i < m_groupOf.size(); i++) {
    int group = m_groupOf[i];
    if (group < 0 || static_cast<size_t>(group) >= m_groups.size() || !m_tabs.hasChip(i)) {
      continue;
    }
    const TitleBarGroup &info = m_groups[group];
    D2D1_RECT_F chip = m_tabs.chip(i);
    bool hot = m_hover == TITLE_BAR_GROUP && m_hoverTab == static_cast<size_t>(group);
    D2D1_RECT_F pill = D2D1::RectF(chip.left, chip.top + 3.0f, chip.right, chip.bottom - 3.0f);
    renderer->fillRoundRect(pill, (pill.bottom - pill.top) / 2.0f, info.fill, hot ? 0.85f : 1.0f);
    if (info.label.empty()) {
      renderer->fillEllipse(D2D1::Point2F((pill.left + pill.right) / 2.0f, (pill.top + pill.bottom) / 2.0f),
                            3.0f, 3.0f, info.text);
    } else {
      renderer->drawText(info.label.c_str(), D2D1::RectF(pill.left + 8.0f, pill.top, pill.right - 8.0f, pill.bottom),
                         info.text, theme.fontSizeSmall, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                         DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    if (info.collapsed) {
      continue;
    }
    // The line of the group, from its chip to its last visible tab.
    float right = chip.right;
    for (size_t j = i; j < m_tabs.count() && j < m_groupOf.size() && m_groupOf[j] == group; j++) {
      if (m_tabs.isVisible(j)) {
        right = m_tabs.tab(j).right;
      }
    }
    renderer->fillRoundRect(D2D1::RectF(chip.left + 4.0f, bottom - 1.0f, right - 4.0f, bottom + 1.0f), 1.0f,
                            info.fill);
  }
}

void TitleBar::paint(ChromeRenderer *renderer, bool active, bool maximized) const
{
  const ThemeTokens &theme = currentTheme();
  float h = height();
  renderer->fillRect(D2D1::RectF(0.0f, 0.0f, m_width, h), theme.titleBar);
  // Separator between the bar and the content, one pixel thick.
  float line = renderer->pixelsToDips(1);
  renderer->fillRect(D2D1::RectF(0.0f, h - line, m_width, h), theme.border);

  for (size_t i = 0; i < m_tabs.count(); i++) {
    paintTab(renderer, i, active, line);
  }
  paintGroups(renderer);

  // Where a dragged tab will land: an accent line in the gap.
  if (m_drop != kNoTab) {
    float x = -1.0f;
    for (size_t i = m_drop; i < m_tabs.count() && x < 0.0f; i++) {
      if (m_tabs.isVisible(i)) {
        x = m_tabs.tab(i).left - TabStripLayout::kTabGap / 2.0f;
      }
    }
    for (size_t i = m_tabs.count(); i > 0 && x < 0.0f; i--) {
      if (m_tabs.isVisible(i - 1)) {
        x = m_tabs.tab(i - 1).right + TabStripLayout::kTabGap / 2.0f;
      }
    }
    if (x < 0.0f) {
      x = m_stripLeft;
    }
    renderer->fillRoundRect(D2D1::RectF(x - 1.5f, kTabVerticalMargin - 1.0f, x + 1.5f,
                                        h - kTabVerticalMargin + 1.0f),
                            1.5f, theme.accent);
  }

  paintStripButton(renderer, TITLE_BAR_NEW_TAB, IDR_LUCIDE_PLUS, kGlyphAdd, L"+", active);
  paintStripButton(renderer, TITLE_BAR_TAB_LIST, IDR_LUCIDE_CHEVRON_DOWN, 0xE70D, L"\x2304", active);
  paintThemeButton(renderer, active);
  paintCaptionButton(renderer, TITLE_BAR_MINIMIZE, kGlyphMinimize, L"\x2014", active);
  paintCaptionButton(renderer, TITLE_BAR_MAXIMIZE, maximized ? kGlyphRestore : kGlyphMaximize,
                     maximized ? L"\x2750" : L"\x25A1", active);
  paintCaptionButton(renderer, TITLE_BAR_CLOSE, kGlyphClose, L"\x2715", active);
}
