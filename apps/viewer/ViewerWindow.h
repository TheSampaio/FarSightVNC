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
// Modified for FarSightVNC on 2026-11-01: DPI changes, display modes and fullscreen monitor selection.
// Modified for FarSightVNC on 2026-11-03: floating auto-hide toolbar in full screen.
// Modified for FarSightVNC on 2026-11-03: connection state in the title and assisted reconnect.
// Modified for FarSightVNC on 2026-11-03: first connection opens maximized and fitted to the window.
// Modified for FarSightVNC on 2026-11-07: the connected session is shown by the window thread (WM_USER_CONNECTED).
// Modified for FarSightVNC on 2026-11-11: frame operations (title, full screen, size, DPI, end of session) go through SessionHost.
// Modified for FarSightVNC on 2026-11-11: child window (FsvSessionView) of the shell window, which forwards the frame events.
// Modified for FarSightVNC on 2026-11-11: the shell handles DPI changes and full screen state; a reconnection reuses the shell.
// Modified for FarSightVNC on 2026-11-11: the tab of the shell shows only the session name.
// Modified for FarSightVNC on 2026-11-11: SessionToolbar (Direct2D) replaces the comctl toolbar; the session state drives it.
// Modified for FarSightVNC on 2026-11-11: the full screen toolbar is a floating pill with the session actions and state.
// Modified for FarSightVNC on 2026-11-11: the remote screen always fits the window (no scale modes, no scroll bars).
// Modified for FarSightVNC on 2026-11-11: the Settings page of the shell covers the running session.
// Modified for FarSightVNC on 2026-11-16: clipboard file paste (Ctrl+V over files copied on the local machine).
// Modified for FarSightVNC on 2026-11-16: keyboard release toggle (the keys go to the local machine while it is on).
// Modified for FarSightVNC on 2026-11-17: file transfer policy (ask once per session, allow, never).
// Modified for FarSightVNC on 2026-11-23: getSessionMenu().
// Modified for FarSightVNC on 2026-12-05: password panel inside the session tab (PasswordPrompter, WM_USER_PASSWORD_PROMPT).
// Modified for FarSightVNC on 2026-12-05: connection options of the session in a drawer inside the tab (OptionsDrawer).
// Modified for FarSightVNC on 2026-12-05: connecting and reconnect prompt as a panel inside the tab (SessionStatusPanel).
// Modified for FarSightVNC on 2026-12-05: authentication errors inside the tab (wrong password in the password panel).
// Modified for FarSightVNC on 2026-12-05: disconnection and connection errors inside the tab.
// Modified for FarSightVNC on 2026-12-24: favorite star of the session toolbar, in step with Home.
// Modified for FarSightVNC on 2026-12-24: notice of the local user of a FarSight server (InputControlCapability).
// Modified for FarSightVNC on 2026-12-24: "Block user input" toggle for a FarSight server.
// Modified for FarSightVNC on 2026-12-29: the file transfer window (FileTransferWindow) replaces the TightVNC dialog.
// Modified for FarSightVNC on 2026-12-30: chat with the user of a FarSight server (ChatCapability, ChatDrawer).
// Modified for FarSightVNC on 2026-12-30: privacy mode toggle for a FarSight server (PrivacyCapability).
//

#ifndef _VIEWER_WINDOW_H_
#define _VIEWER_WINDOW_H_

#include "ClipboardFilePaste.h"
#include "ConnectionData.h"
#include "DesktopWindow.h"
#include "FileTransferWindow.h"
#include "FullScreenToolbar.h"
#include "NamingDefs.h"
#include "OptionsDialog.h"
#include "PasswordPromptBroker.h"
#include "PasswordPrompter.h"
#include "ReconnectPromptState.h"
#include "ScaleManager.h"
#include "ViewerMenu.h"
#include "shell/ChatDrawer.h"
#include "shell/OptionsDrawer.h"
#include "shell/PasswordPanel.h"
#include "shell/SessionStatusPanel.h"
#include "shell/SessionHost.h"
#include "shell/SessionToolbar.h"
#include "log-writer/LogWriter.h"
#include "viewer-core/ChatCapability.h"
#include "viewer-core/ClipboardFilesCapability.h"
#include "viewer-core/FileTransferCapability.h"
#include "viewer-core/InputControlCapability.h"
#include "viewer-core/PrivacyCapability.h"
#include "viewer-core/RemoteViewerCore.h"
#include "viewer-core/CoreEventsAdapter.h"
#include "viewer-core/VncAuthentication.h"
#include "win-system/WindowsApplication.h"
#include "win-system/WinHooks.h"

class ViewerWindow : public BaseWindow,
                     public CoreEventsAdapter,
                     public PasswordPrompter,
                     private PasswordPanelListener,
                     private OptionsDrawerListener,
                     private SessionStatusPanelListener,
                     private HookEventListener,
                     private DesktopPointerListener,
                     private DesktopFilePasteListener,
                     private SessionToolbarListener,
                     private InputControlListener,
                     private ChatDrawerListener,
                     private ChatListener,
                     private PrivacyListener
{
public:
  // Creates the session view as a child of host->hostHwnd().
  ViewerWindow(WindowsApplication *application,
               ConnectionData *conData, ConnectionConfig *conConf,
               SessionHost *host, Logger *logger = 0);
  virtual ~ViewerWindow();

  void setFileTransfer(FileTransferCapability *ft);
  // Modified for FarSightVNC on 2026-11-16: clipboard file paste.
  void setClipboardFiles(ClipboardFilesCapability *clipboardFiles);
  // Modified for FarSightVNC on 2026-12-24: input control of a FarSight
  // server (nothing happens with a TightVNC server).
  void setInputControl(InputControlCapability *inputControl);
  // Modified for FarSightVNC on 2026-12-30: chat with the user of a FarSight
  // server (nothing happens with a TightVNC server).
  void setChat(ChatCapability *chat);
  // Modified for FarSightVNC on 2026-12-30: privacy mode of a FarSight server.
  void setPrivacy(PrivacyCapability *privacy);
  void setRemoteViewerCore(RemoteViewerCore *pCore);

  //
  // This function return value of flag m_requiresReconnect.
  //
  bool requiresReconnect() const;

  //
  // This function return value of flag m_stopped.
  //
  bool isStopped() const;

  //
  // Shows the window before the session is established, with the
  // "connecting" state in its title and the connecting panel over the
  // session area. Used by reconnection attempts.
  //
  void showConnecting();

  //
  // Events of the top-level frame (the shell), which only a top-level
  // window receives.
  //
  // WM_COMMAND or WM_SYSCOMMAND; returns true when the command is handled.
  bool onFrameCommand(WPARAM wParam, LPARAM lParam);
  // WM_ACTIVATE: the keyboard hook follows the activation of the frame.
  void onFrameActivate(WPARAM wParam);
  // The Settings page of the shell covers the session view (hidden, the
  // session keeps running) or shows it again.
  void onFrameCovered();
  void onFrameUncovered();
  // WM_SIZING: the user sizes the frame, which keeps that size from now on.
  void onFrameSizing();
  void onFrameDisplayChange();
  // WM_DPICHANGED; frameMoved when the windowed frame takes the rectangle
  // suggested by the system.
  void onFrameDpiChanged(UINT dpi, bool frameMoved);
  // The tab of the session moved to another frame (SessionHost::rootHwnd()
  // is the new one): the popups follow it. The connection is not touched.
  void onFrameChanged();
  // Window that takes the keyboard focus (the remote desktop).
  HWND getFocusHwnd() const;
  // Menu with the commands of the session (the frame copies it into its
  // system menu).
  HMENU getSessionMenu() const;
  // True when the frame is visible (a reconnection reuses a shown frame).
  bool isFrameShown() const;

  //
  // Password panel of the session tab.
  //
  // PasswordPrompter, on the connection thread: posts
  // WM_USER_PASSWORD_PROMPT and waits for Connect or Cancel on the panel.
  virtual Answer promptPassword(StringStorage *password);
  // Any thread: the prompt can no longer be answered (the session stops):
  // a waiting request and every later one get Cancel.
  void cancelPasswordPrompt();
  // Window thread: the panel is shown (its keys are the tab shortcuts of
  // the shell, not the remote keyboard).
  bool isPromptingPassword() const;
  // Window thread: a panel of the tab has the keyboard (password, status,
  // options drawer): Ctrl+T, Ctrl+W and Ctrl+Tab are the tab shortcuts of the
  // shell.
  bool panelHasKeyboard() const;
  // Modified for FarSightVNC on 2026-12-24: the address the session
  // connected to, as the user gave it; empty for an incoming connection
  // (a pinned tab keeps it for the next start).
  StringStorage getConnectionHost() const;

  static const int WM_USER_ERROR = WM_USER + 1;
  static const int WM_USER_STOP = WM_USER + 2;
  static const int WM_USER_DISCONNECT = WM_USER + 3;
  static const int WM_USER_AUTH_ERROR = WM_USER + 4;
  static const int WM_USER_CONNECTED = WM_USER + 6;
  // wParam: serial of the password request (PasswordPromptBroker).
  static const int WM_USER_PASSWORD_PROMPT = WM_USER + 7;
  // wParam: a StatusAction chosen on the status panel, carried out from
  // its own message (never inside a handler of the panel it destroys).
  static const int WM_USER_STATUS_ACTION = WM_USER + 8;
  // A state of the input control of the server (InputControlListener, posted
  // from the thread of the core). wParam: INPUT_CONTROL_*; lParam: the state
  // (0 or 1) and, for the lock, the reason in bits 8 to 15.
  static const int WM_USER_INPUT_CONTROL = WM_USER + 9;
  // Messages of the remote user are waiting in m_chatInbox (ChatListener,
  // posted from the thread of the core).
  static const int WM_USER_CHAT = WM_USER + 10;
  // A state of privacy mode (PrivacyListener, posted from the thread of the
  // core). wParam: on (0 or 1); lParam: the reason.
  static const int WM_USER_PRIVACY = WM_USER + 11;
  static const WPARAM INPUT_CONTROL_LOCAL_ACTIVITY = 0;
  static const WPARAM INPUT_CONTROL_LOCK = 1;

protected:
  static const int TIMER_DESKTOP_STATE = 1;
  static const int TIMER_DESKTOP_STATE_DELAY = 50;
  // Renews the lock of "Block user input" while it is on
  // (InputControlDefs::INPUT_LOCK_RENEW_MS).
  static const int TIMER_INPUT_LOCK_RENEW = 2;
  // Modified for FarSightVNC on 2026-12-24: reads the round-trip time of the
  // connection from the TCP stack once a second while connected.
  static const int TIMER_LATENCY = 3;
  static const int TIMER_LATENCY_DELAY = 1000;
  // Renews privacy mode while it is on (PrivacyDefs::PRIVACY_RENEW_MS).
  static const int TIMER_PRIVACY_RENEW = 4;

  bool onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  bool onEraseBackground(HDC hdc);
  
  bool onDisconnect();
  bool onAuthError(WPARAM wParam);
  bool onError();

  // Shows the password panel for request serial (window thread).
  bool onPasswordPrompt(WPARAM serial);
  // Hides the panel and gives the session area back to the remote desktop.
  void hidePasswordPanel();
  // Implementation of PasswordPanelListener.
  virtual void onPasswordPanelSubmit();
  virtual void onPasswordPanelCancel();
  // Implementation of OptionsDrawerListener: OK applies the options like
  // the Options dialog did, Cancel drops them.
  virtual void onOptionsDrawerOk();
  virtual void onOptionsDrawerCancel();
  // Hides the drawer; the remote desktop gets the focus back if it had it.
  void hideOptionsDrawer();

  // What the status panel shows over the session area.
  enum StatusMode
  {
    STATUS_NONE,
    STATUS_CONNECTING,
    STATUS_RECONNECT,
    // An authentication error other than a wrong password: Retry, Cancel.
    STATUS_AUTH_ERROR,
    // A disconnection or an error that ends the session: Close.
    STATUS_MESSAGE
  };
  // Decisions of the status panel (WM_USER_STATUS_ACTION).
  enum StatusAction
  {
    // The session ends (Cancel, Close): the tab becomes Home.
    ACTION_END = 1,
    // The session ends and the next reconnection attempt starts.
    ACTION_RECONNECT,
    // The session ends and a new connection asks the password again (Retry
    // after an authentication error).
    ACTION_RETRY_AUTH,
    // The session ends and a new connection uses the password typed after
    // a wrong one (m_retryPassword).
    ACTION_RETRY_PASSWORD
  };
  // Shows content over the session area (the remote desktop is hidden and
  // gets no key); bringForward: the frame comes forward, as the dialog did.
  void showStatusPanel(const SessionStatusPanel::Content &content, StatusMode mode,
                       bool bringForward);
  void hideStatusPanel();
  // "Connecting" (or "Reconnecting", attempt n) with Cancel, while the
  // session is not established and no password is asked.
  void showConnectingPanel();
  // Note and buttons of the reconnect prompt in its current state.
  std::wstring reconnectNote(unsigned int secondsLeft) const;
  std::vector<SessionStatusPanel::Button> reconnectButtons() const;
  void postStatusAction(StatusAction action);
  bool onStatusAction(WPARAM action);
  // A wrong password: the password panel again with the error, for a new
  // connection (Connect) or the end of the session (Cancel).
  void showPasswordRetry();
  // Any other authentication error: the status panel with Retry and Cancel
  // (Close only for an incoming connection).
  void showAuthErrorPanel();
  // The end of the session explained in the tab (the former message box):
  // title and text, Close turns the tab into Home. Returns false when the
  // panel cannot be shown.
  bool showEndMessage(int icon, wchar_t glyph, bool danger, const wchar_t *title,
                      const TCHAR *text);
  // Implementation of SessionStatusPanelListener.
  virtual void onStatusPanelButton(int id);
  virtual void onStatusPanelTick();
  // Shows the established session (window thread part of onConnected()).
  bool onSessionShown();
  // Offers to reconnect after an established session dropped
  // (sessionWasEstablished) or after a failed reconnection attempt. Returns
  // false, without any window, when reconnecting is not offered.
  bool offerReconnect(bool sessionWasEstablished, const StringStorage *reason);
  bool onSize(WPARAM wParam, LPARAM lParam);
  void onDisplayChange();
  bool onCreate(LPCREATESTRUCT lps);
  bool onCommand(WPARAM wParam, LPARAM lParam);
  bool onSysCommand(WPARAM wParam, LPARAM lParam);
  bool onClose();
  bool onDestroy();
  // Tears the session view down and tells the frame (reconnecting or not).
  void endSession();
  // Asks the application for a new session with conData and the current
  // options, shown in the same frame.
  void postReconnect(const ConnectionData &conData);
  bool onFocus(WPARAM wParam);
  bool onKillFocus(WPARAM wParam);
  bool onTimer(WPARAM idTimer);

  void desktopStateUpdate();
  void commandCtrlAltDel();
  void commandCtrlEsc();
  void commandCtrl();
  void commandAlt();
  void commandToolBar();
  void commandWinKey();
  void commandReleaseKeyboard();
  void commandPause();
  void onAbout();
  void onCheckForUpdates();
  void commandNewConnection();
  void commandSaveSession();
  // Modified for FarSightVNC on 2026-12-24: the favorite star.
  // The session has an address that can be a favorite (not incoming).
  bool canBeFavorite() const;
  // Reads the favorites again (FavoritesSync::changedMessage()).
  void refreshFavorite();
  void commandToggleFavorite();
  // Asks the FarSight server to lock or release its physical input.
  void commandToggleInputLock();
  // The lock is gone (the server said so, or the connection ended).
  void clearInputLock();
  // Asks the FarSight server to start or end privacy mode.
  void commandTogglePrivacy();
  // Privacy mode is off (the server said so, or the connection ended).
  void clearPrivacy();
  // PrivacyListener (thread of the core): posted to the window.
  virtual void onPrivacyChanged(bool on, unsigned char reason);
  // WM_USER_PRIVACY in the window thread.
  bool onPrivacyPosted(WPARAM on, LPARAM reason);
  // Opens or closes the chat drawer (Chat button, "More" menu).
  void commandToggleChat();
  void showChatDrawer();
  void hideChatDrawer();
  // The connection ended: the messages are forgotten, the drawer closes.
  void resetChat();
  // The unread count changed: the toolbar badge and the tab follow it.
  void setChatUnread(unsigned count);
  // WM_USER_CHAT in the window thread.
  bool onChatPosted();
  // ChatListener (thread of the core): queued and posted to the window.
  virtual void onChatMessage(const std::wstring &text);
  // ChatDrawerListener.
  virtual void onChatDrawerSend(const std::wstring &text);
  virtual void onChatDrawerClose();
  // Modified for FarSightVNC on 2026-12-24: the latency counter of the
  // toolbar. updateLatency() reads the round-trip time again (a system
  // counter, no message to the server); stopLatency() ends it with the
  // connection.
  void startLatency();
  void updateLatency();
  void stopLatency();

  //
  // It is implementation of CoreEventsAdapter functions.
  //
  void onBell();
  void onConnected(RfbOutputGate *output);
  void onDisconnect(const StringStorage *message);
  void onAuthError(const AuthException *exception);
  void onError(const Exception *exception);
  void onFrameBufferUpdate(const FrameBuffer *fb, const Rect *rect);
  void onFrameBufferPropChange(const FrameBuffer *fb);
  void onCutText(const StringStorage *cutText);

  //
  // It is implementation of DesktopFilePasteListener functions (clipboard
  // file paste, local machine -> remote machine).
  //
  virtual bool isFilePasteSupported() const;
  virtual bool isFileTransferSupported() const;
  virtual bool isFilePasteInProgress() const;
  virtual bool isFileTransferBusy() const;
  virtual bool startFilePaste(const std::vector<StringStorage> *localFiles);

  // InputControlListener (thread of the core): posted to the window.
  virtual void onLocalActivityChanged(bool blocked);
  virtual void onInputLockChanged(bool locked, unsigned char reason);
  // WM_USER_INPUT_CONTROL in the window thread.
  bool onInputControl(WPARAM kind, LPARAM state);

  int translateAccelToTB(int val);
  void applyScreenChanges(bool isFullScreen);
  

  LogWriter m_logWriter;

  Control m_control;

  ConnectionConfigSM m_ccsm;
  ConnectionConfig *m_conConf;
  WindowsApplication *m_application;
  RemoteViewerCore *m_viewerCore;
  FileTransferCapability *m_fileTransfer;
  FileTransferWindow *m_ftDialog;
  // The file transfer question is on the screen (it is modal and pumps
  // messages, so it must not be asked a second time meanwhile).
  bool m_askingFileTransfer;
  // Clipboard file paste; the paste object is created with the first paste
  // of the session, because it needs the remote desktop window.
  ClipboardFilesCapability *m_clipboardFiles;
  std::unique_ptr<ClipboardFilePaste> m_clipboardPaste;
  // Input control of a FarSight server (the capability belongs to the
  // viewer instance).
  InputControlCapability *m_inputControl;
  // The server said that the user of the remote computer is using it and
  // the input of this session is ignored (local input priority).
  bool m_localUserActive;
  // The server confirmed that the physical keyboard and mouse of the remote
  // computer are locked for this session ("Block user input"). Only the
  // answer of the server sets it, so the button shows the real state.
  bool m_inputLocked;
  // Modified for FarSightVNC on 2026-12-30: chat of a FarSight server (the
  // capability belongs to the viewer instance), the messages that wait for
  // the window thread, and the count of messages that arrived while the
  // drawer was closed.
  ChatCapability *m_chat;
  // Modified for FarSightVNC on 2026-12-30: privacy mode of a FarSight
  // server; only the answer of the server sets m_privacyOn.
  PrivacyCapability *m_privacy;
  bool m_privacyOn;
  // A request to start is waiting for its answer (a refusal is then shown).
  bool m_privacyAsked;
  LocalMutex m_chatInboxMutex;
  std::vector<std::wstring> m_chatInbox;
  unsigned m_chatUnread;
  // Round-trip time of the connection in microseconds, and whether there is
  // one (TIMER_LATENCY).
  bool m_latencyKnown;
  unsigned long m_latencyUs;
  DesktopWindow m_dsktWnd;
  SessionToolbar m_toolbar;
  ViewerMenu m_menu;
  ConnectionData *m_conData;

  // The top-level frame (shell) that hosts the session view.
  SessionHost *m_host;

  // This variable save Exception after call onError().
  Exception m_error;
  // This variable save disconnect-message after call onDisconnect().
  StringStorage m_disconnectMessage;

  // Flag is set, if now viewer is in full screen mode
  bool m_isFullScr;
  // The Settings page of the shell covers the session view.
  bool m_covered;


  // Flag is set after the first WM_SIZING of the frame.
  bool m_sizeIsChanged;
  // The first connection of the window opens it maximized and fitted.
  bool m_isFirstConnection;
  // The user wants the toolbar (hidden anyway in full screen).
  bool m_bToolBar;
  // Screen updates are paused (Pause command).
  bool m_isPaused;

  // The user handed the keyboard back to their own machine (toggle of the
  // session toolbar, of the full screen pill and of the session menu). While
  // it is set the session hook owns no key, so every local hot key fires,
  // combinations included: no hot key list to configure and no knowledge of
  // the tools of the user (see WinHooks::viewerOwnsKeyboard()).
  // It belongs to this session window, so two sessions are independent; it is
  // never saved, so a new session starts with the keyboard captured; and it
  // survives a focus change, a full screen switch and the Settings page,
  // because it is a deliberate choice of the user and not a focus artifact.
  bool m_keyboardReleased;

  // The computer of the session is a favorite (the star of the toolbar).
  bool m_isFavorite;

  // Flag is set after onConnected().
  bool m_isConnected;

  // State shown in the title and in the full screen toolbar.
  enum ConnectionState
  {
    STATE_CONNECTING,
    STATE_CONNECTED,
    STATE_DISCONNECTED
  };
  ConnectionState m_connectionState;
  void setConnectionState(ConnectionState state);
  const TCHAR *connectionStateLabel() const;
  // Text of the full screen pill: session name and connection state.
  StringStorage fullScreenToolbarLabel() const;

  // Flag is set, if instance is requires to reconnect.
  bool m_requiresReconnect;

  // Flag is set, if viewer instance is stopped.
  // Destructor of ViewerWindow may be called, if this flag is true.
  bool m_stopped;
private:
  vector<HMONITOR> m_fullscreenMonitors;
  HMONITOR m_fullscreenMonitor;
  bool m_spanMonitors;
  HMENU m_displayMenu;
  int m_fixedDisplayMenuItems;
  void addDisplayMenus();
  void refreshMonitorMenu();
  void applyFullscreenTarget();
  static BOOL CALLBACK collectMonitor(HMONITOR monitor, HDC, LPRECT, LPARAM data);
  void changeCursor(int type);
  void applySettings();
  void setSizeFullScreenWindow();
  void doFullScr();
  void doUnFullScr();
  void doSize();
  void doCommand(int iCommand);
  void showFileTransferDialog();
  // File transfer policy: true when file transfer may be used now. With the
  // policy "ask" the operator is asked once per session (see the definition).
  bool confirmFileTransfer();
  // Menu item and toolbar follow the availability of file transfer.
  void updateFileTransferUi();
  void showWindow();
  void enableUserElements();
  bool viewerCoreSettings();
  void dialogConnectionOptions();
  void dialogConnectionInfo();
  void switchFullScreenMode();
  void dialogConfiguration();
  void adjustWindowSize();
  // Remote desktop name, or the host while it is unknown (tab title).
  StringStorage formatSessionName() const;
  // The name of the computer: what its server sent in ServerInit (this
  // session or an earlier one), else what the reverse DNS gave; empty when
  // unknown or for an incoming connection.
  std::wstring machineName() const;
  // The computer as the connecting, password and reconnect panels name it:
  // the machine name, a middle dot and "host:port" when the name is known, else "host:port".
  StringStorage panelAddress() const;
  StringStorage formatWindowName() const;
  // formatWindowName() with the connection state when it is not "connected".
  StringStorage formatWindowTitle() const;
  void updateKeyState();

  // The toolbar shows the session state: what can be used, which toggles
  // are on.
  SessionToolbarState toolbarState() const;
  void updateToolbar();
  // Implementation of SessionToolbarListener: the drop-down menus.
  virtual void onToolbarMenu(SessionAction action, const RECT &anchor);
  HMENU createMonitorMenu();
  HMENU createSpecialKeysMenu();
  HMENU createMoreMenu();

  // onHookProc function implementation of HookEventListener base abstract class.
  virtual LRESULT onHookProc(int code, WPARAM wParam, LPARAM lParam);
  WinHooks m_winHooks;
  bool m_hooksEnabledFirstTime;

  // Password request of the connection thread and the panel that answers
  // it. m_passwordPanelReady is set once, before the core starts.
  fsv::PasswordPromptBroker m_passwordPrompt;
  PasswordPanel m_passwordPanel;
  bool m_passwordPanelReady;

  // Connection options of the session (the drawer; without it, the
  // modal Options dialog).
  OptionsDrawer m_optionsDrawer;
  bool m_optionsDrawerReady;
  // Modified for FarSightVNC on 2026-12-30: the chat drawer of the session.
  ChatDrawer m_chatDrawer;
  bool m_chatDrawerReady;

  // Connecting, reconnect prompt (without it, the modal ReconnectDialog).
  SessionStatusPanel m_statusPanel;
  bool m_statusPanelReady;
  StatusMode m_statusMode;
  // The reconnect prompt: its decision and what its texts show.
  std::unique_ptr<ReconnectPromptState> m_reconnectPrompt;
  unsigned int m_reconnectAttemptsMade;
  unsigned int m_reconnectMaxAttempts;
  bool m_reconnectAutoRetry;
  unsigned int m_reconnectShownSeconds;
  // The password panel answers a wrong password (a new connection), not a
  // request of the connection thread.
  bool m_passwordRetry;
  // The password typed after a wrong one, until ACTION_RETRY_PASSWORD uses
  // and wipes it.
  std::wstring m_retryPassword;

  // Floating toolbar of the full screen mode; it exists only in full screen.
  FullScreenToolbar m_fsToolbar;
  HMONITOR fullScreenToolbarMonitor();
  // Implementation of DesktopPointerListener.
  virtual void onDesktopPointerMove(POINT clientPoint);
};

#endif
