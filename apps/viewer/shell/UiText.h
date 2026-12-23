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

#ifndef _UI_TEXT_H_
#define _UI_TEXT_H_

#include <cstddef>
#include <cwchar>

// The texts of the FarSightVNC interface in English and in Brazilian
// Portuguese, in one table, without any window or registry type so that
// they can be tested (viewer-favorites-test checks that every text has both
// translations and the same printf placeholders in each).
//
// The legacy TightVNC dialogs, menus and message boxes keep their English
// resources. This file is UTF-8 with a BOM, so that MSVC reads the accented
// letters as such (the test checks one of them).
//
// Usage: tr(T::HomeHeading). The language comes from setLanguage(), which
// the viewer calls at start up and when the setting changes (Language.h).
namespace fsv::i18n {

enum class Language
{
  English,
  Portuguese
};

// The choice of Settings > General > Language.
enum class LanguageSetting
{
  Automatic,
  English,
  Portuguese
};

// Every text of the table. The order is the order of kTexts below.
enum class T : unsigned
{
  // Language setting.
  LanguageHeader,
  LanguageLabel,
  LanguageAutomatic,
  LanguageEnglish,
  LanguagePortuguese,
  LanguageNote,

  Count
};

struct TextEntry
{
  T id;
  const wchar_t *en;
  const wchar_t *pt;
};

// clang-format off
inline constexpr TextEntry kTexts[] = {
  { T::LanguageHeader, L"Language", L"Idioma" },
  { T::LanguageLabel, L"Interface language", L"Idioma da interface" },
  { T::LanguageAutomatic, L"Automatic (Windows language)", L"Automático (idioma do Windows)" },
  { T::LanguageEnglish, L"English", L"English" },
  { T::LanguagePortuguese, L"Português (Brasil)", L"Português (Brasil)" },
  { T::LanguageNote,
    L"Automatic uses Português (Brasil) when Windows is in Portuguese and English otherwise. "
    L"The legacy dialogs inherited from TightVNC stay in English.",
    L"Automático usa o Português (Brasil) quando o Windows está em português e o inglês nos "
    L"outros casos. As janelas antigas herdadas do TightVNC continuam em inglês." },
};
// clang-format on

static_assert(sizeof(kTexts) / sizeof(kTexts[0]) == static_cast<size_t>(T::Count),
              "every text of T has an entry in kTexts");

namespace uitext_detail {

inline Language &activeLanguage()
{
  static Language language = Language::English;
  return language;
}

} // namespace uitext_detail

// The text in language; the English one when the translation is missing.
inline const wchar_t *text(T id, Language language)
{
  size_t index = static_cast<size_t>(id);
  if (index >= static_cast<size_t>(T::Count)) {
    return L"";
  }
  const TextEntry &entry = kTexts[index];
  if (language == Language::Portuguese && entry.pt != 0 && entry.pt[0] != 0) {
    return entry.pt;
  }
  return entry.en;
}

inline Language language()
{
  return uitext_detail::activeLanguage();
}

inline void setLanguage(Language value)
{
  uitext_detail::activeLanguage() = value;
}

// The text in the language of the interface.
inline const wchar_t *tr(T id)
{
  return text(id, language());
}

// The language of the interface for a setting; Automatic follows the
// Windows display language (its locale name, "pt-BR", "en-US"): every
// Portuguese locale gives Portuguese, any other English.
inline Language resolveLanguage(LanguageSetting setting, const wchar_t *uiLocale)
{
  switch (setting) {
  case LanguageSetting::English:
    return Language::English;
  case LanguageSetting::Portuguese:
    return Language::Portuguese;
  default:
    break;
  }
  if (uiLocale != 0 && (uiLocale[0] == L'p' || uiLocale[0] == L'P') &&
      (uiLocale[1] == L't' || uiLocale[1] == L'T') && (uiLocale[2] == 0 || uiLocale[2] == L'-')) {
    return Language::Portuguese;
  }
  return Language::English;
}

// The stored form of a setting (REG_SZ "Language"): "auto", "en", "pt-BR".
inline const wchar_t *settingName(LanguageSetting setting)
{
  switch (setting) {
  case LanguageSetting::English:
    return L"en";
  case LanguageSetting::Portuguese:
    return L"pt-BR";
  default:
    return L"auto";
  }
}

// A stored value back to a setting; anything unknown is Automatic.
inline LanguageSetting parseSetting(const wchar_t *name)
{
  if (name == 0) {
    return LanguageSetting::Automatic;
  }
  if (_wcsicmp(name, L"en") == 0) {
    return LanguageSetting::English;
  }
  if (_wcsicmp(name, L"pt-BR") == 0 || _wcsicmp(name, L"pt") == 0) {
    return LanguageSetting::Portuguese;
  }
  return LanguageSetting::Automatic;
}

} // namespace fsv::i18n

#endif
