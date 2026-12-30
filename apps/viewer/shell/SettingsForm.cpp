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

#include "SettingsForm.h"

#include "gui/d2d/Theme.h"

#include "gui/DpiUtils.h"

#include <commctrl.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

const wchar_t kWindowClassName[] = L"FsvSettingsForm";

// Layout in DIPs, on an 8 DIP grid.
const float kMarginX = 40.0f;
const float kMaxWidth = 640.0f;
const float kTop = 32.0f;
// Windows 10 Settings: a large page title and group headers.
const float kTitleSize = 28.0f;
const float kTitleHeight = 40.0f;
const float kHeadingGap = 8.0f;
const float kRowsGap = 16.0f;
const float kHeaderSize = 18.0f;
const float kHeaderGap = 28.0f;
const float kHeaderHeight = 36.0f;
const float kNoteSize = 13.0f;
const float kNoteGap = 8.0f;
const float kControlFontSize = 14.0f;
const float kCheckRow = 32.0f;
const float kCheckHeight = 26.0f;
const float kCheckBox = 32.0f;     // Box and gap before the text.
// A toggle switch (a check box of the Settings page) and the gap after it.
const float kToggleWidth = 40.0f;
const float kToggleHeight = 20.0f;
const float kToggleKnob = 12.0f;
const float kToggleGap = 12.0f;
const float kFieldRow = 40.0f;
const float kFieldHeight = 28.0f;
const float kLabelWidth = 216.0f;
const float kNumberWidth = 96.0f;
const float kTrackWidth = 200.0f;
const float kTrackHeight = 32.0f;
const float kCaptionWidth = 40.0f;
const float kButtonHeight = 32.0f;
const float kButtonPadding = 16.0f;
const float kButtonMinWidth = 96.0f;
const float kGap = 8.0f;
const float kIndent = 24.0f;
const float kBottom = 40.0f;
const float kWheelStep = 48.0f;
const float kComboDropHeight = 240.0f;
const float kScrollbarWidth = 4.0f;
// Embedded form: no heading, narrower margins.
const float kEmbeddedMarginX = 24.0f;
const float kEmbeddedTop = 8.0f;
const float kEmbeddedBottom = 16.0f;

COLORREF toColorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

}

SettingsForm::SettingsForm(HWND parent, SettingsFormListener *listener)
: m_hwnd(0),
  m_listener(listener),
  m_embedded(false),
  m_font(0),
  m_background(CreateSolidBrush(toColorRef(currentTheme().background))),
  m_fieldBrush(CreateSolidBrush(toColorRef(currentTheme().field))),
  m_toggleTarget(0),
  m_subtitleHeight(0.0f),
  m_contentHeight(0.0f),
  m_scroll(0.0f)
{
  if (!registerClass()) {
    return;
  }
  // A control parent: the dialog manager of the page reaches the controls.
  CreateWindowExW(WS_EX_CONTROLPARENT, kWindowClassName, L"",
                  WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                  0, 0, 0, 0, parent, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return;
  }
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  updateFont();
}

SettingsForm::~SettingsForm()
{
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
  if (m_font != 0) {
    DeleteObject(m_font);
  }
  if (m_background != 0) {
    DeleteObject(m_background);
  }
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  if (m_toggleTarget != 0) {
    m_toggleTarget->Release();
  }
}

bool SettingsForm::isToggle(HWND control) const
{
  if (m_embedded || control == 0) {
    return false;
  }
  wchar_t className[16] = L"";
  GetClassNameW(control, className, 16);
  return _wcsicmp(className, L"BUTTON") == 0 &&
         (GetWindowLongW(control, GWL_STYLE) & BS_TYPEMASK) == BS_AUTOCHECKBOX;
}

bool SettingsForm::drawToggle(void *nmcustomdraw)
{
  NMCUSTOMDRAW *custom = static_cast<NMCUSTOMDRAW *>(nmcustomdraw);
  if (custom == 0 || custom->dwDrawStage != CDDS_PREPAINT || !isToggle(custom->hdr.hwndFrom)) {
    return false;
  }
  if (m_toggleTarget == 0) {
    ID2D1Factory *factory = ChromeRenderer::getD2DFactory();
    // 96 DPI: the target works in pixels, sized here from the DPI.
    D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
      D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
      96.0f, 96.0f);
    if (factory == 0 || FAILED(factory->CreateDCRenderTarget(&properties, &m_toggleTarget))) {
      m_toggleTarget = 0;
      return false;
    }
  }
  HWND button = custom->hdr.hwndFrom;
  HDC dc = custom->hdc;
  RECT rect = custom->rc;
  const ThemeTokens &theme = currentTheme();
  bool on = SendMessage(button, BM_GETCHECK, 0, 0) == BST_CHECKED;
  bool enabled = IsWindowEnabled(button) != FALSE;
  bool hot = (custom->uItemState & CDIS_HOT) != 0;
  bool focus = (custom->uItemState & CDIS_FOCUS) != 0 &&
               (SendMessage(button, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) == 0;
  float scale = m_chrome.getDpi() / 96.0f;
  FillRect(dc, &rect, m_background);
  if (SUCCEEDED(m_toggleTarget->BindDC(dc, &rect))) {
    ID2D1DCRenderTarget *target = m_toggleTarget;
    target->BeginDraw();
    target->Clear(D2D1::ColorF(backgroundColor()));
    float height = kToggleHeight * scale;
    float width = kToggleWidth * scale;
    float left = 3.0f * scale;
    float top = std::floor((rect.bottom - rect.top - height) / 2.0f);
    D2D1_ROUNDED_RECT track = { D2D1::RectF(left, top, left + width, top + height), height / 2.0f,
                                height / 2.0f };
    // On: the accent with a white knob at the right. Off: an outline and a
    // knob in the text color at the left. Disabled: muted.
    ThemeColor ink = enabled ? theme.text : theme.disabledText;
    ThemeColor fill = !enabled ? theme.disabledText : hot ? theme.accentHover : theme.accent;
    ID2D1SolidColorBrush *brush = 0;
    if (SUCCEEDED(target->CreateSolidColorBrush(D2D1::ColorF(on ? fill : ink), &brush))) {
      if (on) {
        target->FillRoundedRectangle(track, brush);
      } else {
        D2D1_ROUNDED_RECT inner = track;
        float half = scale;
        inner.rect = D2D1::RectF(track.rect.left + half, track.rect.top + half, track.rect.right - half,
                                 track.rect.bottom - half);
        inner.radiusX = inner.radiusY = height / 2.0f - half;
        target->DrawRoundedRectangle(inner, brush, 2.0f * scale);
      }
      float knob = kToggleKnob * scale;
      float inset = (height - knob) / 2.0f;
      float knobLeft = on ? track.rect.right - inset - knob : track.rect.left + inset;
      D2D1_ELLIPSE dot = D2D1::Ellipse(D2D1::Point2F(knobLeft + knob / 2.0f, top + height / 2.0f),
                                       knob / 2.0f, knob / 2.0f);
      brush->SetColor(D2D1::ColorF(on ? (enabled ? theme.accentText : theme.background) : ink));
      target->FillEllipse(dot, brush);
      if (focus) {
        // The keyboard focus: a ring around the switch.
        float gap = 2.0f * scale;
        D2D1_ROUNDED_RECT ring = { D2D1::RectF(track.rect.left - gap, track.rect.top - gap,
                                               track.rect.right + gap, track.rect.bottom + gap),
                                   height / 2.0f + gap, height / 2.0f + gap };
        brush->SetColor(D2D1::ColorF(theme.text));
        target->DrawRoundedRectangle(ring, brush, 1.5f * scale);
      }
      brush->Release();
    }
    if (target->EndDraw() == D2DERR_RECREATE_TARGET) {
      m_toggleTarget->Release();
      m_toggleTarget = 0;
    }
  }
  wchar_t text[512] = L"";
  GetWindowTextW(button, text, 512);
  HGDIOBJ oldFont = SelectObject(dc, reinterpret_cast<HFONT>(SendMessage(button, WM_GETFONT, 0, 0)));
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, toColorRef(enabled ? theme.text : theme.disabledText));
  RECT label = rect;
  label.left += static_cast<LONG>((3.0f + kToggleWidth + kToggleGap) * scale);
  DrawTextW(dc, text, -1, &label, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  SelectObject(dc, oldFont);
  return true;
}

bool SettingsForm::registerClass()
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

void SettingsForm::updateFont()
{
  HFONT font = CreateFontW(-m_chrome.dipsToPixels(kControlFontSize), 0, 0, 0, FW_NORMAL,
                           FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                           currentTheme().fontFamily);
  for (HWND child = GetWindow(m_hwnd, GW_CHILD); child != 0; child = GetWindow(child, GW_HWNDNEXT)) {
    SendMessage(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
  }
  if (m_font != 0) {
    DeleteObject(m_font);
  }
  m_font = font;
}

void SettingsForm::setDpi(UINT dpi)
{
  if (dpi == 0 || dpi == m_chrome.getDpi()) {
    return;
  }
  m_chrome.setDpi(dpi);
  updateFont();
  layout();
}

void SettingsForm::setEmbedded(bool embedded)
{
  m_embedded = embedded;
  // The brush of the background follows the new color.
  onThemeChanged();
  layout();
}

ThemeColor SettingsForm::backgroundColor() const
{
  // The panel of an embedded form is a card: raised in the dark theme, the
  // page color in the light one (as the password panel).
  const ThemeTokens &theme = currentTheme();
  return m_embedded && Theme::isDark() ? theme.surface : theme.background;
}

HWND SettingsForm::nextTabStop(HWND from, bool backward) const
{
  if (m_hwnd == 0) {
    return 0;
  }
  // The tab stops in creation order: a radio group is its first button
  // (the one with WS_TABSTOP).
  std::vector<HWND> stops;
  for (HWND child = GetWindow(m_hwnd, GW_CHILD); child != 0; child = GetWindow(child, GW_HWNDNEXT)) {
    LONG style = GetWindowLong(child, GWL_STYLE);
    if ((style & WS_TABSTOP) != 0 && (style & WS_VISIBLE) != 0 && (style & WS_DISABLED) == 0) {
      stops.push_back(child);
    }
  }
  if (stops.empty()) {
    return 0;
  }
  // from stands for the stop of its group (a radio button that is not the
  // first of its group).
  int index = -1;
  for (HWND item = from; item != 0 && index < 0; item = GetWindow(item, GW_HWNDPREV)) {
    for (size_t i = 0; i < stops.size(); i++) {
      if (stops[i] == item) {
        index = static_cast<int>(i);
        break;
      }
    }
    if ((GetWindowLong(item, GWL_STYLE) & WS_GROUP) != 0) {
      break;
    }
  }
  int next;
  if (from == 0 || index < 0) {
    next = backward ? static_cast<int>(stops.size()) - 1 : 0;
  } else {
    next = backward ? index - 1 : index + 1;
  }
  if (next < 0 || next >= static_cast<int>(stops.size())) {
    return 0;
  }
  HWND stop = stops[next];
  // Like the dialog manager: a radio group is entered at its checked button.
  if ((SendMessage(stop, WM_GETDLGCODE, 0, 0) & DLGC_RADIOBUTTON) != 0) {
    for (HWND item = stop; item != 0; item = GetWindow(item, GW_HWNDNEXT)) {
      if (item != stop && (GetWindowLong(item, GWL_STYLE) & WS_GROUP) != 0) {
        break;
      }
      if ((SendMessage(item, WM_GETDLGCODE, 0, 0) & DLGC_RADIOBUTTON) != 0 &&
          SendMessage(item, BM_GETCHECK, 0, 0) == BST_CHECKED && IsWindowEnabled(item)) {
        return item;
      }
    }
  }
  return stop;
}

bool SettingsForm::moveInRadioGroup(HWND radio, WPARAM key)
{
  if ((SendMessage(radio, WM_GETDLGCODE, 0, 0) & DLGC_RADIOBUTTON) == 0) {
    return false;
  }
  bool previous = key == VK_UP || key == VK_LEFT;
  HWND next = GetNextDlgGroupItem(m_hwnd, radio, previous ? TRUE : FALSE);
  if (next == 0 || next == radio) {
    return true;
  }
  SetFocus(next);
  // Checks it and unchecks the others; the listener gets BN_CLICKED.
  SendMessage(next, BM_CLICK, 0, 0);
  return true;
}

bool SettingsForm::paintDisabledLabel(HWND label)
{
  wchar_t className[16] = L"";
  GetClassNameW(label, className, 16);
  if (_wcsicmp(className, L"STATIC") != 0) {
    return false;
  }
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(label, &ps);
  if (dc == 0) {
    return true;
  }
  RECT client;
  GetClientRect(label, &client);
  FillRect(dc, &client, m_background);
  wchar_t text[128] = L"";
  GetWindowTextW(label, text, 128);
  LONG style = GetWindowLong(label, GWL_STYLE);
  UINT format = DT_NOPREFIX | DT_SINGLELINE | DT_VCENTER;
  if ((style & SS_TYPEMASK) == SS_RIGHT) {
    format |= DT_RIGHT;
  } else if ((style & SS_TYPEMASK) == SS_CENTER) {
    format |= DT_CENTER;
  }
  HGDIOBJ oldFont = SelectObject(dc, m_font);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, toColorRef(currentTheme().disabledText));
  DrawTextW(dc, text, -1, &client, format);
  SelectObject(dc, oldFont);
  EndPaint(label, &ps);
  return true;
}

void SettingsForm::clear()
{
  // The controls go first: their notifications must not reach old rows.
  HWND child;
  while ((child = GetWindow(m_hwnd, GW_CHILD)) != 0) {
    DestroyWindow(child);
  }
  m_rows.clear();
  m_title.clear();
  m_subtitle.clear();
  m_scroll = 0.0f;
  m_contentHeight = 0.0f;
  invalidate();
}

void SettingsForm::setHeading(const wchar_t *title, const wchar_t *subtitle)
{
  m_title = title != 0 ? title : L"";
  m_subtitle = subtitle != 0 ? subtitle : L"";
}

LRESULT CALLBACK SettingsForm::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  SettingsForm *form;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    form = static_cast<SettingsForm *>(create->lpCreateParams);
    form->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(form));
  } else {
    form = reinterpret_cast<SettingsForm *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (form == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    form->m_hwnd = 0;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return form->onMessage(message, wParam, lParam);
}

LRESULT CALLBACK SettingsForm::controlProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                           UINT_PTR id, DWORD_PTR data)
{
  SettingsForm *form = reinterpret_cast<SettingsForm *>(data);
  switch (message) {
  case WM_KEYDOWN:
    // No dialog manager runs for an embedded form: the keys of the dialog
    // manager come here.
    if (form->m_embedded) {
      bool modifier = GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0;
      bool dropped = SendMessage(hwnd, CB_GETDROPPEDSTATE, 0, 0) != 0 &&
                     (SendMessage(hwnd, WM_GETDLGCODE, 0, 0) & DLGC_WANTARROWS) != 0;
      switch (wParam) {
      case VK_UP:
      case VK_DOWN:
      case VK_LEFT:
      case VK_RIGHT:
        if (!modifier && form->moveInRadioGroup(hwnd, wParam)) {
          return 0;
        }
        break;
      case VK_TAB:
      case VK_RETURN:
      case VK_ESCAPE:
        // An open drop-down list closes with Enter and Esc first.
        if ((wParam == VK_TAB || !dropped) && form->m_listener != 0 &&
            form->m_listener->onFormKey(hwnd, wParam)) {
          return 0;
        }
        break;
      }
    }
    break;
  case WM_CHAR:
    // Tab, Enter and Esc were handled on WM_KEYDOWN: no beep.
    if (form->m_embedded && (wParam == L'\t' || wParam == L'\r' || wParam == 0x1B)) {
      return 0;
    }
    break;
  case WM_PAINT:
    // A disabled label (the captions of a track bar that is off) would be
    // drawn embossed, with a white shadow that shows on a dark background.
    if (!IsWindowEnabled(hwnd) && form->paintDisabledLabel(hwnd)) {
      return 0;
    }
    break;
  case WM_ENABLE:
    InvalidateRect(hwnd, 0, TRUE);
    break;
  case WM_SETFOCUS:
    // Tab may reach a control below the visible part of the form.
    form->ensureVisible(hwnd);
    break;
  case WM_MOUSEWHEEL:
    // The wheel scrolls the form instead of changing the value under the
    // pointer (combo boxes, track bars, spin buttons).
    if (form->m_hwnd != 0) {
      return SendMessage(form->m_hwnd, message, wParam, lParam);
    }
    break;
  case WM_NCDESTROY:
    RemoveWindowSubclass(hwnd, controlProc, id);
    break;
  }
  return DefSubclassProc(hwnd, message, wParam, lParam);
}

LRESULT SettingsForm::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == Theme::changedMessage()) {
    onThemeChanged();
    return 0;
  }
  switch (message) {
  case WM_SIZE:
    m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
    layout();
    return 0;
  case WM_ERASEBKGND:
  {
    // The themed check boxes and radio buttons ask their parent for the
    // background behind them (DrawThemeParentBackground) with this message
    // and WM_PRINTCLIENT. The page itself is painted by WM_PAINT.
    RECT box;
    HDC dc = reinterpret_cast<HDC>(wParam);
    if (GetClipBox(dc, &box) != ERROR) {
      FillRect(dc, &box, m_background);
    }
    return 1;
  }
  case WM_PRINTCLIENT:
  {
    RECT client;
    GetClientRect(m_hwnd, &client);
    FillRect(reinterpret_cast<HDC>(wParam), &client, m_background);
    return 0;
  }
  case WM_PAINT:
    paint();
    return 0;
  case WM_CTLCOLORSTATIC:
  case WM_CTLCOLORBTN:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, toColorRef(currentTheme().text));
    SetBkColor(dc, toColorRef(backgroundColor()));
    return reinterpret_cast<LRESULT>(m_background);
  }
  // The fields and the drop-down list of a combo box draw themselves: without
  // these the dark theme would show black text on a white box.
  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORLISTBOX:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, toColorRef(currentTheme().text));
    SetBkColor(dc, toColorRef(currentTheme().field));
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_NOTIFY:
  {
    // The check boxes and the radio buttons are drawn by Theme in the dark
    // theme, which is the only way to give their label a readable color.
    NMHDR *header = reinterpret_cast<NMHDR *>(lParam);
    // The check boxes of the Settings page are toggle switches, in both
    // themes.
    if (header != 0 && header->code == NM_CUSTOMDRAW && drawToggle(reinterpret_cast<void *>(lParam))) {
      return CDRF_SKIPDEFAULT;
    }
    if (header != 0 && header->code == NM_CUSTOMDRAW &&
        Theme::customDrawButton(header->hwndFrom, reinterpret_cast<void *>(lParam))) {
      return CDRF_SKIPDEFAULT;
    }
    break;
  }
  case WM_COMMAND:
    if (lParam != 0 && m_listener != 0) {
      m_listener->onFormCommand(LOWORD(wParam), HIWORD(wParam), reinterpret_cast<HWND>(lParam));
      return 0;
    }
    break;
  case WM_HSCROLL:
    if (lParam != 0 && m_listener != 0) {
      m_listener->onFormHScroll(reinterpret_cast<HWND>(lParam));
      return 0;
    }
    break;
  case WM_MOUSEWHEEL:
  {
    float notches = static_cast<short>(HIWORD(wParam)) / static_cast<float>(WHEEL_DELTA);
    scrollTo(m_scroll - notches * kWheelStep);
    return 0;
  }
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

HWND SettingsForm::createControl(const wchar_t *className, const wchar_t *text, DWORD style,
                                 UINT id)
{
  HWND hwnd = CreateWindowExW(0, className, text, WS_CHILD | WS_VISIBLE | style,
                              0, 0, 0, 0, m_hwnd,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                              GetModuleHandle(0), 0);
  if (hwnd == 0) {
    return 0;
  }
  SendMessage(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(m_font), FALSE);
  Theme::applyControlTheme(hwnd);
  SetWindowSubclass(hwnd, controlProc, 1, reinterpret_cast<DWORD_PTR>(this));
  return hwnd;
}

SettingsForm::Row SettingsForm::newRow(RowKind kind, const wchar_t *text, int indent)
{
  Row row;
  row.kind = kind;
  row.text = text != 0 ? text : L"";
  row.indent = indent;
  row.width = 0.0f;
  row.label = 0;
  row.control = 0;
  row.extra = 0;
  row.value = 0;
  row.trailing = 0;
  row.top = 0.0f;
  row.height = 0.0f;
  return row;
}

void SettingsForm::header(const wchar_t *text)
{
  m_rows.push_back(newRow(ROW_HEADER, text, 0));
}

void SettingsForm::note(const wchar_t *text, int indent)
{
  m_rows.push_back(newRow(ROW_NOTE, text, indent));
}

void SettingsForm::value(const wchar_t *label, const wchar_t *text)
{
  Row row = newRow(ROW_VALUE, label, 0);
  row.detail = text != 0 ? text : L"";
  m_rows.push_back(row);
}

HWND SettingsForm::checkBox(UINT id, const wchar_t *label, int indent)
{
  Row row = newRow(ROW_CHECK, label, indent);
  row.control = createControl(L"BUTTON", label, BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, id);
  m_rows.push_back(row);
  return row.control;
}

HWND SettingsForm::radio(UINT id, const wchar_t *label, bool group, int indent)
{
  Row row = newRow(ROW_CHECK, label, indent);
  row.control = createControl(L"BUTTON", label,
                              BS_AUTORADIOBUTTON | (group ? WS_GROUP | WS_TABSTOP : 0), id);
  m_rows.push_back(row);
  return row.control;
}

HWND SettingsForm::comboBox(UINT id, const wchar_t *label, float width)
{
  Row row = newRow(ROW_FIELD, label, 0);
  row.width = width;
  row.label = createControl(L"STATIC", label, SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, 0);
  row.control = createControl(L"COMBOBOX", L"",
                              CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP | WS_GROUP, id);
  m_rows.push_back(row);
  return row.control;
}

HWND SettingsForm::numberField(UINT id, const wchar_t *label, int minimum, int maximum)
{
  Row row = newRow(ROW_FIELD, label, 0);
  row.width = kNumberWidth;
  row.label = createControl(L"STATIC", label, SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, 0);
  row.control = createControl(L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL | WS_BORDER |
                                           WS_TABSTOP | WS_GROUP, id);
  if (row.control != 0) {
    SendMessage(row.control, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELPARAM(m_chrome.dipsToPixels(4.0f), m_chrome.dipsToPixels(4.0f)));
    row.extra = CreateWindowExW(0, UPDOWN_CLASSW, L"",
                                WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ALIGNRIGHT |
                                UDS_ARROWKEYS | UDS_NOTHOUSANDS | UDS_HOTTRACK,
                                0, 0, 0, 0, m_hwnd, 0, GetModuleHandle(0), 0);
    if (row.extra != 0) {
      SetWindowSubclass(row.extra, controlProc, 1, reinterpret_cast<DWORD_PTR>(this));
      SendMessage(row.extra, UDM_SETBUDDY, reinterpret_cast<WPARAM>(row.control), 0);
      SendMessage(row.extra, UDM_SETRANGE32, minimum, maximum);
    }
  }
  m_rows.push_back(row);
  return row.control;
}

HWND SettingsForm::textField(UINT id, const wchar_t *label)
{
  Row row = newRow(ROW_FIELD, label, 0);
  row.label = createControl(L"STATIC", label, SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, 0);
  row.control = createControl(L"EDIT", L"", ES_READONLY | ES_AUTOHSCROLL | WS_BORDER |
                                           WS_TABSTOP | WS_GROUP, id);
  if (row.control != 0) {
    SendMessage(row.control, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELPARAM(m_chrome.dipsToPixels(4.0f), m_chrome.dipsToPixels(4.0f)));
  }
  m_rows.push_back(row);
  return row.control;
}

HWND SettingsForm::trackBar(UINT id, UINT lowId, const wchar_t *low, UINT highId,
                            const wchar_t *high, UINT valueId, int indent)
{
  Row row = newRow(ROW_TRACK, L"", indent);
  row.label = createControl(L"STATIC", low, SS_RIGHT | SS_CENTERIMAGE | SS_NOPREFIX, lowId);
  row.control = createControl(TRACKBAR_CLASSW, L"", TBS_AUTOTICKS | TBS_HORZ | WS_TABSTOP | WS_GROUP,
                              id);
  row.extra = createControl(L"STATIC", high, SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, highId);
  row.value = createControl(L"STATIC", L"", SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, valueId);
  m_rows.push_back(row);
  return row.control;
}

HWND SettingsForm::button(UINT id, const wchar_t *label, bool sameRow)
{
  HWND hwnd = createControl(L"BUTTON", label, BS_PUSHBUTTON | WS_TABSTOP | WS_GROUP, id);
  if (sameRow && !m_rows.empty() && m_rows.back().trailing == 0 &&
      (m_rows.back().kind == ROW_FIELD || m_rows.back().kind == ROW_BUTTON)) {
    m_rows.back().trailing = hwnd;
    return hwnd;
  }
  Row row = newRow(ROW_BUTTON, label, 0);
  row.control = hwnd;
  m_rows.push_back(row);
  return hwnd;
}

HWND SettingsForm::control(UINT id) const
{
  return id != 0 && m_hwnd != 0 ? GetDlgItem(m_hwnd, id) : 0;
}

float SettingsForm::textWidth(const wchar_t *text) const
{
  // GDI and DirectWrite widths differ slightly: a little room is added.
  float width = const_cast<ChromeRenderer &>(m_chrome).measureText(text, kControlFontSize);
  return std::ceil(width) + kGap;
}

float SettingsForm::buttonWidthOf(HWND button) const
{
  wchar_t text[64] = L"";
  GetWindowTextW(button, text, 64);
  return (std::max)(kButtonMinWidth, textWidth(text) + 2.0f * kButtonPadding);
}

float SettingsForm::contentLeft() const
{
  return m_embedded ? kEmbeddedMarginX : kMarginX;
}

float SettingsForm::contentWidth() const
{
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right - client.left) - 2.0f * contentLeft();
  return (std::max)(240.0f, (std::min)(kMaxWidth, width));
}

void SettingsForm::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  float width = contentWidth();
  // An embedded form has no heading.
  float y = m_embedded ? kEmbeddedTop : kTop + kTitleHeight + kHeadingGap;
  m_subtitleHeight = 0.0f;
  if (!m_embedded && !m_subtitle.empty()) {
    m_subtitleHeight = std::ceil(m_chrome.measureParagraph(m_subtitle.c_str(), width,
                                                           m_chrome.pixelsToDips(0) + 14.0f));
    y += m_subtitleHeight;
  }
  if (!m_embedded) {
    y += kRowsGap;
  }
  for (size_t i = 0; i < m_rows.size(); i++) {
    Row &row = m_rows[i];
    switch (row.kind) {
    case ROW_HEADER:
      if (i > 0) {
        y += kHeaderGap - kGap;
      }
      row.height = kHeaderHeight;
      break;
    case ROW_NOTE:
    {
      float noteWidth = width - row.indent * kIndent;
      float text = std::ceil(m_chrome.measureParagraph(row.text.c_str(), noteWidth, kNoteSize));
      row.height = text + kNoteGap;
      break;
    }
    case ROW_VALUE:
    case ROW_CHECK:
      row.height = kCheckRow;
      break;
    case ROW_FIELD:
    case ROW_TRACK:
    case ROW_BUTTON:
      row.height = kFieldRow;
      break;
    }
    row.top = y;
    y += row.height;
  }
  m_contentHeight = y + (m_embedded ? kEmbeddedBottom : kBottom);
  placeRows();
  // Keeps the scroll offset inside the new content.
  float offset = m_scroll;
  m_scroll = -1.0f;
  scrollTo(offset);
}

void SettingsForm::place(HWND hwnd, float left, float top, float width, float height)
{
  if (hwnd == 0) {
    return;
  }
  int x = m_chrome.dipsToPixels(left);
  int y = m_chrome.dipsToPixels(top - m_scroll);
  SetWindowPos(hwnd, 0, x, y, (std::max)(m_chrome.dipsToPixels(left + width) - x, 0),
               (std::max)(m_chrome.dipsToPixels(top - m_scroll + height) - y, 0),
               SWP_NOZORDER | SWP_NOACTIVATE);
}

void SettingsForm::placeRows()
{
  float left = contentLeft();
  float width = contentWidth();
  for (size_t i = 0; i < m_rows.size(); i++) {
    Row &row = m_rows[i];
    float x = left + row.indent * kIndent;
    float available = left + width - x;
    float center = row.top + row.height / 2.0f;
    switch (row.kind) {
    case ROW_CHECK:
    {
      // A toggle switch is wider than the box of a check box or a radio
      // button; their labels start at the same place within each kind.
      float box = isToggle(row.control) ? 3.0f + kToggleWidth + kToggleGap : kCheckBox;
      place(row.control, x, center - kCheckHeight / 2.0f,
            (std::min)(available, box + textWidth(row.text.c_str()) + 4.0f), kCheckHeight);
      break;
    }
    case ROW_FIELD:
    {
      place(row.label, x, center - kFieldHeight / 2.0f, kLabelWidth - kGap, kFieldHeight);
      float controlLeft = x + kLabelWidth;
      float controlWidth = row.width > 0.0f ? row.width : available - kLabelWidth;
      wchar_t className[16] = L"";
      GetClassNameW(row.control, className, 16);
      bool combo = _wcsicmp(className, L"COMBOBOX") == 0;
      HWND button = row.trailing;
      HWND spin = row.extra;
      float buttonWidth = button != 0 ? buttonWidthOf(button) : 0.0f;
      if (button != 0 && row.width <= 0.0f) {
        controlWidth -= buttonWidth + kGap;
      }
      if (combo) {
        // The closed height of a combo box follows its font: center it.
        place(row.control, controlLeft, row.top, controlWidth, kComboDropHeight);
        RECT rect;
        GetWindowRect(row.control, &rect);
        float closed = m_chrome.pixelsToDips(rect.bottom - rect.top);
        place(row.control, controlLeft, center - closed / 2.0f, controlWidth, kComboDropHeight);
      } else {
        place(row.control, controlLeft, center - kFieldHeight / 2.0f, controlWidth, kFieldHeight);
      }
      if (spin != 0) {
        // The spin buttons attach to the right side of the field again.
        SendMessage(spin, UDM_SETBUDDY, reinterpret_cast<WPARAM>(row.control), 0);
      }
      if (button != 0) {
        place(button, controlLeft + controlWidth + kGap, center - kButtonHeight / 2.0f,
              buttonWidth, kButtonHeight);
      }
      break;
    }
    case ROW_TRACK:
      place(row.label, x, center - kFieldHeight / 2.0f, kCaptionWidth, kFieldHeight);
      x += kCaptionWidth + kGap;
      place(row.control, x, center - kTrackHeight / 2.0f, kTrackWidth, kTrackHeight);
      x += kTrackWidth + kGap;
      place(row.extra, x, center - kFieldHeight / 2.0f, kCaptionWidth, kFieldHeight);
      x += kCaptionWidth + kGap;
      place(row.value, x, center - kFieldHeight / 2.0f, kCaptionWidth, kFieldHeight);
      break;
    case ROW_BUTTON:
    {
      float buttonWidth = buttonWidthOf(row.control);
      place(row.control, x, center - kButtonHeight / 2.0f, buttonWidth, kButtonHeight);
      if (row.trailing != 0) {
        place(row.trailing, x + buttonWidth + kGap, center - kButtonHeight / 2.0f,
              buttonWidthOf(row.trailing), kButtonHeight);
      }
      break;
    }
    default:
      break;
    }
  }
}

void SettingsForm::scrollTo(float offset)
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  float view = m_chrome.pixelsToDips(client.bottom - client.top);
  float maximum = (std::max)(0.0f, m_contentHeight - view);
  offset = std::floor((std::max)(0.0f, (std::min)(offset, maximum)));
  if (offset == m_scroll) {
    return;
  }
  m_scroll = offset;
  placeRows();
  invalidate();
}

void SettingsForm::ensureVisible(HWND control)
{
  for (size_t i = 0; i < m_rows.size(); i++) {
    const Row &row = m_rows[i];
    if (row.control != control && row.extra != control && row.label != control &&
        row.trailing != control) {
      continue;
    }
    RECT client;
    GetClientRect(m_hwnd, &client);
    float view = m_chrome.pixelsToDips(client.bottom - client.top);
    float margin = currentTheme().spacingLarge;
    if (row.top - margin < m_scroll) {
      scrollTo(row.top - margin);
    } else if (row.top + row.height + margin > m_scroll + view) {
      scrollTo(row.top + row.height + margin - view);
    }
    return;
  }
}

void SettingsForm::onThemeChanged()
{
  // The brushes are GDI objects of the old palette.
  if (m_background != 0) {
    DeleteObject(m_background);
  }
  m_background = CreateSolidBrush(toColorRef(backgroundColor()));
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  m_fieldBrush = CreateSolidBrush(toColorRef(currentTheme().field));
  Theme::applyControlThemeTree(m_hwnd);
  invalidate();
}

void SettingsForm::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, TRUE);
  }
}

void SettingsForm::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    FillRect(dc, &ps.rcPaint, m_background);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(backgroundColor());
  float left = contentLeft();
  float width = contentWidth();
  float top = kTop - m_scroll;
  if (!m_embedded) {
    m_chrome.drawText(m_title.c_str(), D2D1::RectF(left, top, left + width, top + kTitleHeight),
                      theme.text, kTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  }
  if (!m_embedded && !m_subtitle.empty()) {
    float y = top + kTitleHeight + kHeadingGap;
    m_chrome.drawParagraph(m_subtitle.c_str(), D2D1::RectF(left, y, left + width, y + m_subtitleHeight),
                           theme.mutedText, 14.0f);
  }
  for (size_t i = 0; i < m_rows.size(); i++) {
    const Row &row = m_rows[i];
    float x = left + row.indent * kIndent;
    float y = row.top - m_scroll;
    switch (row.kind) {
    case ROW_HEADER:
      m_chrome.drawText(row.text.c_str(), D2D1::RectF(x, y, left + width, y + row.height),
                        theme.text, kHeaderSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
      break;
    case ROW_NOTE:
      m_chrome.drawParagraph(row.text.c_str(), D2D1::RectF(x, y, left + width, y + row.height),
                             theme.mutedText, kNoteSize);
      break;
    case ROW_VALUE:
      m_chrome.drawText(row.text.c_str(), D2D1::RectF(x, y, x + kLabelWidth - kGap, y + row.height),
                        theme.mutedText, kControlFontSize);
      m_chrome.drawText(row.detail.c_str(), D2D1::RectF(x + kLabelWidth, y, left + width, y + row.height),
                        theme.text, kControlFontSize);
      break;
    default:
      break;
    }
  }
  // A thin scroll indicator when the rows do not fit.
  RECT client;
  GetClientRect(m_hwnd, &client);
  float view = m_chrome.pixelsToDips(client.bottom - client.top);
  float viewWidth = m_chrome.pixelsToDips(client.right - client.left);
  if (m_contentHeight > view && view > 0.0f) {
    float thumb = (std::max)(32.0f, view * view / m_contentHeight);
    float range = view - thumb - 2.0f * kGap;
    float position = kGap + range * m_scroll / (m_contentHeight - view);
    m_chrome.fillRoundRect(D2D1::RectF(viewWidth - kScrollbarWidth - kGap / 2.0f, position,
                                       viewWidth - kGap / 2.0f, position + thumb),
                           kScrollbarWidth / 2.0f, theme.border);
  }
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}
