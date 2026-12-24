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
// Added for FarSightVNC on 2026-12-24.
//

#include "MenuIcons.h"

#include "ChromeRenderer.h"
#include "SvgIcons.h"
#include "Theme.h"
#include "gui/DpiUtils.h"

namespace {

template <class T> void safeRelease(T *&object)
{
  if (object != 0) {
    object->Release();
    object = 0;
  }
}

// Finds the item with the command id in menu or one of its submenus.
bool findItem(HMENU menu, UINT commandId, HMENU *owner, MENUITEMINFOW *state)
{
  int count = GetMenuItemCount(menu);
  for (int i = 0; i < count; i++) {
    MENUITEMINFOW info;
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    info.fMask = MIIM_ID | MIIM_STATE | MIIM_SUBMENU | MIIM_FTYPE;
    if (!GetMenuItemInfoW(menu, i, TRUE, &info)) {
      continue;
    }
    if (info.hSubMenu != 0) {
      if (findItem(info.hSubMenu, commandId, owner, state)) {
        return true;
      }
      continue;
    }
    if (!(info.fType & MFT_SEPARATOR) && info.wID == commandId) {
      *owner = menu;
      *state = info;
      return true;
    }
  }
  return false;
}

}

MenuIcons::MenuIcons(UINT dpi)
: m_size(DpiUtils::getSystemMetrics(SM_CXSMICON, dpi != 0 ? dpi : 96)),
  m_ready(-1),
  m_target(0),
  m_icons(0)
{
  if (m_size <= 0) {
    m_size = 16;
  }
}

MenuIcons::~MenuIcons()
{
  // The documents of the cache belong to the target.
  if (m_icons != 0) {
    m_icons->release();
    delete m_icons;
  }
  safeRelease(m_target);
  // The menu is gone (or no longer shown): its items keep a stale handle
  // that nothing draws again.
  for (size_t i = 0; i < m_bitmaps.size(); i++) {
    DeleteObject(m_bitmaps[i]);
  }
}

bool MenuIcons::prepare()
{
  if (m_ready >= 0) {
    return m_ready == 1;
  }
  m_ready = 0;
  ID2D1Factory *factory = ChromeRenderer::getD2DFactory();
  if (factory == 0) {
    return false;
  }
  // Pixels are DIPs here: the size already follows the DPI of the menu.
  // Premultiplied alpha, as a 32-bit menu bitmap needs it.
  D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
    D2D1_RENDER_TARGET_TYPE_DEFAULT,
    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
  if (FAILED(factory->CreateDCRenderTarget(&properties, &m_target))) {
    m_target = 0;
    return false;
  }
  m_icons = new SvgIconCache;
  if (!m_icons->attach(m_target)) {
    return false;
  }
  m_ready = 1;
  return true;
}

HBITMAP MenuIcons::render(int resourceId, ThemeColor color)
{
  if (!prepare()) {
    return 0;
  }
  BITMAPINFO info;
  ZeroMemory(&info, sizeof(info));
  info.bmiHeader.biSize = sizeof(info.bmiHeader);
  info.bmiHeader.biWidth = m_size;
  info.bmiHeader.biHeight = -m_size;  // Top-down.
  info.bmiHeader.biPlanes = 1;
  info.bmiHeader.biBitCount = 32;
  info.bmiHeader.biCompression = BI_RGB;
  void *bits = 0;
  HDC dc = CreateCompatibleDC(0);
  if (dc == 0) {
    return 0;
  }
  HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, 0, 0);
  if (bitmap == 0) {
    DeleteDC(dc);
    return 0;
  }
  ZeroMemory(bits, static_cast<size_t>(m_size) * m_size * 4);
  HGDIOBJ old = SelectObject(dc, bitmap);
  RECT area = { 0, 0, m_size, m_size };
  bool drawn = false;
  if (SUCCEEDED(m_target->BindDC(dc, &area))) {
    m_target->BeginDraw();
    m_target->SetTransform(D2D1::Matrix3x2F::Identity());
    m_target->Clear(D2D1::ColorF(0, 0.0f));
    float size = static_cast<float>(m_size);
    drawn = m_icons->draw(resourceId, D2D1::RectF(0.0f, 0.0f, size, size), color);
    drawn = SUCCEEDED(m_target->EndDraw()) && drawn;
  }
  SelectObject(dc, old);
  DeleteDC(dc);
  if (!drawn) {
    DeleteObject(bitmap);
    return 0;
  }
  return bitmap;
}

bool MenuIcons::set(HMENU menu, UINT commandId, int resourceId)
{
  HMENU owner = 0;
  MENUITEMINFOW state;
  if (menu == 0 || !findItem(menu, commandId, &owner, &state)) {
    return false;
  }
  const ThemeTokens &theme = Theme::tokens();
  bool disabled = (state.fState & MFS_DISABLED) != 0;
  HBITMAP bitmap = render(resourceId, disabled ? theme.disabledText : theme.text);
  if (bitmap == 0) {
    return false;
  }
  m_bitmaps.push_back(bitmap);
  MENUITEMINFOW item;
  ZeroMemory(&item, sizeof(item));
  item.cbSize = sizeof(item);
  item.fMask = MIIM_BITMAP;
  item.hbmpItem = bitmap;
  return SetMenuItemInfoW(owner, commandId, FALSE, &item) != 0;
}
