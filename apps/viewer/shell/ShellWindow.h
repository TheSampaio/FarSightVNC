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
// Modified for FarSightVNC on 2026-11-12: "+" new connection button of the title bar (client button, tooltip).
// Modified for FarSightVNC on 2026-11-22: the tabs are an fsv::shell::TabModel (any number of tabs, active index).
// Modified for FarSightVNC on 2026-11-23: browser-style tabs (title bar tab strip, per-tab activation, closing and reconnection).
// Modified for FarSightVNC on 2026-11-23: tab keyboard shortcuts (onShortcutKey()).
// Modified for FarSightVNC on 2026-12-28: one pinned Home per window, new-tab Home pages (newTab(), homeConnectTabId()).
// Modified for FarSightVNC on 2026-12-29: tabs move between windows (drag out of the strip, onto another strip, the tab
// menu) and a whole window merges into another one (ShellWindows, moveTabToNewWindow(), mergeInto()).
// Modified for FarSightVNC on 2026-12-29: tab groups (named, colored, collapsible; not kept for the next start).
//

#ifndef _SHELL_WINDOW_H_
#define _SHELL_WINDOW_H_

#include "HomeActions.h"
#include "SettingsActions.h"
#include "SettingsTab.h"
#include "SessionTab.h"
#include "ShellTab.h"
#include "TabModel.h"
#include "TabPlacement.h"
#include "TabGroups.h"
#include "TitleBar.h"
#include "PinnedTabs.h"
#include "gui/d2d/ChromeRenderer.h"
#include "gui/BaseWindow.h"
#include "log-writer/LogWriter.h"
#include "region/Rect.h"
#include "win-system/SystemInformation.h"

#include <memory>
#include <vector>

class HomeTab;
class ViewerInstance;
class ShellWindow;

// The shell windows of the application, for the tabs that move from one to
// another. The application (TvnViewer) implements it and owns the windows.
class ShellWindows
{
public:
  virtual ~ShellWindows() {}
  // A new shell window, not shown yet.
  virtual ShellWindow *newShellWindow() = 0;
  // The shell windows that are open, in the order they were created.
  virtual std::vector<ShellWindow *> openShellWindows() = 0;
};

// Tabs of a shell window and the active one.
typedef fsv::shell::TabModel<ShellTab> TabModel;

// The viewer frame hosts Home, session and Settings tabs. It starts in
// borderless full screen with the tab strip visible. A session can use its
// own full screen mode, which hides the tab strip until the session leaves
// that mode, ends or loses the active tab.
//
// The application owns the frame until WM_NCDESTROY. Sessions can reconnect
// in place. Closing the last session brings Home forward; closing the frame
// closes all tabs, unless a session refuses during a file transfer.
class ShellWindow : public BaseWindow
{
public:
  // home receives the actions of the Home page.
  // settings receives the actions of the Settings page.
  // windows lists the other shell windows (tabs move between them).
  ShellWindow(const TCHAR *windowClassName, Logger *logger, HomeActions *home,
              SettingsActions *settings, ShellWindows *windows);
  virtual ~ShellWindow();

  // Creates the tab of a session that is about to start, to be passed to its
  // ViewerInstance as the host, and then shown with attachSession(). With
  // replaceId the session takes the place of the tab with that id (the tab
  // of a session that ended to reconnect); else it is a new tab right after
  // the active one (a session started from Home leaves the Home tab alone).
  SessionTab *beginSessionTab(unsigned replaceId = 0);
  // Shows the session of instance in tab, which beginSessionTab() returned.
  void attachSession(SessionTab *tab, ViewerInstance *instance);
  // Shows the pinned Home of the window (adds it when there is none, as the
  // first tab), opening the frame if necessary.
  void showHome();
  // The id of the tab a connection from the Home page replaces: the active
  // tab when it is a new-tab Home, else 0 (the pinned Home stays, the
  // session opens in a tab of its own).
  unsigned homeConnectTabId() const;
  // The shell has a tab with this id.
  bool hasTab(unsigned id) const;
  // Live sessions and sessions waiting to reconnect.
  size_t sessionCount() const;
  // The state of the application shown by the tabs changed.
  void onAppStateChanged();

  // True after the window received WM_NCDESTROY.
  bool isDestroyed() const;

  // The frame is full screen.
  bool isFullscreen() const;

  // Frame services of the session tabs: a SessionTab forwards the calls of
  // its SessionHost here, with itself as tab. Calls of a tab that is no
  // longer in the shell (an ended session) change nothing; the frame
  // services that concern the whole frame (full screen, size) only follow
  // the active tab, or the only tab.
  void frameShow(const ShellTab *tab);
  void frameSetTitle(const ShellTab *tab, const StringStorage *windowTitle,
                     const StringStorage *tabTitle);
  void frameEnterFullscreen(const ShellTab *tab, const RECT &monitorRect);
  void frameExitFullscreen(const ShellTab *tab);
  bool frameIsFullscreen(const ShellTab *tab) const;
  void frameRequestClientSize(const ShellTab *tab, int width, int height);
  void frameOpenMaximized(const ShellTab *tab);
  void frameSessionEnded(const ShellTab *tab, bool reconnecting);
  // Opens or activates the Settings tab and selects its section.
  void openSettings(SettingsSectionId section);

  // Tab commands (title bar, keyboard shortcuts). newTab() ("+", Ctrl+T): on
  // a Home tab its address field; else a new-tab Home after the sessions.
  void newTab();
  void activateTab(size_t index);
  // Activates tab, a tab of this window (a merged tab stays the open one).
  void activateTabObject(const ShellTab *tab);
  void activateNextTab();
  void activatePreviousTab();
  // Closes the tab: a Home tab at once, a session through its window (it may
  // refuse).
  void closeTab(size_t index);
  void closeActiveTab();
  // Ctrl+T, Ctrl+W, Ctrl+Tab and Ctrl+Shift+Tab (ShellShortcuts.h) while the
  // Home page or the Settings page has the keyboard. In a session every key
  // goes to the remote computer: returns false then, and for any other key.
  // key is the virtual key of a WM_KEYDOWN.
  bool onShortcutKey(WPARAM key);
  // The shell can take an incoming connection as a new tab: it is shown and
  // not in full screen.
  bool canTakeIncomingTab() const;

  // Modified for FarSightVNC on 2026-12-24: pinned tabs. Pins or unpins the
  // tab at index (TabPlacement.h, pinTargetIndex()).
  void togglePin(size_t index);
  // Adds the pinned tabs kept from the last run as placeholders after Home
  // and the pinned tabs there are; none of them connects, the active tab
  // stays.
  void restorePinnedTabs(const std::vector<fsv::shell::PinnedTab> &tabs);
  // The pinned tabs with an address, in their order, to be kept.
  std::vector<fsv::shell::PinnedTab> pinnedTabs() const;

  // Tabs that move between windows, browser style. A session moves with its
  // view and its connection (nothing reconnects); a new-tab Home starts
  // again empty in the other window. The pinned Home of a window never
  // moves on its own, nor does the Settings tab or a session that is
  // reconnecting.
  bool canMoveTab(size_t index) const;
  // The tab goes to a new window of its own, which gets its pinned Home at
  // index 0; screenPoint (null: near this window) is where it was dropped.
  void moveTabToNewWindow(size_t index, const POINT *screenPoint);
  // The tab goes to target, at insertion (an index of the tab strip of
  // target, TabModel::npos: after its sessions), and becomes its active tab.
  // hovered: the tab of target under the pointer of a drop (its group).
  void moveTabToWindow(size_t index, ShellWindow *target, size_t insertion,
                       size_t hovered = TabModel::npos);
  // Every tab of this window, its pinned Home included, goes to target; the
  // target then counts two pinned Home tabs and removes the most recent one
  // (normalizePinnedHome()), keeping its own at index 0. This window closes.
  bool canMergeInto() const;
  void mergeInto(ShellWindow *target);
  // A tab group of the window. Groups are not kept for the next start (the
  // sessions are not restored either).
  struct TabGroup
  {
    unsigned id;
    std::wstring name;
    fsv::shell::GroupColor color;
    bool collapsed;
  };
  // Takes a tab from another window: at insertion (TabModel::npos: where a
  // new tab of its kind goes), active or not. hovered (the tab under the
  // pointer of a drop) decides the group it joins; keepGroup, when given,
  // is the group it keeps (a whole group or window that moves).
  void adoptTab(std::unique_ptr<ShellTab> tab, size_t insertion, bool activate,
                size_t hovered = TabModel::npos, const TabGroup *keepGroup = 0);
  // The tab strip of this window is under screen: insertion gets where a
  // dragged tab would land, hovered the tab under the point (or npos).
  bool stripHit(POINT screen, size_t *insertion, size_t *hovered) const;
  // The drop line of a tab dragged from another window (npos: none).
  void showDropIndicator(size_t insertion);
  // The title of the active tab, to name the window in the menus.
  std::wstring windowLabel() const;

private:
  // Window procedure installed over the one of the window class: the title
  // bar needs message results (hit test codes) that BaseWindow cannot
  // return. Unhandled messages go on to the class procedure.
  static LRESULT CALLBACK frameProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  bool onFrameMessage(UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);
  LRESULT callBaseProc(UINT message, WPARAM wParam, LPARAM lParam);
  void restoreBaseProc();

  virtual bool onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  virtual bool onCommand(WPARAM wParam, LPARAM lParam);
  virtual bool onSysCommand(WPARAM wParam, LPARAM lParam);

  void onActivate(WPARAM wParam);
  void onDpiChanged(WPARAM wParam, LPARAM lParam);
  void layoutActiveTab();
  // Takes tab out of the shell. A session tab is kept (m_retired): its
  // session may still call it.
  void retireTab(std::unique_ptr<ShellTab> tab);
  void retireAllTabs();
  // Takes the tab at index out of the shell for another window: its view
  // stays alive (hidden), the next tab is shown.
  std::unique_ptr<ShellTab> releaseTab(size_t index);
  // A new window of a detached tab: its pinned Home, windowed at point.
  void showAsDetached(POINT point, SIZE size);
  // The other open windows, for the tab menu.
  std::vector<ShellWindow *> otherWindows() const;
  // The tab at index can be dragged (in the strip, out of it).
  bool canDragTab(size_t index) const;
  // A tab being dragged with the mouse: where it is (screen coordinates),
  // and its drop (or cancel).
  void updateTabDrag(POINT screen);
  void endTabDrag(bool drop, POINT screen);
  void clearDragTarget();
  // After a tab moved away: a window left with nothing but its pinned Home
  // closes (when another window remains).
  void closeIfOnlyHome();

  // Tab groups (TabGroups.h).
  std::vector<fsv::shell::TabSlot> tabSlots() const;
  TabGroup *findGroup(unsigned id);
  // Drops the groups that have no tab left.
  void pruneGroups();
  // The tab at index is hidden in a collapsed group.
  bool hiddenByCollapse(size_t index) const;
  void addToNewGroup(size_t index);
  void addToGroup(size_t index, unsigned group);
  void removeFromGroup(size_t index);
  void toggleGroupCollapsed(unsigned group);
  void ungroup(unsigned group);
  void closeGroup(unsigned group);
  void moveGroupToNewWindow(unsigned group);
  // The menu of the chip of a group (right click).
  void showGroupMenu(unsigned group, POINT screenPoint);
  // The name of a group is edited in place, over its chip.
  void beginGroupRename(unsigned group);
  void endGroupRename(bool apply);
  static LRESULT CALLBACK groupEditProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                        UINT_PTR id, DWORD_PTR data);
  bool isCurrent(const ShellTab *tab) const;
  // The frame services of a tab are for the whole frame when the tab is the
  // active one, or the frame has no other tab, or was never shown.
  bool isFrameOwner(const ShellTab *tab) const;
  size_t indexOfId(unsigned id) const;
  // Index of the pinned Home, TabModel::npos without one.
  size_t homeIndex() const;
  // A Home tab: the pinned Home of the window or a new-tab Home.
  std::unique_ptr<HomeTab> makeHome(bool pinned);
  // Adds the pinned Home, not active, when the window has tabs but no Home.
  void addMissingPinnedHome();
  // Where tab goes in the order of the tabs (TabPlacement.h).
  fsv::shell::TabKind tabKind(const ShellTab *tab) const;
  // Adds tab in its place (newTabIndex()) and shows it, or puts it in the place of
  // the tab with replaceId (0: add). A new session is not "uncovered".
  void insertTab(std::unique_ptr<ShellTab> tab, unsigned replaceId);
  // The active tab changed from old (null: removed): shows the new one and
  // hides old. fresh: the tab is new, not coming back from the shadow.
  void presentActive(ShellTab *old, bool fresh);
  // Takes the tab at index out of the shell and destroys its view; the
  // window goes with the last tab.
  void removeTab(size_t index);
  // Applies the window title of the active tab.
  void applyWindowTitle();
  // Gives the title bar the titles of the tabs and the active one.
  void refreshTabBar();
  // Tooltip of the tab under the pointer when its title is cut.
  void updateTabTooltip();
  // Copies the session menu of the active tab into the system menu.
  void refreshSystemMenu();
  void enterFullscreen(const RECT &monitorRect);
  void exitFullscreen();
  void requestClientSize(int width, int height);
  void openMaximized();
  void showFrame();
  void fitFullscreenFrame(const RECT &rect, HWND zOrder);
  void restoreWindowedFrame();
  // Work area of the monitor that holds m_chromeFullscreenRect (see
  // framedMonitorRect()); the framed window is fitted to it, not applied here
  // while a session is in full screen.
  void refitFramedRect();

  // Title bar.
  LRESULT hitTest(WPARAM wParam, LPARAM lParam);
  // Height of the title bar in pixels, 0 in full screen.
  int titleBarHeight() const;
  // Resize frame of a maximized window that lies outside of the monitor.
  int maximizedFrameThickness() const;
  void layoutTitleBar();
  void createTooltip();
  void updateTooltipRect();
  void invalidateTitleBar();
  void paint();
  void updateDwmFrame();
  // Window button under a non-client hit test code, or TITLE_BAR_NONE.
  static TitleBarPart windowButtonFromHitCode(WPARAM hitCode);
  TitleBarPart partAtClientPoint(LPARAM lParam, size_t *tab = 0) const;
  void trackMouseLeave(bool nonClient);
  void executeTitleBarPart(TitleBarPart part, size_t tab);
  // Modified for FarSightVNC on 2026-12-24: the theme button switches light
  // and dark (saved, applied to every window).
  void toggleTheme();
  void updateThemeTooltip();
  // The menu of the theme button (right click): "Show theme button".
  void showThemeButtonMenu(POINT screenPoint);
  // The menu of a tab (right click): Pin or Unpin (sessions only) and Close.
  void showTabMenu(size_t index, POINT screenPoint);
  // The tab at index is a placeholder: asks the application to connect it
  // (once).
  void connectPlaceholder(size_t index);
  // The content area of a placeholder: its title and how to connect.
  void paintPlaceholder(const ShellTab *tab);
  void focusActiveTab();
  // Frame rectangle for a client area of width x height on the work area of
  // the shell's monitor.
  Rect calculateDefaultSize(int width, int height);

  LogWriter m_logWriter;
  SystemInformation m_sysinf;
  HomeActions *m_home;
  ShellWindows *m_windows;
  // The tab pressed in the strip (its id; 0: none), where, and whether it is
  // being dragged; the window whose strip shows the drop line and where.
  unsigned m_dragTabId;
  POINT m_dragStart;
  bool m_tabDragging;
  ShellWindow *m_dragTarget;
  size_t m_dragInsertion;
  size_t m_dragHovered;
  // Every tab is leaving (mergeInto()): the remaining ones are not shown.
  bool m_releasingAll;
  // The groups of the window, and the group of each chip of the title bar
  // (in the order of the strip).
  std::vector<TabGroup> m_groups;
  std::vector<unsigned> m_barGroups;
  // The field that renames a group (0: none), its group and its colors.
  HWND m_groupEdit;
  unsigned m_groupEditId;
  HFONT m_groupEditFont;
  HBRUSH m_groupEditBrush;
  SettingsActions *m_settingsActions;
  TabModel m_tabs;
  // Tab of the session that is being started, until attachSession(), and
  // the tab it replaces (0: none).
  std::unique_ptr<SessionTab> m_staged;
  unsigned m_stagedReplaceId;
  // Session tabs that left the shell.
  std::vector<std::unique_ptr<ShellTab> > m_retired;
  unsigned m_nextTabId;
  // The Settings tab is owned by m_tabs.
  SettingsTab *m_settings;
  // Tab whose middle button went down, until it is released.
  unsigned m_middleTabId;
  // Focused descendant saved when the shell is deactivated.
  HWND m_lastFocus;
  bool m_destroyed;
  bool m_closingFrame;
  // The user closed the window (WM_CLOSE): it goes with its last tab, even
  // when a session ends after WM_CLOSE returned.
  bool m_closeRequested;
  // The frame has already chosen its initial presentation.
  bool m_sessionWasShown;

  // The session can temporarily hide the tabs and select its own monitor(s).
  bool m_isFullscreen;
  bool m_chromeFullscreen;
  RECT m_chromeFullscreenRect;
  // Placement of the windowed frame (position, size, maximized state), saved
  // when entering full screen and restored when leaving it.
  WINDOWPLACEMENT m_windowedPlacement;
  // Default frame size applied by requestClientSize().
  Rect m_rcNormal;

  WNDPROC m_baseProc;
  // Tooltip of the "+" button and of the cut titles of the tabs (owned by
  // the window), or 0.
  HWND m_tooltip;
  ChromeRenderer m_chrome;
  TitleBar m_titleBar;
  bool m_frameActive;
  bool m_trackingMouse;
  bool m_trackingNcMouse;
};

#endif
