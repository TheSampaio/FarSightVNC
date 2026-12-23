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

#ifndef _ONLINE_PROBE_SCHEDULE_H_
#define _ONLINE_PROBE_SCHEDULE_H_

#include <set>
#include <string>
#include <vector>

// When the Home page checks whether its saved computers are online, without
// any window or socket type so that it can be tested. A round probes the
// cards on screen (OnlineProbe.h: a TCP connect to host:port that is closed
// at once, no RFB byte sent) when the Home page is shown and then every
// kProbeIntervalMs while it stays visible; never while the setting "Show
// online status of saved computers" is off. Times are GetTickCount() values
// in milliseconds; the differences are unsigned, so they survive the wrap of
// the 32-bit counter.
namespace fsv::shell {

// Interval of the rounds while the Home page is visible.
const unsigned int kProbeIntervalMs = 60000;
// A Home page shown again sooner than this after a round (switching tabs
// back and forth) does not start another one.
const unsigned int kProbeShowGapMs = 10000;
// Connect timeout of one probe.
const unsigned int kProbeTimeoutMs = 1500;
// At most this many probes run at a time.
const size_t kProbeMaxInFlight = 32;

enum class ProbeTrigger
{
  Shown,  // The Home page was shown (or its list changed).
  Timer   // The periodic timer fired.
};

// State of the rounds of one Home page.
struct ProbeRounds
{
  bool started = false;          // A round ran before.
  unsigned int lastRound = 0;    // Tick of the last round.
};

// True when a round must start now. Never when the setting is off or the
// page is not visible; the first round starts at once.
inline bool probeRoundDue(const ProbeRounds &rounds, bool enabled, bool visible,
                          ProbeTrigger trigger, unsigned int now)
{
  if (!enabled || !visible) {
    return false;
  }
  if (!rounds.started) {
    return true;
  }
  unsigned int elapsed = now - rounds.lastRound;
  return elapsed >= (trigger == ProbeTrigger::Timer ? kProbeIntervalMs : kProbeShowGapMs);
}

// Addresses ("host:port") of a round: those of the cards on screen, without
// duplicates and without those whose probe still runs, no more than room
// for kProbeMaxInFlight probes in flight, in the order of the cards.
inline std::vector<std::wstring> probeTargets(const std::vector<std::wstring> &visible,
                                              const std::set<std::wstring> &inFlight)
{
  std::vector<std::wstring> targets;
  std::set<std::wstring> taken;
  size_t room = inFlight.size() >= kProbeMaxInFlight ? 0 : kProbeMaxInFlight - inFlight.size();
  for (const std::wstring &address : visible) {
    if (targets.size() >= room) {
      break;
    }
    if (address.empty() || inFlight.count(address) != 0 || !taken.insert(address).second) {
      continue;
    }
    targets.push_back(address);
  }
  return targets;
}

} // namespace fsv::shell

#endif
