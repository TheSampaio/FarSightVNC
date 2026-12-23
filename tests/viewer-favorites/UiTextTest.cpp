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

// Deterministic test of the texts of the interface (viewer/shell/UiText.h):
// every text has an English and a Brazilian Portuguese version with the
// same printf placeholders, the table is in the order of its enum, the
// accented letters survive the compiler, and the Language setting resolves
// as Settings > General describes it. No window is created.

#include "viewer/shell/UiText.h"

#include <string>
#include <vector>

using namespace fsv::i18n;

namespace {

// The printf conversions of a format ("%u", "%.1f", "%s"), "%%" ignored.
std::vector<std::wstring> placeholders(const wchar_t *text)
{
  std::vector<std::wstring> result;
  for (const wchar_t *c = text; *c != 0; c++) {
    if (*c != L'%') {
      continue;
    }
    if (c[1] == L'%') {
      c++;
      continue;
    }
    std::wstring spec(1, L'%');
    const wchar_t *p = c + 1;
    while (*p != 0 && wcschr(L"-+ #0123456789.hlLzjtI", *p) != 0) {
      spec += *p++;
    }
    if (*p != 0) {
      spec += *p;
    }
    result.push_back(spec);
    c = *p != 0 ? p : p - 1;
  }
  return result;
}

void testTable(void (*check)(bool, const char *))
{
  bool ordered = true;
  bool english = true;
  bool portuguese = true;
  bool samePlaceholders = true;
  bool noOuterSpaces = true;
  size_t count = sizeof(kTexts) / sizeof(kTexts[0]);
  for (size_t i = 0; i < count; i++) {
    const TextEntry &entry = kTexts[i];
    ordered = ordered && static_cast<size_t>(entry.id) == i;
    english = english && entry.en != 0 && entry.en[0] != 0;
    portuguese = portuguese && entry.pt != 0 && entry.pt[0] != 0;
    if (entry.en == 0 || entry.pt == 0) {
      continue;
    }
    if (placeholders(entry.en) != placeholders(entry.pt)) {
      samePlaceholders = false;
      printf("  placeholders differ in text %u\n", static_cast<unsigned>(i));
    }
    size_t en = wcslen(entry.en);
    size_t pt = wcslen(entry.pt);
    bool enSpaces = entry.en[0] == L' ' || entry.en[en - 1] == L' ';
    bool ptSpaces = entry.pt[0] == L' ' || entry.pt[pt - 1] == L' ';
    if (enSpaces != ptSpaces) {
      noOuterSpaces = false;
      printf("  outer spaces differ in text %u\n", static_cast<unsigned>(i));
    }
  }
  check(count == static_cast<size_t>(T::Count), "one entry per text");
  check(ordered, "the table is in the order of the enum");
  check(english, "every text has an English version");
  check(portuguese, "every text has a Brazilian Portuguese version");
  check(samePlaceholders, "both versions have the same printf placeholders");
  check(noOuterSpaces, "both versions start and end alike (spaces)");
  check(placeholders(L"%u of %u (%.1f%%) %s") ==
          std::vector<std::wstring>({ L"%u", L"%u", L"%.1f", L"%s" }),
        "placeholders are found");
}

void testText(void (*check)(bool, const char *))
{
  // UiText.h is UTF-8 with a BOM: without it, MSVC would read the e with a
  // circumflex as two letters.
  check(std::wstring(text(T::LanguagePortuguese, Language::English)) == L"Portugu\x00EAs (Brasil)",
        "accented letters are read as such");
  check(std::wstring(text(T::LanguageHeader, Language::English)) == L"Language", "English text");
  check(std::wstring(text(T::LanguageHeader, Language::Portuguese)) == L"Idioma", "Portuguese text");
  check(std::wstring(text(T::Count, Language::English)).empty(), "no text past the table");
  Language saved = language();
  setLanguage(Language::Portuguese);
  check(std::wstring(tr(T::LanguageHeader)) == L"Idioma", "tr() follows the language");
  setLanguage(Language::English);
  check(std::wstring(tr(T::LanguageHeader)) == L"Language", "tr() back in English");
  setLanguage(saved);
}

void testLanguageSetting(void (*check)(bool, const char *))
{
  check(resolveLanguage(LanguageSetting::Automatic, L"pt-BR") == Language::Portuguese,
        "Automatic: Brazilian Windows gives Portuguese");
  check(resolveLanguage(LanguageSetting::Automatic, L"pt-PT") == Language::Portuguese,
        "Automatic: any Portuguese Windows gives Portuguese");
  check(resolveLanguage(LanguageSetting::Automatic, L"pt") == Language::Portuguese,
        "Automatic: neutral Portuguese");
  check(resolveLanguage(LanguageSetting::Automatic, L"en-US") == Language::English,
        "Automatic: English Windows gives English");
  check(resolveLanguage(LanguageSetting::Automatic, L"es-ES") == Language::English,
        "Automatic: another language gives English");
  check(resolveLanguage(LanguageSetting::Automatic, L"ptx") == Language::English,
        "Automatic: only the pt language code");
  check(resolveLanguage(LanguageSetting::Automatic, L"") == Language::English &&
          resolveLanguage(LanguageSetting::Automatic, 0) == Language::English,
        "Automatic: unknown Windows language gives English");
  check(resolveLanguage(LanguageSetting::English, L"pt-BR") == Language::English,
        "English wins over Windows");
  check(resolveLanguage(LanguageSetting::Portuguese, L"en-US") == Language::Portuguese,
        "Portuguese wins over Windows");

  const LanguageSetting all[3] = { LanguageSetting::Automatic, LanguageSetting::English,
                                   LanguageSetting::Portuguese };
  bool roundTrip = true;
  for (int i = 0; i < 3; i++) {
    roundTrip = roundTrip && parseSetting(settingName(all[i])) == all[i];
  }
  check(roundTrip, "the stored names read back");
  check(std::wstring(settingName(LanguageSetting::Portuguese)) == L"pt-BR", "stored as pt-BR");
  check(parseSetting(L"PT-br") == LanguageSetting::Portuguese, "stored name in any case");
  check(parseSetting(L"fr") == LanguageSetting::Automatic && parseSetting(0) == LanguageSetting::Automatic,
        "an unknown value is Automatic");
}

} // namespace

// Called by main() of FavoritesTest.cpp with its check().
void testUiText(void (*check)(bool, const char *))
{
  testTable(check);
  testText(check);
  testLanguageSetting(check);
}
