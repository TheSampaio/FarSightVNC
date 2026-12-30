// Copyright (C) 2026 FarSightVNC contributors.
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
// Added for FarSightVNC on 2026-12-30: language, theme and texts of the
// windows the FarSight server shows to the user of its machine (chat window,
// privacy screen).
//

#ifndef __REMOTEASSISTLOOK_H__
#define __REMOTEASSISTLOOK_H__

#include "util/CommonHeader.h"
#include "log-writer/LogWriter.h"

// Texts of the windows of the server machine, in English and Brazilian
// Portuguese.
enum RemoteAssistTextId
{
  RA_CHAT_TITLE,
  RA_CHAT_NOTICE,
  RA_CHAT_TECHNICIAN,
  RA_CHAT_YOU,
  RA_CHAT_PLACEHOLDER,
  RA_CHAT_SEND,
  RA_PRIVACY_TITLE,
  RA_PRIVACY_DETAIL,
  RA_TEXT_COUNT
};

// How the windows look for the user of the interactive session: the
// Windows display language (Portuguese or English) and the app theme
// (Settings > Personalization > Colors, "Choose your app mode").
//
// The server may run as the service's desktop server, under the SYSTEM
// account: the current user's registry is then not the one of the user in
// front of the screen. read() impersonates the user of the session of this
// process when it can (WTSQueryUserToken needs the SYSTEM account) and reads
// the registry of the running user otherwise (application mode).
struct RemoteAssistLook
{
  bool dark;
  bool portuguese;

  static RemoteAssistLook read(LogWriter *log);

  const wchar_t *text(RemoteAssistTextId id) const;

  // Colors (COLORREF) of the palette of the viewer (gui/d2d/ThemeTokens.h).
  COLORREF background() const;
  COLORREF field() const;
  COLORREF border() const;
  COLORREF textColor() const;
  COLORREF mutedText() const;
  COLORREF accent() const;
  COLORREF accentText() const;
};

#endif // __REMOTEASSISTLOOK_H__
