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

// Deterministic test of the schedule of the online probes of the Home page
// (tvnviewer/shell/OnlineProbeSchedule.h). No socket is opened.

#include "tvnviewer/shell/OnlineProbeSchedule.h"

using fsv::shell::ProbeRounds;
using fsv::shell::ProbeTrigger;
using fsv::shell::probeRoundDue;
using fsv::shell::probeTargets;

// Called by main() of FavoritesTest.cpp with its check().
void testOnlineProbeSchedule(void (*check)(bool, const char *))
{
  const unsigned int interval = fsv::shell::kProbeIntervalMs;
  const unsigned int gap = fsv::shell::kProbeShowGapMs;
  ProbeRounds fresh;
  // The setting off or the page hidden: never.
  check(!probeRoundDue(fresh, false, true, ProbeTrigger::Shown, 1000), "setting off never probes");
  check(!probeRoundDue(fresh, false, true, ProbeTrigger::Timer, 1000), "setting off, timer never probes");
  check(!probeRoundDue(fresh, true, false, ProbeTrigger::Shown, 1000), "hidden page never probes");
  check(!probeRoundDue(fresh, true, false, ProbeTrigger::Timer, 1000), "hidden page, timer never probes");
  // The first round starts at once.
  check(probeRoundDue(fresh, true, true, ProbeTrigger::Shown, 1000), "first show probes");
  check(probeRoundDue(fresh, true, true, ProbeTrigger::Timer, 1000), "first timer tick probes");

  ProbeRounds rounds;
  rounds.started = true;
  rounds.lastRound = 50000;
  // Timer: every interval.
  check(!probeRoundDue(rounds, true, true, ProbeTrigger::Timer, 50000 + interval - 1),
        "timer before the interval waits");
  check(probeRoundDue(rounds, true, true, ProbeTrigger::Timer, 50000 + interval), "timer at the interval");
  // Shown again: not before the gap.
  check(!probeRoundDue(rounds, true, true, ProbeTrigger::Shown, 50000 + gap - 1),
        "shown right after a round waits");
  check(probeRoundDue(rounds, true, true, ProbeTrigger::Shown, 50000 + gap), "shown after the gap probes");
  check(!probeRoundDue(rounds, false, true, ProbeTrigger::Timer, 50000 + 10 * interval),
        "setting off after rounds never probes");
  // Across the wrap of the 32-bit tick counter.
  rounds.lastRound = 0xFFFFFFFFu - 1000u;
  check(!probeRoundDue(rounds, true, true, ProbeTrigger::Timer, 5000u), "wrap: 6 s later waits");
  check(probeRoundDue(rounds, true, true, ProbeTrigger::Timer, interval), "wrap: interval later probes");

  // Targets: visible cards, no duplicates, none in flight, capped.
  std::vector<std::wstring> visible = { L"a:5900", L"b:5901", L"a:5900", L"", L"c:5902" };
  std::set<std::wstring> inFlight = { L"b:5901" };
  std::vector<std::wstring> targets = probeTargets(visible, inFlight);
  check(targets.size() == 2 && targets[0] == L"a:5900" && targets[1] == L"c:5902",
        "targets skip duplicates, empty and in-flight addresses");
  check(probeTargets(std::vector<std::wstring>(), inFlight).empty(), "no cards, no targets");
  std::vector<std::wstring> many;
  for (int i = 0; i < 50; i++) {
    many.push_back(L"h" + std::to_wstring(i) + L":5900");
  }
  check(probeTargets(many, std::set<std::wstring>()).size() == fsv::shell::kProbeMaxInFlight,
        "targets capped at the in-flight limit");
  std::set<std::wstring> busy;
  for (size_t i = 0; i < fsv::shell::kProbeMaxInFlight; i++) {
    busy.insert(L"x" + std::to_wstring(i));
  }
  check(probeTargets(many, busy).empty(), "no room, no targets");
}
