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
// Added for FarSightVNC on 2026-12-24: the latency counter of the session
// toolbar (the round-trip time of the TCP connection).
//

#ifndef _LATENCY_DISPLAY_H_
#define _LATENCY_DISPLAY_H_

#include <string>

namespace fsv::shell {

// How the round-trip time reads: the color of the counter.
enum class LatencyLevel
{
  Unknown, // No value (before the connection, Windows before 10 1703).
  Good,    // Below kLatencyFairMs: typing and the mouse feel immediate.
  Fair,    // Below kLatencyPoorMs: noticeable, still usable.
  Poor     // kLatencyPoorMs or more.
};

// Thresholds in milliseconds, the usual ones of remote desktop tools.
const unsigned long kLatencyFairMs = 50;
const unsigned long kLatencyPoorMs = 150;

// Round-trip time in whole milliseconds, rounded to the nearest.
inline unsigned long latencyMs(unsigned long rttUs)
{
  return rttUs / 1000 + (rttUs % 1000 >= 500 ? 1 : 0);
}

inline LatencyLevel latencyLevel(bool known, unsigned long rttUs)
{
  if (!known) {
    return LatencyLevel::Unknown;
  }
  unsigned long ms = latencyMs(rttUs);
  if (ms < kLatencyFairMs) {
    return LatencyLevel::Good;
  }
  return ms < kLatencyPoorMs ? LatencyLevel::Fair : LatencyLevel::Poor;
}

// Text of the counter: "12 ms", "<1 ms" below half a millisecond (a local
// network or the same computer), "\x2014 ms" (an em dash) without a value.
// Values of ten seconds and more read "9999+ ms", so the text stays short.
inline std::wstring formatLatency(bool known, unsigned long rttUs)
{
  if (!known) {
    return L"\x2014 ms";
  }
  unsigned long ms = latencyMs(rttUs);
  if (ms == 0) {
    return L"<1 ms";
  }
  if (ms > 9999) {
    return L"9999+ ms";
  }
  return std::to_wstring(ms) + L" ms";
}

} // namespace fsv::shell

#endif // _LATENCY_DISPLAY_H_
