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
// Added for FarSightVNC on 2026-12-30: the search box of the Settings page.
//

#ifndef _SETTINGS_SEARCH_H_
#define _SETTINGS_SEARCH_H_

#include <cstddef>
#include <string>
#include <vector>

// The search of the Settings page, without any window so that it can be
// tested: the sections whose texts (title, headers, labels of the settings,
// SettingsSections::searchTexts()) hold every word typed, in any case and
// with or without accents ("conexao" finds "Conexão").
namespace fsv::shell {

namespace settings_search_detail {

// Lower case without the accent, for the Latin-1 letters of Portuguese.
inline wchar_t fold(wchar_t c)
{
  if (c >= L'A' && c <= L'Z') {
    return static_cast<wchar_t>(c - L'A' + L'a');
  }
  if (c >= 0xC0 && c <= 0xDE && c != 0xD7) {
    c = static_cast<wchar_t>(c + 0x20);
  }
  switch (c) {
  case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5:
    return L'a';
  case 0xE7:
    return L'c';
  case 0xE8: case 0xE9: case 0xEA: case 0xEB:
    return L'e';
  case 0xEC: case 0xED: case 0xEE: case 0xEF:
    return L'i';
  case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6:
    return L'o';
  case 0xF9: case 0xFA: case 0xFB: case 0xFC:
    return L'u';
  default:
    return c;
  }
}

inline std::wstring folded(const std::wstring &text)
{
  std::wstring result = text;
  for (wchar_t &c : result) {
    c = fold(c);
  }
  return result;
}

// The words of the query, folded.
inline std::vector<std::wstring> words(const std::wstring &query)
{
  std::vector<std::wstring> result;
  std::wstring word;
  for (wchar_t c : query) {
    if (c == L' ' || c == L'\t') {
      if (!word.empty()) {
        result.push_back(folded(word));
        word.clear();
      }
    } else {
      word += c;
    }
  }
  if (!word.empty()) {
    result.push_back(folded(word));
  }
  return result;
}

} // namespace settings_search_detail

// The indices of the sections (sectionTexts[i] are the texts of section i)
// where every word of query is part of one of the texts. An empty query (or
// only spaces) matches every section.
inline std::vector<size_t> matchingSections(const std::vector<std::vector<std::wstring>> &sectionTexts,
                                            const std::wstring &query)
{
  using namespace settings_search_detail;
  std::vector<std::wstring> wanted = words(query);
  std::vector<size_t> result;
  for (size_t i = 0; i < sectionTexts.size(); i++) {
    std::wstring all;
    for (const std::wstring &text : sectionTexts[i]) {
      all += folded(text);
      all += L'\n';
    }
    bool every = true;
    for (const std::wstring &word : wanted) {
      every = every && all.find(word) != std::wstring::npos;
    }
    if (every) {
      result.push_back(i);
    }
  }
  return result;
}

} // namespace fsv::shell

#endif // _SETTINGS_SEARCH_H_
