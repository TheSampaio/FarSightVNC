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

#ifndef _RECONNECT_PROMPT_STATE_H_
#define _RECONNECT_PROMPT_STATE_H_

#include "ReconnectPolicy.h"

// Decision of the reconnect prompt (the panel of a session tab, and the
// semantics of the former ReconnectDialog), without any window so that it
// can be tested. Times come from a wrapping 32-bit millisecond tick counter
// (GetTickCount()).
//
// With a delay the prompt counts down and reconnects by itself when it
// expires; "Stop retrying" stops the countdown and the prompt stays open.
// Without a delay there is nothing to stop. "Reconnect now" and "Close"
// decide at once. The first decision is final: a later button or an expired
// countdown changes nothing, so a session is never reconnected twice or
// both reconnected and closed.
class ReconnectPromptState
{
public:
  enum Decision
  {
    DECISION_NONE,
    DECISION_RECONNECT,
    DECISION_CLOSE
  };

  // delayMs 0: no countdown. startTick: the tick when the prompt is shown.
  ReconnectPromptState(unsigned int delayMs, unsigned int startTick)
  : m_delayMs(delayMs),
    m_startTick(startTick),
    m_counting(delayMs != 0),
    m_decision(DECISION_NONE)
  {
  }

  // The prompt has a countdown (its text and the Stop button are shown).
  bool hasCountdown() const { return m_delayMs != 0; }
  // The countdown is running: it can be stopped.
  bool isCounting() const { return m_counting && m_decision == DECISION_NONE; }
  Decision decision() const { return m_decision; }

  // Whole seconds left at tick now (0 without a countdown or once stopped).
  unsigned int secondsLeft(unsigned int now) const
  {
    if (!isCounting()) {
      return 0;
    }
    return ReconnectPolicy::secondsLeft(m_delayMs, now - m_startTick);
  }

  // Timer: DECISION_RECONNECT when the countdown expired at tick now (once).
  Decision tick(unsigned int now)
  {
    if (isCounting() && secondsLeft(now) == 0) {
      m_decision = DECISION_RECONNECT;
      return m_decision;
    }
    return DECISION_NONE;
  }

  // "Stop retrying": no automatic reconnection; the prompt stays.
  void stop()
  {
    m_counting = false;
  }

  // "Reconnect now" and "Close" (or Esc): the decision, unless one was
  // already taken (then DECISION_NONE).
  Decision reconnectNow()
  {
    return decide(DECISION_RECONNECT);
  }

  Decision close()
  {
    return decide(DECISION_CLOSE);
  }

private:
  Decision decide(Decision decision)
  {
    if (m_decision != DECISION_NONE) {
      return DECISION_NONE;
    }
    m_decision = decision;
    return decision;
  }

  unsigned int m_delayMs;
  unsigned int m_startTick;
  bool m_counting;
  Decision m_decision;
};

#endif
