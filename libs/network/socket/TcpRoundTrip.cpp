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

// SIO_TCP_INFO and TCP_INFO_v0 are declared for Windows 10 1703 (mstcpip.h);
// util/winhdr.h would fix WINVER 0x0501 and hide them, so this file sets the
// version before any header, as gui/d2d/Theme.cpp does. The ioctl fails on
// an older system, which the caller shows as an unknown latency.
#ifdef WINVER
#undef WINVER
#endif
#define WINVER 0x0A00
#ifdef _WIN32_WINNT
#undef _WIN32_WINNT
#endif
#define _WIN32_WINNT 0x0A00
#ifdef NTDDI_VERSION
#undef NTDDI_VERSION
#endif
#define NTDDI_VERSION 0x0A000003

#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>

#include "TcpRoundTrip.h"

namespace TcpRoundTrip {

bool query(SOCKET socket, unsigned long *rttUs)
{
  if (socket == INVALID_SOCKET || rttUs == 0) {
    return false;
  }
  DWORD version = 0;
  TCP_INFO_v0 info;
  ZeroMemory(&info, sizeof(info));
  DWORD returned = 0;
  if (WSAIoctl(socket, SIO_TCP_INFO, &version, sizeof(version), &info, sizeof(info), &returned,
               0, 0) != 0 || returned < sizeof(info)) {
    return false;
  }
  if (info.State != TCPSTATE_ESTABLISHED) {
    return false;
  }
  *rttUs = info.RttUs;
  return true;
}

}
