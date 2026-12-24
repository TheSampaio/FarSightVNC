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
// Added for FarSightVNC on 2026-12-24: the round-trip time of a TCP
// connection, as the system measures it, for the latency of a session.
//

#ifndef _TCP_ROUND_TRIP_H_
#define _TCP_ROUND_TRIP_H_

// No util/winhdr.h: TcpRoundTrip.cpp includes this header under a newer
// WINVER.
#include <winsock2.h>

namespace TcpRoundTrip {

// Smoothed round-trip time of the connected TCP socket in microseconds, as
// the TCP stack of Windows measures it from the acknowledgements of the data
// that the connection sends anyway (WSAIoctl SIO_TCP_INFO, TCP_INFO_v0
// RttUs). It reads a counter of the system and sends nothing. Returns false
// before Windows 10 1703 and for a socket that is not connected.
bool query(SOCKET socket, unsigned long *rttUs);

}

#endif
