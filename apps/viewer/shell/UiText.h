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
  HomeSearchShort,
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

  // Settings sections (SettingsSections.cpp)
  SetAppearanceSubtitle,
  SetConnectionSubtitle,
  SetInputSubtitle,
  SetFileTransferNote,
  SetDisplaySubtitle,
  SetGeneralSubtitle,
  SetOnlineStatusNote,
  SetUpdatesSubtitle,
  SetAboutSubtitle,
  SetSectionAppearance,
  SetSectionConnection,
  SetSectionInput,
  SetSectionDisplay,
  SetSectionGeneral,
  SetSectionUpdates,
  SetSectionAbout,
  SetTheme,
  SetThemeAuto,
  SetThemeLight,
  SetThemeDark,
  SetKeyName,
  SetLocalShortcuts,
  SetLocalKeysNote,
  SetLocalKeys,
  SetAddKey,
  SetClearKeys,
  SetPressKey,
  SetNoKeys,
  SetFileTransfer,
  SetFtAsk,
  SetFtAllow,
  SetFtNever,
  SetRenderer,
  SetRendererGdi,
  SetRendererAuto,
  SetRendererGpu,
  SetRendererNote,
  SetRendererOverride,
  SetScaling,
  SetScalingNote,
  SetInterface,
  SetShowToolbar,
  SetHomePage,
  SetOnlineStatus,
  SetHistory,
  SetHistoryLimit,
  SetClearHistory,
  SetClearHistoryNote,
  SetListeningMode,
  SetListenPort,
  SetLogging,
  SetLogLevel,
  SetLogFile,
  SetLocateLog,
  SetInstalledVersion,
  SetLastCheck,
  SetChecks,
  SetAutoCheck,
  SetPrereleases,
  SetCheckNow,
  SetUpdatesPolicy,
  SetUpdatesUnavailable,
  SetNever,
  SetVersion,
  SetBasedOn,
  SetLicense,
  SetProject,
  SetSourceCode,
  SetWebSite,
  SetGplLicense,
  SetThirdParty,

  // Settings page (SettingsPage.cpp)
  SettingsTitle,
  SettingsBack,

  // Shell window (ShellWindow.cpp)
  ShellSettingsTab,
  ShellNewTabTooltip,

  // Connection options (ConnectionOptionRows.cpp)
  OptEncoding,
  OptPreferredEncoding,
  OptEightBit,
  OptCompression,
  OptFast,
  OptBest,
  OptJpeg,
  OptPoor,
  OptCopyRect,
  OptSession,
  OptShared,
  OptFullScreen,
  OptDeiconify,
  OptRemoteCursor,
  OptTrackCursor,
  OptRemoteDraws,
  OptNoRemoteCursor,
  OptLocalCursor,
  OptNormalDot,
  OptSmallDot,
  OptArrow,
  OptNoLocalCursor,
  OptRestrictions,
  OptViewOnly,
  OptNoClipboard,
  OptMouse,
  OptSwapMouse,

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
    L"Computadores com estrela. Clique duas vezes para conectar." },
  { T::HomeRecentHeading, L"Recent connections", L"Conexões recentes" },
  { T::HomeRecentSubtitle,
    L"Every computer you connected to. Double-click one to connect.",
    L"Computadores já conectados. Clique duas vezes para conectar." },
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
  { T::HomeSearchShort, L"Search", L"Buscar" },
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
  { T::SetAppearanceSubtitle,
    L"Choose how FarSightVNC looks. Auto follows the Windows app theme.",
    L"Escolha a aparência do FarSightVNC. Automático segue o tema de aplicativos do Windows." },
  { T::SetConnectionSubtitle,
    L"Options of new connections. A computer you connected to before keeps the options it was "
    L"last used with.",
    L"Opções das novas conexões. Um computador ao qual você já se conectou mantém as opções "
    L"usadas na última vez." },
  { T::SetInputSubtitle,
    L"Keyboard, mouse and clipboard options of new connections.",
    L"Opções de teclado, mouse e área de transferência das novas conexões." },
  { T::SetFileTransferNote,
    L"Ask: the File Transfer window, which lists the remote folders as it opens, and the "
    L"paste of files with Ctrl+V stay off until you confirm once in the session. Allow: they "
    L"work whenever the remote computer supports them. Never: file transfer is not announced "
    L"to the remote computer, so it is unavailable and the paste of files is off.",
    L"Perguntar: a janela de Transferência de arquivos, que lista as pastas remotas ao abrir, "
    L"e a colagem de arquivos com Ctrl+V ficam desligadas até você confirmar uma vez na "
    L"sessão. Permitir: funcionam sempre que o computador remoto oferece suporte. Nunca: a "
    L"transferência de arquivos não é anunciada ao computador remoto, então fica indisponível "
    L"e a colagem de arquivos fica desligada." },
  { T::SetDisplaySubtitle, L"How the remote screen is drawn.", L"Como a tela remota é desenhada." },
  { T::SetGeneralSubtitle,
    L"Toolbar, Home page, history, listening mode and logging.",
    L"Barra de ferramentas, página inicial, histórico, modo de escuta e log." },
  { T::SetOnlineStatusNote,
    L"Every minute while the Home page is shown, FarSightVNC checks whether each favorite on "
    L"the screen accepts connections on its VNC port. The connection is closed at once; "
    L"nothing is sent.",
    L"A cada minuto, enquanto a página inicial está aberta, o FarSightVNC verifica se cada "
    L"favorito na tela aceita conexões na porta VNC. A conexão é fechada na hora; nada é "
    L"enviado." },
  { T::SetUpdatesSubtitle,
    L"FarSightVNC can check GitHub for new versions.",
    L"O FarSightVNC pode procurar novas versões no GitHub." },
  { T::SetAboutSubtitle,
    L"FarSightVNC for Windows, a remote desktop viewer.",
    L"FarSightVNC para Windows, um visualizador de área de trabalho remota." },
  { T::SetSectionAppearance, L"Appearance", L"Aparência" },
  { T::SetSectionConnection, L"Connection", L"Conexão" },
  { T::SetSectionInput, L"Input", L"Entrada" },
  { T::SetSectionDisplay, L"Display", L"Tela" },
  { T::SetSectionGeneral, L"General", L"Geral" },
  { T::SetSectionUpdates, L"Updates", L"Atualizações" },
  { T::SetSectionAbout, L"About", L"Sobre" },
  { T::SetTheme, L"Theme", L"Tema" },
  { T::SetThemeAuto, L"Auto (follow Windows)", L"Automático (seguir o Windows)" },
  { T::SetThemeLight, L"Light", L"Claro" },
  { T::SetThemeDark, L"Dark", L"Escuro" },
  { T::SetKeyName, L"Key %02X", L"Tecla %02X" },
  { T::SetLocalShortcuts, L"Local shortcuts", L"Atalhos locais" },
  { T::SetLocalKeysNote,
    L"Keys listed here go to Windows and the applications of this computer (a screenshot "
    L"tool, for example) and are never sent to the remote computer, in every session. Only "
    L"the key alone is local: with Ctrl, Alt or Shift held the modifier still goes to the "
    L"remote computer. Numpad keys depend on Num Lock. Print Screen is local by default and "
    L"can be removed with Clear, then added again with Add key.",
    L"As teclas desta lista vão para o Windows e os aplicativos deste computador (uma "
    L"ferramenta de captura de tela, por exemplo) e nunca são enviadas ao computador remoto, "
    L"em nenhuma sessão. Só a tecla sozinha é local: com Ctrl, Alt ou Shift pressionado, o "
    L"modificador continua indo para o computador remoto. As teclas do teclado numérico "
    L"dependem do Num Lock. Print Screen é local por padrão; Limpar a remove e Adicionar "
    L"tecla a adiciona de novo." },
  { T::SetLocalKeys, L"Local keys", L"Teclas locais" },
  { T::SetAddKey, L"Add key\x2026", L"Adicionar tecla…" },
  { T::SetClearKeys, L"Clear", L"Limpar" },
  { T::SetPressKey, L"Press a key\x2026 (Esc to cancel)", L"Pressione uma tecla… (Esc cancela)" },
  { T::SetNoKeys, L"None", L"Nenhuma" },
  { T::SetFileTransfer, L"File transfer", L"Transferência de arquivos" },
  { T::SetFtAsk,
    L"Ask once per session before using it (recommended)",
    L"Perguntar uma vez por sessão antes de usar (recomendado)" },
  { T::SetFtAllow, L"Allow, without asking", L"Permitir, sem perguntar" },
  { T::SetFtNever,
    L"Never (not offered to the remote computer)",
    L"Nunca (não é oferecida ao computador remoto)" },
  { T::SetRenderer, L"Renderer", L"Renderizador" },
  { T::SetRendererGdi, L"GDI (most compatible)", L"GDI (mais compatível)" },
  { T::SetRendererAuto,
    L"Automatic (GPU when available, GDI otherwise)",
    L"Automático (GPU quando disponível, senão GDI)" },
  { T::SetRendererGpu,
    L"GPU (Direct3D 11, GDI as the fallback)",
    L"GPU (Direct3D 11, com GDI como alternativa)" },
  { T::SetRendererNote, L"Applies to new connections.", L"Vale para as novas conexões." },
  { T::SetRendererOverride,
    L"This run uses the renderer of the command line (-renderer) or of the "
    L"FARSIGHTVNC_RENDERER variable; the choice above applies the next time FarSightVNC "
    L"starts without them.",
    L"Esta execução usa o renderizador da linha de comando (-renderer) ou da variável "
    L"FARSIGHTVNC_RENDERER; a escolha acima vale na próxima vez que o FarSightVNC abrir sem "
    L"eles." },
  { T::SetScaling, L"Scaling", L"Escala" },
  { T::SetScalingNote,
    L"The remote screen always fits the window, keeping its aspect ratio, in a window and in "
    L"full screen. There are no scroll bars.",
    L"A tela remota sempre se ajusta à janela, mantendo a proporção, em janela e em tela "
    L"cheia. Não há barras de rolagem." },
  { T::SetInterface, L"Interface", L"Interface" },
  { T::SetShowToolbar,
    L"Show the toolbar in new sessions",
    L"Mostrar a barra de ferramentas nas novas sessões" },
  { T::SetHomePage, L"Home page", L"Página inicial" },
  { T::SetOnlineStatus,
    L"Show online status of saved computers",
    L"Mostrar se os computadores salvos estão online" },
  { T::SetHistory, L"History", L"Histórico" },
  { T::SetHistoryLimit, L"Computers to remember", L"Computadores a lembrar" },
  { T::SetClearHistory, L"Clear history", L"Limpar histórico" },
  { T::SetClearHistoryNote,
    L"Favorites are kept when the history is cleared.",
    L"Os favoritos são mantidos quando o histórico é limpo." },
  { T::SetListeningMode, L"Listening mode", L"Modo de escuta" },
  { T::SetListenPort, L"Port for incoming connections", L"Porta para conexões de entrada" },
  { T::SetLogging, L"Logging", L"Log" },
  { T::SetLogLevel, L"Log level (0 turns it off)", L"Nível de log (0 desliga)" },
  { T::SetLogFile, L"Log file", L"Arquivo de log" },
  { T::SetLocateLog, L"Locate", L"Localizar" },
  { T::SetInstalledVersion, L"Installed version", L"Versão instalada" },
  { T::SetLastCheck, L"Last check", L"Última verificação" },
  { T::SetChecks, L"Checks", L"Verificações" },
  { T::SetAutoCheck, L"Check for updates automatically", L"Procurar atualizações automaticamente" },
  { T::SetPrereleases,
    L"Include pre-release versions (alpha and beta)",
    L"Incluir versões de pré-lançamento (alfa e beta)" },
  { T::SetCheckNow, L"Check now", L"Verificar agora" },
  { T::SetUpdatesPolicy,
    L"Update checks are disabled by your administrator.",
    L"As verificações de atualização foram desativadas pelo administrador." },
  { T::SetUpdatesUnavailable,
    L"This build of FarSightVNC cannot be updated automatically.",
    L"Esta compilação do FarSightVNC não pode ser atualizada automaticamente." },
  { T::SetNever, L"Never", L"Nunca" },
  { T::SetVersion, L"Version", L"Versão" },
  { T::SetBasedOn, L"Based on", L"Baseado em" },
  { T::SetLicense, L"License", L"Licença" },
  { T::SetProject, L"Project", L"Projeto" },
  { T::SetSourceCode,
    L"Source code: https://github.com/TheSampaio/FarSightVNC",
    L"Código-fonte: https://github.com/TheSampaio/FarSightVNC" },
  { T::SetWebSite, L"Visit the web site", L"Visitar o site" },
  { T::SetGplLicense, L"GPL license", L"Licença GPL" },
  { T::SetThirdParty, L"Third-party notices", L"Avisos de terceiros" },
  { T::SettingsTitle, L"Settings", L"Configurações" },
  { T::SettingsBack, L"Back", L"Voltar" },
  { T::ShellSettingsTab, L"Settings", L"Configurações" },
  { T::ShellNewTabTooltip, L"New tab (Ctrl+T)", L"Nova aba (Ctrl+T)" },
  { T::OptEncoding, L"Encoding", L"Codificação" },
  { T::OptPreferredEncoding, L"Preferred encoding", L"Codificação preferida" },
  { T::OptEightBit, L"256 colors (less traffic)", L"256 cores (menos tráfego)" },
  { T::OptCompression, L"Custom compression level", L"Nível de compressão personalizado" },
  { T::OptFast, L"Fast", L"Rápido" },
  { T::OptBest, L"Best", L"Melhor" },
  { T::OptJpeg, L"Allow JPEG, with image quality", L"Permitir JPEG, com qualidade de imagem" },
  { T::OptPoor, L"Poor", L"Baixa" },
  { T::OptCopyRect, L"Allow CopyRect encoding", L"Permitir a codificação CopyRect" },
  { T::OptSession, L"Session", L"Sessão" },
  { T::OptShared,
    L"Request a shared session (other viewers stay connected)",
    L"Pedir sessão compartilhada (outros visualizadores continuam conectados)" },
  { T::OptFullScreen, L"Start in full screen", L"Iniciar em tela cheia" },
  { T::OptDeiconify,
    L"Restore the window on a remote bell",
    L"Restaurar a janela quando o remoto tocar o sinal" },
  { T::OptRemoteCursor, L"Remote cursor", L"Cursor remoto" },
  { T::OptTrackCursor, L"Track the remote cursor locally", L"Acompanhar o cursor remoto localmente" },
  { T::OptRemoteDraws,
    L"Let the remote computer draw the cursor",
    L"Deixar o computador remoto desenhar o cursor" },
  { T::OptNoRemoteCursor, L"Don't show the remote cursor", L"Não mostrar o cursor remoto" },
  { T::OptLocalCursor, L"Local cursor shape", L"Formato do cursor local" },
  { T::OptNormalDot, L"Normal dot", L"Ponto normal" },
  { T::OptSmallDot, L"Small dot", L"Ponto pequeno" },
  { T::OptArrow, L"Arrow", L"Seta" },
  { T::OptNoLocalCursor, L"No local cursor", L"Sem cursor local" },
  { T::OptRestrictions, L"Restrictions", L"Restrições" },
  { T::OptViewOnly,
    L"View only (keyboard and mouse are not sent)",
    L"Só visualizar (teclado e mouse não são enviados)" },
  { T::OptNoClipboard,
    L"Disable clipboard transfer",
    L"Desativar a transferência da área de transferência" },
  { T::OptMouse, L"Mouse", L"Mouse" },
  { T::OptSwapMouse, L"Swap the right and middle buttons", L"Trocar os botões direito e do meio" },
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
