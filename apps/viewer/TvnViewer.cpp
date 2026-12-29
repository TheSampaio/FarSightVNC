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
// Modified for FarSightVNC on 2026-11-01: message loop translates remote keyboard input after dispatch.
// Modified for FarSightVNC on 2026-11-11: every session is shown in its own shell window, owned by the application.
// Modified for FarSightVNC on 2026-11-11: a reconnection reuses the shell window of the session.
// Modified for FarSightVNC on 2026-11-11: the Home page of a shell window replaces the login dialog; a shell returns to Home when its session ends.
// Modified for FarSightVNC on 2026-11-11: the Settings page of a shell window (SettingsActions).
// Modified for FarSightVNC on 2026-11-11: the Settings page replaces the configuration and about dialogs.
// Modified for FarSightVNC on 2026-11-11: the messages of the removed configuration and about dialogs are gone.
// Modified for FarSightVNC on 2026-11-14: the automatic update check timer repeats; update notifications are owned by a shell and wait for full screen to end.
// Modified for FarSightVNC on 2026-11-14: "Restart and Install Now" closes every shell window to install a staged update.
// Modified for FarSightVNC on 2026-11-14: a CBT hook re-owns the update dialog before its owner shell is destroyed.
// Modified for FarSightVNC on 2026-11-22: every session has its own tab as host (SessionTab), created before the ViewerInstance.
// Modified for FarSightVNC on 2026-11-23: a reconnection or a connection from Home shows the session in the same tab; open sessions count the session tabs.
// Modified for FarSightVNC on 2026-11-23: tab shortcuts on Home and Settings; an incoming connection is a tab of the most recently active shell.
// Modified for FarSightVNC on 2026-12-24: pinned tabs: kept for the next start, restored in the first Home window, connected in their tab.
// Modified for FarSightVNC on 2026-12-28: a connection from a new-tab Home replaces that tab.
// Modified for FarSightVNC on 2026-12-29: ShellWindows, the windows tabs move between.
//

#include "TvnViewer.h"
#include "shell/SessionTab.h"
#include "shell/ShellPreferences.h"
#include "DefaultConnectionConfig.h"
#include "client-config/ConnectionConfigSM.h"
#include "network/socket/WindowsSocket.h"
#include "util/ResourceLoader.h"
#include "resource.h"
#include "UpdateController.h"

TvnViewer::TvnViewer(HINSTANCE appInstance, const TCHAR *windowClassName,
                     const TCHAR *viewerWindowClassName)
: WindowsApplication(appInstance, windowClassName),
  m_viewerWindowClassName(viewerWindowClassName),
  m_conListener(0),
  m_hAccelTable(0),
  m_logWriter(ViewerConfig::getInstance()->getLogger()),
  m_cbtHook(0),
  m_isListening(false),
  m_pinnedRestored(false)
{
  m_logWriter.info(_T("Init WinSock 2.1"));
  WindowsSocket::startup(2, 1);
  registerViewerWindowClass();

  // working with accelerator
  ResourceLoader *rLoader = ResourceLoader::getInstance();
  m_hAccelTable = rLoader->loadAccelerator(IDR_ACCEL_APP_KEYS);

  m_trayIcon = new ControlTrayIcon(this);
}

TvnViewer *TvnViewer::s_hookOwner = 0;

LRESULT CALLBACK TvnViewer::cbtHookProc(int code, WPARAM wParam, LPARAM lParam)
{
  if (code == HCBT_DESTROYWND && s_hookOwner != 0 && s_hookOwner->m_updateController &&
      s_hookOwner->findShell(reinterpret_cast<HWND>(wParam)) != nullptr) {
    s_hookOwner->m_updateController->onShellDestroying(reinterpret_cast<HWND>(wParam));
  }
  return CallNextHookEx(0, code, wParam, lParam);
}

TvnViewer::~TvnViewer()
{
  if (m_cbtHook != 0) {
    UnhookWindowsHookEx(m_cbtHook);
    m_cbtHook = 0;
  }
  s_hookOwner = 0;

  // Cancels and joins the update worker thread before anything else goes away.
  m_updateController.reset();

  m_logWriter.info(_T("Viewer collector: destroy all instances"));
  m_instances.destroyAllInstances();
  m_shells.clear();

  delete m_trayIcon;

  unregisterViewerWindowClass();

  m_logWriter.info(_T("Shutdown WinSock"));
  WindowsSocket::cleanup();
}

void TvnViewer::startListeningServer(const int listeningPort)
{
  try {
    if (m_conListener != 0) {
      throw Exception(_T("Listening Server already started"));
    }
    m_conListener = new ConnectionListener(this, listeningPort);
  } catch (const Exception &ex) {
    m_isListening = false;
    m_logWriter.error(_T("Error in start listening: %s"), ex.getMessage());
    MessageBox(0,
               StringTable::getString(IDS_ERROR_START_LISTENING),
               ProductNames::VIEWER_PRODUCT_NAME,
               MB_OK | MB_ICONERROR);
  }
}

void TvnViewer::stopListeningServer()
{
  try {
    if (m_conListener != 0) {
      delete m_conListener;
    }
  } catch (const Exception &ex) {
    m_logWriter.error(_T("Error of delete m_conListener: %s"), ex.getMessage());
  }
  m_conListener = 0;
}

void TvnViewer::restartListeningServer()
{
  if (m_isListening) {
    UINT16 newListenPort = ViewerConfig::getInstance()->getListenPort();
    if (m_conListener->getBindPort() != newListenPort) {
      stopListeningServer();
      // FIXME: remove this parameter.
      startListeningServer(newListenPort);
    }
  }
}

void TvnViewer::startListening(const int listeningPort)
{
  if (m_isListening) {
    _ASSERT(true);
    return;
  }
  m_isListening = true;

  startListeningServer(listeningPort);
  m_trayIcon->showIcon();
  notifyShells();
}

void TvnViewer::stopListening()
{
  if (m_isListening) {
    m_trayIcon->hide();
    stopListeningServer();

    m_isListening = false;
    notifyShells();
  }
}

bool TvnViewer::isListening() const
{
  return m_isListening;
}

void TvnViewer::toggleListening()
{
  if (m_isListening) {
    stopListening();
  } else {
    startListening(ViewerConfig::getInstance()->getListenPort());
  }
}

void TvnViewer::connectFromHome(HWND shell, const StringStorage *host,
                                const ConnectionConfig *config, bool viewOnly)
{
  // What the login dialog did on Connect: the host goes to the top of the
  // history and the options of the connection are saved for it.
  ConnectionHistory *conHistory = ViewerConfig::getInstance()->getConnectionHistory();
  conHistory->load();
  conHistory->addHost(host->getString());
  conHistory->save();

  ConnectionConfig conConfig(*config);
  if (!host->isEmpty()) {
    ConnectionConfigSM ccsm(RegistryPaths::VIEWER_PATH, host->getString());
    conConfig.saveToStorage(&ccsm);
  }
  if (viewOnly) {
    conConfig.setViewOnly(true);
    conConfig.enableClipboard(false);
    conConfig.setSharedFlag(true);
  }

  ConnectionData conData;
  conData.setHost(host);
  // From the pinned Home the session opens in a tab of its own, after the
  // sessions; a new-tab Home ("+", Ctrl+T) becomes the session.
  ShellWindow *target = findShell(shell);
  unsigned tabId = target != nullptr ? target->homeConnectTabId() : 0;
  postMessage(WM_USER_HOME_CONNECT, 0,
              reinterpret_cast<LPARAM>(new ReconnectRequest(conData, conConfig, shell, tabId)));
}

void TvnViewer::openHome()
{
  postMessage(WM_USER_SHOW_HOME);
}

void TvnViewer::connectPinned(HWND shell, const StringStorage *host, unsigned tabId)
{
  // The options saved for the host (by the history) over the options of new
  // connections, as a card of Home uses them; the host goes to the top of
  // the history like any connection from Home.
  ConnectionConfig conConfig;
  DefaultConnectionConfig::load(&conConfig);
  if (!host->isEmpty()) {
    ConnectionConfigSM ccsm(RegistryPaths::VIEWER_PATH, host->getString());
    conConfig.loadFromStorage(&ccsm);
  }
  ConnectionHistory *conHistory = ViewerConfig::getInstance()->getConnectionHistory();
  conHistory->load();
  conHistory->addHost(host->getString());
  conHistory->save();

  ConnectionData conData;
  conData.setHost(host);
  // The session takes the place of the pinned tab.
  postMessage(WM_USER_HOME_CONNECT, 0,
              reinterpret_cast<LPARAM>(new ReconnectRequest(conData, conConfig, shell, tabId)));
}

void TvnViewer::pinnedTabsChanged()
{
  // Every shell window counts, in the order of the windows: the list is the
  // pinned tabs that are open now (ShellPreferences::savePinnedTabs() drops
  // repeated addresses and keeps at most fsv::shell::kMaxPinnedTabs).
  std::vector<fsv::shell::PinnedTab> tabs;
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed()) {
      std::vector<fsv::shell::PinnedTab> pinned = (*iter)->pinnedTabs();
      tabs.insert(tabs.end(), pinned.begin(), pinned.end());
    }
  }
  ShellPreferences::savePinnedTabs(tabs);
}

ShellWindow *TvnViewer::newShellWindow()
{
  return createShell();
}

std::vector<ShellWindow *> TvnViewer::openShellWindows()
{
  std::vector<ShellWindow *> result;
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed()) {
      result.push_back(iter->get());
    }
  }
  return result;
}

void TvnViewer::addDialogWindow(HWND window)
{
  addModelessDialog(window);
}

void TvnViewer::removeDialogWindow(HWND window)
{
  removeModelessDialog(window);
}

void TvnViewer::onViewerConfigChanged()
{
  postMessage(WM_USER_CONFIGURATION_RELOAD);
}

UpdateController::Preferences TvnViewer::updatePreferences()
{
  if (m_updateController) {
    return m_updateController->preferences();
  }
  UpdateController::Preferences none = { false, false, false, false, 0, std::wstring() };
  return none;
}

void TvnViewer::setUpdateAutoCheck(bool enabled)
{
  if (m_updateController) {
    m_updateController->setAutoCheck(enabled);
  }
}

void TvnViewer::setUpdatePrereleases(bool enabled)
{
  if (m_updateController) {
    m_updateController->setIncludePrereleases(enabled);
  }
}

void TvnViewer::showSettings(SettingsSectionId section)
{
  // The foreground shell, else the first one, else a new one on Home.
  ShellWindow *shell = nullptr;
  HWND foreground = GetForegroundWindow();
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed() && IsWindowVisible((*iter)->getHWnd()) &&
        (shell == nullptr || (*iter)->getHWnd() == foreground)) {
      shell = iter->get();
    }
  }
  if (shell == nullptr) {
    shell = createShell();
    shell->showHome();
  }
  HWND hwnd = shell->getHWnd();
  if (IsIconic(hwnd)) {
    ShowWindow(hwnd, SW_RESTORE);
  }
  SetForegroundWindow(hwnd);
  shell->openSettings(section);
}

void TvnViewer::checkForUpdates()
{
  postMessage(WM_USER_CHECK_UPDATES);
}

std::vector<UpdateController::Host::Shell> TvnViewer::updateShells()
{
  std::vector<UpdateController::Host::Shell> result;
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    HWND hwnd = (*iter)->getHWnd();
    if (!(*iter)->isDestroyed() && IsWindowVisible(hwnd)) {
      UpdateController::Host::Shell shell = { hwnd, (*iter)->isFullscreen() };
      result.push_back(shell);
    }
  }
  return result;
}

void TvnViewer::updateLog(const std::wstring &line)
{
  m_logWriter.info(_T("%s"), line.c_str());
}

int TvnViewer::updateOpenSessions()
{
  int count = 0;
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed()) {
      count += static_cast<int>((*iter)->sessionCount());
    }
  }
  return count;
}

void TvnViewer::updateCloseAllWindows()
{
  // The normal close path of each shell (WM_CLOSE) ends its session; when no
  // shell, session or listener is left, onTimer() shuts the application down
  // and main() starts the updater. Nothing is terminated forcibly, and other
  // viewer processes are left alone (the updater waits for them).
  stopListening();
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed()) {
      PostMessage((*iter)->getHWnd(), WM_CLOSE, 0, 0);
    }
  }
}

void TvnViewer::addInstance(ViewerInstance *viewerInstance)
{
  m_instances.addInstance(viewerInstance);
}

void TvnViewer::runInstance(const StringStorage *hostName, const ConnectionConfig *config)
{
  ConnectionData *conData = new ConnectionData;
  conData->setHost(hostName);
  runInstance(conData, config);
}

void TvnViewer::runInstance(ConnectionData *conData, const ConnectionConfig *config,
                            ShellWindow *target, unsigned replaceTab)
{
  ShellWindow *shell = target != nullptr ? target : createShell();
  SessionTab *tab = shell->beginSessionTab(replaceTab);
  startInstance(new ViewerInstance(this, conData, config, tab), shell, tab);
}

ShellWindow *TvnViewer::findShell(HWND hwnd) const
{
  std::list<std::unique_ptr<ShellWindow> >::const_iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed() && (*iter)->getHWnd() == hwnd) {
      return iter->get();
    }
  }
  return nullptr;
}

ShellWindow *TvnViewer::findIncomingShell() const
{
  // The z-order lists the top-level windows from the most recently active.
  for (HWND window = GetTopWindow(0); window != 0; window = GetWindow(window, GW_HWNDNEXT)) {
    ShellWindow *shell = findShell(window);
    if (shell != nullptr && shell->canTakeIncomingTab()) {
      return shell;
    }
  }
  return nullptr;
}

bool TvnViewer::handleTabShortcut(const MSG &msg)
{
  if (msg.message != WM_KEYDOWN || msg.hwnd == 0) {
    return false;
  }
  ShellWindow *shell = findShell(GetAncestor(msg.hwnd, GA_ROOT));
  return shell != nullptr && shell->onShortcutKey(msg.wParam);
}

ShellWindow *TvnViewer::createShell()
{
  m_shells.push_back(std::unique_ptr<ShellWindow>(
    new ShellWindow(m_viewerWindowClassName.getString(),
                    ViewerConfig::getInstance()->getLogger(), this, this, this)));
  return m_shells.back().get();
}

void TvnViewer::startInstance(ViewerInstance *viewerInst, ShellWindow *shell, SessionTab *tab)
{
  shell->attachSession(tab, viewerInst);
  viewerInst->start();

  addInstance(viewerInst);
}

void TvnViewer::deleteDeadShells()
{
  std::list<std::unique_ptr<ShellWindow> >::iterator iter = m_shells.begin();
  while (iter != m_shells.end()) {
    if ((*iter)->isDestroyed()) {
      iter = m_shells.erase(iter);
    } else {
      ++iter;
    }
  }
}

void TvnViewer::notifyShells()
{
  std::list<std::unique_ptr<ShellWindow> >::iterator iter;
  for (iter = m_shells.begin(); iter != m_shells.end(); ++iter) {
    if (!(*iter)->isDestroyed()) {
      (*iter)->onAppStateChanged();
    }
  }
}

void TvnViewer::newConnection(const StringStorage *hostName, const ConnectionConfig *config)
{
  ConnectionData *conData = new ConnectionData;
  conData->setHost(hostName);
  runInstance(conData, config);
}

void TvnViewer::newConnection(const ConnectionData *conData, const ConnectionConfig *config)
{
  ConnectionData *copyConData = new ConnectionData(*conData);
  runInstance(copyConData, config);
}

void TvnViewer::showHome()
{
  ShellWindow *shell = createShell();
  shell->showHome();
  // The pinned tabs of the last run come back once, in the first Home
  // window, as tabs that connect only when the user opens them.
  if (!m_pinnedRestored) {
    m_pinnedRestored = true;
    shell->restorePinnedTabs(ShellPreferences::loadPinnedTabs());
  }
}

void TvnViewer::createWindow(const TCHAR *className)
{
  WindowsApplication::createWindow(className);
  SetWindowLongPtr(m_mainWindow, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

  SetTimer(m_mainWindow, TIMER_DELETE_DEAD_INSTANCE, TIMER_DELETE_DEAD_INSTANCE_DELAY, (TIMERPROC)NULL);

  // The automatic update check runs a few seconds after start, never before
  // the first connection or dialog is up.
  m_updateController.reset(new UpdateController(m_mainWindow, this));
  // Only this (UI) thread: the shells and the update dialog live here.
  s_hookOwner = this;
  m_cbtHook = SetWindowsHookEx(WH_CBT, cbtHookProc, 0, GetCurrentThreadId());
  if (m_updateController->interruptedUpdateFound()) {
    m_logWriter.info(_T("Update: an interrupted update was found, it will be repaired when the viewer exits"));
  }
  SetTimer(m_mainWindow, TIMER_UPDATE_STARTUP, TIMER_UPDATE_STARTUP_DELAY, (TIMERPROC)NULL);
}

void TvnViewer::registerWindowClass(WNDCLASS *wndClass)
{
  memset(wndClass, 0, sizeof(WNDCLASS));

  wndClass->lpfnWndProc = wndProc;
  wndClass->hInstance = m_appInstance;
  wndClass->lpszClassName = m_windowClassName.getString();

  RegisterClass(wndClass);
}

void TvnViewer::registerViewerWindowClass()
{
  memset(&m_viewerWndClass, 0, sizeof(WNDCLASS));

  m_viewerWndClass.lpfnWndProc   = wndProcViewer;
  m_viewerWndClass.hInstance     = m_appInstance;
  m_viewerWndClass.lpszClassName = m_viewerWindowClassName.getString();
  m_viewerWndClass.style         = CS_HREDRAW | CS_VREDRAW;
  m_viewerWndClass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);

  RegisterClass(&m_viewerWndClass);

  // The session view, a child of the shell window (m_viewerWndClass).
  m_sessionViewWndClass = m_viewerWndClass;
  m_sessionViewWndClass.lpszClassName = WindowNames::FSV_SESSION_VIEW_CLASS_NAME;
  RegisterClass(&m_sessionViewWndClass);
}

void TvnViewer::unregisterViewerWindowClass()
{
  UnregisterClass(m_sessionViewWndClass.lpszClassName, GetModuleHandle(0));
  UnregisterClass(m_viewerWndClass.lpszClassName, GetModuleHandle(0));
}

LRESULT CALLBACK TvnViewer::wndProcViewer(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  BaseWindow *_this = 0;

  if (message == WM_CREATE) {
    CREATESTRUCT * createStruct = reinterpret_cast<CREATESTRUCT *>(lParam);
    BaseWindow *newBaseWindow = reinterpret_cast<BaseWindow *>(createStruct->lpCreateParams);
    SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(_this));
    newBaseWindow->setHWnd(hWnd);
    _this = newBaseWindow;
  } else {
    _this = reinterpret_cast<BaseWindow *>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
  }
  if (_this != 0) {
    if (_this->wndProc(message, wParam, lParam)) {
      return 0;
    }
  }
  return DefWindowProc(hWnd, message, wParam, lParam);
}

void TvnViewer::showListeningOptions()
{
  ConnectionConfigSM ccsm(RegistryPaths::VIEWER_PATH,
                          _T(".listen"));
  ConnectionConfig conConfig;
  conConfig.loadFromStorage(&ccsm);

  OptionsDialog dialog;
  dialog.setConnectionConfig(&conConfig);
  if (dialog.showModal() == 1) {
    conConfig.saveToStorage(&ccsm);
  }
}

void TvnViewer::showConfiguration()
{
  showSettings(SETTINGS_GENERAL);
}

void TvnViewer::showAboutViewer()
{
  showSettings(SETTINGS_ABOUT);
}

int TvnViewer::processMessages()
{
  MSG msg;
  BOOL ret;
  while ((ret = GetMessage(&msg, NULL, 0, 0)) != 0) {
    if (ret < 0) {
      return 1;
    }
    if (m_hAccelTable && ret != 0) {
      if (TranslateAccelerator(GetActiveWindow(), m_hAccelTable, &msg)) {
        continue;
      }
    }

    // Ctrl+T, Ctrl+W and Ctrl+Tab on the Home and Settings pages: before the
    // dialog manager of the pages takes Ctrl+Tab.
    if (handleTabShortcut(msg)) {
      continue;
    }

    if (!processDialogMessage(&msg)) {
      // Modified for FarSightVNC on 2026-11-01: probe before TranslateMessage
      // consumes the pending dead key. Controls retain the usual order.
      if (GetProp(msg.hwnd, _T("FarSightVNC.RemoteKeyboard")) &&
          (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN)) {
        DispatchMessage(&msg);
        TranslateMessage(&msg);
        // A burst of hook-posted keys can already be in the queue. Deliver
        // this key's text before the next key changes composition state.
        MSG text;
        while (PeekMessage(&text, msg.hwnd, WM_CHAR, WM_DEADCHAR, PM_REMOVE)) {
          DispatchMessage(&text);
        }
        while (PeekMessage(&text, msg.hwnd, WM_SYSCHAR, WM_SYSDEADCHAR, PM_REMOVE)) {
          DispatchMessage(&text);
        }
      } else {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
      }
    }
  }

  return (int)msg.wParam;
}

void TvnViewer::newListeningConnection()
{
  ConnectionData connectionData;
  connectionData.setIncoming(true);

  ConnectionConfig connectionConfig;
  ConnectionConfigSM ccsm(RegistryPaths::VIEWER_PATH, _T(".listen"));
  connectionConfig.loadFromStorage(&ccsm);

  if (m_conListener != 0) {
    SocketIPv4 *socket = m_conListener->getNewConnection();
    while (socket != 0) {
      // Each incoming connection is a new tab of the most recently active
      // shell window, or gets a window of its own.
      ShellWindow *shell = findIncomingShell();
      if (shell == nullptr) {
        shell = createShell();
      }
      SessionTab *tab = shell->beginSessionTab();
      ViewerInstance *viewerInst = new ViewerInstance(this,
                                                      &connectionData,
                                                      &connectionConfig,
                                                      tab,
                                                      socket);
      startInstance(viewerInst, shell, tab);

      socket = m_conListener->getNewConnection();
    }
  }
}

bool TvnViewer::onTimer(WPARAM idTimer)
{
  switch (idTimer) {
  case TIMER_DELETE_DEAD_INSTANCE:
    // The sessions go first: a dead shell may still be the host of a
    // stopped session.
    m_instances.deleteDeadInstances();
    deleteDeadShells();
    if (m_instances.empty() &&
        m_shells.empty() &&
        !m_isListening) {
      shutdown();
    }
    return true;
  case TIMER_UPDATE_STARTUP:
    // The first tick re-arms the timer with the long period: a viewer that
    // stays open checks again when the policy says it is due.
    SetTimer(m_mainWindow, TIMER_UPDATE_STARTUP, TIMER_UPDATE_PERIOD, (TIMERPROC)NULL);
    if (m_updateController) {
      m_updateController->onAutoCheckTimer();
    }
    return true;
  case TIMER_UPDATE_DEFERRED:
    if (m_updateController) {
      m_updateController->onDeferredTimer();
    } else {
      KillTimer(m_mainWindow, TIMER_UPDATE_DEFERRED);
    }
    return true;
  default:
    _ASSERT(false);
    return false;
  }
}

LRESULT CALLBACK TvnViewer::wndProc(HWND hWnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
  if (msg >= WM_USER || msg == WM_TIMER) {
    TvnViewer *_this = reinterpret_cast<TvnViewer *>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    if (_this != 0) {
      switch (msg) {
      case WM_TIMER:
        return _this->onTimer(wparam);

      case WM_USER_NEW_LISTENING:
        _this->newListeningConnection();
        break;

      case WM_USER_SHOW_HOME:
        _this->showHome();
        break;

      case WM_USER_CHECK_UPDATES:
        if (_this->m_updateController) {
          _this->m_updateController->requestManualCheck();
        }
        break;

      case WM_USER_UPDATE_CHECK_DONE:
        if (_this->m_updateController) {
          _this->m_updateController->onCheckDone();
        }
        break;

      case WM_USER_UPDATE_PROGRESS:
        if (_this->m_updateController) {
          _this->m_updateController->onProgress();
        }
        break;

      case WM_USER_UPDATE_STAGE_DONE:
        if (_this->m_updateController) {
          _this->m_updateController->onStageDone();
        }
        break;

      case WM_USER_RECONNECT: {
        std::unique_ptr<ReconnectRequest> request(reinterpret_cast<ReconnectRequest *>(lparam));
        // The session copies the data; a shell closed meanwhile is replaced
        // by a new one. A tab the user closed meanwhile cancels the
        // reconnection.
        ShellWindow *shell = _this->findShell(request->shell);
        if (shell == nullptr || shell->hasTab(request->tabId)) {
          _this->runInstance(&request->conData, &request->conConfig, shell,
                             shell != nullptr ? request->tabId : 0);
        }
        _this->m_instances.decreaseToReconnect();
        break;
      }

      case WM_USER_HOME_CONNECT: {
        std::unique_ptr<ReconnectRequest> request(reinterpret_cast<ReconnectRequest *>(lparam));
        // Only a shell that is still there takes the session, in a new tab
        // or in the pinned tab that asked for it.
        ShellWindow *shell = _this->findShell(request->shell);
        if (shell != nullptr) {
          _this->runInstance(&request->conData, &request->conConfig, shell,
                             shell->hasTab(request->tabId) ? request->tabId : 0);
        }
        break;
      }

      case WM_USER_CONFIGURATION_RELOAD:
        _this->restartListeningServer();
        break;
      }
    }
    return true;
  } else {
    return WindowsApplication::wndProc(hWnd, msg, wparam, lparam);
  }
}
