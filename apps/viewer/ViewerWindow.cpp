// Copyright (C) 2011,2012 GlavSoft LLC.
// All rights reserved.
//
//-------------------------------------------------------------------------
// This file is part of the TightVNC software.  Please visit our Web site:
//
//                       http://www.tightvnc.com/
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
//-------------------------------------------------------------------------
//
// Modified for FarSightVNC on 2026-11-01: ordered keyboard input, DPI changes, display menu, fullscreen monitor selection, default window size within the work area.
// Modified for FarSightVNC on 2026-11-03: floating auto-hide toolbar in full screen.
// Modified for FarSightVNC on 2026-11-03: connection state in the title and assisted reconnect.
// Modified for FarSightVNC on 2026-11-03: "FarSightVNC Viewer - <host>" title; sessions open maximized and fitted to the window.
// Modified for FarSightVNC on 2026-11-04: "FarSightVNC | <host>" title; system shortcuts go to the server in windowed mode too.
// Modified for FarSightVNC on 2026-11-07: a session opened in full screen no longer freezes the viewer (window work moved to the window thread).
// Modified for FarSightVNC on 2026-11-11: frame operations (title, full screen, size, DPI, end of session) go through SessionHost.
// Modified for FarSightVNC on 2026-11-11: child window (FsvSessionView) of the shell window; frame events come from the shell, dialogs are owned by it.
// Modified for FarSightVNC on 2026-11-11: the shell handles DPI changes and full screen state; a reconnection reuses the shell.
// Modified for FarSightVNC on 2026-11-11: the tab of the shell shows only the session name.
// Modified for FarSightVNC on 2026-11-11: SessionToolbar (Direct2D) replaces the comctl toolbar; the session state drives it.
// Modified for FarSightVNC on 2026-11-11: the full screen toolbar is a floating pill with the session actions and state.
// Modified for FarSightVNC on 2026-11-11: the remote screen always fits the window (no scale modes, no scroll bars).
// Modified for FarSightVNC on 2026-11-11: New connection opens a shell window on the Home page.
// Modified for FarSightVNC on 2026-11-11: the Settings page of the shell covers the running session (no full screen, no keyboard hook).
// Modified for FarSightVNC on 2026-11-11: About opens the About section of the Settings page.
// Modified for FarSightVNC on 2026-11-11: the keyboard hook releases a key on the same path it pressed it (no Ctrl/Alt stuck locally or on the server).
// Modified for FarSightVNC on 2026-11-14: a key Windows already has down when the hook sees it first stays with Windows until its key-up.
// Modified for FarSightVNC on 2026-11-14: the local keys of the settings are applied to the keyboard hook.
// Modified for FarSightVNC on 2026-11-16: keyboard release toggle (toolbar, full screen pill and session menu) that hands every key back to the local machine.
// Modified for FarSightVNC on 2026-11-17: file transfer policy (ask once per session, allow, never).
// Modified for FarSightVNC on 2026-11-23: the session menu is the session's own menu (the shell copies it into its system menu while the tab is active); a reconnection names the tab.
// Modified for FarSightVNC on 2026-12-05: the VNC password is asked by a panel inside the session tab (window thread), the connection thread waits for it.
// Modified for FarSightVNC on 2026-12-05: addresses are shown as "host:port" with one colon (title, tab, password panel, reconnect prompt, connection info).
// Modified for FarSightVNC on 2026-12-05: the time of a successful outgoing connection is recorded for the Home page (HostMetadata).
// Modified for FarSightVNC on 2026-12-05: the connection options of the session open in a drawer inside the tab (the dialog is the fallback).
// Modified for FarSightVNC on 2026-12-05: connecting and the reconnect prompt are a panel inside the tab that covers the session area (the dialog is the fallback).
// Modified for FarSightVNC on 2026-12-05: a wrong password is shown in the password panel and other authentication errors in the status panel (the message box is the fallback).
// Modified for FarSightVNC on 2026-12-05: a disconnection or an error that ends the session is shown in the status panel (the message box is the fallback).
// Modified for FarSightVNC on 2026-12-24: the favorite star of the session toolbar, in step with Home (FavoritesSync).
// Modified for FarSightVNC on 2026-12-24: the notice of the local user of a FarSight server (InputControlCapability).
// Modified for FarSightVNC on 2026-12-24: the "Block user input" toggle for a FarSight server.
// Modified for FarSightVNC on 2026-12-28: a tab shown again sends the local clipboard it missed.
// Modified for FarSightVNC on 2026-12-29: the file transfer window (FileTransferWindow) replaces the TightVNC dialog.
// Modified for FarSightVNC on 2026-12-29: onFrameChanged(), the tab moves to another window.
//

#include "client-config/ConnectionFavorites.h"
#include "client-config/HostMetadata.h"
#include "shell/HostDisplay.h"
#include "shell/ProcessWindows.h"
#include "config/IniFileSettingsManager.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/MenuIcons.h"
#include "util/Exception.h"
#include "util/ResourceLoader.h"
#include "rfb/MsgDefs.h"
#include "thread/AutoLock.h"
#include "rfb/StandardPixelFormatFactory.h"

#include <time.h>

#include "NamingDefs.h"
#include "ReconnectDialog.h"
#include "ReconnectPolicy.h"
#include "TvnViewer.h"
#include "ViewerWindow.h"

#include <stdio.h>
#include "shell/UiText.h"

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

// Buttons of the status panel.
enum StatusButton
{
  STATUS_BUTTON_CANCEL = 1,
  STATUS_BUTTON_RECONNECT_NOW,
  STATUS_BUTTON_STOP_RETRYING,
  STATUS_BUTTON_CLOSE,
  STATUS_BUTTON_RETRY
};

// System icon font glyphs: the fallback of the Lucide icons.
const wchar_t kGlyphMonitor = 0xE7F4;  // TVMonitor
const wchar_t kGlyphRefresh = 0xE72C;  // Refresh
const wchar_t kGlyphNoWifi = 0xEB5E;   // WifiWarning4
const wchar_t kGlyphError = 0xE783;    // Error


}

ViewerWindow::ViewerWindow(WindowsApplication *application,
                           ConnectionData *conData,
                           ConnectionConfig *conConf,
                           SessionHost *host,
                           Logger *logger)
: m_ccsm(RegistryPaths::VIEWER_PATH,
         conData->getHost().getString()),
  m_application(application),
  m_logWriter(logger),
  m_conConf(conConf),
  m_isFullScr(false),
  m_covered(false),
  m_ftDialog(0),
  m_askingFileTransfer(false),
  m_clipboardFiles(0),
  m_inputControl(0),
  m_localUserActive(false),
  m_inputLocked(false),
  m_chat(0),
  m_privacy(0),
  m_privacyOn(false),
  m_privacyAsked(false),
  m_chatUnread(0),
  m_latencyKnown(false),
  m_latencyUs(0),
  m_viewerCore(0),
  m_fileTransfer(0),
  m_conData(conData),
  m_host(host),
  m_dsktWnd(&m_logWriter, conConf),
  m_isConnected(false),
  m_connectionState(STATE_CONNECTING),
  m_sizeIsChanged(false),
  m_isFirstConnection(true),
  m_bToolBar(true),
  m_isPaused(false),
  m_keyboardReleased(false),
  m_isFavorite(false),
  m_hooksEnabledFirstTime(true),
  m_requiresReconnect(false),
  m_stopped(false),
  m_fullscreenMonitor(0),
  m_spanMonitors(false),
  m_displayMenu(0),
  m_fixedDisplayMenuItems(0),
  m_passwordPanelReady(false),
  m_optionsDrawerReady(false),
  m_chatDrawerReady(false),
  m_statusPanelReady(false),
  m_statusMode(STATUS_NONE),
  m_reconnectAttemptsMade(0),
  m_reconnectMaxAttempts(0),
  m_reconnectAutoRetry(false),
  m_reconnectShownSeconds(0),
  m_passwordRetry(false)
{
  StringStorage windowClass = WindowNames::TVN_WINDOW_CLASS_NAME;
  StringStorage viewClass = WindowNames::FSV_SESSION_VIEW_CLASS_NAME;
  StringStorage titleName = WindowNames::TVN_WINDOW_TITLE_NAME;
  StringStorage subTitleName = WindowNames::TVN_SUB_WINDOW_TITLE_NAME;

  // The session view fills the client area of the shell (the frame).
  setClass(&viewClass);
  createWindow(&titleName, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
               m_host->hostHwnd(), 0, 0, 0, 0);

  m_dsktWnd.setClass(&windowClass);
  m_dsktWnd.createWindow(&subTitleName,
                         WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_CHILD,
                         getHWnd());
  m_dsktWnd.setPointerListener(this);
  m_dsktWnd.setFilePasteListener(this);
  // Clicks on the toolbar give the focus back to the remote desktop.
  m_toolbar.setFocusTarget(m_dsktWnd.getHWnd());

  SetTimer(m_hWnd, TIMER_DESKTOP_STATE, TIMER_DESKTOP_STATE_DELAY, (TIMERPROC)NULL);
}

ViewerWindow::~ViewerWindow()
{
  if (m_inputControl != 0) {
    m_inputControl->setListener(0);
  }
  if (m_chat != 0) {
    m_chat->setListener(0);
  }
  if (m_privacy != 0) {
    m_privacy->setListener(0);
  }
  // Unregistration of keyboard hook.
  m_winHooks.unregisterKeyboardHook(this);

  if (m_ftDialog != 0) {
    try {
      delete m_ftDialog;
    } catch (...) {
    }
    m_ftDialog = 0;
  }
}

void ViewerWindow::setFileTransfer(FileTransferCapability *ft)
{
  m_fileTransfer = ft;
}

void ViewerWindow::setClipboardFiles(ClipboardFilesCapability *clipboardFiles)
{
  m_clipboardFiles = clipboardFiles;
}

void ViewerWindow::setInputControl(InputControlCapability *inputControl)
{
  m_inputControl = inputControl;
}

void ViewerWindow::setChat(ChatCapability *chat)
{
  m_chat = chat;
}

void ViewerWindow::setPrivacy(PrivacyCapability *privacy)
{
  m_privacy = privacy;
}

void ViewerWindow::onPrivacyChanged(bool on, unsigned char reason)
{
  postMessage(WM_USER_PRIVACY, on ? 1 : 0, static_cast<LPARAM>(reason));
}

bool ViewerWindow::onPrivacyPosted(WPARAM on, LPARAM reasonParam)
{
  unsigned char reason = static_cast<unsigned char>(reasonParam & 0xff);
  m_logWriter.info(_T("Privacy mode is %s (reason %d)"), on ? _T("on") : _T("off"), (int)reason);
  bool asked = m_privacyAsked;
  m_privacyAsked = false;
  if (on != 0) {
    m_privacyOn = true;
    // The server ends privacy mode when it is not renewed: a viewer that
    // hangs or vanishes never leaves the remote screen black.
    SetTimer(m_hWnd, TIMER_PRIVACY_RENEW, PrivacyDefs::PRIVACY_RENEW_MS, (TIMERPROC)NULL);
    updateToolbar();
    return true;
  }
  clearPrivacy();
  if (!asked || reason == PrivacyDefs::PRIVACY_ANSWER || reason == PrivacyDefs::PRIVACY_EXPIRED) {
    return true;
  }
  // The answer to this viewer's request to start: the reason of the refusal.
  T text = T::PrivacyRefusedFailed;
  switch (reason) {
  case PrivacyDefs::PRIVACY_REFUSED:
    text = T::PrivacyRefusedViewOnly;
    break;
  case PrivacyDefs::PRIVACY_UNSUPPORTED_OS:
    text = T::PrivacyRefusedOs;
    break;
  case PrivacyDefs::PRIVACY_UNSUPPORTED_CAPTURE:
    text = T::PrivacyRefusedCapture;
    break;
  }
  MessageBox(m_host->rootHwnd(), tr(text), tr(T::PrivacyRefusedTitle), MB_OK | MB_ICONWARNING);
  return true;
}

void ViewerWindow::commandTogglePrivacy()
{
  if (m_privacy == 0 || !m_privacy->isSupported() || !m_isConnected ||
      m_conConf->isViewOnly()) {
    return;
  }
  // The button changes when the server answers (onPrivacyPosted()).
  m_privacyAsked = !m_privacyOn;
  m_privacy->requestPrivacy(!m_privacyOn);
}

void ViewerWindow::clearPrivacy()
{
  KillTimer(m_hWnd, TIMER_PRIVACY_RENEW);
  if (m_privacyOn) {
    m_privacyOn = false;
    updateToolbar();
  }
}

void ViewerWindow::onChatMessage(const std::wstring &text)
{
  // The thread of the core: the window takes the message in its own thread.
  {
    AutoLock al(&m_chatInboxMutex);
    m_chatInbox.push_back(text);
  }
  postMessage(WM_USER_CHAT);
}

bool ViewerWindow::onChatPosted()
{
  std::vector<std::wstring> messages;
  {
    AutoLock al(&m_chatInboxMutex);
    messages.swap(m_chatInbox);
  }
  if (messages.empty() || !m_isConnected) {
    return true;
  }
  for (size_t i = 0; i < messages.size(); i++) {
    m_chatDrawer.addMessage(false, messages[i]);
  }
  m_logWriter.info(_T("%u chat message(s) of the remote user"), (unsigned)messages.size());
  // Unread while the drawer is closed, or while this tab is not the one
  // shown.
  if (!m_chatDrawer.isShown() || m_covered) {
    setChatUnread(m_chatUnread + static_cast<unsigned>(messages.size()));
    if (GetForegroundWindow() != m_host->rootHwnd()) {
      FLASHWINFO flash;
      ZeroMemory(&flash, sizeof(flash));
      flash.cbSize = sizeof(flash);
      flash.hwnd = m_host->rootHwnd();
      flash.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
      FlashWindowEx(&flash);
    }
  }
  return true;
}

void ViewerWindow::setChatUnread(unsigned count)
{
  if (count == m_chatUnread) {
    return;
  }
  m_chatUnread = count;
  m_host->setAttention(count != 0);
  updateToolbar();
}

void ViewerWindow::commandToggleChat()
{
  if (m_chatDrawer.isShown()) {
    hideChatDrawer();
    return;
  }
  if (m_chat == 0 || !m_chat->isSupported() || !m_isConnected || !m_chatDrawerReady) {
    return;
  }
  showChatDrawer();
}

void ViewerWindow::showChatDrawer()
{
  // One drawer at a time.
  if (m_optionsDrawer.isShown()) {
    hideOptionsDrawer();
  }
  if (!m_chatDrawer.isShown()) {
    StringStorage name = formatSessionName();
    m_chatDrawer.show(name.getString());
    m_chatDrawer.setCanSend(m_isConnected);
    onSize(0, 0);
    // The chat window of the server opens for the user of the remote
    // computer.
    m_chat->openChat();
  }
  setChatUnread(0);
  if (!m_covered) {
    SetFocus(m_chatDrawer.focusHwnd());
  }
  updateToolbar();
}

void ViewerWindow::hideChatDrawer()
{
  bool hadFocus = m_chatDrawer.hasFocus();
  m_chatDrawer.hide();
  if (hadFocus && !m_covered) {
    SetFocus(getFocusHwnd());
  }
  updateToolbar();
}

void ViewerWindow::onChatDrawerSend(const std::wstring &text)
{
  if (m_chat == 0 || !m_isConnected) {
    return;
  }
  std::wstring sent;
  try {
    sent = m_chat->sendText(text);
  } catch (Exception &e) {
    m_logWriter.error(_T("Could not send a chat message: %s"), e.getMessage());
    return;
  }
  if (!sent.empty()) {
    m_chatDrawer.addMessage(true, sent);
  }
}

void ViewerWindow::onChatDrawerClose()
{
  hideChatDrawer();
}

void ViewerWindow::resetChat()
{
  {
    AutoLock al(&m_chatInboxMutex);
    m_chatInbox.clear();
  }
  // Only in memory, and only for the connection it belongs to.
  m_chatDrawer.clear();
  if (m_chatDrawer.isShown()) {
    hideChatDrawer();
  }
  setChatUnread(0);
}

void ViewerWindow::onLocalActivityChanged(bool blocked)
{
  postMessage(WM_USER_INPUT_CONTROL, INPUT_CONTROL_LOCAL_ACTIVITY, blocked ? 1 : 0);
}

void ViewerWindow::onInputLockChanged(bool locked, unsigned char reason)
{
  postMessage(WM_USER_INPUT_CONTROL, INPUT_CONTROL_LOCK,
              static_cast<LPARAM>((locked ? 1 : 0) | (static_cast<unsigned>(reason) << 8)));
}

bool ViewerWindow::onInputControl(WPARAM kind, LPARAM state)
{
  bool on = (state & 0xff) != 0;
  if (kind == INPUT_CONTROL_LOCAL_ACTIVITY) {
    m_logWriter.info(_T("The server says the local user %s"),
                     on ? _T("is using the computer") : _T("stopped"));
    m_localUserActive = on;
    updateToolbar();
  } else if (kind == INPUT_CONTROL_LOCK) {
    unsigned char reason = static_cast<unsigned char>((state >> 8) & 0xff);
    m_logWriter.info(_T("Block user input is %s (reason %d)"), on ? _T("on") : _T("off"),
                     (int)reason);
    if (!on) {
      if (reason == InputControlDefs::LOCK_REFUSED) {
        MessageBeep(MB_ICONWARNING);
      }
      clearInputLock();
      return true;
    }
    m_inputLocked = true;
    // The server releases a lock that is not renewed: so a viewer that hangs
    // or vanishes never leaves the remote computer locked.
    SetTimer(m_hWnd, TIMER_INPUT_LOCK_RENEW, InputControlDefs::INPUT_LOCK_RENEW_MS, (TIMERPROC)NULL);
    updateToolbar();
  }
  return true;
}

void ViewerWindow::commandToggleInputLock()
{
  if (m_inputControl == 0 || !m_inputControl->isInputLockSupported() || !m_isConnected ||
      m_conConf->isViewOnly()) {
    return;
  }
  // The button changes when the server answers (onInputControl()).
  m_inputControl->requestInputLock(!m_inputLocked);
}

void ViewerWindow::clearInputLock()
{
  KillTimer(m_hWnd, TIMER_INPUT_LOCK_RENEW);
  if (m_inputLocked) {
    m_inputLocked = false;
    updateToolbar();
  }
}

//
// Clipboard file paste (local machine -> remote machine).
//

bool ViewerWindow::isFilePasteSupported() const
{
  return m_clipboardFiles != 0 && m_clipboardFiles->isSupported();
}

bool ViewerWindow::isFileTransferSupported() const
{
  // The clipboard file paste is gated by the same file transfer policy, and
  // that is deliberate. A paste starts on this computer, with the operator's
  // own files, which differs from the listing of the remote folders that
  // D-08 is about. But it runs on the file transfer core, so for as long as
  // it lasts the server's file transfer replies reach the same parsers, and
  // it cannot work at all without the file transfer capability: with the
  // policy "never" the capability is not announced, the server cannot
  // enable it and the paste is never taken over (Ctrl+V reaches the remote
  // application unchanged). With "ask" the first paste asks the same single
  // question as the file transfer window (startFilePaste()); a declined
  // question also lets Ctrl+V through unchanged, because nothing is
  // available any more. With "allow" nothing changes.
  return m_fileTransfer != 0 && m_fileTransfer->isAvailable();
}

bool ViewerWindow::isFilePasteInProgress() const
{
  return m_clipboardPaste.get() != 0 && m_clipboardPaste->isInProgress();
}

bool ViewerWindow::isFileTransferBusy() const
{
  // The file transfer dialog and the paste share one file transfer core, so
  // only one of them may use it.
  return m_ftDialog != 0 && m_ftDialog->isCreated();
}

bool ViewerWindow::startFilePaste(const std::vector<StringStorage> *localFiles)
{
  if (m_clipboardFiles == 0 || m_fileTransfer == 0) {
    return false;
  }
  // The same once-per-session question as the file transfer window. When it
  // is declined the paste is not started and Ctrl+V reaches the remote
  // application.
  if (!confirmFileTransfer()) {
    return false;
  }
  if (m_clipboardPaste.get() == 0) {
    m_clipboardPaste.reset(new ClipboardFilePaste(&m_logWriter, m_fileTransfer,
                                                  m_clipboardFiles, &m_control,
                                                  m_dsktWnd.getHWnd()));
  }
  if (!m_clipboardPaste->begin(localFiles)) {
    return false;
  }
  // The progress window is modeless, like the file transfer dialog.
  HWND dialogWnd = m_clipboardPaste->getDialogWindow();
  if (dialogWnd != 0) {
    m_application->addModelessDialog(dialogWnd);
  }
  return true;
}

void ViewerWindow::setRemoteViewerCore(RemoteViewerCore *pCore)
{
  m_viewerCore = pCore;
  m_dsktWnd.setViewerCore(pCore);
  applySettings();
}

bool ViewerWindow::onCreate(LPCREATESTRUCT lps)
{
  // Dialogs of the session are owned by the frame.
  m_control.setWindow(m_host->rootHwnd());

  setClassCursor(LoadCursor(NULL, IDC_ARROW));
  // Hidden until the setting below says otherwise.
  m_toolbar.create(getHWnd(), this);
  // Load the saved favorite before the toolbar is first shown.
  refreshFavorite();
  // The session menu is the session's own: the frame copies it into its
  // system menu while this session is the one shown, and forwards the
  // commands (onFrameCommand()).
  m_menu.create();
  m_menu.loadMenu();
  addDisplayMenus();
  applySettings();

  ViewerConfig *config = ViewerConfig::getInstance();
  // Local keys (Settings, Input) of the hook and of the desktop window; the
  // Settings page applies a change itself.
  StringStorage localKeys;
  config->getLocalKeys(&localKeys);
  WinHooks::setLocalKeys(WinHooks::parseLocalKeys(localKeys.getString()));
  m_bToolBar = config->isToolbarShown();
  if (m_bToolBar) {
    m_toolbar.show();
  }
  m_menu.checkedMenuItem(IDS_TB_TOOLBAR, m_bToolBar);
  // The password prompt of the session (hidden until the core asks). Without
  // it the classic dialog asks, as before.
  m_passwordPanelReady = m_passwordPanel.create(getHWnd(), this);
  // The connection options of the session; without the drawer the modal
  // dialog opens, as before.
  m_optionsDrawerReady = m_optionsDrawer.create(getHWnd(), this);
  // The chat with the user of a FarSight server (no button without it).
  m_chatDrawerReady = m_chatDrawer.create(getHWnd(), this);
  // Connecting and the reconnect prompt; without the panel the reconnect
  // dialog asks, as before.
  m_statusPanelReady = m_statusPanel.create(getHWnd(), this);
  return true;
}

void ViewerWindow::enableUserElements()
{
  bool isEnable = !m_conConf->isViewOnly();

  UINT enableMenu = static_cast<UINT>(!isEnable);
  m_menu.enableMenuItem(IDS_TB_CTRLALTDEL, enableMenu);
  m_menu.enableMenuItem(IDS_TB_CTRLESC, enableMenu);
  m_menu.enableMenuItem(IDS_TB_CTRL, enableMenu);
  m_menu.enableMenuItem(IDS_TB_ALT, enableMenu);

  if (!isEnable) {
    m_menu.checkedMenuItem(IDS_TB_ALT, false);
    m_menu.checkedMenuItem(IDS_TB_CTRL, false);
  }
  updateToolbar();
}

void ViewerWindow::updateFileTransferUi()
{
  // Unavailable (grayed out) when the server does not offer file transfer,
  // when the policy is "never" (then nothing was announced and the server
  // cannot offer it) or when the operator declined it for this session.
  bool bFileTransfer = m_fileTransfer && m_fileTransfer->isAvailable();

  UINT enableMenu = static_cast<UINT>(!(bFileTransfer && !m_conConf->isViewOnly()));
  m_menu.enableMenuItem(IDS_TB_TRANSFER, enableMenu);
  updateToolbar();
}

bool ViewerWindow::viewerCoreSettings()
{
  if (!m_viewerCore) {
    return false;
  }

  updateFileTransferUi();

  m_viewerCore->allowCopyRect(m_conConf->isCopyRectAllowed());
  m_viewerCore->setPreferredEncoding(m_conConf->getPreferredEncoding());

  m_viewerCore->ignoreCursorShapeUpdates(m_conConf->isIgnoringShapeUpdates());
  m_viewerCore->enableCursorShapeUpdates(m_conConf->isRequestingShapeUpdates());

  // set -1, if compression is disabled
  m_viewerCore->setCompressionLevel(m_conConf->getCustomCompressionLevel());

  // set -1, if jpeg-compression is disabled
  m_viewerCore->setJpegQualityLevel(m_conConf->getJpegCompressionLevel());

  if (m_conConf->isUsing8BitColor()) {
    const PixelFormat pixelFormat = StandardPixelFormatFactory::create8bppPixelFormat();
    m_viewerCore->setPixelFormat(&pixelFormat);
  } else {
    const PixelFormat pixelFormat = StandardPixelFormatFactory::create32bppPixelFormat();
    m_viewerCore->setPixelFormat(&pixelFormat);
  }
  return true;
}

void ViewerWindow::applySettings()
{
  // The remote screen always fits the window with its aspect ratio and no
  // scroll bars, like AnyDesk and RustDesk: a scale saved for the host, given
  // by -scale= or read from a .vnc file is ignored (see DesktopWindow).
  if (!m_conConf->isFitWindowEnabled()) {
    m_conConf->fitWindow(true);
  }
  if (m_isConnected) {
    if (m_conConf->isFullscreenEnabled()) {
      doFullScr();
    } else {
      doUnFullScr();
    }
  }
  changeCursor(m_conConf->getLocalCursorShape());
  enableUserElements();
  viewerCoreSettings();
  updateToolbar();
}

void ViewerWindow::changeCursor(int type)
{
  HCURSOR hcur = 0;

  ResourceLoader *rLoader = ResourceLoader::getInstance();
  switch (type) {
    case ConnectionConfig::DOT_CURSOR:
      hcur = rLoader->loadCursor(IDI_CDOT);
      break;
    case ConnectionConfig::SMALL_CURSOR:
      hcur = rLoader->loadCursor(IDI_CSMALLDOT);
      break;
    case ConnectionConfig::NO_CURSOR:
      hcur = rLoader->loadCursor(IDI_CNOCURSOR);
      break;
    case ConnectionConfig::NORMAL_CURSOR:
      hcur = rLoader->loadStandardCursor(IDC_ARROW);
      break;
  }
  // The cursor of the remote desktop is the class cursor of its window.
  if (m_dsktWnd.getHWnd() != 0) {
    m_dsktWnd.setClassCursor(hcur);
  }
}

bool ViewerWindow::onSysCommand(WPARAM wParam, LPARAM lParam)
{
  return onCommand(wParam, lParam);
}

bool ViewerWindow::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // Not a constant (RegisterWindowMessage), so it cannot be a case label.
  if (message == FavoritesSync::changedMessage()) {
    refreshFavorite();
    return true;
  }
  switch (message) {
  case WM_NCDESTROY:
    m_stopped = true;
    return true;
  case WM_USER_STOP:
    SendMessage(m_hWnd, WM_DESTROY, 0, 0);
    return true;
  case WM_USER_CONNECTED:
    return onSessionShown();
  case WM_USER_PASSWORD_PROMPT:
    return onPasswordPrompt(wParam);
  case WM_USER_STATUS_ACTION:
    return onStatusAction(wParam);
  case WM_USER_INPUT_CONTROL:
    return onInputControl(wParam, lParam);
  case WM_USER_CHAT:
    return onChatPosted();
  case WM_USER_PRIVACY:
    return onPrivacyPosted(wParam, lParam);
  case WM_CLOSE:
    return onClose();
  case WM_DESTROY:
    return onDestroy();
  case WM_CREATE:
    return onCreate((LPCREATESTRUCT) lParam);
  case WM_SIZE:
    return onSize(wParam, lParam);
  case WM_USER_AUTH_ERROR:
    return onAuthError(wParam);
  case WM_USER_ERROR:
    return onError();
  case WM_USER_DISCONNECT:
    return onDisconnect();
  case WM_SETFOCUS:
    return onFocus(wParam);
  case WM_ERASEBKGND:
    return onEraseBackground((HDC)wParam);
  case WM_KILLFOCUS:
    return onKillFocus(wParam);
  case WM_TIMER:
    return onTimer(wParam);
  }
  return false;
}

bool ViewerWindow::onFrameCommand(WPARAM wParam, LPARAM lParam)
{
  return onCommand(wParam, lParam);
}

void ViewerWindow::onFrameActivate(WPARAM wParam)
{
  // The keyboard hook sends system shortcuts (Win, Alt+Tab, Ctrl+Esc...)
  // to the server while the viewer is the active window, windowed or not,
  // and not covered by the Settings page.
  if ((LOWORD(wParam) == WA_ACTIVE || LOWORD(wParam) == WA_CLICKACTIVE) && !m_covered) {
    // full screen viewer can be minimized from other screen
    if (IsIconic(m_host->rootHwnd())) {
      return;
    }
    try {
      // Registration of keyboard hook.
      m_winHooks.registerKeyboardHook(this);
      // Switching off ignoring win key.
      m_dsktWnd.setWinKeyIgnore(false);
    } catch (Exception &e) {
      m_logWriter.error(_T("%s"), e.getMessage());
    }
  } else if (LOWORD(wParam) == WA_INACTIVE) {
    // Unregistration of keyboard hook.
    m_winHooks.unregisterKeyboardHook(this);
    // Switching on ignoring win key.
    m_dsktWnd.setWinKeyIgnore(true);
  }
}

void ViewerWindow::onFrameCovered()
{
  // A hidden session keeps running. Leave its full screen mode and
  // return the keyboard to the active tab.
  if (m_isFullScr) {
    doUnFullScr();
  }
  m_covered = true;
  m_winHooks.unregisterKeyboardHook(this);
  m_dsktWnd.setWinKeyIgnore(true);
}

void ViewerWindow::onFrameUncovered()
{
  // The shell sends WM_ACTIVATE again if it is active (onFrameActivate()).
  m_covered = false;
  // The messages that arrived while the tab was hidden are seen now if the
  // chat is open.
  if (m_chatDrawer.isShown()) {
    setChatUnread(0);
  }
  // The tab is visible again: a text copied while it was hidden reaches the
  // server now, before the user pastes it there.
  m_dsktWnd.syncClipboard();
}

void ViewerWindow::onFrameSizing()
{
  m_sizeIsChanged = true;
}

void ViewerWindow::onFrameDisplayChange()
{
  onDisplayChange();
  adjustWindowSize();
}

void ViewerWindow::onFrameDpiChanged(UINT dpi, bool frameMoved)
{
  m_toolbar.setDpi(dpi);
  m_passwordPanel.setDpi(dpi);
  m_optionsDrawer.setDpi(dpi);
  m_chatDrawer.setDpi(dpi);
  m_statusPanel.setDpi(dpi);
  if (frameMoved) {
    // The frame is being moved between monitors: keep the size suggested by
    // the system and don't let adjustWindowSize() move it back to the center.
    m_sizeIsChanged = true;
  }
  m_dsktWnd.refreshLayout();
  doSize();
}

void ViewerWindow::onFrameChanged()
{
  HWND root = m_host->rootHwnd();
  // Message boxes and the paste progress use m_control as their owner.
  m_control.setWindow(root);
  if (m_ftDialog != 0) {
    m_ftDialog->setOwner(root);
  }
}

bool ViewerWindow::isFrameShown() const
{
  return !!IsWindowVisible(m_host->rootHwnd());
}

HWND ViewerWindow::getFocusHwnd() const
{
  // The password field while the panel asks, never the hidden desktop.
  if (m_passwordPanel.isShown()) {
    return m_passwordPanel.focusHwnd();
  }
  // Connecting, the reconnect prompt.
  if (m_statusPanel.isShown()) {
    return m_statusPanel.focusHwnd();
  }
  // The options drawer while it is open.
  if (m_optionsDrawer.isShown()) {
    return m_optionsDrawer.focusHwnd();
  }
  // The chat drawer while it is open.
  if (m_chatDrawer.isShown()) {
    return m_chatDrawer.focusHwnd();
  }
  return m_dsktWnd.getHWnd();
}

HMENU ViewerWindow::getSessionMenu() const
{
  return const_cast<ViewerMenu &>(m_menu).getMenu();
}

bool ViewerWindow::onEraseBackground(HDC hdc)
{
  return true;
}

bool ViewerWindow::onKillFocus(WPARAM wParam)
{
  // The Ctrl and Alt toggles of the toolbar follow the remote desktop
  // state (updateToolbar()).
  return true;
}

bool ViewerWindow::onTimer(WPARAM idTimer)
{
  switch (idTimer) {
  case TIMER_DESKTOP_STATE:
    desktopStateUpdate();
    return true;
  case TIMER_LATENCY:
    updateLatency();
    return true;
  case TIMER_INPUT_LOCK_RENEW:
    if (m_inputLocked && m_isConnected && m_inputControl != 0) {
      m_inputControl->requestInputLock(true);
    } else {
      KillTimer(m_hWnd, TIMER_INPUT_LOCK_RENEW);
    }
    return true;
  case TIMER_PRIVACY_RENEW:
    if (m_privacyOn && m_isConnected && m_privacy != 0) {
      m_privacy->requestPrivacy(true);
    } else {
      KillTimer(m_hWnd, TIMER_PRIVACY_RENEW);
    }
    return true;
  default:
    _ASSERT(false);
    return false;
  }
}

void ViewerWindow::dialogConnectionOptions()
{
  if (m_optionsDrawerReady && m_optionsDrawer.getHWnd() != 0) {
    // The drawer at the right of the session, which stays visible.
    if (!m_optionsDrawer.isShown()) {
      // One drawer at a time.
      if (m_chatDrawer.isShown()) {
        hideChatDrawer();
      }
      StringStorage host = m_conData->getDisplayHost();
      m_optionsDrawer.show(m_conConf, host.getString());
      onSize(0, 0);
    }
    if (!m_covered) {
      SetFocus(m_optionsDrawer.focusHwnd());
    }
    return;
  }
  OptionsDialog dialog;

  dialog.setConnected();
  dialog.setConnectionConfig(m_conConf);
  // FIXME: Removed Control from this code and another
  Control control = m_host->rootHwnd();
  dialog.setParent(&control);

  if (dialog.showModal() == 1) {
    m_conConf->saveToStorage(&m_ccsm);
    applySettings();
  }
}

void ViewerWindow::onOptionsDrawerOk()
{
  // What OK of the Options dialog did.
  m_optionsDrawer.save(m_conConf);
  hideOptionsDrawer();
  m_conConf->saveToStorage(&m_ccsm);
  applySettings();
}

void ViewerWindow::onOptionsDrawerCancel()
{
  hideOptionsDrawer();
}

void ViewerWindow::hideOptionsDrawer()
{
  HWND drawer = m_optionsDrawer.getHWnd();
  bool hadFocus = m_optionsDrawer.hasFocus();
  m_optionsDrawer.hide();
  if (drawer == 0) {
    return;
  }
  // The keyboard goes back to the remote desktop (or to the password panel
  // if it asks meanwhile).
  if (hadFocus && !m_covered) {
    SetFocus(getFocusHwnd());
  }
}

void ViewerWindow::dialogConnectionInfo()
{
  StringStorage host = m_conData->getDisplayHost();
  std::vector<TCHAR> kbdName;
  kbdName.resize(KL_NAMELENGTH);
  memset(&kbdName[0], 0, sizeof(TCHAR) * KL_NAMELENGTH);
  if (!GetKeyboardLayoutName( &kbdName[0] )) {
    kbdName[0] = _T('?');
    kbdName[1] = _T('?');
    kbdName[2] = _T('?');
  }

  Rect geometry;
  int pixelSize = 0;
  m_dsktWnd.getServerGeometry(&geometry, &pixelSize);
  StringStorage str;
  str.format(StringTable::getString(IDS_CONNECTION_INFO_FORMAT),
             host.getString(),
             m_viewerCore->getRemoteDesktopName().getString(),
             m_viewerCore->getProtocolString().getString(),
             geometry.getWidth(),
             geometry.getHeight(),
             pixelSize,
             &kbdName[0]);
  MessageBox(m_host->rootHwnd(),
             str.getString(),
             StringTable::getString(IDS_CONNECTION_INFO_CAPTION),
             MB_OK | MB_ICONINFORMATION);
}

void ViewerWindow::switchFullScreenMode()
{
  if (m_isFullScr) {
    m_logWriter.debug(_T("Switch to windowed mode"));
    doUnFullScr();
  } else {
    m_logWriter.debug(_T("Switch to full screen mode"));
    doFullScr();
  }
}

void ViewerWindow::dialogConfiguration()
{
  // The Settings page of the shell, over this session.
  m_host->openSettings(SETTINGS_GENERAL);
}

void ViewerWindow::desktopStateUpdate()
{
  // Adjust window of viewer to size of remote desktop.
  adjustWindowSize();

  // Update state of toolbar-buttons (Ctrl, Alt) to hardware-button state.
  updateKeyState();
}

// The key commands are refused in view-only mode, like the disabled
// buttons and menu items that send them.
void ViewerWindow::commandCtrlAltDel()
{
  if (!m_keyboardReleased && !m_conConf->isViewOnly()) {
    m_dsktWnd.sendCtrlAltDel();
  }
}

void ViewerWindow::commandCtrlEsc()
{
  if (!m_keyboardReleased && !m_conConf->isViewOnly()) {
    m_dsktWnd.sendKey(VK_LCONTROL, true);
    m_dsktWnd.sendKey(VK_ESCAPE,   true);
    m_dsktWnd.sendKey(VK_ESCAPE,   false);
    m_dsktWnd.sendKey(VK_LCONTROL, false);
  }
}

void ViewerWindow::commandWinKey()
{
  // Ignored like the physical Win key while the frame is not active
  // (RfbKeySym::setWinKeyIgnore()).
  if (!m_keyboardReleased && !m_conConf->isViewOnly()) {
    m_dsktWnd.sendKey(VK_LWIN, true);
    m_dsktWnd.sendKey(VK_LWIN, false);
  }
}

void ViewerWindow::commandCtrl()
{
  if (m_keyboardReleased || m_conConf->isViewOnly()) {
    return;
  }
  // Toggles the latch of the remote desktop, which the toolbar shows.
  bool down = !m_dsktWnd.getCtrlState();
  m_menu.checkedMenuItem(IDS_TB_CTRL, down);
  m_dsktWnd.setCtrlState(down);
  m_dsktWnd.sendKey(VK_LCONTROL, down);
  updateToolbar();
}

void ViewerWindow::commandAlt()
{
  if (m_keyboardReleased || m_conConf->isViewOnly()) {
    return;
  }
  bool down = !m_dsktWnd.getAltState();
  m_menu.checkedMenuItem(IDS_TB_ALT, down);
  m_dsktWnd.setAltState(down);
  m_dsktWnd.sendKey(VK_LMENU, down);
  updateToolbar();
}

void ViewerWindow::commandReleaseKeyboard()
{
  m_keyboardReleased = !m_keyboardReleased;
  m_logWriter.debug(m_keyboardReleased ? _T("Keyboard released to the local machine")
                                       : _T("Keyboard captured by the session"));
  if (m_keyboardReleased) {
    // The user may hold Ctrl (or a latch of the toolbar may be on) at this
    // moment: every key the server has pressed is released now, because its
    // key-up will go to the local machine. Re-capturing presses nothing back:
    // a key still held belongs to Windows until its key-up (KeyRouter) and
    // the focus restoration never presses a modifier either.
    m_menu.checkedMenuItem(IDS_TB_CTRL, false);
    m_menu.checkedMenuItem(IDS_TB_ALT, false);
  }
  m_dsktWnd.setKeyboardReleased(m_keyboardReleased);
  m_menu.checkedMenuItem(IDS_TB_RELEASE_KEYBOARD, m_keyboardReleased);
  updateToolbar();
}

void ViewerWindow::commandPause()
{
  m_isPaused = !m_isPaused;
  m_viewerCore->stopUpdating(m_isPaused);
  updateToolbar();
}

void ViewerWindow::commandToolBar()
{
  // The full screen session has no toolbar (the menu item is disabled).
  if (m_isFullScr) {
    return;
  }
  m_bToolBar = !m_bToolBar;
  m_logWriter.debug(m_bToolBar ? _T("Show toolbar") : _T("Hide toolbar"));
  m_menu.checkedMenuItem(IDS_TB_TOOLBAR, m_bToolBar);
  if (m_bToolBar) {
    m_toolbar.show();
  } else {
    m_toolbar.hide();
  }
  doSize();
}

void ViewerWindow::commandNewConnection()
{
  m_application->postMessage(TvnViewer::WM_USER_SHOW_HOME);
}

void ViewerWindow::commandSaveSession()
{
  TCHAR fileName[MAX_PATH] = _T("");

  StringStorage filterVncFiles(StringTable::getString(IDS_SAVE_SESSION_FILTER_VNC_FILES));
  StringStorage filterAllFiles(StringTable::getString(IDS_SAVE_SESSION_FILTER_ALL_FILES));
  TCHAR vncMask[] = _T("*.vnc");
  TCHAR allMask[] = _T("*.*");


  vector<TCHAR> filter;
  filter.insert(filter.end(), filterVncFiles.getString(), filterVncFiles.getString() + filterVncFiles.getLength() + 1);
  filter.insert(filter.end(), vncMask, vncMask + sizeof(vncMask) / sizeof(TCHAR) - 1);
  filter.push_back(_T(';'));
  filter.push_back(_T('\0'));

  filter.insert(filter.end(), filterAllFiles.getString(), filterAllFiles.getString() + filterAllFiles.getLength() + 1);
  filter.insert(filter.end(), allMask, allMask + sizeof(allMask) / sizeof(TCHAR) - 1);
  filter.push_back(_T('\0'));
  filter.push_back(_T('\0'));


  OPENFILENAME ofn;
  ZeroMemory(&ofn, sizeof(ofn));
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = m_host->rootHwnd();
  ofn.lpstrFilter = &filter.front();
  ofn.lpstrDefExt = _T("vnc");
  ofn.lpstrFile= fileName;
  ofn.nMaxFile = MAX_PATH;
  ofn.Flags = OFN_OVERWRITEPROMPT;
  try {
    if (GetSaveFileName(&ofn)) {
      File oldSettings(fileName);
      if (oldSettings.exists()) {
        oldSettings.remove();
      }
      IniFileSettingsManager sm(fileName);
      sm.setApplicationName(_T("connection"));

      StringStorage host;
      m_conData->getReducedHost(&host);
      sm.setString(_T("host"), host.getString());
      sm.setUINT(_T("port"), m_conData->getPort());

      if (m_conData->isSetPassword()) {
        int whetherToSavePass = MessageBox(m_host->rootHwnd(),
          StringTable::getString(IDS_QUESTION_SAVE_PASSWORD),
          StringTable::getString(IDS_SECURITY_WARNING_CAPTION),
          MB_YESNO);
        if (whetherToSavePass == IDYES) {
          StringStorage password = m_conData->getCryptedPassword();
          sm.setString(_T("password"), password.getString());
        }
      }

      sm.setApplicationName(_T("options"));
      m_conConf->saveToStorage(&sm);
    }
  } catch (...) {
    m_logWriter.error(_T("Error in save connection"));
  }
}

int ViewerWindow::translateAccelToTB(int val)
{
  static const std::pair<int, int> accelerators[] = {
    make_pair(ID_CONN_OPTIONS,    IDS_TB_CONNOPTIONS),
    make_pair(ID_CONN_INFO,       IDS_TB_CONNINFO),
    make_pair(ID_SHOW_TOOLBAR,    IDS_TB_TOOLBAR),
    make_pair(ID_FULL_SCR,        IDS_TB_FULLSCREEN),
    make_pair(ID_REQ_SCR_REFRESH, IDS_TB_REFRESH),
    make_pair(ID_CTRL_ALT_DEL,    IDS_TB_CTRLALTDEL),
    make_pair(ID_TRANSF_FILES,    IDS_TB_TRANSFER)
  };

  for (int i = 0; i < sizeof(accelerators) / sizeof(std::pair<int, int>); i++) {
    if (accelerators[i].first == val) {
      m_logWriter.debug(_T("accelerator pressed: %d"), val);
      return accelerators[i].second;
    }
  }
  return -1;
}

void ViewerWindow::onCheckForUpdates()
{
  m_application->postMessage(TvnViewer::WM_USER_CHECK_UPDATES);
}

void ViewerWindow::onAbout()
{
  // The About section of the Settings page of the shell, over this session.
  m_host->openSettings(SETTINGS_ABOUT);
}

bool ViewerWindow::onCommand(WPARAM wParam, LPARAM lParam)
{
  if (HIWORD(wParam) == 1) {
    int transl = translateAccelToTB(LOWORD(wParam));

    if (transl != -1) {
      wParam = transl;
    }
  }
  UINT command = LOWORD(wParam);
  if (command >= 0xA000 && command < 0xA800 && (command & 15) == 0) {
    size_t index = (command - 0xA000) / 16;
    if (index < m_fullscreenMonitors.size()) {
      m_fullscreenMonitor = m_fullscreenMonitors[index];
      m_spanMonitors = false;
      applyFullscreenTarget();
    }
    return true;
  }
  if (command == 0xA800 || command == 0xA810) {
    m_spanMonitors = command == 0xA800;
    m_fullscreenMonitor = 0;
    applyFullscreenTarget();
    return true;
  }
  switch(wParam) {
    case IDS_ABOUT_VIEWER:
      onAbout();
      return true;
    case IDS_CHECK_FOR_UPDATES:
      onCheckForUpdates();
      return true;
    case IDS_TB_CONNOPTIONS:
      dialogConnectionOptions();
      return true;
    case IDS_TB_CONNINFO:
      dialogConnectionInfo();
      return true;
    case IDS_TB_PAUSE:
      commandPause();
      return true;
    case IDS_TB_REFRESH:
      m_viewerCore->refreshFrameBuffer();
      return true;
    case IDS_TB_CTRLALTDEL:
      commandCtrlAltDel();
      return true;
    case IDS_TB_CTRLESC:
      commandCtrlEsc();
      return true;
    case ID_SEND_WIN_KEY:
      commandWinKey();
      return true;
    case ID_TOGGLE_FAVORITE:
      commandToggleFavorite();
      return true;
    case ID_TOGGLE_INPUT_LOCK:
      commandToggleInputLock();
      return true;
    case ID_TOGGLE_CHAT:
      commandToggleChat();
      return true;
    case ID_TOGGLE_PRIVACY:
      commandTogglePrivacy();
      return true;
    case IDS_TB_CTRL:
      commandCtrl();
      return true;
    case IDS_TB_ALT:
      commandAlt();
      return true;
    case IDS_TB_RELEASE_KEYBOARD:
      commandReleaseKeyboard();
      return true;
    case IDS_TB_TOOLBAR:
      commandToolBar();
      return true;
    case IDS_TB_TRANSFER:
      showFileTransferDialog();
      return true;
    case IDS_TB_NEWCONNECTION:
      commandNewConnection();
      return true;
    case IDS_TB_SAVESESSION:
      commandSaveSession();
      return true;
    case IDS_TB_FULLSCREEN:
      switchFullScreenMode();
      return true;
    case IDS_TB_CONFIGURATION:
      dialogConfiguration();
      return true;
  }
  return false;
}

bool ViewerWindow::confirmFileTransfer()
{
  if (m_fileTransfer == 0 || !m_fileTransfer->isEnabled()) {
    return false;
  }
  if (m_fileTransfer->isPermitted()) {
    return true;
  }
  // Policy "ask". The question comes only from an action of the operator
  // (the file transfer window, a paste of files) and is asked once: the
  // answer holds for the rest of the session, and nothing a server sends can
  // cause another question.
  if (!m_fileTransfer->needsConsent() || m_askingFileTransfer) {
    return false;
  }
  m_askingFileTransfer = true;
  int answer = MessageBox(getHWnd(),
                          tr(T::SesFtQuestion),
                          tr(T::SesFtTitle),
                          MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
  m_askingFileTransfer = false;
  m_fileTransfer->setConsent(answer == IDYES);
  updateFileTransferUi();
  return answer == IDYES;
}

void ViewerWindow::showFileTransferDialog()
{
  // The file transfer dialog and a clipboard file paste share one file
  // transfer core, so the dialog waits until the paste is done.
  if (isFilePasteInProgress()) {
    MessageBox(getHWnd(),
               tr(T::SesFtBusy),
               tr(T::SesFtTitle), MB_OK | MB_ICONINFORMATION);
    return;
  }
  bool canTransfer = m_fileTransfer != 0 && m_fileTransfer->isEnabled() &&
                     !m_conConf->isViewOnly() && confirmFileTransfer();
  if (canTransfer) {
    // FIXME: FT check it
    if (m_ftDialog != 0) {
      if (!m_ftDialog->isCreated()) {
        _ASSERT(m_fileTransfer != 0);
        m_fileTransfer->setInterface(0);
        delete m_ftDialog;
        m_ftDialog = 0;
      }
    }
    if (m_ftDialog == 0) {
      _ASSERT(m_fileTransfer != 0);
      m_ftDialog = new FileTransferWindow(m_fileTransfer->getCore(), m_host->rootHwnd(),
                                                  formatSessionName().getString());
      m_fileTransfer->setInterface(m_ftDialog);
    }
    m_ftDialog->show();
  }
}

void ViewerWindow::applyScreenChanges(bool isFullScreen)
{
  m_isFullScr = isFullScreen;
  doSize();
  redraw();
}

void ViewerWindow::setSizeFullScreenWindow()
{
  // Get size of desktop.
  HMONITOR hmon = m_fullscreenMonitor ? m_fullscreenMonitor : MonitorFromWindow(m_host->rootHwnd(), MONITOR_DEFAULTTONEAREST);
  MONITORINFO mi;
  mi.cbSize = sizeof(mi);

  RECT fullScreenWindowsRect;
  if (m_spanMonitors) {
    fullScreenWindowsRect.left = GetSystemMetrics(SM_XVIRTUALSCREEN);
    fullScreenWindowsRect.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
    fullScreenWindowsRect.right = fullScreenWindowsRect.left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
    fullScreenWindowsRect.bottom = fullScreenWindowsRect.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
  } else if (!!GetMonitorInfo(hmon, &mi)) {
    fullScreenWindowsRect = mi.rcMonitor;
  } else {
    m_logWriter.warning(_T("Get monitor info is failed. Use second method (no multi-screen)."));
    GetWindowRect(GetDesktopWindow(), &fullScreenWindowsRect);
  }
  m_host->enterFullscreen(fullScreenWindowsRect);
}

void ViewerWindow::doFullScr()
{
  // Covered by the Settings page, the session stays windowed (full screen
  // would take the focus to the hidden remote desktop).
  if (m_isFullScr || m_covered) {
    return;
  }

  m_conConf->enableFullscreen(true);
  m_conConf->saveToStorage(&m_ccsm);

  ViewerConfig *config = ViewerConfig::getInstance();
  // The full screen session has no toolbar; m_bToolBar brings it back.
  m_toolbar.hide();

  m_menu.checkedMenuItem(IDS_TB_FULLSCREEN, true);
  m_menu.checkedMenuItem(IDS_TB_TOOLBAR,    false);
  m_menu.enableMenuItem(IDS_TB_TOOLBAR,     1);

  setSizeFullScreenWindow();

  SetFocus(m_dsktWnd.getHWnd());
  applyScreenChanges(true);

  m_fsToolbar.setLabel(fullScreenToolbarLabel().getString());
  m_fsToolbar.setState(toolbarState());
  m_fsToolbar.create(m_host->rootHwnd(), getHWnd(), this, m_dsktWnd.getHWnd(),
                     fullScreenToolbarMonitor());

  try {
    // Registration of keyboard hook.
    m_winHooks.registerKeyboardHook(this);
    // Switching off ignoring win key.
    m_dsktWnd.setWinKeyIgnore(false);
  } catch (Exception &e) {
    m_logWriter.error(_T("%s"), e.getMessage());
  }
}

void ViewerWindow::doUnFullScr()
{
  if (!m_isFullScr) {
    return;
  }

  m_fsToolbar.destroy();

  m_conConf->enableFullscreen(false);
  m_conConf->saveToStorage(&m_ccsm);

  m_menu.checkedMenuItem(IDS_TB_FULLSCREEN, false);
  m_menu.checkedMenuItem(IDS_TB_TOOLBAR, m_bToolBar);

  if (m_bToolBar) {
    m_toolbar.show();
  } else {
    m_toolbar.hide();
  }

  UINT isEnable = static_cast<UINT>(m_conConf->isViewOnly());
  m_menu.enableMenuItem(IDS_TB_TOOLBAR, isEnable);

  m_host->exitFullscreen();

  m_dsktWnd.refreshLayout();
  applyScreenChanges(false);

  // The windowed viewer keeps the keyboard hook while it is active.
  if (GetForegroundWindow() != m_host->rootHwnd()) {
    m_winHooks.unregisterKeyboardHook(this);
    m_dsktWnd.setWinKeyIgnore(true);
  }
}

bool ViewerWindow::onClose()
{
  if (m_ftDialog != 0 && m_ftDialog->isCreated()) {
    if (!m_ftDialog->tryClose()) {
      return true;
    }
  }
  endSession();
  return true;
}

bool ViewerWindow::onDestroy()
{
  // The tab or the window goes away while the panel may be up: the core
  // gets Cancel, exactly like the Cancel button.
  cancelPasswordPrompt();
  fsv::wipeText(&m_retryPassword);
  KillTimer(m_hWnd, TIMER_DESKTOP_STATE);
  KillTimer(m_hWnd, TIMER_INPUT_LOCK_RENEW);
  KillTimer(m_hWnd, TIMER_PRIVACY_RENEW);
  KillTimer(m_hWnd, TIMER_LATENCY);
  // Stops the staging thread of a clipboard file paste while the file
  // transfer and the viewer core are still alive.
  m_clipboardPaste.reset();
  // The frame may outlive the session (reconnection): its full screen
  // toolbar goes with the session.
  m_fsToolbar.destroy();
  return true;
}

void ViewerWindow::endSession()
{
  cancelPasswordPrompt();
  m_passwordPanel.hide();
  m_statusPanel.hide();
  m_statusMode = STATUS_NONE;
  m_dsktWnd.destroyWindow();
  m_host->onSessionEnded(m_requiresReconnect);
}

void ViewerWindow::postReconnect(const ConnectionData &conData)
{
  // The application keeps running until the new instance is created (see
  // m_requiresReconnect); the new session is shown in the same frame.
  m_requiresReconnect = true;
  TvnViewer::ReconnectRequest *request =
    new TvnViewer::ReconnectRequest(conData, *m_conConf, m_host->rootHwnd(), m_host->tabId());
  m_application->postMessage(TvnViewer::WM_USER_RECONNECT, 0,
                             reinterpret_cast<LPARAM>(request));
}

void ViewerWindow::doSize()
{
  postMessage(WM_SIZE);
}

bool ViewerWindow::onSize(WPARAM wParam, LPARAM lParam)
{
  RECT rc;
  int x, y;

  getClientRect(&rc);
  m_logWriter.debug(_T("client rect: %d, %d; %d, %d"),
                    rc.left, rc.top, rc.right, rc.bottom);
  x = y = 0;
  if (m_toolbar.isVisible()) {
    // The toolbar on top, the remote desktop below it.
    y = m_toolbar.getHeight();
    SetWindowPos(m_toolbar.getHWnd(), 0, 0, 0, rc.right - rc.left, y,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    rc.bottom -= y;
  }
  if (m_dsktWnd.getHWnd()) {

    int h = rc.bottom - rc.top;
    int w = rc.right - rc.left;

    m_logWriter.debug(_T("Desktop-window. (x, y): (%d, %d); (w, h): (%d, %d)"),
                      x, y, w, h);
    if (h > 0 && w > 0) {
      m_dsktWnd.setPosition(x, y);
      m_dsktWnd.setSize(w, h);
    }
  }
  // The status panel and the password panel cover the area of the remote
  // desktop (the password panel on top).
  if (m_statusPanel.getHWnd() != 0) {
    int h = rc.bottom - rc.top;
    int w = rc.right - rc.left;
    SetWindowPos(m_statusPanel.getHWnd(), HWND_TOP, x, y, w > 0 ? w : 0, h > 0 ? h : 0,
                 SWP_NOACTIVATE);
  }
  if (m_passwordPanel.getHWnd() != 0) {
    int h = rc.bottom - rc.top;
    int w = rc.right - rc.left;
    SetWindowPos(m_passwordPanel.getHWnd(), HWND_TOP, x, y, w > 0 ? w : 0, h > 0 ? h : 0,
                 SWP_NOACTIVATE);
  }
  // The options drawer at the right of that area, the session at its left.
  if (m_optionsDrawer.getHWnd() != 0 && m_optionsDrawer.isShown()) {
    int h = rc.bottom - rc.top;
    int w = m_optionsDrawer.preferredWidth(rc.right - rc.left);
    // Under the panels that cover the area when they are up.
    HWND after = HWND_TOP;
    if (m_passwordPanel.isShown()) {
      after = m_passwordPanel.getHWnd();
    } else if (m_statusPanel.isShown()) {
      after = m_statusPanel.getHWnd();
    }
    SetWindowPos(m_optionsDrawer.getHWnd(), after, rc.right - w, y, w, h > 0 ? h : 0,
                 SWP_NOACTIVATE);
  }
  // The chat drawer takes the same place.
  if (m_chatDrawer.getHWnd() != 0 && m_chatDrawer.isShown()) {
    int h = rc.bottom - rc.top;
    int w = m_chatDrawer.preferredWidth(rc.right - rc.left);
    HWND after = HWND_TOP;
    if (m_passwordPanel.isShown()) {
      after = m_passwordPanel.getHWnd();
    } else if (m_statusPanel.isShown()) {
      after = m_statusPanel.getHWnd();
    }
    RECT bounds = { rc.right - w, y, rc.right, y + (std::max)(0, h) };
    m_chatDrawer.place(after, bounds);
  }
  return true;
}

void ViewerWindow::showWindow()
{
  m_host->showFrame();

  StringStorage windowName = formatWindowTitle();
  StringStorage sessionName = formatSessionName();
  m_host->setTitle(&windowName, &sessionName);
  m_dsktWnd.setWindowText(&windowName);

}

void ViewerWindow::showConnecting()
{
  m_connectionState = STATE_CONNECTING;
  showWindow();
  // The session area has no picture yet: the panel covers it (nothing of
  // another tab shows through) and Cancel ends the attempt.
  showConnectingPanel();
}

void ViewerWindow::showStatusPanel(const SessionStatusPanel::Content &content, StatusMode mode,
                                   bool bringForward)
{
  m_statusMode = mode;
  // The drawer of a session that is gone or not there yet has nothing to
  // apply to.
  if (m_optionsDrawer.isShown()) {
    m_optionsDrawer.hide();
  }
  if (m_chatDrawer.isShown()) {
    m_chatDrawer.hide();
  }
  m_statusPanel.show(content);
  onSize(0, 0);
  // The remote desktop has nothing to show; hidden, it can't take the
  // keyboard either.
  if (m_dsktWnd.getHWnd() != 0) {
    ShowWindow(m_dsktWnd.getHWnd(), SW_HIDE);
  }
  // Only the tab shown (not an inactive tab, not under the Settings page)
  // takes the focus.
  if (IsWindowVisible(m_hWnd) && !m_covered && !m_passwordPanel.isShown()) {
    HWND root = m_host->rootHwnd();
    if (bringForward && GetForegroundWindow() != root) {
      SetForegroundWindow(root);
    }
    if (GetActiveWindow() == root) {
      SetFocus(m_statusPanel.focusHwnd());
    }
  }
}

void ViewerWindow::hideStatusPanel()
{
  HWND panel = m_statusPanel.getHWnd();
  HWND focus = GetFocus();
  bool hadFocus = panel != 0 && focus != 0 && (focus == panel || IsChild(panel, focus));
  m_statusPanel.hide();
  m_statusMode = STATUS_NONE;
  HWND desktop = m_dsktWnd.getHWnd();
  if (desktop != 0 && IsWindow(desktop) && !m_passwordPanel.isShown()) {
    ShowWindow(desktop, SW_SHOW);
    if (hadFocus) {
      SetFocus(desktop);
    }
  }
}

void ViewerWindow::showConnectingPanel()
{
  if (!m_statusPanelReady || m_isConnected || m_stopped || m_passwordPanel.isShown()) {
    return;
  }
  unsigned int attempt = m_conData->getReconnectAttempt();
  SessionStatusPanel::Content content;
  content.icon = attempt > 0 ? IDR_LUCIDE_REFRESH_CW : IDR_LUCIDE_MONITOR;
  content.glyph = attempt > 0 ? kGlyphRefresh : kGlyphMonitor;
  content.danger = false;
  content.title = attempt > 0 ? tr(T::SesReconnecting) : tr(T::SesConnecting);
  StringStorage host = panelAddress();
  content.host = host.getString();
  if (attempt > 0) {
    ReconnectPolicy policy;
    wchar_t line[96];
    if (attempt <= policy.getMaxAttempts()) {
      swprintf_s(line, tr(T::SesAttemptOf), attempt, policy.getMaxAttempts());
    } else {
      swprintf_s(line, tr(T::SesAttempt), attempt);
    }
    content.detail = line;
  }
  SessionStatusPanel::Button cancel = { STATUS_BUTTON_CANCEL, tr(T::SesCancel), false };
  content.buttons.push_back(cancel);
  content.focusId = STATUS_BUTTON_CANCEL;
  content.escapeId = STATUS_BUTTON_CANCEL;
  showStatusPanel(content, STATUS_CONNECTING, false);
}

std::wstring ViewerWindow::reconnectNote(unsigned int secondsLeft) const
{
  if (!m_reconnectAutoRetry) {
    return tr(T::SesNoAttemptsLeft);
  }
  if (m_reconnectPrompt && m_reconnectPrompt->isCounting()) {
    wchar_t line[160];
    swprintf_s(line, tr(T::SesReconnectIn),
               secondsLeft, m_reconnectAttemptsMade + 1, m_reconnectMaxAttempts);
    return line;
  }
  return tr(T::SesReconnectStopped);
}

std::vector<SessionStatusPanel::Button> ViewerWindow::reconnectButtons() const
{
  // As the dialog: Reconnect (focused first), Stop retrying while the
  // countdown runs, Close.
  std::vector<SessionStatusPanel::Button> buttons;
  SessionStatusPanel::Button reconnect = { STATUS_BUTTON_RECONNECT_NOW, tr(T::SesReconnectNow), true };
  buttons.push_back(reconnect);
  if (m_reconnectPrompt && m_reconnectPrompt->isCounting()) {
    SessionStatusPanel::Button stop = { STATUS_BUTTON_STOP_RETRYING, tr(T::SesStopRetrying), false };
    buttons.push_back(stop);
  }
  SessionStatusPanel::Button close = { STATUS_BUTTON_CLOSE, tr(T::SesClose), false };
  buttons.push_back(close);
  return buttons;
}

void ViewerWindow::postStatusAction(StatusAction action)
{
  PostMessage(m_hWnd, WM_USER_STATUS_ACTION, action, 0);
}

bool ViewerWindow::onStatusAction(WPARAM action)
{
  if (m_stopped) {
    return true;
  }
  switch (action) {
  case ACTION_RECONNECT:
  {
    // Same host, options and in-memory password, as the dialog did.
    ConnectionData connectionData(*m_conData);
    connectionData.setReconnectAttempt(m_reconnectAttemptsMade + 1);
    postReconnect(connectionData);
    endSession();
    break;
  }
  case ACTION_END:
    endSession();
    break;
  case ACTION_RETRY_PASSWORD:
  {
    StringStorage text(m_retryPassword.c_str());
    fsv::wipeText(&m_retryPassword);
    ConnectionData connectionData(*m_conData);
    connectionData.resetPassword();
    connectionData.setPlainPassword(&text);
    connectionData.setReconnectAttempt(0);
    text.setString(_T(""));
    postReconnect(connectionData);
    endSession();
    break;
  }
  case ACTION_RETRY_AUTH:
    // What Retry of the error message did: a new connection that asks the
    // password again (an incoming connection only ends).
    if (!m_conData->isIncoming()) {
      ConnectionData connectionData(*m_conData);
      connectionData.resetPassword();
      connectionData.setReconnectAttempt(0);
      postReconnect(connectionData);
    }
    endSession();
    break;
  }
  return true;
}

void ViewerWindow::onStatusPanelButton(int id)
{
  switch (m_statusMode) {
  case STATUS_CONNECTING:
    // Cancel: like closing the attempt; the tab becomes Home.
    if (id == STATUS_BUTTON_CANCEL) {
      m_statusPanel.update(std::wstring(), std::vector<SessionStatusPanel::Button>(), -1);
      postStatusAction(ACTION_END);
    }
    break;
  case STATUS_RECONNECT:
    if (!m_reconnectPrompt) {
      break;
    }
    switch (id) {
    case STATUS_BUTTON_RECONNECT_NOW:
      if (m_reconnectPrompt->reconnectNow() == ReconnectPromptState::DECISION_RECONNECT) {
        m_statusPanel.setTicking(false);
        postStatusAction(ACTION_RECONNECT);
      }
      break;
    case STATUS_BUTTON_CLOSE:
      if (m_reconnectPrompt->close() == ReconnectPromptState::DECISION_CLOSE) {
        m_statusPanel.setTicking(false);
        postStatusAction(ACTION_END);
      }
      break;
    case STATUS_BUTTON_STOP_RETRYING:
      // The countdown stops; the prompt stays.
      m_reconnectPrompt->stop();
      m_statusPanel.setTicking(false);
      m_statusPanel.update(reconnectNote(0), reconnectButtons(), STATUS_BUTTON_CLOSE);
      break;
    }
    break;
  case STATUS_MESSAGE:
    if (id == STATUS_BUTTON_CLOSE) {
      m_statusPanel.update(std::wstring(), std::vector<SessionStatusPanel::Button>(), -1);
      postStatusAction(ACTION_END);
    }
    break;
  case STATUS_AUTH_ERROR:
    if (id == STATUS_BUTTON_RETRY) {
      m_statusPanel.update(std::wstring(), std::vector<SessionStatusPanel::Button>(), -1);
      postStatusAction(ACTION_RETRY_AUTH);
    } else if (id == STATUS_BUTTON_CANCEL || id == STATUS_BUTTON_CLOSE) {
      m_statusPanel.update(std::wstring(), std::vector<SessionStatusPanel::Button>(), -1);
      postStatusAction(ACTION_END);
    }
    break;
  default:
    break;
  }
}

void ViewerWindow::showPasswordRetry()
{
  m_passwordRetry = true;
  if (!isFrameShown()) {
    // A password of the command line, wrong, before the frame was shown.
    showWindow();
  }
  if (m_statusPanel.isShown()) {
    m_statusPanel.hide();
  }
  m_statusMode = STATUS_NONE;
  StringStorage host = panelAddress();
  m_passwordPanel.show(host.getString());
  m_passwordPanel.setError(tr(T::SesWrongPassword));
  onSize(0, 0);
  if (m_dsktWnd.getHWnd() != 0) {
    ShowWindow(m_dsktWnd.getHWnd(), SW_HIDE);
  }
  // Like the password prompt: only the tab shown comes forward.
  if (IsWindowVisible(m_hWnd) && !m_covered) {
    HWND root = m_host->rootHwnd();
    if (GetForegroundWindow() != root) {
      SetForegroundWindow(root);
    }
    if (GetActiveWindow() == root) {
      SetFocus(m_passwordPanel.focusHwnd());
    }
  }
}

bool ViewerWindow::showEndMessage(int icon, wchar_t glyph, bool danger, const wchar_t *title,
                                  const TCHAR *text)
{
  if (!m_statusPanelReady || m_statusPanel.getHWnd() == 0 || m_stopped) {
    return false;
  }
  if (!isFrameShown()) {
    // A connection of the command line that failed before it was shown.
    showWindow();
  }
  if (m_passwordPanel.isShown()) {
    m_passwordPanel.hide();
  }
  SessionStatusPanel::Content content;
  content.icon = icon;
  content.glyph = glyph;
  content.danger = danger;
  content.title = title;
  StringStorage host = panelAddress();
  content.host = host.getString();
  content.detail = text != 0 ? text : _T("");
  SessionStatusPanel::Button close = { STATUS_BUTTON_CLOSE, tr(T::SesClose), true };
  content.buttons.push_back(close);
  content.focusId = STATUS_BUTTON_CLOSE;
  content.escapeId = STATUS_BUTTON_CLOSE;
  showStatusPanel(content, STATUS_MESSAGE, true);
  return true;
}

void ViewerWindow::showAuthErrorPanel()
{
  if (!isFrameShown()) {
    showWindow();
  }
  SessionStatusPanel::Content content;
  content.icon = IDR_LUCIDE_CIRCLE_ALERT;
  content.glyph = kGlyphError;
  content.danger = true;
  content.title = tr(T::SesAuthFailed);
  StringStorage host = panelAddress();
  content.host = host.getString();
  content.detail = m_error.getMessage();
  if (m_conData->isIncoming()) {
    // Nothing to retry: the remote computer connected to this one.
    SessionStatusPanel::Button close = { STATUS_BUTTON_CLOSE, tr(T::SesClose), true };
    content.buttons.push_back(close);
    content.focusId = STATUS_BUTTON_CLOSE;
    content.escapeId = STATUS_BUTTON_CLOSE;
  } else {
    // Retry and Cancel, as the message box.
    SessionStatusPanel::Button retry = { STATUS_BUTTON_RETRY, tr(T::SesRetry), true };
    SessionStatusPanel::Button cancel = { STATUS_BUTTON_CANCEL, tr(T::SesCancel), false };
    content.buttons.push_back(retry);
    content.buttons.push_back(cancel);
    content.focusId = STATUS_BUTTON_RETRY;
    content.escapeId = STATUS_BUTTON_CANCEL;
  }
  showStatusPanel(content, STATUS_AUTH_ERROR, true);
}

void ViewerWindow::onStatusPanelTick()
{
  if (m_statusMode != STATUS_RECONNECT || !m_reconnectPrompt) {
    return;
  }
  DWORD now = GetTickCount();
  if (m_reconnectPrompt->tick(now) == ReconnectPromptState::DECISION_RECONNECT) {
    m_statusPanel.setTicking(false);
    postStatusAction(ACTION_RECONNECT);
    return;
  }
  unsigned int left = m_reconnectPrompt->secondsLeft(now);
  if (left != m_reconnectShownSeconds) {
    m_reconnectShownSeconds = left;
    m_statusPanel.update(reconnectNote(left), reconnectButtons(), STATUS_BUTTON_CLOSE);
  }
}

void ViewerWindow::setConnectionState(ConnectionState state)
{
  m_connectionState = state;
  StringStorage windowName = formatWindowTitle();
  StringStorage sessionName = formatSessionName();
  m_host->setTitle(&windowName, &sessionName);
  m_fsToolbar.setLabel(fullScreenToolbarLabel().getString());
}

const TCHAR *ViewerWindow::connectionStateLabel() const
{
  switch (m_connectionState) {
  case STATE_CONNECTING: return tr(T::SesStateConnecting);
  case STATE_CONNECTED: return tr(T::SesStateConnected);
  default: return tr(T::SesStateDisconnected);
  }
}

StringStorage ViewerWindow::fullScreenToolbarLabel() const
{
  // The session name, and the connection state while it is not connected.
  StringStorage label = formatSessionName();
  if (m_connectionState != STATE_CONNECTED) {
    if (label.isEmpty()) {
      label.setString(connectionStateLabel());
    } else {
      label.appendString(_T(" \x00B7 "));
      label.appendString(connectionStateLabel());
    }
  }
  return label;
}

bool ViewerWindow::offerReconnect(bool sessionWasEstablished, const StringStorage *reason)
{
  ReconnectPolicy policy;
  ReconnectPolicy::Cause cause = sessionWasEstablished
                                 ? ReconnectPolicy::CAUSE_CONNECTION_LOST
                                 : ReconnectPolicy::CAUSE_CONNECT_FAILED;
  // A drop of an established session starts a new series of attempts.
  unsigned int attemptsMade = sessionWasEstablished ? 0 : m_conData->getReconnectAttempt();
  if (!policy.shouldOffer(cause, m_conData->isIncoming(), attemptsMade)) {
    return false;
  }
  m_logWriter.info(_T("Offering to reconnect (%u attempts made): %s"),
                   attemptsMade, reason->getString());

  setConnectionState(STATE_DISCONNECTED);
  if (m_isFullScr && m_fsToolbar.isCreated()) {
    m_fsToolbar.showOn(fullScreenToolbarMonitor());
  }

  bool autoRetry = policy.canRetryAutomatically(attemptsMade);
  StringStorage instruction;
  if (sessionWasEstablished) {
    instruction.setString(tr(T::SesLostInstruction));
  } else {
    instruction.format(tr(T::SesAttemptFailedInstruction), attemptsMade);
  }
  if (m_statusPanelReady && m_statusPanel.getHWnd() != 0) {
    // The prompt inside the tab: the decision comes later from the panel
    // (onStatusPanelButton(), onStatusPanelTick()), the session view stays
    // until then.
    unsigned int delayMs = autoRetry ? policy.delayBeforeAttemptMs(attemptsMade) : 0;
    m_reconnectPrompt.reset(new ReconnectPromptState(delayMs, GetTickCount()));
    m_reconnectAttemptsMade = attemptsMade;
    m_reconnectMaxAttempts = policy.getMaxAttempts();
    m_reconnectAutoRetry = autoRetry;
    m_reconnectShownSeconds = m_reconnectPrompt->secondsLeft(GetTickCount());

    SessionStatusPanel::Content content;
    content.icon = sessionWasEstablished ? IDR_LUCIDE_WIFI_OFF : IDR_LUCIDE_REFRESH_CW;
    content.glyph = sessionWasEstablished ? kGlyphNoWifi : kGlyphRefresh;
    content.danger = false;
    if (sessionWasEstablished) {
      content.title = tr(T::SesConnectionLost);
    } else {
      wchar_t title[96];
      swprintf_s(title, tr(T::SesAttemptFailed), attemptsMade);
      content.title = title;
    }
    StringStorage host = panelAddress();
    content.host = host.getString();
    content.detail = reason->getString();
    content.note = reconnectNote(m_reconnectShownSeconds);
    content.buttons = reconnectButtons();
    content.focusId = STATUS_BUTTON_RECONNECT_NOW;
    content.escapeId = STATUS_BUTTON_CLOSE;
    showStatusPanel(content, STATUS_RECONNECT, true);
    m_statusPanel.setTicking(m_reconnectPrompt->isCounting());
    return true;
  }

  StringStorage details = *reason;
  if (!autoRetry) {
    details.appendString(tr(T::SesNoAttemptsLeftDetail));
  }
  HWND owner = IsWindowVisible(m_host->rootHwnd()) ? m_host->rootHwnd() : 0;
  bool reconnect = ReconnectDialog::show(owner,
                                         formatWindowName().getString(),
                                         instruction.getString(),
                                         details.getString(),
                                         autoRetry ? policy.delayBeforeAttemptMs(attemptsMade) : 0,
                                         attemptsMade + 1,
                                         policy.getMaxAttempts());
  if (reconnect) {
    // Same host, options and in-memory password.
    ConnectionData connectionData(*m_conData);
    connectionData.setReconnectAttempt(attemptsMade + 1);
    postReconnect(connectionData);
  }
  endSession();
  return true;
}

bool ViewerWindow::onDisconnect()
{
  // The notice and the lock of the server go with the connection (the server
  // releases the lock of a session that ends).
  m_localUserActive = false;
  clearInputLock();
  // The server ends privacy mode of a session that ends.
  m_privacyAsked = false;
  clearPrivacy();
  // The chat lives as long as the connection.
  resetChat();
  stopLatency();
  updateToolbar();
  if (offerReconnect(m_isConnected, &m_disconnectMessage)) {
    return true;
  }
  // In the tab; the session ends from its Close button.
  if (showEndMessage(IDR_LUCIDE_WIFI_OFF, kGlyphNoWifi, false, tr(T::SesDisconnected),
                     m_disconnectMessage.getString())) {
    return true;
  }
  MessageBox(m_host->rootHwnd(),
             m_disconnectMessage.getString(),
             formatWindowName().getString(),
             MB_OK);

  endSession();
  return true;
}

bool ViewerWindow::onAuthError(WPARAM wParam)
{
  // If authentication is canceled, then do quiet exit, else show error-message.
  if (wParam != AuthException::AUTH_CANCELED && !m_stopped) {
    // Inside the tab: a rejected password (one was given, the server said
    // no) in the password panel, any other error in the status panel. The
    // session ends later, from the panel.
    if (wParam == AuthException::AUTH_ERROR && m_conData->isSetPassword() &&
        !m_conData->isIncoming() && m_passwordPanelReady && m_passwordPanel.getHWnd() != 0) {
      showPasswordRetry();
      return true;
    }
    if (m_statusPanelReady && m_statusPanel.getHWnd() != 0) {
      showAuthErrorPanel();
      return true;
    }
  }
  if (wParam != AuthException::AUTH_CANCELED) {
    StringStorage error = m_error.getMessage();
    int result = MessageBox(0,
                            error.getString(),
                            formatWindowName().getString(),
                            MB_RETRYCANCEL | MB_ICONERROR);
    if (result == IDRETRY) {
      if (!m_conData->isIncoming()) {
        // Retry connect to remote host.
        ConnectionData connectionData(*m_conData);
        connectionData.resetPassword();
        connectionData.setReconnectAttempt(0);
        postReconnect(connectionData);
      }
    }
  }
  endSession();
  return true;
}

bool ViewerWindow::onError()
{
  resetChat();
  m_privacyAsked = false;
  clearPrivacy();
  stopLatency();
  updateToolbar();
  // Errors of an established session are not connection drops.
  if (!m_isConnected) {
    StringStorage reason(m_error.getMessage());
    if (offerReconnect(false, &reason)) {
      return true;
    }
  }
  // In the tab; the session ends from its Close button.
  if (showEndMessage(IDR_LUCIDE_CIRCLE_ALERT, kGlyphError, true,
                     m_isConnected ? tr(T::SesConnectionError) : tr(T::SesCouldNotConnect),
                     m_error.getMessage())) {
    return true;
  }
  StringStorage error;
  error.format(_T("Error in %s: %s"), ProductNames::VIEWER_PRODUCT_NAME, m_error.getMessage());
  MessageBox(m_host->rootHwnd(),
             error.getString(),
             formatWindowName().getString(),
             MB_OK | MB_ICONERROR);

  endSession();
  return true;
}

bool ViewerWindow::onFocus(WPARAM wParam)
{
  if (!m_covered) {
    SetFocus(getFocusHwnd());
  }
  return true;
}

PasswordPrompter::Answer ViewerWindow::promptPassword(StringStorage *password)
{
  // Connection thread. m_passwordPanelReady and m_hWnd were set by the
  // window thread before the core started.
  if (!m_passwordPanelReady) {
    return PROMPT_UNAVAILABLE;
  }
  HWND window = m_hWnd;
  std::wstring text;
  fsv::PasswordPromptBroker::Result result = m_passwordPrompt.request(
    [window](unsigned serial) {
      return PostMessage(window, WM_USER_PASSWORD_PROMPT, serial, 0) != FALSE;
    }, &text);
  if (result != fsv::PasswordPromptBroker::ACCEPTED) {
    return PROMPT_CANCELED;
  }
  password->setString(text.c_str());
  fsv::wipeText(&text);
  return PROMPT_ACCEPTED;
}

void ViewerWindow::cancelPasswordPrompt()
{
  m_passwordPrompt.close();
}

bool ViewerWindow::isPromptingPassword() const
{
  return m_passwordPanel.isShown();
}

bool ViewerWindow::panelHasKeyboard() const
{
  return m_passwordPanel.isShown() || m_statusPanel.isShown() || m_optionsDrawer.hasFocus() ||
         m_chatDrawer.hasFocus();
}

bool ViewerWindow::onPasswordPrompt(WPARAM serial)
{
  // A request canceled meanwhile (the session stopped) is not shown.
  if (m_stopped || !m_passwordPrompt.isPending(static_cast<unsigned>(serial)) ||
      m_dsktWnd.getHWnd() == 0) {
    return true;
  }
  // The first connection of a new window keeps its frame hidden until the
  // session is established: the panel needs it now.
  bool frameWasHidden = !isFrameShown();
  if (frameWasHidden) {
    showConnecting();
  }
  StringStorage host = panelAddress();
  // The password panel takes the place of the connecting panel for a
  // while (hidePasswordPanel() shows it again).
  if (m_statusPanel.isShown()) {
    m_statusPanel.hide();
  }
  m_passwordPanel.show(host.getString());
  onSize(0, 0);
  // The remote desktop has nothing to show yet; hidden, it can't take the
  // keyboard either.
  ShowWindow(m_dsktWnd.getHWnd(), SW_HIDE);
  // Only the tab shown (not an inactive tab, not under the Settings page)
  // comes forward and takes the focus, like the classic dialog did.
  if (IsWindowVisible(m_hWnd) && !m_covered) {
    HWND root = m_host->rootHwnd();
    if (GetForegroundWindow() != root) {
      SetForegroundWindow(root);
    }
    if (GetActiveWindow() == root) {
      SetFocus(m_passwordPanel.focusHwnd());
    }
  }
  return true;
}

void ViewerWindow::hidePasswordPanel()
{
  HWND panel = m_passwordPanel.getHWnd();
  HWND focus = GetFocus();
  bool hadFocus = panel != 0 && focus != 0 && (focus == panel || IsChild(panel, focus));
  m_passwordPanel.hide();
  // Still connecting (the password is being checked): the connecting panel
  // covers the area again.
  if (m_statusMode == STATUS_CONNECTING && !m_isConnected && !m_stopped) {
    showConnectingPanel();
    return;
  }
  HWND desktop = m_dsktWnd.getHWnd();
  if (desktop != 0 && IsWindow(desktop)) {
    ShowWindow(desktop, SW_SHOW);
    if (hadFocus) {
      SetFocus(desktop);
    }
  }
}

void ViewerWindow::onPasswordPanelSubmit()
{
  if (m_passwordRetry) {
    // After a wrong password: a new connection with the new one (Retry of
    // the former message box, which asked the password again), and this
    // session ends.
    // Carried out from a posted message, like the other decisions: the new
    // connection is asked for in the same message that ends this session.
    m_passwordRetry = false;
    fsv::wipeText(&m_retryPassword);
    m_passwordPanel.takePassword(&m_retryPassword);
    postStatusAction(ACTION_RETRY_PASSWORD);
    return;
  }
  std::wstring password;
  m_passwordPanel.takePassword(&password);
  m_passwordPrompt.answer(password);
  fsv::wipeText(&password);
  hidePasswordPanel();
}

void ViewerWindow::onPasswordPanelCancel()
{
  if (m_passwordRetry) {
    // Cancel of the former message box: the session ends.
    m_passwordRetry = false;
    postStatusAction(ACTION_END);
    return;
  }
  m_passwordPrompt.cancel();
  hidePasswordPanel();
}

void ViewerWindow::onBell()
{
  if (m_conConf->isDeiconifyOnRemoteBellEnabled()) {
    ShowWindow(m_host->rootHwnd(), SW_RESTORE);
    SetForegroundWindow(m_host->rootHwnd());
  }
  MessageBeep(MB_ICONASTERISK);
}

void ViewerWindow::onConnected(RfbOutputGate *output)
{
  // Set flags.
  m_isConnected = true;
  m_connectionState = STATE_CONNECTED;
  m_conData->setReconnectAttempt(0);
  m_sizeIsChanged = false;
  m_dsktWnd.setConnected();

  // The "last connected" time of the Home cards (FarSightVNC's own key; an
  // incoming connection has no address of the user's).
  if (!m_conData->isIncoming()) {
    StringStorage host;
    m_conData->getReducedHost(&host);
    StringStorage address = HostMetadata::canonicalAddress(host.getString(), m_conData->getPort());
    if (!address.isEmpty()) {
      HostMetadata metadata;
      metadata.setLastConnected(address.getString(), static_cast<unsigned long long>(_time64(0)));
      // The desktop name of the server (TightVNC: the computer name) names the
      // computer on the Home cards, also when it is reached by its IP address.
      StringStorage desktopName = m_viewerCore->getRemoteDesktopName();
      metadata.setMachineName(address.getString(), desktopName.getString());
    }
  }

  // Set output for client-to-server messages in file transfer.
  m_fileTransfer->setOutput(output);
  if (m_clipboardFiles != 0) {
    m_clipboardFiles->setOutput(output);
  }

  // Update list of supported operation for file transfer.
  vector<UINT32> clientMsgCodes;
  m_viewerCore->getEnabledClientMsgCapabilities(&clientMsgCodes);

  vector<UINT32> serverMsgCodes;
  m_viewerCore->getEnabledServerMsgCapabilities(&serverMsgCodes);

  m_fileTransfer->getCore()->updateSupportedOperations(&clientMsgCodes, &serverMsgCodes);

  // The clipboard file paste is only offered when the server advertised it.
  if (m_clipboardFiles != 0) {
    m_clipboardFiles->updateSupport(&clientMsgCodes, &serverMsgCodes);
  }

  // The input control of a FarSight server; a TightVNC server announces
  // none of it and gets nothing.
  if (m_inputControl != 0) {
    m_inputControl->setListener(this);
    m_inputControl->setOutput(output);
    m_inputControl->updateSupport(&clientMsgCodes, &serverMsgCodes);
  }
  // The chat of a FarSight server: enabled at once (nothing shows on the
  // remote computer until the technician opens the chat).
  if (m_chat != 0) {
    m_chat->setListener(this);
    m_chat->setOutput(output);
    m_chat->updateSupport(&clientMsgCodes, &serverMsgCodes);
  }
  // Privacy mode of a FarSight server (only on request).
  if (m_privacy != 0) {
    m_privacy->setListener(this);
    m_privacy->setOutput(output);
    m_privacy->updateSupport(&clientMsgCodes, &serverMsgCodes);
  }

  // This runs in the thread of the viewer core, which pumps no messages.
  // Full screen created the floating toolbar and the low level keyboard hook
  // in it, so the window thread blocked on the toolbar and the keyboard
  // stalled: the session opened in full screen froze. Windows are touched
  // in the window thread only.
  postMessage(WM_USER_CONNECTED);
}

bool ViewerWindow::onSessionShown()
{
  if (m_stopped || !m_isConnected) {
    return true;
  }
  // The picture comes: the connecting panel goes.
  if (m_statusMode == STATUS_CONNECTING) {
    hideStatusPanel();
  }
  // Start viewer window and applying settings.
  showWindow();
  // Like AnyDesk and RustDesk, a session opens maximized (the remote
  // desktop is scaled to the window by default, see ConnectionConfig); a
  // reconnected session keeps the frame of the previous one.
  if (m_isFirstConnection) {
    m_isFirstConnection = false;
    if (!m_conConf->isFullscreenEnabled()) {
      // The user's size from now on: adjustWindowSize() must not shrink it.
      m_sizeIsChanged = true;
      m_host->openMaximized();
    }
  }
  SetForegroundWindow(m_host->rootHwnd());
  applySettings();
  startLatency();
  return true;
}

void ViewerWindow::startLatency()
{
  updateLatency();
  SetTimer(m_hWnd, TIMER_LATENCY, TIMER_LATENCY_DELAY, (TIMERPROC)NULL);
}

void ViewerWindow::updateLatency()
{
  // WSAIoctl(SIO_TCP_INFO) only copies a counter of the TCP stack: it does
  // not wait for the network, sends nothing and does not touch the socket
  // that the viewer core reads in its own thread.
  unsigned long rttUs = 0;
  bool known = m_isConnected && m_viewerCore != 0 && m_viewerCore->getRoundTripTime(&rttUs);
  if (!known) {
    rttUs = 0;
  }
  if (known != m_latencyKnown || rttUs != m_latencyUs) {
    m_latencyKnown = known;
    m_latencyUs = rttUs;
    updateToolbar();
  }
}

void ViewerWindow::stopLatency()
{
  KillTimer(m_hWnd, TIMER_LATENCY);
  m_latencyKnown = false;
  m_latencyUs = 0;
}

void ViewerWindow::onDisconnect(const StringStorage *message)
{
  m_logWriter.info(_T("onDisconnect: %s"), message->getString());
  m_disconnectMessage = *message;
  if (!m_stopped) {
    postMessage(WM_USER_DISCONNECT);
  }
}

void ViewerWindow::onAuthError(const AuthException *exception)
{
  m_logWriter.info(_T("onAuthError (%d): %s"),
                   exception->getAuthCode(), exception->getMessage());
  int authCode = exception->getAuthCode();
  m_error = *exception;
  postMessage(WM_USER_AUTH_ERROR, authCode);
}

void ViewerWindow::onError(const Exception *exception)
{
  m_error = *exception;
  postMessage(WM_USER_ERROR);
}

void ViewerWindow::onFrameBufferUpdate(const FrameBuffer *fb, const Rect *rect)
{
  m_dsktWnd.updateFramebuffer(fb, rect);
}

void ViewerWindow::onFrameBufferPropChange(const FrameBuffer *fb)
{
  m_dsktWnd.setNewFramebuffer(fb);
}

void ViewerWindow::onCutText(const StringStorage *cutText)
{
  m_dsktWnd.setClipboardData(cutText);
}

void ViewerWindow::doCommand(int iCommand)
{
  postMessage(WM_COMMAND, iCommand);
}

bool ViewerWindow::requiresReconnect() const
{
  return m_requiresReconnect;
}

bool ViewerWindow::isStopped() const
{
  return m_stopped;
}

void ViewerWindow::adjustWindowSize()
{
  // If size isn't changed by user, then adjust size. Before the first
  // framebuffer (a reconnection attempt shows the window early) there is
  // nothing to fit.
  if (!m_sizeIsChanged && m_dsktWnd.getViewerGeometry().area() != 0) {
    // The windowed frame fits the remote screen and the toolbar (the frame
    // keeps that size until the remote screen size changes).
    if (!m_isFullScr) {
      Rect viewerRect = m_dsktWnd.getViewerGeometry();
      int clientHeight = viewerRect.getHeight() + 1;
      if (m_toolbar.isVisible()) {
        clientHeight += m_toolbar.getHeight();
      }
      m_host->requestClientSize(viewerRect.getWidth(), clientHeight);
    }

    // This is done for keyboard hooks to work.
    // If m_conConf->isFullscreenEnabled() is true,
    // hooks don't work at the first start of the viewer.
    if (m_hooksEnabledFirstTime && !m_covered && GetForegroundWindow() == m_host->rootHwnd()) {
      try {
        // Registration of keyboard hook.
        m_winHooks.registerKeyboardHook(this);
        // Switching off ignoring win key.
        m_dsktWnd.setWinKeyIgnore(false);
        m_hooksEnabledFirstTime = false;
      } catch (Exception &e) {
        m_logWriter.error(_T("%s"), e.getMessage());
      }
    }
  }
}

void ViewerWindow::updateKeyState()
{
  // The Ctrl and Alt toggles follow the keys held on the remote desktop.
  updateToolbar();
}

SessionToolbarState ViewerWindow::toolbarState() const
{
  SessionToolbarState state;
  bool canType = m_isConnected && !m_conConf->isViewOnly();
  bool canUseKeys = canType && !m_keyboardReleased;

  state.enabled.set();
  state.checked[SESSION_ACTION_FULL_SCREEN] = m_isFullScr;

  state.enabled[SESSION_ACTION_CTRL_ALT_DEL] = canUseKeys;
  state.enabled[SESSION_ACTION_WIN_KEY] = canUseKeys;
  state.enabled[SESSION_ACTION_CTRL_LATCH] = canUseKeys;
  state.enabled[SESSION_ACTION_ALT_LATCH] = canUseKeys;
  state.enabled[SESSION_ACTION_SPECIAL_KEYS] = canType;
  state.checked[SESSION_ACTION_CTRL_LATCH] = canType && m_dsktWnd.getCtrlState();
  state.checked[SESSION_ACTION_ALT_LATCH] = canType && m_dsktWnd.getAltState();
  // The keyboard can be released whenever the session hook may own it, so a
  // view-only session can hand the keyboard back as well.
  state.checked[SESSION_ACTION_KEYBOARD] = m_keyboardReleased;
  state.keyboardReleased = m_keyboardReleased;

  state.enabled[SESSION_ACTION_FILE_TRANSFER] = canType && m_fileTransfer != 0 &&
                                                m_fileTransfer->isAvailable();
  state.enabled[SESSION_ACTION_PAUSE] = m_isConnected;
  state.enabled[SESSION_ACTION_REFRESH] = m_isConnected;
  state.checked[SESSION_ACTION_PAUSE] = m_isPaused;
  state.hidden[SESSION_ACTION_FAVORITE] = !canBeFavorite();
  state.localUserActive = m_isConnected && m_localUserActive;
  // "Block user input" only exists with a FarSight server that offers it;
  // with a TightVNC server there is no button at all.
  state.hidden[SESSION_ACTION_INPUT_LOCK] =
    m_inputControl == 0 || !m_inputControl->isInputLockSupported();
  state.enabled[SESSION_ACTION_INPUT_LOCK] = canType;
  state.checked[SESSION_ACTION_INPUT_LOCK] = m_isConnected && m_inputLocked;
  // The chat only exists with a FarSight server that offers it. View-only
  // sessions may chat too (talking is not controlling).
  // Privacy mode, the same: a FarSight server only, not in a view-only
  // session.
  state.hidden[SESSION_ACTION_PRIVACY] = m_privacy == 0 || !m_privacy->isSupported();
  state.enabled[SESSION_ACTION_PRIVACY] = canType;
  state.checked[SESSION_ACTION_PRIVACY] = m_isConnected && m_privacyOn;
  state.hidden[SESSION_ACTION_CHAT] = m_chat == 0 || !m_chat->isSupported() || !m_chatDrawerReady;
  state.enabled[SESSION_ACTION_CHAT] = m_isConnected;
  state.checked[SESSION_ACTION_CHAT] = m_chatDrawer.isShown();
  state.chatUnread = m_chatUnread;
  state.checked[SESSION_ACTION_FAVORITE] = m_isFavorite;
  state.latencyKnown = m_isConnected && m_latencyKnown;
  state.latencyUs = state.latencyKnown ? m_latencyUs : 0;
  return state;
}

StringStorage ViewerWindow::getConnectionHost() const
{
  return canBeFavorite() ? m_conData->getHost() : StringStorage();
}

bool ViewerWindow::canBeFavorite() const
{
  return !m_conData->isIncoming() && !m_conData->getHost().isEmpty();
}

void ViewerWindow::refreshFavorite()
{
  bool favorite = false;
  if (canBeFavorite()) {
    ConnectionFavorites favorites;
    favorites.load();
    favorite = favorites.contains(m_conData->getHost().getString());
  }
  if (favorite != m_isFavorite) {
    m_isFavorite = favorite;
    updateToolbar();
  }
}

void ViewerWindow::commandToggleFavorite()
{
  if (!canBeFavorite()) {
    return;
  }
  // The same favorites and the same key of the computer as the Home page
  // (ConnectionFavorites, config/HostKey.h).
  ConnectionFavorites favorites;
  favorites.load();
  ConnectionFavorites::ToggleResult result = favorites.toggle(m_conData->getHost().getString());
  if (result == ConnectionFavorites::TOGGLE_FULL) {
    MessageBeep(MB_ICONWARNING);
    return;
  }
  if (result != ConnectionFavorites::TOGGLE_ADDED && result != ConnectionFavorites::TOGGLE_REMOVED) {
    return;
  }
  favorites.save();
  m_isFavorite = result == ConnectionFavorites::TOGGLE_ADDED;
  updateToolbar();
  // Every Home page and every other session of the same computer.
  FavoritesSync::notifyChanged();
}

void ViewerWindow::updateToolbar()
{
  SessionToolbarState state = toolbarState();
  m_toolbar.setState(state);
  // The full screen pill has no latency counter: a new value must not
  // redraw it every second.
  state.latencyKnown = false;
  state.latencyUs = 0;
  m_fsToolbar.setState(state);
}

namespace {

// The text of a command of the toolbar menus (Special keys, More) in the
// language of the interface; T::Count for a command that has none (its
// resource string is used). The system menu keeps the resource strings.
T commandText(UINT id)
{
  switch (id) {
  case IDS_TB_NEWCONNECTION:
    return T::MenuNewConnection;
  case IDS_TB_SAVESESSION:
    return T::MenuSaveSession;
  case IDS_TB_CONNOPTIONS:
    return T::MenuConnOptions;
  case IDS_TB_CONNINFO:
    return T::MenuConnInfo;
  case IDS_TB_CTRLESC:
    return T::MenuCtrlEsc;
  case IDS_TB_CTRLALTDEL:
    return T::MenuCtrlAltDel;
  case IDS_TB_CTRL:
    return T::MenuCtrl;
  case IDS_TB_ALT:
    return T::MenuAlt;
  case IDS_TB_RELEASE_KEYBOARD:
    return T::MenuReleaseKeyboard;
  case IDS_TB_TOOLBAR:
    return T::MenuToolbar;
  case IDS_TB_CONFIGURATION:
    return T::MenuConfiguration;
  case IDS_CHECK_FOR_UPDATES:
    return T::MenuCheckUpdates;
  case IDS_ABOUT_VIEWER:
    return T::MenuAbout;
  default:
    return T::Count;
  }
}

void appendCommand(HMENU menu, UINT id, bool enabled = true, bool checked = false)
{
  StringStorage text;
  T translated = commandText(id);
  if (translated != T::Count) {
    text.setString(tr(translated));
  } else {
    ResourceLoader::getInstance()->loadString(id, &text);
  }
  AppendMenu(menu, MF_STRING | (enabled ? 0 : MF_GRAYED) | (checked ? MF_CHECKED : 0),
             id, text.getString());
}

}

HMENU ViewerWindow::createMonitorMenu()
{
  // The monitors may have changed since the last WM_DISPLAYCHANGE.
  refreshMonitorMenu();
  HMENU menu = CreatePopupMenu();
  AppendMenu(menu, MF_STRING, 0xA810, tr(T::SesMonitorCurrent));
  AppendMenu(menu, MF_STRING | (m_isFullScr && m_spanMonitors ? MF_CHECKED : 0),
             0xA800, tr(T::SesMonitorAll));
  AppendMenu(menu, MF_SEPARATOR, 0, 0);
  for (size_t i = 0; i < m_fullscreenMonitors.size(); i++) {
    MONITORINFOEX info;
    info.cbSize = sizeof(info);
    if (!GetMonitorInfo(m_fullscreenMonitors[i], &info)) {
      continue;
    }
    StringStorage label;
    label.format(tr(T::SesMonitorItem), (unsigned)i + 1,
                 (int)(info.rcMonitor.right - info.rcMonitor.left),
                 (int)(info.rcMonitor.bottom - info.rcMonitor.top),
                 (info.dwFlags & MONITORINFOF_PRIMARY) != 0 ? tr(T::SesMonitorPrimary) : _T(""));
    bool selected = m_isFullScr && !m_spanMonitors &&
                    m_fullscreenMonitors[i] == m_fullscreenMonitor;
    AppendMenu(menu, MF_STRING | (selected ? MF_CHECKED : 0), 0xA000 + i * 16,
               label.getString());
  }
  return menu;
}

HMENU ViewerWindow::createSpecialKeysMenu()
{
  bool canType = m_isConnected && !m_keyboardReleased && !m_conConf->isViewOnly();
  HMENU menu = CreatePopupMenu();
  appendCommand(menu, IDS_TB_CTRLESC, canType);
  AppendMenu(menu, MF_STRING | (canType ? 0 : MF_GRAYED), ID_SEND_WIN_KEY, tr(T::SesSendWinKey));
  appendCommand(menu, IDS_TB_CTRLALTDEL, canType);
  AppendMenu(menu, MF_SEPARATOR, 0, 0);
  appendCommand(menu, IDS_TB_CTRL, canType, canType && m_dsktWnd.getCtrlState());
  appendCommand(menu, IDS_TB_ALT, canType, canType && m_dsktWnd.getAltState());
  AppendMenu(menu, MF_SEPARATOR, 0, 0);
  appendCommand(menu, IDS_TB_RELEASE_KEYBOARD, true, m_keyboardReleased);
  return menu;
}

HMENU ViewerWindow::createMoreMenu()
{
  // The session commands that have no button of their own (the system menu
  // has them all too).
  HMENU menu = CreatePopupMenu();
  appendCommand(menu, IDS_TB_NEWCONNECTION);
  appendCommand(menu, IDS_TB_SAVESESSION);
  AppendMenu(menu, MF_SEPARATOR, 0, 0);
  appendCommand(menu, IDS_TB_CONNOPTIONS);
  appendCommand(menu, IDS_TB_CONNINFO, m_isConnected);
  AppendMenu(menu, MF_SEPARATOR, 0, 0);
  appendCommand(menu, IDS_TB_TOOLBAR, !m_isFullScr, m_bToolBar && !m_isFullScr);
  appendCommand(menu, IDS_TB_RELEASE_KEYBOARD, true, m_keyboardReleased);
  // Modified for FarSightVNC on 2026-12-30: what a FarSight server offers
  // (nothing with a TightVNC server).
  bool chat = m_chat != 0 && m_chat->isSupported() && m_chatDrawerReady;
  bool inputLock = m_inputControl != 0 && m_inputControl->isInputLockSupported();
  bool privacy = m_privacy != 0 && m_privacy->isSupported();
  if (chat || inputLock || privacy) {
    AppendMenu(menu, MF_SEPARATOR, 0, 0);
  }
  if (inputLock) {
    bool canType = m_isConnected && !m_conConf->isViewOnly();
    AppendMenu(menu, MF_STRING | (canType ? 0 : MF_GRAYED) |
               (m_isConnected && m_inputLocked ? MF_CHECKED : 0), ID_TOGGLE_INPUT_LOCK,
               tr(T::MenuInputLock));
  }
  if (privacy) {
    bool canType = m_isConnected && !m_conConf->isViewOnly();
    AppendMenu(menu, MF_STRING | (canType ? 0 : MF_GRAYED) |
               (m_isConnected && m_privacyOn ? MF_CHECKED : 0), ID_TOGGLE_PRIVACY,
               tr(T::MenuPrivacy));
  }
  if (chat) {
    AppendMenu(menu, MF_STRING | (m_isConnected ? 0 : MF_GRAYED) |
               (m_chatDrawer.isShown() ? MF_CHECKED : 0), ID_TOGGLE_CHAT, tr(T::MenuChat));
  }
  AppendMenu(menu, MF_SEPARATOR, 0, 0);
  appendCommand(menu, IDS_TB_CONFIGURATION);
  appendCommand(menu, IDS_CHECK_FOR_UPDATES);
  appendCommand(menu, IDS_ABOUT_VIEWER);
  return menu;
}

void ViewerWindow::onToolbarMenu(SessionAction action, const RECT &anchor)
{
  HMENU menu = 0;
  switch (action) {
  case SESSION_ACTION_MONITOR:
    menu = createMonitorMenu();
    break;
  case SESSION_ACTION_SPECIAL_KEYS:
    menu = createSpecialKeysMenu();
    break;
  case SESSION_ACTION_MORE:
    menu = createMoreMenu();
    break;
  default:
    return;
  }
  if (menu == 0) {
    return;
  }
  // Modified for FarSightVNC on 2026-12-24: Lucide icons on the commands
  // (not on the check items, whose mark says their state).
  MenuIcons icons(DpiUtils::getDpiForWindow(m_hWnd));
  icons.set(menu, 0xA810, IDR_LUCIDE_MONITOR);
  icons.set(menu, IDS_TB_CTRLESC, IDR_LUCIDE_KEYBOARD);
  icons.set(menu, ID_SEND_WIN_KEY, IDR_LUCIDE_KEYBOARD);
  icons.set(menu, IDS_TB_CTRLALTDEL, IDR_LUCIDE_KEYBOARD);
  icons.set(menu, IDS_TB_NEWCONNECTION, IDR_LUCIDE_PLUS);
  icons.set(menu, IDS_TB_SAVESESSION, IDR_LUCIDE_SAVE);
  if (!m_chatDrawer.isShown()) {
    icons.set(menu, ID_TOGGLE_CHAT, IDR_LUCIDE_MESSAGE_SQUARE);
  }
  if (!m_inputLocked) {
    icons.set(menu, ID_TOGGLE_INPUT_LOCK, IDR_LUCIDE_LOCK);
  }
  if (!m_privacyOn) {
    icons.set(menu, ID_TOGGLE_PRIVACY, IDR_LUCIDE_EYE_OFF);
  }
  icons.set(menu, IDS_TB_CONNOPTIONS, IDR_LUCIDE_SLIDERS);
  icons.set(menu, IDS_TB_CONNINFO, IDR_LUCIDE_MONITOR);
  icons.set(menu, IDS_TB_CONFIGURATION, IDR_LUCIDE_SETTINGS);
  icons.set(menu, IDS_CHECK_FOR_UPDATES, IDR_LUCIDE_REFRESH_CW);
  icons.set(menu, IDS_ABOUT_VIEWER, IDR_LUCIDE_INFO);
  // The menu runs a modal loop in which this session may end: only locals
  // are used after it.
  HWND self = m_hWnd;
  HWND owner = m_host->rootHwnd();
  if (GetForegroundWindow() != owner) {
    // A popup menu needs a foreground owner to close when the user clicks
    // elsewhere.
    SetForegroundWindow(owner);
  }
  TPMPARAMS params;
  params.cbSize = sizeof(params);
  params.rcExclude = anchor;
  UINT command = TrackPopupMenuEx(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_VERTICAL |
                                  TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                  anchor.left, anchor.bottom, owner, &params);
  DestroyMenu(menu);
  if (command != 0 && IsWindow(self)) {
    PostMessage(self, WM_COMMAND, command, 0);
  }
}

StringStorage ViewerWindow::formatSessionName() const
{
  // What the session showed before the machine name: the desktop name, else
  // the host.
  StringStorage desktopName = m_viewerCore->getRemoteDesktopName();
  if (desktopName.isEmpty() && !m_conData->getHost().isEmpty()) {
    desktopName = m_conData->getDisplayHost();
  }
  if (m_conData->getHost().isEmpty()) {
    return desktopName;
  }
  StringStorage host;
  m_conData->getReducedHost(&host);
  StringStorage key = HostMetadata::canonicalAddress(host.getString(), m_conData->getPort());
  StringStorage nickname;
  if (!key.isEmpty()) {
    HostMetadata().getLabel(key.getString(), &nickname);
  }
  std::wstring title = fsv::shell::sessionTitle(nickname.getString(), machineName(), host.getString(),
                                                desktopName.getString());
  return StringStorage(title.c_str());
}

std::wstring ViewerWindow::machineName() const
{
  if (m_conData->isIncoming() || m_conData->getHost().isEmpty()) {
    return std::wstring();
  }
  StringStorage host;
  m_conData->getReducedHost(&host);
  StringStorage key = HostMetadata::canonicalAddress(host.getString(), m_conData->getPort());
  StringStorage stored;
  StringStorage dns;
  unsigned long long checked = 0;
  if (!key.isEmpty()) {
    HostMetadata metadata;
    metadata.getMachineName(key.getString(), &stored);
    metadata.getDnsName(key.getString(), &dns, &checked);
  }
  StringStorage live = m_viewerCore->getRemoteDesktopName();
  return fsv::shell::chooseMachineName(
    live.getString(), fsv::shell::chooseMachineName(stored.getString(), dns.getString()));
}

StringStorage ViewerWindow::panelAddress() const
{
  if (m_conData->isIncoming() || m_conData->getHost().isEmpty()) {
    return m_conData->getDisplayHost();
  }
  StringStorage host;
  m_conData->getReducedHost(&host);
  std::wstring text = fsv::shell::panelAddress(machineName(), host.getString(), m_conData->getPort());
  return StringStorage(text.c_str());
}

StringStorage ViewerWindow::formatWindowName() const
{
  StringStorage desktopName = formatSessionName();
  StringStorage windowName;
  if (!desktopName.isEmpty()) {
    windowName.format(_T("%s | %s"), ProductNames::VIEWER_PRODUCT_NAME, desktopName.getString());
  } else {
    windowName.format(_T("%s"), ProductNames::VIEWER_PRODUCT_NAME);
  }
  return windowName;
}

StringStorage ViewerWindow::formatWindowTitle() const
{
  StringStorage windowName = formatWindowName();
  if (m_connectionState == STATE_CONNECTING) {
    windowName.appendString(tr(T::SesTitleConnecting));
  } else if (m_connectionState == STATE_DISCONNECTED) {
    windowName.appendString(tr(T::SesTitleDisconnected));
  }
  return windowName;
}

LRESULT ViewerWindow::onHookProc(int code, WPARAM wParam, LPARAM lParam)
{
  HWND focus = GetFocus();
  bool ownsKeyboard = !m_covered && GetForegroundWindow() == m_host->rootHwnd() &&
    (focus == m_dsktWnd.getHWnd() || IsChild(m_dsktWnd.getHWnd(), focus));
  // A windowed viewer that cannot type into the server leaves the shortcuts
  // (Alt+Tab, Win...) to the local desktop.
  if (!m_isFullScr && (!m_isConnected || m_conConf->isViewOnly())) {
    ownsKeyboard = false;
  }
  // The keyboard release toggle: while it is on the viewer owns no key, so
  // every local hot key reaches Windows with its modifiers.
  ownsKeyboard = WinHooks::viewerOwnsKeyboard(ownsKeyboard, m_keyboardReleased);
  KBDLLHOOKSTRUCT *str = (KBDLLHOOKSTRUCT*) lParam;
  // The key-up of a key follows its key-down: a Ctrl pressed in another
  // window and released in the viewer reaches Windows, a Ctrl pressed in the
  // viewer and released elsewhere does not.
  // Inside the hook GetAsyncKeyState reports the state before this event:
  // a key Windows already has down stays with Windows until its key-up.
  bool systemHasKeyDown = (GetAsyncKeyState(str->vkCode & 0xff) & 0x8000) != 0;
  if (WinHooks::routeKey(str->vkCode, str->flags, ownsKeyboard, systemHasKeyDown) ==
      WinHooks::HOOK_KEY_PASS) {
    return false;
  }
  // Without the keyboard only the release is delivered: the focus loss already
  // released the key on the server, the message keeps the thread key state.
  bool isUp = (str->flags & LLKHF_UP) != 0;
  LPARAM newLParam = WinHooks::makeKeyMessageLParam(str->scanCode, str->flags);
  if ((ownsKeyboard || isUp) &&
      (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN ||
       wParam == WM_KEYUP || wParam == WM_SYSKEYUP)) {
    PostMessage(m_dsktWnd.getHWnd(), static_cast<UINT>(wParam), str->vkCode, newLParam);
  }
  return true;
}

BOOL CALLBACK ViewerWindow::collectMonitor(HMONITOR monitor, HDC, LPRECT, LPARAM data)
{
  ViewerWindow *viewer = reinterpret_cast<ViewerWindow *>(data);
  viewer->m_fullscreenMonitors.push_back(monitor);
  return viewer->m_fullscreenMonitors.size() < 64;
}

void ViewerWindow::addDisplayMenus()
{
  m_displayMenu = CreatePopupMenu();
  AppendMenu(m_displayMenu, MF_STRING, 0xA810, _T("Fullscreen on current monitor"));
  AppendMenu(m_displayMenu, MF_STRING, 0xA800, _T("Fullscreen across all monitors"));
  m_fixedDisplayMenuItems = GetMenuItemCount(m_displayMenu);
  refreshMonitorMenu();
  InsertMenu(m_menu.getMenu(), 0, MF_BYPOSITION | MF_POPUP,
             reinterpret_cast<UINT_PTR>(m_displayMenu), _T("Display"));
}

void ViewerWindow::refreshMonitorMenu()
{
  // The list of monitors changes when a monitor is plugged or unplugged.
  while (GetMenuItemCount(m_displayMenu) > m_fixedDisplayMenuItems) {
    DeleteMenu(m_displayMenu, m_fixedDisplayMenuItems, MF_BYPOSITION);
  }
  m_fullscreenMonitors.clear();
  EnumDisplayMonitors(0, 0, collectMonitor, reinterpret_cast<LPARAM>(this));
  bool selectedMonitorExists = false;
  for (size_t i = 0; i < m_fullscreenMonitors.size(); i++) {
    MONITORINFOEX info;
    info.cbSize = sizeof(info);
    if (GetMonitorInfo(m_fullscreenMonitors[i], &info)) {
      StringStorage label;
      label.format(_T("Fullscreen monitor %u (%s)"), (unsigned)i + 1, info.szDevice);
      AppendMenu(m_displayMenu, MF_STRING, 0xA000 + i * 16, label.getString());
    }
    selectedMonitorExists = selectedMonitorExists || m_fullscreenMonitors[i] == m_fullscreenMonitor;
  }
  if (!selectedMonitorExists) {
    m_fullscreenMonitor = 0;
  }
}

void ViewerWindow::applyFullscreenTarget()
{
  if (m_isFullScr) {
    setSizeFullScreenWindow();
    doSize();
    m_fsToolbar.showOn(fullScreenToolbarMonitor());
  } else {
    doFullScr();
  }
}

void ViewerWindow::onDisplayChange()
{
  if (m_displayMenu != 0) {
    refreshMonitorMenu();
  }
  if (m_isFullScr) {
    // Keep covering the selected monitor(s) after a resolution or layout change.
    setSizeFullScreenWindow();
    doSize();
    m_fsToolbar.showOn(fullScreenToolbarMonitor());
  }
}

HMONITOR ViewerWindow::fullScreenToolbarMonitor()
{
  // Across all monitors the toolbar starts on the monitor of the pointer;
  // the hot strip of any monitor brings it there later.
  if (m_spanMonitors) {
    POINT pt;
    if (GetCursorPos(&pt)) {
      return MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    }
  }
  return MonitorFromWindow(m_host->rootHwnd(), MONITOR_DEFAULTTONEAREST);
}

void ViewerWindow::onDesktopPointerMove(POINT clientPoint)
{
  if (!m_isFullScr || !m_fsToolbar.isCreated()) {
    return;
  }
  POINT screenPoint = clientPoint;
  if (ClientToScreen(m_dsktWnd.getHWnd(), &screenPoint)) {
    m_fsToolbar.onPointerMove(screenPoint);
  }
}