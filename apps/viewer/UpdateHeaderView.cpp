// Copyright (C) 2026 FarSightVNC contributors.
// Licensed under the GNU GPL, version 2 or (at your option) any later version.

#include "UpdateHeaderView.h"

#include "resource.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"

#include <algorithm>
#include <cmath>

namespace {

const wchar_t kWindowClassName[] = L"FsvUpdateHeader";

// Layout in DIPs.
const float kTile = 48.0f;
const float kTileRadius = 12.0f;
const float kTileIcon = 26.0f;
const float kTextGap = 16.0f;
const float kTitleSize = 20.0f;
const float kTitleHeight = 28.0f;
const float kMessageSize = 14.0f;
const float kMessageGap = 4.0f;
const float kSectionGap = 20.0f;
// The version card.
const float kCardHeight = 78.0f;
const float kCardRadius = 10.0f;
const float kCardPadding = 18.0f;
const float kCaptionSize = 12.5f;
const float kVersionSize = 19.0f;
const float kArrow = 20.0f;
// The steps.
const float kStepsHeight = 50.0f;
const float kStepDot = 24.0f;
const float kStepTextSize = 13.0f;
// The progress bar and its status line.
const float kBarHeight = 8.0f;
const float kBarGap = 10.0f;
const float kStatusSize = 13.5f;
const float kStatusHeight = 20.0f;
const float kProgressHeight = kBarHeight + kBarGap + kStatusHeight;

const UINT_PTR kAnimationTimer = 1;
const UINT kAnimationMs = 30;

// Glyphs of the system icon font: the fallback of the Lucide icons.
const wchar_t kGlyphRefresh = 0xE72C;
const wchar_t kGlyphError = 0xE783;
const wchar_t kGlyphInfo = 0xE946;
const wchar_t kGlyphForward = 0xE72A;

}

UpdateHeaderView::UpdateHeaderView(HWND parent)
: m_hwnd(0),
  m_phase(0.0f),
  m_timer(false)
{
  if (!registerClass()) {
    return;
  }
  CreateWindowExW(0, kWindowClassName, L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, parent, 0,
                  GetModuleHandle(0), this);
  if (m_hwnd != 0) {
    m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  }
}

UpdateHeaderView::~UpdateHeaderView()
{
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
}

bool UpdateHeaderView::registerClass()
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

LRESULT CALLBACK UpdateHeaderView::windowProc(HWND hwnd, UINT message, WPARAM wParam,
                                              LPARAM lParam)
{
  UpdateHeaderView *view;
  if (message == WM_NCCREATE) {
    CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
    view = static_cast<UpdateHeaderView *>(create->lpCreateParams);
    view->m_hwnd = hwnd;
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(view));
  } else {
    view = reinterpret_cast<UpdateHeaderView *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (view == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  if (message == WM_NCDESTROY) {
    SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
    view->m_hwnd = 0;
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return view->onMessage(message, wParam, lParam);
}

LRESULT UpdateHeaderView::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  if (message == Theme::changedMessage()) {
    InvalidateRect(m_hwnd, 0, FALSE);
    return 0;
  }
  switch (message) {
  case WM_SIZE:
    m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
    InvalidateRect(m_hwnd, 0, FALSE);
    return 0;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT:
    paint();
    return 0;
  case WM_TIMER:
    if (wParam == kAnimationTimer) {
      m_phase += 0.012f;
      if (m_phase > 1.0f) {
        m_phase -= 1.0f;
      }
      InvalidateRect(m_hwnd, 0, FALSE);
      return 0;
    }
    break;
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

void UpdateHeaderView::setModel(const Model &model)
{
  m_model = model;
  updateTimer();
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void UpdateHeaderView::setDpi(UINT dpi)
{
  if (m_hwnd != 0 && dpi != 0 && dpi != m_chrome.getDpi()) {
    m_chrome.setDpi(dpi);
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void UpdateHeaderView::updateTimer()
{
  bool wanted = m_model.progress && m_model.indeterminate;
  if (m_hwnd == 0 || wanted == m_timer) {
    return;
  }
  m_timer = wanted;
  if (wanted) {
    SetTimer(m_hwnd, kAnimationTimer, kAnimationMs, 0);
  } else {
    KillTimer(m_hwnd, kAnimationTimer);
  }
}

float UpdateHeaderView::textHeight(float width)
{
  float height = kTitleHeight;
  if (!m_model.message.empty()) {
    height += kMessageGap + m_chrome.measureParagraph(m_model.message.c_str(), width, kMessageSize);
  }
  return height;
}

float UpdateHeaderView::heightFor(float width)
{
  float textWidth = (std::max)(40.0f, width - kTile - kTextGap);
  float height = (std::max)(kTile, textHeight(textWidth));
  if (!m_model.newVersion.empty() || !m_model.currentVersion.empty()) {
    height += kSectionGap + kCardHeight;
  }
  if (!m_model.stepLabels[0].empty()) {
    height += kSectionGap + kStepsHeight;
  }
  if (m_model.progress) {
    height += kSectionGap + kProgressHeight;
  }
  return std::ceil(height);
}

void UpdateHeaderView::paint()
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(m_hwnd, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  if (!m_chrome.beginDraw()) {
    HBRUSH brush = CreateSolidBrush(RGB((theme.background >> 16) & 0xFF,
                                        (theme.background >> 8) & 0xFF, theme.background & 0xFF));
    FillRect(dc, &ps.rcPaint, brush);
    DeleteObject(brush);
    EndPaint(m_hwnd, &ps);
    return;
  }
  m_chrome.clear(theme.background);
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right);

  // The icon tile, the title and the message.
  D2D1_RECT_F tile = D2D1::RectF(0.0f, 0.0f, kTile, kTile);
  paintIcon(tile);
  float left = kTile + kTextGap;
  // Alone, the title is centered on the tile.
  float titleBottom = m_model.message.empty() ? kTile : kTitleHeight;
  m_chrome.drawText(m_model.title.c_str(), D2D1::RectF(left, 0.0f, width, titleBottom), theme.text,
                    kTitleSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  float textBottom = textHeight(width - left);
  if (!m_model.message.empty()) {
    m_chrome.drawParagraph(m_model.message.c_str(),
                           D2D1::RectF(left, kTitleHeight + kMessageGap, width, textBottom + 4.0f),
                           theme.mutedText, kMessageSize);
  }
  float y = (std::max)(kTile, textBottom);
  if (!m_model.newVersion.empty() || !m_model.currentVersion.empty()) {
    y = paintVersions(y + kSectionGap, 0.0f, width);
  }
  if (!m_model.stepLabels[0].empty()) {
    y = paintSteps(y + kSectionGap, 0.0f, width);
  }
  if (m_model.progress) {
    paintProgress(y + kSectionGap, 0.0f, width);
  }
  m_chrome.endDraw();
  EndPaint(m_hwnd, &ps);
}

void UpdateHeaderView::paintIcon(const D2D1_RECT_F &tile)
{
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F icon = D2D1::RectF((tile.left + tile.right - kTileIcon) / 2.0f,
                                 (tile.top + tile.bottom - kTileIcon) / 2.0f,
                                 (tile.left + tile.right + kTileIcon) / 2.0f,
                                 (tile.top + tile.bottom + kTileIcon) / 2.0f);
  switch (m_model.icon) {
  case Icon::App:
    if (!m_chrome.drawIconResource(IDI_APPICON, tile)) {
      m_chrome.fillRoundRect(tile, kTileRadius, theme.accent);
    }
    return;
  case Icon::Checking:
    m_chrome.fillRoundRect(tile, kTileRadius, theme.selected);
    if (!m_chrome.drawSvgIcon(IDR_LUCIDE_REFRESH_CW, icon, theme.accent)) {
      m_chrome.drawIconGlyph(kGlyphRefresh, icon, theme.accent, kTileIcon - 4.0f);
    }
    return;
  case Icon::Success:
  {
    // A check mark in a green circle.
    m_chrome.fillRoundRect(tile, kTileRadius, theme.successSurface);
    float cx = (tile.left + tile.right) / 2.0f;
    float cy = (tile.top + tile.bottom) / 2.0f;
    m_chrome.drawLine(D2D1::Point2F(cx - 9.0f, cy + 0.5f), D2D1::Point2F(cx - 3.0f, cy + 6.5f),
                      theme.success, 3.0f);
    m_chrome.drawLine(D2D1::Point2F(cx - 3.0f, cy + 6.5f), D2D1::Point2F(cx + 9.5f, cy - 6.0f),
                      theme.success, 3.0f);
    return;
  }
  case Icon::Error:
    m_chrome.fillRoundRect(tile, kTileRadius, theme.dangerSurface);
    if (!m_chrome.drawSvgIcon(IDR_LUCIDE_CIRCLE_ALERT, icon, theme.danger)) {
      m_chrome.drawIconGlyph(kGlyphError, icon, theme.danger, kTileIcon - 4.0f);
    }
    return;
  default:
    m_chrome.fillRoundRect(tile, kTileRadius, theme.surface);
    if (!m_chrome.drawSvgIcon(IDR_LUCIDE_INFO, icon, theme.mutedText)) {
      m_chrome.drawIconGlyph(kGlyphInfo, icon, theme.mutedText, kTileIcon - 4.0f);
    }
    return;
  }
}

float UpdateHeaderView::paintVersions(float top, float left, float right)
{
  // A card: the installed version, an arrow, the new version in the brand
  // color with its date and channel.
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F card = D2D1::RectF(left, top, right, top + kCardHeight);
  m_chrome.fillRoundRect(card, kCardRadius, Theme::isDark() ? theme.surface : theme.card);
  m_chrome.drawRoundRect(D2D1::RectF(card.left + 0.5f, card.top + 0.5f, card.right - 0.5f,
                                     card.bottom - 0.5f),
                         kCardRadius, theme.border, 1.0f);
  float half = (card.left + card.right) / 2.0f;
  float captionTop = card.top + 14.0f;
  float valueTop = captionTop + 18.0f;
  float x = card.left + kCardPadding;
  m_chrome.drawText(m_model.currentLabel.c_str(), D2D1::RectF(x, captionTop, half - kArrow, captionTop + 18.0f),
                    theme.mutedText, kCaptionSize);
  m_chrome.drawText(m_model.currentVersion.c_str(),
                    D2D1::RectF(x, valueTop, half - kArrow, valueTop + 28.0f), theme.text,
                    kVersionSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  if (!m_model.newVersion.empty()) {
    D2D1_RECT_F arrow = D2D1::RectF(half - kArrow / 2.0f - 12.0f, card.top + (kCardHeight - kArrow) / 2.0f,
                                    half + kArrow / 2.0f - 12.0f, card.top + (kCardHeight + kArrow) / 2.0f);
    if (!m_chrome.drawSvgIcon(IDR_LUCIDE_ARROW_RIGHT, arrow, theme.mutedText)) {
      m_chrome.drawIconGlyph(kGlyphForward, arrow, theme.mutedText, kArrow - 4.0f);
    }
    x = half + 8.0f;
    std::wstring caption = m_model.newLabel;
    m_chrome.drawText(caption.c_str(), D2D1::RectF(x, captionTop, card.right - kCardPadding, captionTop + 18.0f),
                      theme.mutedText, kCaptionSize);
    float versionWidth = m_chrome.measureText(m_model.newVersion.c_str(), kVersionSize,
                                              DWRITE_FONT_WEIGHT_SEMI_BOLD);
    ThemeColor accent = Theme::isDark() ? theme.selectedText : theme.accent;
    m_chrome.drawText(m_model.newVersion.c_str(),
                      D2D1::RectF(x, valueTop, x + versionWidth + 2.0f, valueTop + 28.0f), accent,
                      kVersionSize, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    if (!m_model.newDetail.empty()) {
      float detailLeft = x + versionWidth + 10.0f;
      m_chrome.drawText(m_model.newDetail.c_str(),
                        D2D1::RectF(detailLeft, valueTop + 3.0f, card.right - kCardPadding, valueTop + 28.0f),
                        theme.mutedText, kCaptionSize);
    }
  }
  return card.bottom;
}

float UpdateHeaderView::paintSteps(float top, float left, float right)
{
  // Three numbered dots joined by a line: done (a check), active (brand
  // blue) or pending (gray), with their labels under them.
  const ThemeTokens &theme = currentTheme();
  float column = (right - left) / 3.0f;
  float dotY = top + kStepDot / 2.0f;
  for (int i = 0; i < 3; i++) {
    float cx = left + column * (static_cast<float>(i) + 0.5f);
    if (i < 2) {
      float nextX = left + column * (static_cast<float>(i) + 1.5f);
      ThemeColor line = m_model.steps[i] == StepState::Done ? theme.accent : theme.border;
      m_chrome.drawLine(D2D1::Point2F(cx + kStepDot / 2.0f + 6.0f, dotY),
                        D2D1::Point2F(nextX - kStepDot / 2.0f - 6.0f, dotY), line, 2.0f);
    }
    StepState state = m_model.steps[i];
    D2D1_POINT_2F center = D2D1::Point2F(cx, dotY);
    if (state == StepState::Pending) {
      m_chrome.fillEllipse(center, kStepDot / 2.0f, kStepDot / 2.0f, theme.surface);
      m_chrome.drawRoundRect(D2D1::RectF(cx - kStepDot / 2.0f + 0.5f, dotY - kStepDot / 2.0f + 0.5f,
                                         cx + kStepDot / 2.0f - 0.5f, dotY + kStepDot / 2.0f - 0.5f),
                             kStepDot / 2.0f, theme.border, 1.0f);
    } else {
      m_chrome.fillEllipse(center, kStepDot / 2.0f, kStepDot / 2.0f, theme.accent);
    }
    D2D1_RECT_F dot = D2D1::RectF(cx - kStepDot / 2.0f, dotY - kStepDot / 2.0f, cx + kStepDot / 2.0f,
                                  dotY + kStepDot / 2.0f);
    if (state == StepState::Done) {
      m_chrome.drawLine(D2D1::Point2F(cx - 5.0f, dotY + 0.5f), D2D1::Point2F(cx - 1.5f, dotY + 4.0f),
                        theme.accentText, 2.0f);
      m_chrome.drawLine(D2D1::Point2F(cx - 1.5f, dotY + 4.0f), D2D1::Point2F(cx + 5.5f, dotY - 3.5f),
                        theme.accentText, 2.0f);
    } else {
      wchar_t number[2] = { static_cast<wchar_t>(L'1' + i), 0 };
      m_chrome.drawText(number, dot, state == StepState::Active ? theme.accentText : theme.mutedText,
                        kStepTextSize, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    m_chrome.drawText(m_model.stepLabels[i].c_str(),
                      D2D1::RectF(cx - column / 2.0f + 4.0f, dotY + kStepDot / 2.0f + 4.0f,
                                  cx + column / 2.0f - 4.0f, top + kStepsHeight),
                      state == StepState::Pending ? theme.mutedText : theme.text, kStepTextSize,
                      state == StepState::Active ? DWRITE_FONT_WEIGHT_SEMI_BOLD
                                                 : DWRITE_FONT_WEIGHT_NORMAL,
                      DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  return top + kStepsHeight;
}

void UpdateHeaderView::paintProgress(float top, float left, float right)
{
  const ThemeTokens &theme = currentTheme();
  D2D1_RECT_F track = D2D1::RectF(left, top, right, top + kBarHeight);
  m_chrome.fillRoundRect(track, kBarHeight / 2.0f, Theme::isDark() ? theme.control : theme.border);
  float width = right - left;
  if (m_model.indeterminate) {
    // A segment a third of the bar wide moving from left to right.
    float segment = width / 3.0f;
    float start = left - segment + (width + segment) * m_phase;
    D2D1_RECT_F bar = D2D1::RectF((std::max)(left, start), top, (std::min)(right, start + segment),
                                  top + kBarHeight);
    if (bar.right > bar.left) {
      m_chrome.pushClip(track);
      m_chrome.fillRoundRect(bar, kBarHeight / 2.0f, theme.accent);
      m_chrome.popClip();
    }
  } else {
    double fraction = (std::max)(0.0, (std::min)(1.0, m_model.fraction));
    float fill = static_cast<float>(width * fraction);
    if (fill > 0.0f) {
      m_chrome.fillRoundRect(D2D1::RectF(left, top, left + (std::max)(fill, kBarHeight), top + kBarHeight),
                             kBarHeight / 2.0f, theme.accent);
    }
  }
  float textTop = top + kBarHeight + kBarGap;
  m_chrome.drawText(m_model.progressText.c_str(), D2D1::RectF(left, textTop, right, textTop + kStatusHeight),
                    theme.mutedText, kStatusSize);
}
