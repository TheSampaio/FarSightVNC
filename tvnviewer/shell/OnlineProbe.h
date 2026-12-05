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

#ifndef _ONLINE_PROBE_H_
#define _ONLINE_PROBE_H_

#include "util/winhdr.h"

#include <memory>
#include <string>

// Checks in the background whether a computer accepts TCP connections on its
// VNC port: a non-blocking connect to host:port with a timeout
// (OnlineProbeSchedule.h kProbeTimeoutMs), closed as soon as it is
// established. No byte is sent or read, so a VNC server only sees a
// connection that closes before the RFB handshake. Each probe runs on its
// own short-lived thread, off the window thread; its result is posted to the
// window given to the constructor.
//
// The window receives message with wParam 0 and lParam an OnlineProbeResult
// it must delete. After detach() (the window is going away) the results of
// the probes still running are dropped.
struct OnlineProbeResult
{
  std::wstring address;  // As passed to probe().
  bool online;
};

class OnlineProbe
{
public:
  OnlineProbe(HWND window, UINT message);
  ~OnlineProbe();

  // Starts the probe of host:port; address identifies it in the result.
  void probe(const std::wstring &address, const std::wstring &host, int port);
  // No result is posted from now on.
  void detach();

private:
  OnlineProbe(const OnlineProbe &);
  OnlineProbe &operator=(const OnlineProbe &);

  struct Channel;
  static bool connects(const std::wstring &host, int port);
  std::shared_ptr<Channel> m_channel;
};

#endif
