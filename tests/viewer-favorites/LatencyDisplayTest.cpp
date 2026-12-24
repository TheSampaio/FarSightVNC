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

// Deterministic test of the latency counter of the session toolbar
// (viewer/shell/LatencyDisplay.h): the text for a round-trip time in
// microseconds and its good, fair and poor colors. No window is created.

#include "viewer/shell/LatencyDisplay.h"

using fsv::shell::LatencyLevel;
using fsv::shell::formatLatency;
using fsv::shell::latencyLevel;

// Called by main() of FavoritesTest.cpp with its check().
void testLatencyDisplay(void (*check)(bool, const char *))
{
  check(formatLatency(false, 0) == L"\x2014 ms", "no value: an em dash");
  check(formatLatency(false, 12000) == L"\x2014 ms", "an unknown value is never shown");
  check(formatLatency(true, 0) == L"<1 ms", "0 us reads <1 ms");
  check(formatLatency(true, 120) == L"<1 ms", "loopback (120 us) reads <1 ms");
  check(formatLatency(true, 499) == L"<1 ms", "499 us reads <1 ms");
  check(formatLatency(true, 500) == L"1 ms", "500 us rounds up to 1 ms");
  check(formatLatency(true, 12000) == L"12 ms", "12 ms");
  check(formatLatency(true, 12499) == L"12 ms", "12.499 ms rounds down");
  check(formatLatency(true, 12500) == L"13 ms", "12.5 ms rounds up");
  check(formatLatency(true, 9999000) == L"9999 ms", "9999 ms still in full");
  check(formatLatency(true, 10000000) == L"9999+ ms", "ten seconds is capped");
  check(formatLatency(true, 0xFFFFFFFFul) == L"9999+ ms", "the largest value is capped");

  check(latencyLevel(false, 0) == LatencyLevel::Unknown, "no value: unknown level");
  check(latencyLevel(true, 0) == LatencyLevel::Good, "loopback is good");
  check(latencyLevel(true, 49499) == LatencyLevel::Good, "49 ms is good");
  check(latencyLevel(true, 49500) == LatencyLevel::Fair, "50 ms (rounded) is fair");
  check(latencyLevel(true, 149000) == LatencyLevel::Fair, "149 ms is fair");
  check(latencyLevel(true, 150000) == LatencyLevel::Poor, "150 ms is poor");
  check(latencyLevel(true, 0xFFFFFFFFul) == LatencyLevel::Poor, "a huge value is poor");
  // The color and the text agree: what reads "50 ms" is fair.
  check(formatLatency(true, 49500) == L"50 ms" && latencyLevel(true, 49500) == LatencyLevel::Fair,
        "the level follows the rounded text");
}
