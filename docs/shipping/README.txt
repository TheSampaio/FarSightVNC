FarSightVNC Viewer v1.15.2
=========================

VNC client for Windows based on TightVNC Viewer 2.8.90.
License: GNU GPL version 2 or later (see LICENSE.txt).
Date: 2026-12-31 - branch develop.


Pinned favorites on Home, local shortcut capture and a button to release
the keyboard to the local computer (v1.3.0a). Print Screen is local by
default and configurable. Optional Ctrl+V file paste requires FarSightVNC
support on both ends; it stays dormant with existing TightVNC servers.
Security fixes in file transfer, and a switch for it (v1.4.0a).
Browser-style tabs and the new look in every window, the password prompt
included (v1.5.0a). Single window with the FarSightVNC identity, a new
start page and panels inside the window (v1.6.0a). Everything from earlier
versions is retained. See CHANGES IN v1.15.2 below.


*** BREAKING CHANGE in v1.0.0a (still applies) ***
The program is now fsvncviewer.exe, at the root of the folder. It is
64-bit only (Windows 10/11 64-bit): the 32-bit version is no longer provided.
Update shortcuts and scripts that pointed to FarSightVNC.exe or
tvnviewer.exe. Settings, .vnc files and command-line options are unchanged.


HOW TO USE
----------
Requires 64-bit Windows 10 or 11.

No installation needed: open fsvncviewer.exe, enter the server address
(e.g. 192.168.1.20::5900) and connect.

Folder layout (flat; keep the files together, the updater relies on it):
  fsvncviewer.exe, fsvncupdater.exe
  LEIAME.txt, LICENSE.txt, README.txt

Command line (examples):
  fsvncviewer.exe 192.168.1.20::5900
  fsvncviewer.exe -renderer=gpu 192.168.1.20::5900


COMPATIBILITY
-------------
Works with existing TightVNC servers with no change on the server side. The
protocol, authentication, encodings, .vnc files and the settings stored in
the registry are unchanged.

Chat, privacy mode (black screen), "Block the remote user's keyboard and
mouse", the local user notice and file paste with Ctrl+V only work when the
remote computer runs the FarSight server. With a TightVNC server their
buttons do not appear and the viewer sends exactly what it sent before.


UPDATES (new in v1.0.0a)
------------------------
Using the viewer as a portable program still works without the updater: you
can ignore it and keep the files where they are.

- Check for Updates... is in the tray menu, in the window system menu (click
  the icon at the left of the title bar) and in the About dialog.
- The automatic check (once a day, at most) is optional: it is a check box in
  the update dialog. Pre-release versions (alpha/beta) are an opt-in there too.
- When an update exists, the dialog shows the release notes and offers:
  Download and Install, Remind Me Later or Skip This Version.
- The update is installed only after ALL FarSightVNC windows are closed.
  Sessions in progress are never interrupted. Your .vnc files and other files
  in the folder are not touched.
- Administrator permission is requested only if the folder is protected (for
  example under C:\Program Files).
- Every download is verified with a digital signature (ECDSA P-256) before it
  is installed. An update that fails the check is discarded. If the
  installation fails, the previous version is restored.
- To disable the update check for all users, an administrator can set the
  DWORD DisableUpdateCheck = 1 in
  HKLM\SOFTWARE\Policies\FarSightVNC\Viewer\Updater
- Manual update (always possible): download the zip from
  https://github.com/TheSampaio/FarSightVNC/releases and extract it over the
  old folder.
- Privacy: the only request is to GitHub, and the only information sent is the
  program version in the User-Agent. There is no telemetry.
- v0.2.1a and older do not have the updater: update them manually once. Because
  v1.0.0a changes the file names and the folder layout, extract it into a NEW
  folder (do not extract it over the old x64\ and Win32\ folders, which can then
  be deleted).
- Where the update is installed: always the folder of the running
  fsvncviewer.exe. If that folder contains LICENSE.txt (the extracted
  package), all five files are updated. If it does not (for example a lone
  fsvncviewer.exe moved to a folder shared with other programs), only
  fsvncviewer.exe and fsvncupdater.exe are replaced or added; no document
  (README.txt, ...) is ever written there, so a README.txt of your own stays
  as it is.


CHANGES IN v1.15.2
------------------
- The update window stays centered as it expands and shrinks.
- This release also includes the wider Home, collapsible sidebar,
  tab pinning and snapping, and the improved session chat.


CHANGES IN v1.15.1
------------------
- The session toolbar shows a filled star as soon as a saved favorite opens.


CHANGES IN v1.15.0
------------------
- Home shows Favorites, Recent Connections and the status bar by default.
  The sidebar collapses, and connection options are in Settings.
- Right-click a session or Home tab to pin it, detach it, or place it in
  a screen corner. Use Win+Z for Windows 11 Snap Layouts.
- Chat opens beside the session with an animated entrance when enabled
  in Windows. It requires a FarSightVNC Server that supports chat.


CHANGES IN v1.14.0
------------------
- Closing the window works again. In v1.13.0 the X button, Alt+F4 and the
  taskbar left the window open and the program running, because the
  pinned Home refused to close.
- Tabs work like a browser and the pinned Home is gone. A window starts
  with one Home tab. "+" and Ctrl+T open a new Home tab at the end.
  Connecting from a Home tab turns that tab into the session. Closing the
  only tab of a session turns it back into Home, closing the last Home tab
  closes the window, and closing the last window ends the program. A tab
  dragged out to a new window takes only itself there. "Move to new
  window" is grayed for the only tab of a window.
- A clean Home. Until you change it, Home shows only the address field:
  Favorites, Recent connections, the status bar and the "Connection
  options" row are off (turn them on with a right-click on Home, or in
  Settings > Appearance > Customize). A choice you already made is kept.
- Typing in the address field always lists the matching favorites and
  recent computers, even when those sections are hidden.
- Long lists come in pages: 24 favorite cards or 25 recent rows per page,
  with a page bar under the list.
- Settings in the style of Windows 10: General, Appearance, Connection,
  Display, Input, Updates, Advanced (listening port and logging, moved
  from General) and About, a "Find a setting" box and switches instead of
  check boxes. Your settings are stored as before.
- Every button of the session toolbar and of the full screen bar has a
  tooltip that says what it does.
- With the FarSight server on the remote computer only (nothing of this
  appears with a TightVNC server):
  - Chat. The Chat button (a speech bubble) opens a chat panel at the
    right of the session: messages with the sender and the time, a box to
    type in, Enter sends. On the remote computer a small chat window
    appears on top of the other windows, in English or Portuguese and
    light or dark like Windows there, and the user can answer. A message
    that arrives while the panel is closed puts a red counter on the
    button and a dot on the tab. Nothing is saved: the chat is cleared
    when the session ends. View-only sessions can chat too.
  - Privacy mode. The crossed-out eye blacks out the monitors of the
    remote computer, with the message "This computer is being serviced
    remotely", while you keep seeing the real desktop. Its keyboard and
    mouse are blocked at the same time. It ends when you click the button
    again, when the connection ends, or 15 seconds after the viewer stops
    renewing it. It needs Windows 10 version 2004 or later on the remote
    computer; when it cannot be used, the viewer says why. Ctrl+Alt+Del
    still works there (Windows does not let a program block it).
  - "Block the remote user's keyboard and mouse": the lock button now says
    so, and the "..." menu has it too, with Chat and Privacy mode.


CHANGES IN v1.13.0
------------------
- Ctrl+C and Ctrl+V work all the time again. The cause: the session
  window joined the old Windows clipboard viewer chain
  (SetClipboardViewer) and never left it (ChangeClipboardChain). When the
  newest tab closed or reconnected, the other tabs stopped getting the
  copies. A hidden tab also threw away whatever was copied. Each session
  now listens to the clipboard on its own (AddClipboardFormatListener),
  and a hidden tab keeps the copy and sends it when it is shown again.
  What goes to the server has not changed.
- One pinned Home per window, always the first tab, with a pin where the
  "x" would be. It does not close. "+" and Ctrl+T on a session tab open a
  "New tab" (an ordinary Home that closes) after the sessions, and
  connecting from it turns that tab into the session. A window opened
  from the command line or a .vnc file also gets its Home behind the
  session. (Replaced in v1.14.0: tabs now work like a browser.)
- Customize Home: right-click Home, or use Settings > Appearance >
  Customize, to hide Favorites, Recent connections, the status bar and the
  Favorites, Recent and Listening Mode entries of the side panel.
- Favorites can be reordered by dragging a card, with Alt+arrows or from
  the card menu. The filter menu sorts by custom order, name or last
  connection.
- The address field of Home also searches: what you type filters the
  favorites and the recent connections by nickname, name or address.
  Enter still connects to the typed address.
- New file transfer. The old TightVNC window is replaced by a two-pane
  file manager in the FarSightVNC style: "This PC" and "Remote PC" side by
  side, a path bar with clickable folders (click its empty part, or
  Ctrl+L, to type a path), back, up, refresh and new folder buttons, Name,
  Size and Modified columns that sort, Windows icons, several items at a
  time, dragging from one side to the other (and from Explorer to the
  remote pane), a context menu with icons and the Send and Receive arrows
  in the middle. Transfers go into a list below and run one after the
  other, each with its progress, speed, time left, a cancel button and the
  errors of the server. Keyboard: Tab switches sides, Enter opens,
  Backspace goes up, F2 renames, F5 refreshes, Del deletes (it asks
  first), Ctrl+Right sends and Ctrl+Left receives. The protocol is the
  same, so it works with the TightVNC servers you already have.
- Tabs between windows, as in a browser. Drag a session tab out of the
  tab bar (or choose "Move to new window" in the tab menu) and it becomes
  a window of its own, with its own Home. Drag it onto the tab bar of
  another window, or use "Move to window", to join that window. The
  session does not reconnect: the connection, the clipboard and the
  keyboard carry on. "Merge this window into" moves every tab to another
  window; the extra Home is removed and the target keeps its own.
  (Since v1.14.0 a new window holds only the moved tab, with no Home.)
- Tab groups. In the tab menu: "Add to new group", "Add to group" and
  "Remove from group". A group has a name and a color. Click the group
  label to collapse or expand it; right-click it to rename it, change its
  color, move the group to a new window, ungroup it or close it. Home and
  pinned tabs are never grouped. Groups are not kept for the next time
  the program starts.


CHANGES IN v1.12.0
------------------
- Pinned tabs, like a browser. Right-click a session tab and choose "Pin
  tab". It becomes small (only the icon; the name shows when you point at
  it), moves right after Home and loses its "x". The middle button does
  not close a pinned tab; "Close tab" in the same menu and Ctrl+W do, as
  in Chrome. "Unpin tab" makes it a normal tab again.
- Pinned tabs come back the next time FarSightVNC starts, but they do not
  connect by themselves: each one connects only when you click it.
  Closing the window keeps the pinned tabs; closing a pinned tab forgets
  it.
- A theme button (sun/moon) in the title bar, before minimize, switches
  between light and dark at once. In Automatic it goes to the opposite of
  the theme on screen. Settings > Appearance follows.
- Customize. Right-click the theme button (or the empty part of the title
  bar) to hide the theme button; right-click the connect area of Home to
  hide "Connection options". Both come back in Settings > Appearance >
  Customize.
- Icons in the context menus: the menu of a card or a row of Home (which
  gained "Copy address") and the menus of the session toolbar.
- The "ms" counter of the session toolbar now shows the round-trip time
  of the connection, measured by Windows itself (Windows 10 1703 or
  later), in green, yellow or red. Nothing more is sent to the server, so
  it works the same with a TightVNC server. On the same computer or a fast
  local network it reads "<1 ms".


CHANGES IN v1.11.0
------------------
- Tabs in order. The FarSightVNC (Home) tab is always the first one and
  there is only one; each connection opens a new tab after the sessions
  that are already open. Ctrl+T and the "+" button show Home instead of
  opening another one. Before, the tabs could read Home, session, Home,
  session.
- A favorite star in the session toolbar adds the connected computer to
  the favorites or removes it. Home and the star follow each other both
  ways, and the same computer written another way (nds-004, NDS-004:0,
  nds-004::5900) stays one favorite.
- With the FarSightVNC server (not with TightVNC):
  - the notice "The local user is using this computer" in the session
    toolbar while the server ignores your keyboard and mouse because the
    person at the remote computer is using it (local input priority, now
    on by default in the FarSightVNC server, 3 seconds);
  - a "Block user input" button (padlock) that locks the physical keyboard
    and mouse of the remote computer while you work. Your own keyboard and
    mouse keep working. The server releases the lock when you click again,
    when the session ends and when the viewer stops answering for 15
    seconds.
- With a TightVNC server none of this appears and the connection is the
  same as before. To give the person at the machine priority on a TightVNC
  server as well, turn on "Local input priority" in the TightVNC server
  settings.


CHANGES IN v1.10.0
------------------
- The interface in Brazilian Portuguese. Settings > General has a Language
  option: Automatic (follows the Windows display language), English or
  Portugues (Brasil). The change applies at once. A few legacy windows
  inherited from TightVNC stay in English.
- Search by nickname on Home. The search box now filters the recent
  connections table too and finds any computer of the history, not only the
  five most recent. It searches by nickname, name or address. The menu of a
  card or a row has "Set nickname..." (or "Edit nickname..." and "Remove
  nickname").
- A larger Home page: the cards, texts, table, address field, Connect
  button and side panel are about 1.3 times larger. The side panel is 255
  pixels wide (at 100% scaling), a little wider than the FarSightVNC tab.
- A new update window, in the light and dark themes: the installed and the
  new version side by side, the release notes, the download, verify and
  install steps with a progress bar, and the Update now, Later, View release
  and Skip this version buttons. After an error, Try again.
- Settings > Updates shows the channel of the installed version, the last
  check in the Windows date format and a button for the releases page.

CHANGES IN v1.9.0
-----------------
- New Home design. A side panel in neutral colors holds Home, Favorites,
  Recent, Settings and, at the bottom, Listening Mode with a switch. A
  status bar shows the version (click it to open Settings > Updates) and,
  while listening mode is on, the port it listens on.
- Home shows your favorites as cards with their online status, a play
  button that connects and a menu. A search box and an All / Online /
  Offline filter sit above them.
- Home also shows the five most recent connections in a table: name,
  address, last connection and status. Click Name or Last Connected to
  sort. "See All" opens the full list.
- Favorites and Recent in the side panel show the full lists, with search
  and filter, in the same tab.
- The Connect button is always blue. With an empty address it puts the
  cursor in the address field.
- Tabs show an icon: the logo on the Home tab, now named FarSightVNC, and a
  monitor on session tabs. Every tab has its own close button.
- New light and dark colors. Text keeps a contrast of at least 4.5:1.

CHANGES IN v1.8.0
-----------------
- The window opens inside the work area and no longer covers the Windows
  taskbar. With the taskbar set to auto-hide, it still appears when you
  move the pointer to the screen edge.
- Connecting from Home opens the session in a new tab to the right of the
  Home tab, which stays open. Closing a session makes Home the active tab.
- Inactive tabs have a background of their own and no longer blend into
  the title bar.
- The same computer is listed once in Favorites and Recent, even when
  written with different letter case or with the default port (nds-004,
  NDS-004:5900).
- The "Version" row of the Home sidebar opens Settings > Updates.
- The computer name is also shown when you connect by IP address: it comes
  from the server (TightVNC sends the computer name) or, without it, from a
  reverse DNS lookup done in the background at most once a day. It appears
  on the cards, in the tab title and in the connecting and password panels.
- Entering full screen no longer shows the warning about how to leave it.
  Ctrl+Alt+Shift+F and the full screen toolbar still work.

CHANGES IN v1.7.0
-----------------
- The viewer opens in full screen with the tabs visible. Closing the
  last connection brings you back to Home.
- Home fits four computer cards per row at 1920 x 1080 and 100% or 125%
  Windows display scaling.
- Open a computer card menu to rename it or start a view-only session.
  View-only blocks keyboard, mouse and clipboard for that session.
- Open Settings from the Home sidebar to use its own tab.
- File Transfer has a resizable window with local and remote lists,
  Send and Receive actions, folder navigation, progress and activity.

CHANGES IN v1.6.0a (single window, with the FarSightVNC look)
-------------------------------------------------------------
- New look with the FarSightVNC identity: a blue sidebar with the logo and
  the brand blue accent, in both the Light and Dark themes.
- New start page (Home): a sidebar with Home, listening mode, Settings and
  the version; an address field with the Connect button; and a grid of
  Favorites and Recent cards with an editable label, a menu (the three
  dots) and a relative "last connected" time.
- Online status: each card shows whether the computer answers. The option
  is under Settings > General and is on by default. It is only a port
  probe (a connection that closes at once, nothing sent); turn it off if
  you do not want the viewer to query saved addresses.
- Addresses are shown as host:port. In the Home field, "host:N" with N
  below 100 is the display number and N of 100 or more is the port. The
  command line and .vnc files work as before (host::port).
- Panels inside the window instead of loose windows: password (with the
  wrong-password error on the same screen), connection options (on Home
  and, in a session, in a drawer on the right), connecting and reconnect
  with a countdown, and a disconnection or connection error explained in
  the tab itself.
- The known issue of v1.5.0a (a reconnecting tab showing what the previous
  tab left on screen) is fixed.
- Still separate windows: file transfer, update, help, the full screen
  notice, connection info and several Windows message boxes, which do not
  follow the theme yet.

Nothing changes about how you connect to the TightVNC servers you already
have.


CHANGES IN v1.5.0a (tabs and the new look of the dialogs)
--------------------------------------------------------
- Tabs: several connections in one window, like a browser. The "+" next to
  the tabs opens a new tab on the start page. Click a tab to switch to it.
  The tab's "x" or the middle mouse button closes it. Ctrl+N still opens a
  new window.
- A session in a tab that is not in front stays connected but does not get
  the keyboard. If its connection drops and you stop reconnecting, the tab
  goes back to the start page in the same place.
- On the start page and in Settings: Ctrl+T opens a tab, Ctrl+W closes the
  current one, and Ctrl+Tab / Ctrl+Shift+Tab switch tabs. Inside a session
  these keys go to the remote computer like any other key.
- In listening mode, an incoming connection opens as a tab in the window
  you used last.
- The password prompt has a new design: it shows the server address and
  has a "Show password" option.
- The other windows that still looked like old TightVNC now follow the
  Light/Dark theme: reconnection, the full screen notice, file paste,
  command line help, connection options and file transfer.
- Known issue: when you open a tab that is trying to reconnect, the remote
  screen area may show what the previous tab left on screen. It is only
  visual and goes away when the session is back.

Nothing changes about how you connect to the TightVNC servers you already
have.


CHANGES IN v1.4.0a (file transfer security)
-------------------------------------------
This is a security release. It fixes problems found in a code audit, the
most serious of them in file transfer. Nothing changes about how you
connect to the TightVNC servers you already have.

- File transfer now asks once per session, the first time you use it.
  Under Settings > Input > Restrictions you choose between asking (the
  default), always allowing, or never allowing. With "never" the viewer
  does not even announce the feature to the server, and the connection is
  normal in every other way.
- The same question covers pasting files with Ctrl+V, because it uses the
  same transfer underneath. If you answer no, Ctrl+V goes through to the
  remote program as usual.
- When downloading, the name of each file the server sends is now checked.
  A name that would place the file outside the folder you chose is refused
  and logged. Before, a hostile or compromised server could write outside
  that folder, including into your Windows startup folder, with no prompt
  at all.
- Downloading over an existing file now has Skip as the default button
  instead of Overwrite, so a stray Enter cannot destroy a file of yours.
- If a download target is a folder that already exists, the download fails
  with a clear error instead of the folder being deleted. If it is a
  junction, it is refused.
- Malformed data from the server now ends the session with a message,
  instead of the viewer carrying on and reading the stream out of step.
  Just reconnect.

What this release does NOT do: it adds no encryption. The VNC protocol
used with TightVNC servers still has no encryption and no server
authentication. On an untrusted network, use a VPN or an SSH tunnel.

CHANGES IN v1.3.0a (local keyboard, favorites and optional file paste)
--------------------------------------------------------------------
- Favorites stay fixed; only recent connections scroll.
- Add key captures key-down before ordinary Windows hotkey handling. For a
  screenshot on Numpad Minus, add that exact key in Settings > Input > Local
  shortcuts; it is different from the regular minus key.
- Release keyboard in the session toolbar, full-screen toolbar and menus
  hands the keyboard to local Windows, including modifiers. Click again to
  type remotely. Held remote keys are released when switching.
- Print Screen is a local, editable entry by default. Remove it from the
  list to send it remotely. Use Release keyboard for local combinations.
- File/folder paste requires the FSVC capability advertised by the server.
  Files are staged and the remote clipboard confirmed before Ctrl+V is sent.
  A handshake timeout/cancellation requires reconnecting before retrying,
  because the protocol has no request identifier.
- Existing TightVNC servers do not offer FSVC clipboard file paste. Normal
  Ctrl+V is preserved there. Only the viewer and updater are distributed,
  without a VNC server or service.
- Per-user installer sources are in the repository; Setup still needs its
  own compilation and validation. The portable zip layout is unchanged.

CHANGES IN v1.2.1a (bug fixes and in-app updater)
-------------------------------------------------
- Install updates from inside the viewer: the update window shows the version
  and the release notes, with Install Update, Skip This Version and Remind Me
  Later. After the download is verified you choose Restart and Install Now or
  Install When I Close FarSightVNC. The updater then starts the viewer again
  and the next start tells you once that the update was applied. Nothing is
  installed without your confirmation; a failed install restores the previous
  version.
- Release notes are shown formatted (headings, bold, italic, lists, links,
  code), in the Light and Dark themes. Only https links are clickable.
- Automatic update checks: on start and every 30 minutes while the viewer
  stays open, but GitHub is asked at most once every 24 hours. A manual check
  always works.
- Local shortcuts (Settings > Input): keys you list there, such as Numpad
  Minus, are never sent to the remote computer and reach Windows and your
  local tools, for example a screenshot program. Print Screen stays local as
  before.
- Home screen: only the list of recent connections scrolls; the address
  field, Connect and the Options and Listen row stay in place.
- Fix: the remote Ctrl key no longer gets stuck (a key held while the
  keyboard hook was re-armed lost its key-up).
- Fix: update notices are no longer hidden behind other windows; in full
  screen they wait until you leave full screen.
- Fix: update checks no longer happen only once per start.
- The updater refuses repeated or conflicting command-line options and never
  restarts the viewer from an elevated process.
- Updating from v1.2.0a or older runs the old updater, so the viewer may not
  restart by itself after that one update.
- Protocol, server side, .vnc files and command-line options are unchanged.
  Tests (x64 Release): keyboard 519/0, input queue 39/0, favorites 121/0,
  updater 2384/0, keyboard end-to-end 42/42, release scripts 31/31.


CHANGES IN v1.2.0a (new interface, phase 2: themes and icons)
------------------------------------------------------------
- The Auto, Light and Dark themes of Settings > Appearance really work now.
  Auto follows the Windows app theme and changes with it, right away.
- The dark theme covers the whole window: title bar, Home screen, Settings,
  session toolbar, full screen bar, fields, lists and the window border.
- Switching the theme repaints every open viewer window at once, with no need
  to close and reopen the program.
- The icon in the top left corner of the window is now the application icon,
  in place of the placeholder square.
- Nothing else changed: protocol, server side, updater, .vnc files, command
  line options and saved settings are the same as in v1.1.0a.


CHANGES IN v1.1.0a (new interface, phase 1: layout)
---------------------------------------------------
- New window: its own title bar with the session tab, a Settings button and
  the Windows 11 Snap Layouts on the maximize button.
- New Home screen when you open the viewer (address, recent and favorite
  computers, listening mode); it replaces the old login dialog.
- New "+" button after the tab (or Ctrl+N): opens a new window on Home.
- New Settings page inside the window (Appearance, Connection, Input,
  Display, General, Updates, About); it replaces the old configuration and
  about dialogs.
- New session toolbar and a floating full screen bar. Full screen now stays
  above the taskbar and other windows.
- The remote screen always fits the window (aspect ratio kept), with no
  scroll bars. The -scale= option is ignored.
- First Lucide icon (see THIRD-PARTY NOTICES). The Appearance setting
  (Auto/Light/Dark) is saved, but the themes come in a later version.
- Includes the keyboard fixes of v1.0.1a. Protocol, server side, updater and
  saved settings are unchanged.


CHANGES IN v1.0.1a (keyboard fixes)
-----------------------------------
- Fixed: Ctrl, Alt and Win pressed in another window and released in the
  viewer stayed "stuck" (on the local Windows and on the server), and Ctrl+C /
  Ctrl+V (for example on an ABNT2 keyboard) were sent as Ctrl+Alt+C. A key is
  now released on the same path that pressed it.
- Fixed: the Print Screen key (also Alt+Print Screen) now stays on the local
  machine, so screenshots and the Windows Snipping Tool work while the viewer
  has focus. It is no longer sent to the server.
- Nothing else changed: protocol, server side, updater and saved settings are
  the same as v1.0.0a.


CHANGES IN v1.0.0a (first public release with the updater)
-----------------------------------------------------------
- BREAKING: the executable is now fsvncviewer.exe (it was tvnviewer.exe), at
  the root of the folder. Only 64-bit Windows 10/11 is supported: the 32-bit
  version (Win32\) is no longer provided. Update shortcuts and scripts. The
  command-line options, .vnc files and settings stored in the registry are
  unchanged.
- New: optional, portable auto-updater (see UPDATES above). New file
  fsvncupdater.exe next to fsvncviewer.exe (keep it in the same folder).
- The package is flat: fsvncviewer.exe, fsvncupdater.exe, LEIAME.txt,
  LICENSE.txt and README.txt, with no sub-folders.
- The VNC protocol, the server side and the saved settings are unchanged.
- (v0.3.0a was an internal build that was never published.)


CHANGES IN v0.2.1a
------------------
- The application name shown by Windows (e.g. in Task Manager) is now just
  "FarSightVNC", without "(based on TightVNC Viewer)". The About dialog still
  credits TightVNC 2.8.90, as the license requires.


CHANGES IN v0.2.0a (since v0.1.1a)
----------------------------------
Security fixes (protection against servers that send invalid or malicious
data):
- Huge desktop name at connection start: now truncated to 64 KiB.
  Previously, a 4 GiB length crashed the viewer.
- ZRLE decoder: every pixel write is checked against the buffer bounds
  (a latent flaw that the current viewer could not reach).
- 0x0 screen sent by the server: the viewer froze at 100% CPU (a flaw
  inherited from TightVNC). Fixed.

Technical base (no visible change for users):
- All code compiles as C++20.
- Third-party libraries moved to vendor\; build output in build\bin and
  build\obj.
- Experimental CMake build (the official build is still Visual Studio).


VERIFIED IN THIS VERSION
------------------------
- The repository report docs/reports/continuidade-codex-2026-11-16.md records
  current build/test results separately from historical tests.
- The fake clipboard server exercises the real RFB core over in-memory pipes;
  it does not upload files or set CF_HDROP on a remote Windows machine.


NOT YET VERIFIED
----------------
- Download/install of this version over a real network and the UAC prompt
  for protected folders.
- Connection to a real TightVNC server in this version.
- Full file paste with actual upload and the remote Windows clipboard.
- Lightshot on the friend's physical ABNT2 keyboard using Numpad Minus.
- Setup compilation and install/uninstall in a disposable account or VM.
- Use on a real network (outside 127.0.0.1) and with servers other than
  TightVNC.
- Real typing on a physical keyboard and real mouse use in this version
  (the tests are automated).
- Windows 10 (the interface was tested on Windows 11), a real DPI change
  while the window is open, several monitors, and screen readers.

This is an alpha release: try it on one machine first before wider use.

THIRD-PARTY NOTICES
-------------------
Icons: Lucide (https://lucide.dev), lucide-static 0.468.0, used under the ISC
License, which includes portions from Feather (MIT). Notice of the Lucide
LICENSE file, kept as is (also in Settings > About):

ISC License

Copyright (c) for portions of Lucide are held by Cole Bemis 2013-2022 as part of Feather (MIT). All other copyright (c) for Lucide are held by Lucide Contributors 2022.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

Full history: MODIFICATIONS.md in the repository.
