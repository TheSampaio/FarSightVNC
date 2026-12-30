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
// Added for FarSightVNC on 2026-12-30: chat with the user of this machine.
//

#ifndef __LOCALCHATLISTENER_H__
#define __LOCALCHATLISTENER_H__

#include "util/StringStorage.h"

// Receives what the user of this machine typed in the chat window of the
// server (already cleaned, rfb/ChatText.h). Called in a thread of the
// desktop (the chat window or the desktop server channel), never in the
// thread of a viewer session.
class LocalChatListener
{
public:
  virtual void onLocalChatMessage(const StringStorage *text) = 0;

protected:
  ~LocalChatListener() {}
};

#endif // __LOCALCHATLISTENER_H__
