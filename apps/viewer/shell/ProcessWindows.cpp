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
// Added for FarSightVNC on 2026-12-24: messages to every window of the
// viewer process (language change, favorites change).
//

#include "ProcessWindows.h"

namespace {

BOOL CALLBACK postToChild(HWND hwnd, LPARAM message)
{
  PostMessageW(hwnd, static_cast<UINT>(message), 0, 0);
  return TRUE;
}

BOOL CALLBACK postToTopLevel(HWND hwnd, LPARAM message)
{
  DWORD processId = 0;
  GetWindowThreadProcessId(hwnd, &processId);
  if (processId != GetCurrentProcessId()) {
    return TRUE;
  }
  PostMessageW(hwnd, static_cast<UINT>(message), 0, 0);
  EnumChildWindows(hwnd, postToChild, message);
  return TRUE;
}

} // namespace

void postToProcessWindows(UINT message)
{
  EnumWindows(postToTopLevel, static_cast<LPARAM>(message));
}

namespace FavoritesSync {

UINT changedMessage()
{
  static UINT message = RegisterWindowMessageW(L"FarSightVNCFavoritesChanged");
  return message;
}

void notifyChanged()
{
  postToProcessWindows(changedMessage());
}

} // namespace FavoritesSync
