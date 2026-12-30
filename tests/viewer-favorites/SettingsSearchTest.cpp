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
//

// Deterministic test of the search box of the Settings page
// (viewer/shell/SettingsSearch.h). No window is created.

#include "viewer/shell/SettingsSearch.h"

#include <string>
#include <vector>

using fsv::shell::matchingSections;

// Called by main() of FavoritesTest.cpp with its check().
void testSettingsSearch(void (*check)(bool, const char *))
{
  std::vector<std::vector<std::wstring>> sections = {
    { L"General", L"Language", L"Show the toolbar in new sessions", L"History" },
    { L"Appearance", L"Theme", L"Dark" },
    { L"Advanced", L"Listening mode", L"Port for incoming connections", L"Log level" },
    { L"Conex\x00E3o", L"Codifica\x00E7\x00E3o preferida" },
  };
  check(matchingSections(sections, L"").size() == 4, "an empty search shows every section");
  check(matchingSections(sections, L"   ").size() == 4, "spaces alone show every section");
  std::vector<size_t> port = matchingSections(sections, L"port");
  check(port.size() == 1 && port[0] == 2, "\"port\" finds the listening port in Advanced");
  std::vector<size_t> theme = matchingSections(sections, L"THEME");
  check(theme.size() == 1 && theme[0] == 1, "the search ignores case");
  std::vector<size_t> accents = matchingSections(sections, L"conexao");
  check(accents.size() == 1 && accents[0] == 3, "the search ignores accents (conexao finds Conex\x00E3o)");
  check(matchingSections(sections, L"codifica\x00E7\x00E3o").size() == 1, "accents typed still match");
  std::vector<size_t> words = matchingSections(sections, L"log level");
  check(words.size() == 1 && words[0] == 2, "every word must be found in the section");
  check(matchingSections(sections, L"log theme").empty(), "words from two sections match none");
  check(matchingSections(sections, L"zzqq").empty(), "nothing matches an unknown word");
  std::vector<size_t> many = matchingSections(sections, L"e");
  check(many.size() == 4 && many[0] == 0 && many[3] == 3, "results keep the order of the navigation");
}
