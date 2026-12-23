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

// Deterministic test of the decision of the reconnect prompt
// (tvnviewer/ReconnectPromptState.h): countdown, Stop retrying, Reconnect
// now, Close and the tick counter wrap. No window is created.

#include "tvnviewer/ReconnectPromptState.h"

// Called by main() of FavoritesTest.cpp with its check().
void testReconnectPromptState(void (*check)(bool, const char *))
{
  typedef ReconnectPromptState S;

  // A 4 s countdown started at tick 1000.
  S counting(4000, 1000);
  check(counting.hasCountdown() && counting.isCounting(), "a delay starts the countdown");
  check(counting.secondsLeft(1000) == 4, "4 s left at the start");
  check(counting.secondsLeft(2500) == 3, "seconds round up");
  check(counting.tick(4999) == S::DECISION_NONE, "no decision before the delay");
  check(counting.tick(5000) == S::DECISION_RECONNECT, "the expired countdown reconnects");
  check(counting.decision() == S::DECISION_RECONNECT, "the decision is kept");
  check(counting.tick(6000) == S::DECISION_NONE, "the countdown reconnects only once");
  check(counting.close() == S::DECISION_NONE, "Close after the reconnection changes nothing");
  check(!counting.isCounting() && counting.secondsLeft(6000) == 0, "no countdown after it");

  // Stop retrying: the prompt stays, nothing happens by itself.
  S stopped(2000, 0);
  stopped.stop();
  check(stopped.hasCountdown() && !stopped.isCounting(), "Stop retrying stops the countdown");
  check(stopped.secondsLeft(500) == 0, "no seconds shown once stopped");
  check(stopped.tick(10000) == S::DECISION_NONE, "a stopped countdown never reconnects");
  check(stopped.decision() == S::DECISION_NONE, "the prompt stays open after Stop retrying");
  check(stopped.reconnectNow() == S::DECISION_RECONNECT, "Reconnect now after Stop retrying");

  // Close during the countdown wins over the timer.
  S closed(2000, 0);
  check(closed.close() == S::DECISION_CLOSE, "Close decides");
  check(closed.tick(5000) == S::DECISION_NONE, "the timer cannot reconnect a closed prompt");
  check(closed.reconnectNow() == S::DECISION_NONE, "Reconnect now after Close changes nothing");
  check(closed.decision() == S::DECISION_CLOSE, "Close is kept");

  // Reconnect now during the countdown.
  S now(16000, 0);
  check(now.reconnectNow() == S::DECISION_RECONNECT, "Reconnect now decides at once");
  check(now.tick(16000) == S::DECISION_NONE, "no second reconnection from the timer");

  // Without a delay: no countdown, nothing to stop.
  S manual(0, 123);
  check(!manual.hasCountdown() && !manual.isCounting(), "no delay, no countdown");
  check(manual.tick(0xFFFFFFFFu) == S::DECISION_NONE, "no delay never reconnects by itself");
  check(manual.close() == S::DECISION_CLOSE, "Close without a countdown");

  // Across the wrap of the tick counter.
  S wrap(4000, 0xFFFFF800u);
  check(wrap.secondsLeft(0xFFFFF800u + 1500u) == 3, "seconds left before the wrap");
  check(wrap.secondsLeft(0x00000100u) == 2, "seconds left after the wrap");
  check(wrap.tick(0x00000100u) == S::DECISION_NONE, "not expired just after the wrap");
  check(wrap.tick(0xFFFFF800u + 4000u) == S::DECISION_RECONNECT, "expires across the wrap");
}
