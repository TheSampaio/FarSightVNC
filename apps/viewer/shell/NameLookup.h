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

#ifndef _NAME_LOOKUP_H_
#define _NAME_LOOKUP_H_

#include "util/winhdr.h"

#include <memory>
#include <string>

// Looks up in the background the name that the reverse DNS gives an IP
// address (getnameinfo with NI_NAMEREQD, the short name before the first
// dot). Each lookup runs on its own short-lived thread, off the window
// thread; its result is posted to the window given to the constructor, like
// OnlineProbe does.
//
// The window receives the message with wParam 0 and lParam a NameLookupResult
// it must delete. After detach() (the window is going away) the results of
// the lookups still running are dropped.
struct NameLookupResult
{
  std::wstring address;  // As passed to lookup().
  std::wstring name;     // Short name, empty when the DNS has none.
};

class NameLookup
{
public:
  NameLookup(HWND window, UINT message);
  ~NameLookup();

  // Starts the lookup of the IP address host; address identifies it in the
  // result.
  void lookup(const std::wstring &address, const std::wstring &host);
  // No result is posted from now on.
  void detach();

  // The short name of the computer at the IP address host (blocking), empty
  // when there is none.
  static std::wstring reverseName(const std::wstring &host);

private:
  NameLookup(const NameLookup &);
  NameLookup &operator=(const NameLookup &);

  struct Channel;
  std::shared_ptr<Channel> m_channel;
};

#endif
