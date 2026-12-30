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

#include "SettingsPage.h"

#include "gui/d2d/Theme.h"

#include "SettingsSearch.h"
#include "SettingsSections.h"
#include "gui/DpiUtils.h"
#include "../DefaultConnectionConfig.h"
#include "../resource.h"

#include <CommCtrl.h>

#include <algorithm>
#include <cmath>
#include "Language.h"
#include "ShellPreferences.h"
#include "UiText.h"

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

const wchar_t kWindowClassName[] = L"FsvSettingsPage";
const wchar_t kGlyphBack = 0xE72B;   // Back (Lucide: arrow-left)

// Child control IDs.
const UINT ID_BACK = 0x5E01;
const UINT ID_NAV = 0x5E02;
const UINT ID_SEARCH = 0x5E03;

// Layout in DIPs, on an 8 DIP grid.
const float kColumnWidth = 232.0f;
const float kColumnPadding = 16.0f;
const float kBackTop = 12.0f;
const float kTitleTop = 60.0f;
const float kTitleHeight = 32.0f;
const float kTitleSize = 20.0f;
const float kSearchTop = 104.0f;
const float kSearchHeight = 36.0f;
const float kSearchIcon = 16.0f;
const float kSearchFontSize = 14.0f;
const float kNavTop = 156.0f;

COLORREF colorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

}

SettingsPage::SettingsPage(HWND shell, SettingsActions *actions, SettingsSectionId section)
: m_hwnd(0),
  m_dialogHwnd(0),
  m_shell(shell),
  m_actions(actions),
  m_search(0),
  m_searchFont(0),
  m_fieldBrush(CreateSolidBrush(colorRef(currentTheme().field))),
  m_sectionId(section)
{
  DefaultConnectionConfig::load(&m_defaultConfig);
  if (!registerClass()) {
    return;
  }
  // A control parent: Tab reaches the controls of the form inside it.
  CreateWindowExW(WS_EX_CONTROLPARENT, kWindowClassName, tr(T::SettingsTitle),
                  WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                  0, 0, 0, 0, shell, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return;
  }
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));

  // Creation order is the tab order: Back, the navigation, the form.
  std::vector<SettingsNav::Item> back(1);
  back[0].glyph = kGlyphBack;
  back[0].label = tr(T::SettingsBack);
  m_back.reset(new SettingsNav(m_hwnd, ID_BACK, SettingsNav::MODE_BUTTON, back));
  createSearch();
  std::vector<SettingsNav::Item> sections(SETTINGS_SECTION_COUNT);
  for (int i = 0; i < SETTINGS_SECTION_COUNT; i++) {
    sections[i].glyph = SettingsSections::glyph(static_cast<SettingsSectionId>(i));
    sections[i].label = SettingsSections::title(static_cast<SettingsSectionId>(i));
    sections[i].icon = SettingsSections::icon(static_cast<SettingsSectionId>(i));
  }
  m_nav.reset(new SettingsNav(m_hwnd, ID_NAV, SettingsNav::MODE_LIST, sections));
  m_form.reset(new SettingsForm(m_hwnd, this));

  m_dialogHwnd = m_hwnd;
  m_actions->addDialogWindow(m_dialogHwnd);
  showSection(section);
}

SettingsPage::~SettingsPage()
{
  if (m_dialogHwnd != 0) {
    m_actions->removeDialogWindow(m_dialogHwnd);
  }
  if (m_hwnd != 0) {
    commit();
  }
  // The section goes before its controls.
  m_section.reset();
  m_form.reset();
  m_nav.reset();
  m_back.reset();
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
  if (m_searchFont != 0) {
    DeleteObject(m_searchFont);
  }
  DeleteObject(m_fieldBrush);
}

void SettingsPage::createSearch()
{
  m_search = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                             0, 0, 0, 0, m_hwnd,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SEARCH)),
                             GetModuleHandle(0), 0);
  if (m_search == 0) {
    return;
  }
  SendMessage(m_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::SettingsSearchCue)));
  SetWindowSubclass(m_search, searchProc, 0, reinterpret_cast<DWORD_PTR>(this));
  Theme::applyControlTheme(m_search);
  updateSearchFont();
}

void SettingsPage::updateSearchFont()
{
  if (m_search == 0) {
    return;
  }
  HFONT font = CreateFontW(-m_chrome.dipsToPixels(kSearchFontSize), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, currentTheme().fontFamily);
  SendMessage(m_search, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  SendMessage(m_search, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
  if (m_searchFont != 0) {
    DeleteObject(m_searchFont);
  }
  m_searchFont = font;
}

LRESULT CALLBACK SettingsPage::searchProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                          UINT_PTR, DWORD_PTR data)
{
  SettingsPage *page = reinterpret_cast<SettingsPage *>(data);
  switch (message) {
  case WM_GETDLGCODE:
  {
    // Enter, and Esc while there is text, belong to the box, not to the
    // dialog manager (Esc would leave the page).
    const MSG *msg = reinterpret_cast<const MSG *>(lParam);
    if (msg != 0 && (msg->message == WM_KEYDOWN || msg->message == WM_CHAR) &&
        (msg->wParam == VK_RETURN || (msg->wParam == VK_ESCAPE && GetWindowTextLengthW(hwnd) > 0))) {
      return DefSubclassProc(hwnd, message, wParam, lParam) | DLGC_WANTMESSAGE;
    }
    break;
  }
  case WM_KEYDOWN:
    if (wParam == VK_ESCAPE) {
      SetWindowTextW(hwnd, L"");
      return 0;
    }
    if (wParam == VK_RETURN) {
      // To the settings of the section shown, else the navigation.
      HWND target = page->m_form ? page->m_form->nextTabStop(0, false) : 0;
      SetFocus(target != 0 ? target : page->m_nav->getHWnd());
      return 0;
    }
    break;
  case WM_CHAR:
    if (wParam == VK_RETURN || wParam == VK_ESCAPE) {
      return 0;
    }
    break;
  case WM_NCDESTROY:
    RemoveWindowSubclass(hwnd, searchProc, 0);
    break;
  }
  return DefSubclassProc(hwnd, message, wParam, lParam);
}

void SettingsPage::applySearch()
{
  if (m_search == 0 || !m_nav) {
    return;
  }
  int length = GetWindowTextLengthW(m_search);
  std::wstring text(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(m_search, &text[0], length + 1);
  text.resize(static_cast<size_t>(length));
  std::vector<std::vector<std::wstring>> texts;
  for (int i = 0; i < SETTINGS_SECTION_COUNT; i++) {
    texts.push_back(SettingsSections::searchTexts(static_cast<SettingsSectionId>(i)));
  }
  std::vector<size_t> matches = fsv::shell::matchingSections(texts, text);
  std::vector<bool> shown(SETTINGS_SECTION_COUNT, false);
  for (size_t index : matches) {
    shown[index] = true;
  }
  m_nav->setShown(shown, tr(T::SettingsSearchEmpty));
  // The section shown is one of the results: the first one when the current
  // one has nothing of the search.
  if (!matches.empty() && !shown[m_sectionId]) {
    showSection(static_cast<SettingsSectionId>(matches[0]));
  }
  layout();
}

D2D1_RECT_F SettingsPage::searchBox() const
{
  return D2D1::RectF(kColumnPadding, kSearchTop, kColumnWidth - kColumnPadding, kSearchTop + kSearchHeight);
}

UINT SettingsPage::closeMessage()
{
  static UINT message = RegisterWindowMessageW(L"FarSightVNC.CloseSettings");
  return message;
}

bool SettingsPage::registerClass()
{
  WNDCLASSEXW wc;
  if (GetClassInfoExW(GetModuleHandle(0), kWindowClassName, &wc)) {
    return true;
  }
  ZeroMemory(&wc, sizeof(wc));
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = windowProc;
  wc.hInstance = GetModuleHandle(0);
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.lpszClassName = kWindowClassName;
  return RegisterClassExW(&wc) != 0;
}

HWND SettingsPage::focusHwnd() const
{
  return m_nav ? m_nav->getHWnd() : m_hwnd;
}

void SettingsPage::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  updateSearchFont();
  if (m_back) {
    m_back->setDpi(dpi);
  }
  if (m_nav) {
    m_nav->setDpi(dpi);
  }
  if (m_form) {
    m_form->setDpi(dpi);
  }
  layout();
}

void SettingsPage::commit()
{
  if (m_section) {
    m_section->commit();
  }
}

std::unique_ptr<SettingsSection> SettingsPage::createSection(SettingsSectionId section)
{
  return SettingsSections::create(section, &m_defaultConfig, m_actions);
}

void SettingsPage::onLanguageChanged()
{
  if (m_hwnd == 0 || !m_back || !m_nav) {
    return;
  }
  std::vector<std::wstring> back(1, tr(T::SettingsBack));
  m_back->setLabels(back);
  std::vector<std::wstring> sections;
  for (int i = 0; i < SETTINGS_SECTION_COUNT; i++) {
    sections.push_back(SettingsSections::title(static_cast<SettingsSectionId>(i)));
  }
  m_nav->setLabels(sections);
  SetWindowTextW(m_hwnd, tr(T::SettingsTitle));
  if (m_search != 0) {
    SendMessage(m_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(T::SettingsSearchCue)));
  }
  // The section is built again in the new language; the focus stays on the
  // same control when it was in the form (the Language box, usually).
  HWND focus = GetFocus();
  UINT focusId = focus != 0 && m_form && IsChild(m_form->getHWnd(), focus)
                   ? static_cast<UINT>(GetDlgCtrlID(focus))
                   : 0;
  showSection(m_sectionId);
  if (focusId != 0 && m_form->control(focusId) != 0) {
    SetFocus(m_form->control(focusId));
  }
  // The search looks at the texts in the new language.
  applySearch();
  InvalidateRect(m_hwnd, 0, FALSE);
}

void SettingsPage::showSection(SettingsSectionId section)
{
  if (m_hwnd == 0 || !m_form || section >= SETTINGS_SECTION_COUNT) {
    return;
  }
  commit();
  m_sectionId = section;
  m_nav->select(section);
  m_section.reset();
  m_form->clear();
  m_section = createSection(section);
  m_section->build(m_form.get());
  m_form->layout();
}

LRESULT CALLBACK SettingsPage::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  SettingsPage *page;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    page = static_cast<SettingsPage *>(create->lpCreateParams);
    page->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(page));
  } else {
    page = reinterpret_cast<SettingsPage *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (page == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == UiLanguage::changedMessage()) {
    page->onLanguageChanged();
    return 0;
  }
  if (message == Theme::changedMessage()) {
    // The search box takes the new palette.
    DeleteObject(page->m_fieldBrush);
    page->m_fieldBrush = CreateSolidBrush(colorRef(currentTheme().field));
    if (page->m_search != 0) {
      Theme::applyControlTheme(page->m_search);
      InvalidateRect(page->m_search, 0, TRUE);
    }
  }
  if ((message == Theme::changedMessage() || message == ShellPreferences::changedMessage()) &&
      page->m_section) {
    // The theme button of the title bar changed the theme, or a right click
    // showed or hid a part of the window: Appearance shows the new choice.
    // The page is repainted by Theme::broadcast().
    page->m_section->refresh();
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    page->m_hwnd = 0;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return page->onMessage(message, wParam, lParam);
}

LRESULT SettingsPage::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  switch (message) {
  case WM_SIZE:
    m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
    layout();
    return 0;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT:
    paint();
    return 0;
  case WM_CTLCOLOREDIT:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, colorRef(currentTheme().text));
    SetBkColor(dc, colorRef(currentTheme().field));
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_SETFOCUS:
    if (m_nav) {
      SetFocus(m_nav->getHWnd());
    }
    return 0;
  case WM_NEXTDLGCTL:
    // The dialog manager (IsDialogMessage) asks the page to move the focus:
    // DefDlgProc is not there to do it.
    moveFocus(wParam, lParam);
    return 0;
  case WM_COMMAND:
  {
    UINT id = LOWORD(wParam);
    UINT code = HIWORD(wParam);
    HWND control = reinterpret_cast<HWND>(lParam);
    if (id == IDCANCEL && control == 0) {
      // Esc.
      back();
      return 0;
    }
    if (id == ID_BACK && code == SettingsNav::NOTIFY_CLICK) {
      back();
      return 0;
    }
    if (id == ID_NAV && code == SettingsNav::NOTIFY_SELECT) {
      showSection(static_cast<SettingsSectionId>(m_nav->selected()));
      return 0;
    }
    if (id == ID_SEARCH && control == m_search) {
      if (code == EN_CHANGE) {
        applySearch();
      } else if (code == EN_SETFOCUS || code == EN_KILLFOCUS) {
        // The outline of the box shows the focus.
        InvalidateRect(m_hwnd, 0, FALSE);
      }
      return 0;
    }
    // Enter on a push button of the form is sent here by the dialog manager.
    if (control != 0 && m_form && IsChild(m_form->getHWnd(), control)) {
      onFormCommand(id, code, control);
    }
    return 0;
  }
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

void SettingsPage::moveFocus(WPARAM wParam, LPARAM lParam)
{
  HWND target;
  if (LOWORD(lParam) != 0) {
    target = reinterpret_cast<HWND>(wParam);
  } else {
    HWND focus = GetFocus();
    if (focus == 0 || (focus != m_hwnd && !IsChild(m_hwnd, focus))) {
      focus = 0;
    }
    target = GetNextDlgTabItem(m_hwnd, focus, wParam != 0);
    // Like the dialog manager: Tab into a group of radio buttons goes to the
    // checked one.
    if (target != 0 &&
        (SendMessage(target, WM_GETDLGCODE, 0, 0) & DLGC_RADIOBUTTON) != 0 &&
        SendMessage(target, BM_GETCHECK, 0, 0) != BST_CHECKED) {
      HWND item = target;
      do {
        item = GetNextDlgGroupItem(m_hwnd, item, FALSE);
        if (item != 0 && SendMessage(item, BM_GETCHECK, 0, 0) == BST_CHECKED) {
          target = item;
          break;
        }
      } while (item != 0 && item != target);
    }
  }
  if (target == 0) {
    return;
  }
  SetFocus(target);
  if ((SendMessage(target, WM_GETDLGCODE, 0, 0) & DLGC_HASSETSEL) != 0) {
    SendMessage(target, EM_SETSEL, 0, -1);
  }
}

void SettingsPage::onFormCommand(UINT controlId, UINT notification, HWND control)
{
  if (m_section) {
    m_section->onCommand(controlId, notification);
  }
}

void SettingsPage::onFormHScroll(HWND control)
{
  if (m_section) {
    m_section->onHScroll(control);
  }
}

void SettingsPage::back()
{
  commit();
  // The shell destroys this page: not from inside its own messages.
  PostMessage(m_shell, closeMessage(), reinterpret_cast<WPARAM>(m_hwnd), 0);
}

void SettingsPage::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  int column = m_chrome.dipsToPixels(kColumnWidth);
  int padding = m_chrome.dipsToPixels(kColumnPadding);
  if (m_back) {
    SetWindowPos(m_back->getHWnd(), 0, padding, m_chrome.dipsToPixels(kBackTop),
                 column - 2 * padding, m_chrome.dipsToPixels(SettingsNav::itemPitch()),
                 SWP_NOZORDER | SWP_NOACTIVATE);
  }
  if (m_search != 0) {
    D2D1_RECT_F box = searchBox();
    float textLeft = box.left + 12.0f + kSearchIcon + 8.0f;
    float textHeight = kSearchFontSize + 8.0f;
    float centerY = (box.top + box.bottom) / 2.0f;
    int x = m_chrome.dipsToPixels(textLeft);
    int y = m_chrome.dipsToPixels(centerY - textHeight / 2.0f);
    SetWindowPos(m_search, 0, x, y, m_chrome.dipsToPixels(box.right - 10.0f) - x,
                 m_chrome.dipsToPixels(centerY + textHeight / 2.0f) - y, SWP_NOZORDER | SWP_NOACTIVATE);
  }
  if (m_nav) {
    SetWindowPos(m_nav->getHWnd(), 0, padding, m_chrome.dipsToPixels(kNavTop),
                 column - 2 * padding, m_chrome.dipsToPixels(m_nav->contentHeight()),
                 SWP_NOZORDER | SWP_NOACTIVATE);
  }
  if (m_form) {
    SetWindowPos(m_form->getHWnd(), 0, column, 0, (std::max)(0L, client.right - column),
                 client.bottom, SWP_NOZORDER | SWP_NOACTIVATE);
  }
  InvalidateRect(m_hwnd, 0, FALSE);
}

void SettingsPage::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    FillRect(dc, &ps.rcPaint, GetSysColorBrush(COLOR_BTNFACE));
    EndPaint(m_hwnd, &ps);
    return;
  }
  // The left column; the form covers the rest (WS_CLIPCHILDREN).
  RECT client;
  GetClientRect(m_hwnd, &client);
  float height = m_chrome.pixelsToDips(client.bottom);
  m_chrome.clear(theme.surface);
  float line = m_chrome.pixelsToDips(1);
  m_chrome.fillRect(D2D1::RectF(kColumnWidth - line, 0.0f, kColumnWidth, height), theme.border);
  m_chrome.drawText(tr(T::SettingsTitle), D2D1::RectF(kColumnPadding + 12.0f, kTitleTop,
                                        kColumnWidth - kColumnPadding, kTitleTop + kTitleHeight),
                    theme.text, kTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  // The search box: a field with a magnifier, outlined in the accent color
  // while it has the focus.
  if (m_search != 0) {
    D2D1_RECT_F box = searchBox();
    bool focused = GetFocus() == m_search;
    m_chrome.fillRoundRect(box, theme.cornerRadius, theme.field);
    D2D1_RECT_F outline = D2D1::RectF(box.left + 0.5f, box.top + 0.5f, box.right - 0.5f, box.bottom - 0.5f);
    m_chrome.drawRoundRect(outline, theme.cornerRadius, focused ? theme.accent : theme.fieldBorder,
                           focused ? 2.0f : 1.0f);
    float centerY = (box.top + box.bottom) / 2.0f;
    D2D1_RECT_F icon = D2D1::RectF(box.left + 12.0f, centerY - kSearchIcon / 2.0f, box.left + 12.0f + kSearchIcon,
                                   centerY + kSearchIcon / 2.0f);
    m_chrome.drawSvgIcon(IDR_LUCIDE_SEARCH, icon, theme.mutedText);
  }
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}
