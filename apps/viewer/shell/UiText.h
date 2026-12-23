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

  // Home page (HomePage.cpp)
  HomeHeading,
  HomeSubtitle,
  HomeFavoritesHeading,
  HomeFavoritesSubtitle,
  HomeRecentHeading,
  HomeRecentSubtitle,
  HomePlaceholder,
  HomeShortPlaceholder,
  HomeConnect,
  HomeOptions,
  HomeAppSubtitle,
  HomeNavHome,
  HomeNavFavorites,
  HomeNavRecent,
  HomeNavSettings,
  HomeListen,
  HomeListenLine,
  HomeListeningFormat,
  HomeFavoritesTitle,
  HomeRecentTitle,
  HomeSearchHint,
  HomeSeeAll,
  HomeColumnName,
  HomeColumnAddress,
  HomeColumnLast,
  HomeColumnStatus,
  HomeNever,
  HomeOnline,
  HomeOffline,
  HomeEmptyFavoritesTitle,
  HomeEmptyFavoritesLine,
  HomeEmptyRecentTitle,
  HomeEmptyRecentLine,
  HomeNoMatchTitle,
  HomeNoMatchLine,
  HomeMenuConnect,
  HomeMenuViewOnly,
  HomeMenuAddFavorite,
  HomeMenuRemoveFavorite,
  HomeMenuRemoveRecent,
  HomeMenuSetLabel,
  HomeMenuEditLabel,
  HomeMenuClearLabel,
  HomeFilterAll,
  HomeFilterOnline,
  HomeFilterOffline,
  HomeLabelCue,
  HomeToday,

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
  { T::HomeHeading, L"Connect to a remote computer", L"Conectar a um computador remoto" },
  { T::HomeSubtitle,
    L"Enter the address of a computer that runs a VNC server.",
    L"Digite o endereço de um computador que executa um servidor VNC." },
  { T::HomeFavoritesHeading, L"Favorites", L"Favoritos" },
  { T::HomeFavoritesSubtitle,
    L"The computers you starred. Double-click one to connect.",
    L"Os computadores que você marcou com estrela. Clique duas vezes em um para conectar." },
  { T::HomeRecentHeading, L"Recent connections", L"Conexões recentes" },
  { T::HomeRecentSubtitle,
    L"Every computer you connected to. Double-click one to connect.",
    L"Todos os computadores a que você se conectou. Clique duas vezes em um para conectar." },
  { T::HomePlaceholder,
    L"Host address (e.g. 192.168.0.10 or host:5901)",
    L"Endereço do host (ex.: 192.168.0.10 ou host:5901)" },
  { T::HomeShortPlaceholder, L"Host address", L"Endereço do host" },
  { T::HomeConnect, L"Connect", L"Conectar" },
  { T::HomeOptions, L"Connection options", L"Opções de conexão" },
  { T::HomeAppSubtitle, L"Remote desktop viewer", L"Visualizador remoto" },
  { T::HomeNavHome, L"Home", L"Início" },
  { T::HomeNavFavorites, L"Favorites", L"Favoritos" },
  { T::HomeNavRecent, L"Recent", L"Recentes" },
  { T::HomeNavSettings, L"Settings", L"Configurações" },
  { T::HomeListen, L"Listening Mode", L"Modo de escuta" },
  { T::HomeListenLine, L"Accept incoming connections", L"Aceitar conexões de entrada" },
  { T::HomeListeningFormat, L"Listening on :%d", L"Escutando em :%d" },
  { T::HomeFavoritesTitle, L"Favorites", L"Favoritos" },
  { T::HomeRecentTitle, L"Recent Connections", L"Conexões recentes" },
  { T::HomeSearchHint, L"Search by nickname, name or address", L"Buscar por apelido, nome ou endereço" },
  { T::HomeSeeAll, L"See All", L"Ver tudo" },
  { T::HomeColumnName, L"Name", L"Nome" },
  { T::HomeColumnAddress, L"Address", L"Endereço" },
  { T::HomeColumnLast, L"Last Connected", L"Última conexão" },
  { T::HomeColumnStatus, L"Status", L"Status" },
  { T::HomeNever, L"Never", L"Nunca" },
  { T::HomeOnline, L"Online", L"Online" },
  { T::HomeOffline, L"Offline", L"Offline" },
  { T::HomeEmptyFavoritesTitle, L"No favorites yet", L"Nenhum favorito ainda" },
  { T::HomeEmptyFavoritesLine,
    L"Use the menu of a recent connection to add it here.",
    L"Use o menu de uma conexão recente para adicioná-la aqui." },
  { T::HomeEmptyRecentTitle, L"No recent connections", L"Nenhuma conexão recente" },
  { T::HomeEmptyRecentLine,
    L"The computers you connect to appear here.",
    L"Os computadores a que você se conectar aparecem aqui." },
  { T::HomeNoMatchTitle, L"Nothing matches", L"Nada encontrado" },
  { T::HomeNoMatchLine, L"Change the search or the filter.", L"Altere a busca ou o filtro." },
  { T::HomeMenuConnect, L"Connect", L"Conectar" },
  { T::HomeMenuViewOnly, L"Connect in view-only mode", L"Conectar só para visualizar" },
  { T::HomeMenuAddFavorite, L"Add to favorites", L"Adicionar aos favoritos" },
  { T::HomeMenuRemoveFavorite, L"Remove from favorites", L"Remover dos favoritos" },
  { T::HomeMenuRemoveRecent, L"Remove from history", L"Remover do histórico" },
  { T::HomeMenuSetLabel, L"Set nickname\x2026", L"Definir apelido…" },
  { T::HomeMenuEditLabel, L"Edit nickname\x2026", L"Editar apelido…" },
  { T::HomeMenuClearLabel, L"Remove nickname", L"Remover apelido" },
  { T::HomeFilterAll, L"All", L"Todos" },
  { T::HomeFilterOnline, L"Online", L"Online" },
  { T::HomeFilterOffline, L"Offline", L"Offline" },
  { T::HomeLabelCue, L"Nickname", L"Apelido" },
  { T::HomeToday, L"Today, ", L"Hoje, " },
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
