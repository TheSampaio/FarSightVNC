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
  HomeMenuCopyAddress,
  HomeMenuShowOptions,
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
  SetCustomize,
  SetShowThemeButton,
  SetShowConnectionOptions,
  SetCustomizeNote,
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
  SetThisVersion,
  SetChannel,
  SetOpenReleases,
  SetUpdatesHow,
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
  ShellThemeToDark,
  ShellThemeToLight,
  ShellShowThemeButton,
  ShellPinnedNotice,
  TabMenuPin,
  TabMenuUnpin,
  TabMenuClose,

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

  // Session window (ViewerWindow.cpp)
  SesWrongPassword,
  SesFtQuestion,
  SesFtBusy,
  SesFtTitle,
  SesReconnecting,
  SesConnecting,
  SesAttemptOf,
  SesAttempt,
  SesCancel,
  SesNoAttemptsLeft,
  SesReconnectIn,
  SesReconnectStopped,
  SesReconnectNow,
  SesStopRetrying,
  SesClose,
  SesAuthFailed,
  SesRetry,
  SesStateConnecting,
  SesStateConnected,
  SesStateDisconnected,
  SesLostInstruction,
  SesAttemptFailedInstruction,
  SesConnectionLost,
  SesAttemptFailed,
  SesNoAttemptsLeftDetail,
  SesDisconnected,
  SesConnectionError,
  SesCouldNotConnect,
  SesMonitorCurrent,
  SesMonitorAll,
  SesMonitorItem,
  SesMonitorPrimary,
  SesSendWinKey,
  SesTitleConnecting,
  SesTitleDisconnected,

  // Password panel (PasswordPanel.cpp)
  PwdTitle,
  PwdHostBefore,
  PwdHostAfter,
  PwdPlaceholder,
  PwdConnect,
  PwdCancel,

  // Options drawer (OptionsDrawer.cpp)
  DrawerTitle,
  DrawerOk,
  DrawerCancel,

  // Session toolbar (SessionActionStrip.cpp)
  TipFullScreen,
  TipMonitor,
  TipCtrlAltDel,
  TipWinKey,
  TipCtrl,
  TipAlt,
  TipKeyboard,
  TipSpecialKeys,
  TipInputLock,
  TipInputUnlock,
  TipFiles,
  TipPause,
  TipRefresh,
  TipFavoriteAdd,
  TipFavoriteRemove,
  TipMore,
  TipPin,
  TipExitFullScreen,
  TipDisconnect,
  TipKeyboardBadge,
  NoticeLocalUser,
  TipLatency,

  // Toolbar menus of a session (ViewerWindow.cpp), from the resource strings.
  MenuNewConnection,
  MenuSaveSession,
  MenuConnOptions,
  MenuConnInfo,
  MenuCtrlEsc,
  MenuCtrlAltDel,
  MenuCtrl,
  MenuAlt,
  MenuReleaseKeyboard,
  MenuToolbar,
  MenuConfiguration,
  MenuCheckUpdates,
  MenuAbout,

  // Update window (UpdateDialog.cpp, UpdateHeaderView.cpp).
  UpdWindowTitle,
  UpdTitleChecking,
  UpdTitleUpToDate,
  UpdTitleUpdated,
  UpdTitleDisabled,
  UpdTitleFailed,
  UpdTitleStageFailed,
  UpdTitleAvailable,
  UpdTitleDownloading,
  UpdTitleVerifying,
  UpdTitleReady,
  UpdInstalled,
  UpdNewVersion,
  UpdStepDownload,
  UpdStepVerify,
  UpdStepInstall,
  UpdProgressChecking,
  UpdProgressConnecting,
  UpdProgressBytes,
  UpdProgressReceived,
  UpdProgressVerifying,
  UpdVerifyingMessage,
  UpdNotesHeading,
  UpdCannotInstall,
  UpdUpdateNow,
  UpdLater,
  UpdSkip,
  UpdViewRelease,
  UpdReleasesPage,
  UpdCancel,
  UpdCancelUpdate,
  UpdRestart,
  UpdRetry,
  UpdInstallLater,
  UpdClose,

  // Update messages (UpdateController.cpp).
  UpdNetOffline,
  UpdNetTimeout,
  UpdNetTls,
  UpdNetOther,
  UpdRateLimit,
  UpdRateLimitUntil,
  UpdStageMissing,
  UpdStageNetwork,
  UpdStageSignature,
  UpdStageInvalid,
  UpdStageTooLarge,
  UpdStageNoSpace,
  UpdStageSave,
  UpdReady,
  UpdElevation,
  UpdPrerelease,
  UpdChannelAlpha,
  UpdChannelBeta,
  UpdChannelStable,
  UpdAvailableMessage,
  UpdCheckNotStarted,
  UpdDownloadNotStarted,
  UpdDownloadingMessage,
  UpdRestartOne,
  UpdRestartMany,
  UpdUpdatedTo,
  UpdNotInBuild,
  UpdCheckingMessage,
  UpdLatest,

  // Home tabs (ShellWindow.cpp)
  TabNewTab,
  TabMenuPinnedHome,

  // Parts of Home (HomePage.cpp, Settings > Appearance)
  HomeMenuShowFavorites,
  HomeMenuShowRecent,
  HomeMenuShowStatusBar,
  HomeMenuShowSideFavorites,
  HomeMenuShowSideRecent,
  HomeMenuShowSideListening,

  // Order of the favorites (HomePage.cpp)
  HomeSortCustom,
  HomeSortName,
  HomeSortLast,
  HomeMenuMoveLeft,
  HomeMenuMoveRight,
  HomeMenuMoveUp,
  HomeMenuMoveDown,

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
    L"Automatic follows the display language of Windows: Português (Brasil) when it is "
    L"Portuguese, English otherwise. The change applies at once to every window. A few "
    L"dialogs inherited from TightVNC stay in English.",
    L"Automático segue o idioma de exibição do Windows: Português (Brasil) quando ele está em "
    L"português, inglês nos outros casos. A mudança vale na hora para todas as janelas. "
    L"Algumas janelas herdadas do TightVNC continuam em inglês." },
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
    L"Address, nickname or name (e.g. 192.168.0.10 or host:5901)",
    L"Endereço, apelido ou nome (ex.: 192.168.0.10 ou host:5901)" },
  { T::HomeShortPlaceholder, L"Address, nickname or name", L"Endereço, apelido ou nome" },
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
  { T::HomeMenuCopyAddress, L"Copy address", L"Copiar endereço" },
  { T::HomeMenuShowOptions, L"Show Connection options", L"Mostrar Opções de conexão" },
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
    L"Language, toolbar, Home page, history, listening mode and logging.",
    L"Idioma, barra de ferramentas, página inicial, histórico, modo de escuta e log." },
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
  { T::SetCustomize, L"Customize", L"Personalizar" },
  { T::SetShowThemeButton, L"Show the theme button in the title bar",
    L"Mostrar o botão de tema na barra de título" },
  { T::SetShowConnectionOptions, L"Show Connection options on Home",
    L"Mostrar Opções de conexão no Início" },
  { T::SetCustomizeNote,
    L"You can also right-click the title bar, or the connect area, a section header, the side panel or the status bar of Home.",
    L"Você também pode clicar com o botão direito na barra de título ou, no Início, na área de conexão, no título de uma seção, no painel lateral ou na barra de status." },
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
  { T::SetThisVersion, L"This version", L"Esta versão" },
  { T::SetChannel, L"Channel", L"Canal" },
  { T::SetOpenReleases, L"Open the releases page", L"Abrir a página de versões" },
  { T::SetUpdatesHow,
    L"A new version shows up in a window with its release notes. The update is downloaded "
    L"from GitHub, its signature is checked, and it is installed when you restart FarSightVNC "
    L"or close its windows. Automatic checks run at most once a day.",
    L"Uma nova versão aparece numa janela com as notas da versão. A atualização é baixada do "
    L"GitHub, a assinatura é conferida, e ela é instalada quando você reinicia o FarSightVNC ou "
    L"fecha as janelas dele. As verificações automáticas acontecem no máximo uma vez por dia." },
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
  { T::ShellThemeToDark, L"Switch to the dark theme", L"Mudar para o tema escuro" },
  { T::ShellThemeToLight, L"Switch to the light theme", L"Mudar para o tema claro" },
  { T::ShellShowThemeButton, L"Show theme button", L"Mostrar o botão de tema" },
  { T::ShellPinnedNotice, L"Pinned tab. Click the tab to connect.",
    L"Aba fixada. Clique na aba para conectar." },
  { T::TabMenuPin, L"Pin tab", L"Fixar aba" },
  { T::TabMenuUnpin, L"Unpin tab", L"Desafixar aba" },
  { T::TabMenuClose, L"Close tab", L"Fechar aba" },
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
  { T::SesWrongPassword, L"Wrong password. Try again.", L"Senha incorreta. Tente de novo." },
  { T::SesFtQuestion,
    L"Allow file transfer with this remote computer for this session?\n\nThe file transfer "
    L"window lists the remote folders as soon as it opens, and a paste of files uses the same "
    L"channel. File and folder names come from the remote computer. Allow it only for a "
    L"computer you trust.\n\nThe answer holds until this session ends. Choose Allow in "
    L"Settings, Input, File transfer, to skip this question.",
    L"Permitir a transferência de arquivos com este computador remoto nesta sessão?\n\nA "
    L"janela de transferência de arquivos lista as pastas remotas assim que abre, e a colagem "
    L"de arquivos usa o mesmo canal. Os nomes de arquivos e pastas vêm do computador remoto. "
    L"Permita só para um computador em que você confia.\n\nA resposta vale até o fim desta "
    L"sessão. Escolha Permitir em Configurações, Entrada, Transferência de arquivos para não "
    L"ver esta pergunta." },
  { T::SesFtBusy,
    L"A clipboard file paste is still copying files to the remote computer. Try again when it "
    L"has finished.",
    L"Uma colagem de arquivos ainda está copiando arquivos para o computador remoto. Tente de "
    L"novo quando ela terminar." },
  { T::SesFtTitle, L"File Transfer", L"Transferência de arquivos" },
  { T::SesReconnecting, L"Reconnecting\x2026", L"Reconectando…" },
  { T::SesConnecting, L"Connecting\x2026", L"Conectando…" },
  { T::SesAttemptOf, L"Attempt %u of %u.", L"Tentativa %u de %u." },
  { T::SesAttempt, L"Attempt %u.", L"Tentativa %u." },
  { T::SesCancel, L"Cancel", L"Cancelar" },
  { T::SesNoAttemptsLeft, L"No automatic attempts are left.", L"Não restam tentativas automáticas." },
  { T::SesReconnectIn,
    L"Reconnecting automatically in %u s (attempt %u of %u).",
    L"Reconectando automaticamente em %u s (tentativa %u de %u)." },
  { T::SesReconnectStopped, L"Automatic reconnection stopped.", L"A reconexão automática foi interrompida." },
  { T::SesReconnectNow, L"Reconnect now", L"Reconectar agora" },
  { T::SesStopRetrying, L"Stop retrying", L"Parar de tentar" },
  { T::SesClose, L"Close", L"Fechar" },
  { T::SesAuthFailed, L"Authentication failed", L"Falha na autenticação" },
  { T::SesRetry, L"Retry", L"Tentar de novo" },
  { T::SesStateConnecting, L"Connecting...", L"Conectando…" },
  { T::SesStateConnected, L"Connected", L"Conectado" },
  { T::SesStateDisconnected, L"Disconnected", L"Desconectado" },
  { T::SesLostInstruction,
    L"The connection to the remote computer was lost.",
    L"A conexão com o computador remoto foi perdida." },
  { T::SesAttemptFailedInstruction, L"Reconnection attempt %u failed.", L"A tentativa de reconexão %u falhou." },
  { T::SesConnectionLost, L"Connection lost", L"Conexão perdida" },
  { T::SesAttemptFailed, L"Reconnection attempt %u failed", L"A tentativa de reconexão %u falhou" },
  { T::SesNoAttemptsLeftDetail, L"\n\nNo automatic attempts are left.", L"\n\nNão restam tentativas automáticas." },
  { T::SesDisconnected, L"Disconnected", L"Desconectado" },
  { T::SesConnectionError, L"Connection error", L"Erro na conexão" },
  { T::SesCouldNotConnect, L"Could not connect", L"Não foi possível conectar" },
  { T::SesMonitorCurrent, L"Full screen on the current monitor", L"Tela cheia no monitor atual" },
  { T::SesMonitorAll, L"Full screen across all monitors", L"Tela cheia em todos os monitores" },
  { T::SesMonitorItem, L"Monitor %u (%d x %d)%s", L"Monitor %u (%d x %d)%s" },
  { T::SesMonitorPrimary, L", primary", L", principal" },
  { T::SesSendWinKey, L"Send Win key", L"Enviar a tecla Win" },
  { T::SesTitleConnecting, L" (connecting...)", L" (conectando…)" },
  { T::SesTitleDisconnected, L" (disconnected)", L" (desconectado)" },
  { T::PwdTitle, L"Password required", L"Senha necessária" },
  { T::PwdHostBefore, L"Enter the password for ", L"Digite a senha de " },
  { T::PwdHostAfter, L".", L"." },
  { T::PwdPlaceholder, L"Password", L"Senha" },
  { T::PwdConnect, L"Connect", L"Conectar" },
  { T::PwdCancel, L"Cancel", L"Cancelar" },
  { T::DrawerTitle, L"Connection options", L"Opções de conexão" },
  { T::DrawerOk, L"OK", L"OK" },
  { T::DrawerCancel, L"Cancel", L"Cancelar" },
  { T::TipFullScreen, L"Full screen (Ctrl+Alt+Shift+F)", L"Tela cheia (Ctrl+Alt+Shift+F)" },
  { T::TipMonitor, L"Full screen on a monitor", L"Tela cheia em um monitor" },
  { T::TipCtrlAltDel, L"Send Ctrl+Alt+Del (Ctrl+Alt+Shift+Del)", L"Enviar Ctrl+Alt+Del (Ctrl+Alt+Shift+Del)" },
  { T::TipWinKey, L"Send the Win key", L"Enviar a tecla Win" },
  { T::TipCtrl, L"Ctrl key down", L"Manter Ctrl pressionado" },
  { T::TipAlt, L"Alt key down", L"Manter Alt pressionado" },
  { T::TipKeyboard,
    L"Release the keyboard to this computer, so its own shortcuts work (Win+Shift+S, "
    L"Alt+Print Screen...). Click again to type on the server.",
    L"Devolver o teclado a este computador, para que os atalhos dele funcionem (Win+Shift+S, "
    L"Alt+Print Screen...). Clique de novo para digitar no servidor." },
  { T::TipSpecialKeys, L"Special keys", L"Teclas especiais" },
  { T::TipInputLock, L"Block user input: lock the keyboard and mouse of the remote computer",
    L"Bloquear a entrada do usuário: travar o teclado e o mouse do computador remoto" },
  { T::TipInputUnlock, L"Allow user input: unlock the keyboard and mouse of the remote computer",
    L"Permitir a entrada do usuário: destravar o teclado e o mouse do computador remoto" },
  { T::TipFiles, L"Transfer files (Ctrl+Alt+Shift+E)", L"Transferir arquivos (Ctrl+Alt+Shift+E)" },
  { T::TipPause, L"Pause screen updates", L"Pausar as atualizações da tela" },
  { T::TipRefresh,
    L"Request screen refresh (Ctrl+Alt+Shift+R)",
    L"Pedir a atualização da tela (Ctrl+Alt+Shift+R)" },
  { T::TipFavoriteAdd, L"Add this computer to favorites", L"Adicionar este computador aos favoritos" },
  { T::TipFavoriteRemove, L"Remove this computer from favorites",
    L"Remover este computador dos favoritos" },
  { T::TipMore, L"More", L"Mais" },
  { T::TipPin, L"Keep the toolbar visible", L"Manter a barra de ferramentas visível" },
  { T::TipExitFullScreen, L"Leave full screen (Ctrl+Alt+Shift+F)", L"Sair da tela cheia (Ctrl+Alt+Shift+F)" },
  { T::TipDisconnect, L"Disconnect", L"Desconectar" },
  { T::TipKeyboardBadge, L"Keyboard: this computer", L"Teclado: este computador" },
  { T::NoticeLocalUser, L"The local user is using this computer",
    L"O usuário local está usando a máquina" },
  { T::TipLatency, L"Round-trip time", L"Latência (ida e volta)" },
  { T::MenuNewConnection, L"New connection...",
    L"Nova conexão..." },
  { T::MenuSaveSession, L"Save session to a .vnc file...",
    L"Salvar a sessão em um arquivo .vnc..." },
  { T::MenuConnOptions, L"Connection &options...\tCtrl+Alt+Shift+O",
    L"&Opções de conexão...\tCtrl+Alt+Shift+O" },
  { T::MenuConnInfo, L"Connection &info...\tCtrl+Alt+Shift+I",
    L"&Informações da conexão...\tCtrl+Alt+Shift+I" },
  { T::MenuCtrlEsc, L"Send Ctrl-Esc",
    L"Enviar Ctrl-Esc" },
  { T::MenuCtrlAltDel, L"Send Ctrl+Alt+&Del\tCtrl+Alt+Shift+Del",
    L"Enviar Ctrl+Alt+&Del\tCtrl+Alt+Shift+Del" },
  { T::MenuCtrl, L"Ctrl key down",
    L"Manter Ctrl pressionado" },
  { T::MenuAlt, L"Alt key down",
    L"Manter Alt pressionado" },
  { T::MenuReleaseKeyboard, L"&Release the keyboard to this computer",
    L"&Devolver o teclado a este computador" },
  { T::MenuToolbar, L"Show &toolbar\tCtrl+Alt+Shift+T",
    L"Mostrar a barra de &ferramentas\tCtrl+Alt+Shift+T" },
  { T::MenuConfiguration, L"&Configuration...",
    L"&Configurações..." },
  { T::MenuCheckUpdates, L"Check for &Updates...",
    L"Procurar &atualizações..." },
  { T::MenuAbout, L"About FarSightVNC...",
    L"Sobre o FarSightVNC..." },
  { T::UpdWindowTitle, L"FarSightVNC Update", L"Atualização do FarSightVNC" },
  { T::UpdTitleChecking, L"Checking for updates", L"Procurando atualizações" },
  { T::UpdTitleUpToDate, L"You have the latest version", L"Você está com a versão mais recente" },
  { T::UpdTitleUpdated, L"FarSightVNC was updated", L"O FarSightVNC foi atualizado" },
  { T::UpdTitleDisabled, L"Updates are turned off", L"As atualizações estão desativadas" },
  { T::UpdTitleFailed, L"The update check failed", L"A verificação de atualizações falhou" },
  { T::UpdTitleStageFailed,
    L"The update could not be prepared",
    L"Não foi possível preparar a atualização" },
  { T::UpdTitleAvailable, L"A new version is available", L"Há uma nova versão disponível" },
  { T::UpdTitleDownloading, L"Downloading the update", L"Baixando a atualização" },
  { T::UpdTitleVerifying, L"Verifying the update", L"Verificando a atualização" },
  { T::UpdTitleReady, L"Ready to install", L"Pronta para instalar" },
  { T::UpdInstalled, L"Installed", L"Instalada" },
  { T::UpdNewVersion, L"New version", L"Nova versão" },
  { T::UpdStepDownload, L"Download", L"Baixar" },
  { T::UpdStepVerify, L"Verify", L"Verificar" },
  { T::UpdStepInstall, L"Install", L"Instalar" },
  { T::UpdProgressChecking,
    L"Asking GitHub for the latest release\x2026",
    L"Consultando o GitHub sobre a versão mais recente…" },
  { T::UpdProgressConnecting, L"Connecting to GitHub\x2026", L"Conectando ao GitHub…" },
  { T::UpdProgressBytes, L"%.1f MB of %.1f MB (%u%%)", L"%.1f MB de %.1f MB (%u%%)" },
  { T::UpdProgressReceived, L"%.1f MB received", L"%.1f MB recebidos" },
  { T::UpdProgressVerifying,
    L"Checking the signature and the files\x2026",
    L"Conferindo a assinatura e os arquivos…" },
  { T::UpdVerifyingMessage,
    L"The download is complete. FarSightVNC checks it before keeping it.",
    L"O download terminou. O FarSightVNC confere a atualização antes de guardá-la." },
  { T::UpdNotesHeading, L"What's new in %s", L"Novidades da versão %s" },
  { T::UpdCannotInstall,
    L"This release cannot be installed automatically.",
    L"Esta versão não pode ser instalada automaticamente." },
  { T::UpdUpdateNow, L"Update now", L"Atualizar agora" },
  { T::UpdLater, L"Later", L"Mais tarde" },
  { T::UpdSkip, L"Skip this version", L"Pular esta versão" },
  { T::UpdViewRelease, L"View release", L"Ver a versão" },
  { T::UpdReleasesPage, L"Releases page", L"Página de versões" },
  { T::UpdCancel, L"Cancel", L"Cancelar" },
  { T::UpdCancelUpdate, L"Discard the update", L"Descartar a atualização" },
  { T::UpdRestart, L"Restart and install", L"Reiniciar e instalar" },
  { T::UpdRetry, L"Try again", L"Tentar de novo" },
  { T::UpdInstallLater, L"Install later", L"Instalar depois" },
  { T::UpdClose, L"Close", L"Fechar" },
  { T::UpdNetOffline,
    L"FarSightVNC could not reach GitHub. Check your internet connection and try again.",
    L"O FarSightVNC não conseguiu acessar o GitHub. Verifique a conexão com a internet e "
    L"tente de novo." },
  { T::UpdNetTimeout,
    L"The connection to GitHub timed out. Try again later.",
    L"A conexão com o GitHub esgotou o tempo. Tente de novo mais tarde." },
  { T::UpdNetTls,
    L"A secure connection to GitHub could not be established (certificate or TLS error).",
    L"Não foi possível abrir uma conexão segura com o GitHub (erro de certificado ou TLS)." },
  { T::UpdNetOther,
    L"GitHub could not be contacted. Try again later.",
    L"Não foi possível contatar o GitHub. Tente de novo mais tarde." },
  { T::UpdRateLimit,
    L"GitHub's request limit was reached; try again later.",
    L"O limite de pedidos do GitHub foi atingido; tente de novo mais tarde." },
  { T::UpdRateLimitUntil,
    L"GitHub's request limit was reached; try again after %02d:%02d.",
    L"O limite de pedidos do GitHub foi atingido; tente de novo depois das %02d:%02d." },
  { T::UpdStageMissing,
    L"This release cannot be installed automatically.",
    L"Esta versão não pode ser instalada automaticamente." },
  { T::UpdStageNetwork,
    L"The update could not be downloaded. ",
    L"Não foi possível baixar a atualização. " },
  { T::UpdStageSignature,
    L"The downloaded update failed verification and was discarded.",
    L"A atualização baixada não passou na verificação e foi descartada." },
  { T::UpdStageInvalid,
    L"The downloaded update is not valid and was discarded.",
    L"A atualização baixada não é válida e foi descartada." },
  { T::UpdStageTooLarge,
    L"The update is larger than expected and was not downloaded.",
    L"A atualização é maior do que o esperado e não foi baixada." },
  { T::UpdStageNoSpace,
    L"There is not enough free disk space to prepare the update.",
    L"Não há espaço livre suficiente no disco para preparar a atualização." },
  { T::UpdStageSave,
    L"The update could not be saved on this computer.",
    L"Não foi possível salvar a atualização neste computador." },
  { T::UpdReady,
    L"FarSightVNC %s has been downloaded and verified. Restart FarSightVNC now to install "
    L"it, or it will be installed when you close all FarSightVNC windows. Connections stay "
    L"open until then.",
    L"O FarSightVNC %s foi baixado e verificado. Reinicie o FarSightVNC agora para "
    L"instalá-lo, ou ele será instalado quando você fechar todas as janelas do FarSightVNC. "
    L"As conexões continuam abertas até lá." },
  { T::UpdElevation,
    L"Installing will ask for administrator permission.",
    L"A instalação vai pedir permissão de administrador." },
  { T::UpdPrerelease,
    L" (pre-release)",
    L" (pré-lançamento)" },
  { T::UpdChannelAlpha,
    L"alpha",
    L"alfa" },
  { T::UpdChannelBeta,
    L"beta",
    L"beta" },
  { T::UpdChannelStable,
    L"stable",
    L"estável" },
  { T::UpdAvailableMessage,
    L"FarSightVNC %s can be downloaded and installed now.",
    L"O FarSightVNC %s pode ser baixado e instalado agora." },
  { T::UpdCheckNotStarted,
    L"The update check could not be started.",
    L"Não foi possível iniciar a verificação de atualizações." },
  { T::UpdDownloadNotStarted,
    L"The download could not be started.",
    L"Não foi possível iniciar o download." },
  { T::UpdDownloadingMessage,
    L"FarSightVNC %s is being downloaded from GitHub.",
    L"O FarSightVNC %s está sendo baixado do GitHub." },
  { T::UpdRestartOne,
    L"1 connection is open. FarSightVNC will close it, install version %s and start "
    L"again.\r\n\r\nRestart now?",
    L"1 conexão está aberta. O FarSightVNC vai fechá-la, instalar a versão %s e abrir de "
    L"novo.\r\n\r\nReiniciar agora?" },
  { T::UpdRestartMany,
    L"%d connections are open. FarSightVNC will close them, install version %s and start "
    L"again.\r\n\r\nRestart now?",
    L"%d conexões estão abertas. O FarSightVNC vai fechá-las, instalar a versão %s e abrir "
    L"de novo.\r\n\r\nReiniciar agora?" },
  { T::UpdUpdatedTo,
    L"FarSightVNC was updated to %s.",
    L"O FarSightVNC foi atualizado para a versão %s." },
  { T::UpdNotInBuild,
    L"Update checks are not available in this build of FarSightVNC.",
    L"As verificações de atualização não estão disponíveis nesta compilação do FarSightVNC." },
  { T::UpdCheckingMessage,
    L"Checking for updates...",
    L"Procurando atualizações..." },
  { T::UpdLatest,
    L"FarSightVNC %s is the latest version for the %s channel.",
    L"O FarSightVNC %s é a versão mais recente do canal %s." },
  // Home tabs (ShellWindow.cpp)
  { T::TabNewTab,
    L"New tab",
    L"Nova aba" },
  { T::TabMenuPinnedHome,
    L"Pinned",
    L"Fixada" },
  // Parts of Home (HomePage.cpp, Settings > Appearance)
  { T::HomeMenuShowFavorites,
    L"Show Favorites on Home",
    L"Mostrar Favoritos no Início" },
  { T::HomeMenuShowRecent,
    L"Show Recent connections on Home",
    L"Mostrar Conexões recentes no Início" },
  { T::HomeMenuShowStatusBar,
    L"Show the status bar",
    L"Mostrar a barra de status" },
  { T::HomeMenuShowSideFavorites,
    L"Show Favorites in the side panel",
    L"Mostrar Favoritos no painel lateral" },
  { T::HomeMenuShowSideRecent,
    L"Show Recent in the side panel",
    L"Mostrar Recentes no painel lateral" },
  { T::HomeMenuShowSideListening,
    L"Show Listening Mode in the side panel",
    L"Mostrar Modo de escuta no painel lateral" },
  // Order of the favorites (HomePage.cpp)
  { T::HomeSortCustom,
    L"Custom order",
    L"Ordem personalizada" },
  { T::HomeSortName,
    L"Sort by name",
    L"Ordenar por nome" },
  { T::HomeSortLast,
    L"Sort by last connection",
    L"Ordenar pela última conexão" },
  { T::HomeMenuMoveLeft,
    L"Move left",
    L"Mover para a esquerda" },
  { T::HomeMenuMoveRight,
    L"Move right",
    L"Mover para a direita" },
  { T::HomeMenuMoveUp,
    L"Move up",
    L"Mover para cima" },
  { T::HomeMenuMoveDown,
    L"Move down",
    L"Mover para baixo" },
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
