# FarSightVNC v1.14.0

This is the seventeenth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.13.0**. It fixes the window that would not close, makes tabs work like a browser, starts Home clean, rebuilds Settings in the Windows 10 style and, with the FarSight server on the remote computer, adds a chat, a privacy mode that blacks out the remote screen and an easier to find "Block the remote user's keyboard and mouse".
> - Use **Settings > Updates > Check now** when v1.14.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites, nicknames and `.vnc` files.

## What's new

- **The window closes again.** In v1.13.0 the X button, Alt+F4, the taskbar and `WM_CLOSE` left the window open and the program running: closing a window closes all its tabs, and the pinned Home refused to close, so the window never became empty. The window now closes with its last tab, and closing the last window ends the program. A new script, `tools/window-close-test.ps1`, checks it (the v1.13.0 viewer fails it).
- **Tabs work like a browser.** The pinned Home is gone. A window starts with one Home tab, and **+** and Ctrl+T open a new Home tab at the end with the cursor in the address field. Connecting from a Home tab (the field, a card or a recent row) turns that tab into the session; a session from the command line, a `.vnc` file or an incoming connection opens a tab of its own. Closing the only tab of a session turns it back into Home, closing the last Home tab closes the window, and closing the last window ends the program. A tab dragged out takes only itself to the new window, merging a window moves its tabs, and **Move to new window** is grayed for the only tab of a window. Pinned session tabs and tab groups keep working, and a Home tab can now join a group.
- **A clean Home.** Until you change it, Home shows only the address field. Favorites, Recent connections, the status bar and the "Connection options" row start hidden (`ShowHomeFavorites`, `ShowHomeRecent`, `ShowStatusBar` and `ShowConnectionOptions` default to off); turn them on with a right-click on Home or in **Settings > Appearance > Customize**. A value you already saved is kept, and every choice is now stored, so it stays whatever the default becomes.
- **Search always shows its results.** Typing in the address field lists the matching favorites and recent computers, by nickname, name or address, also when those sections are hidden; Favorites says "Nothing matches" when nothing does. Enter still connects to the address you typed.
- **Pages.** The Favorites view shows 24 cards and the Recent view 25 rows at a time, with a page bar ("1-24 of 60", previous, next and the page numbers). Search, filter and sort apply to the whole list, and reordering favorites still works across pages.
- **Settings in the Windows 10 style.** The sections are General, Appearance, Connection, Display, Input, Updates, Advanced (new: the listening port and logging, moved out of General) and About, with Lucide icons. A **Find a setting** box shows only the sections that have every word you type, the pages have larger titles and short descriptions, and the check boxes are drawn as switches. The registry storage is unchanged.
- **Tooltips on the session toolbar.** Every button of the session toolbar and of the full screen bar says what it does, with its shortcut when it has one, in English and Portuguese, in the colors of the theme.

### With the FarSight server on the remote computer

These three need the FarSight server on the remote computer. **They are not offered against TightVNC servers:** with a TightVNC server none of their buttons or menu entries appears and the viewer sends exactly the bytes v1.13.0 sent.

- **Chat.** A **Chat** button (Lucide speech bubble) and a **Chat with the remote user** entry in the **...** menu open a chat panel at the right of the session tab: the messages with the sender and the time, the newest at the bottom, a box to type in and a Send button. Enter sends, Esc closes. Opening the panel opens a small always-on-top chat window on the remote computer, in English or Brazilian Portuguese and light or dark like the Windows settings of the user there; it appears without taking the keyboard, and the user can type an answer. A message that arrives while your panel is closed puts a red counter on the Chat button and a dot on the tab, and the taskbar button flashes when the viewer is in the background. Messages are plain text (no markup is ever interpreted), at most 4096 bytes, with control characters removed. Nothing is saved on either side: the panel is cleared when the connection ends, and the remote window when the last chat session ends. View-only sessions can chat too. With several viewers, every message goes to the one chat window of the remote user, and what the user types goes to every viewer that has the chat.
- **Privacy mode.** A toggle with the Lucide crossed-out eye (and **Privacy mode** in the **...** menu) blacks out every monitor of the remote computer, with the line "This computer is being serviced remotely", while you keep seeing and using the real desktop. The black windows are excluded from screen capture (`SetWindowDisplayAffinity` with `WDA_EXCLUDEFROMCAPTURE`), so the server still captures the desktop below them. While privacy mode is on, the keyboard and mouse of the remote computer are blocked too, like RustDesk does, so nobody acts blindly on a black screen; your input still passes. The button is pressed only when the server confirms. Privacy mode ends when you click the button again, when the connection ends, 15 seconds after the viewer stops renewing it (it renews every 5 seconds), and when the server process ends. It needs Windows 10 version 2004 or later on the remote computer; when the server refuses (older Windows, a mirror driver capture that would show the black screen, a view-only session or an error), the viewer shows the reason.
- **Block the remote user's keyboard and mouse.** The lock button of v1.11.0 now says what it does ("Block the remote user's keyboard and mouse", "Unblock ..." while it is on), keeps its accent color while pressed, and is also in the **...** menu.

## Security

- Existing TightVNC servers see the same RFB protocol, authentication and encodings. The chat and privacy mode are new optional capabilities with the FarSight vendor signature `FSVC`: chat `CHAT_MESSAGE` (client `0xFC000404`, server `0xFC000403`) and privacy mode `PRIVACY_REQUEST` (client `0xFC000405`) and `PRIVACY_STATE` (server `0xFC000404`). The viewer uses them only when the server announced both messages of a capability, and the server never sends them to a viewer that did not ask first. The wire format is documented in `libs/rfb/MsgDefs.h`.
- The FarSight server offers privacy mode only to sessions that are not view-only, keeps it per session, and lets it go with the session, without renewal for 15 s, or with its process. The black screen is never left behind by a viewer that vanished. Ctrl+Alt+Del still reaches Windows on the remote computer: no program can block it.
- Chat text is checked on both sides: strict UTF-8, at most 4096 bytes (a longer message ends the connection), control characters, bidirectional overrides and the byte order mark removed, and it is drawn as plain text.
- The new viewer settings are unchanged from v1.13.0 apart from the new Home defaults; nothing new is written to the TightVNC key, and the chat is never stored.
- The updater protocol, the signed manifest check and `fsvncupdater.exe` are unchanged.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-30:** eight automated test programs passed: viewer-favorites (947 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (185), input-control-test (71), the new session-assist-test (101) and updater-test (14 suites, 2412 checks), plus server-identity-test and the scan of the server binaries. session-assist-test covers the chat text rules (UTF-8, cleaning, the 4096-byte cut), the decisions of the chat and privacy mode sessions of the server (nothing sent before the viewer asks, the 15 s lease, view-only refusal, the keyboard and mouse lock taken and released with privacy mode, release when the session ends) and the real viewer core against an in-memory TightVNC-style server. A full rebuild has the same 51 compiler warnings as v1.13.0. The signed assets were accepted by the production staging path (`--stage-local`) over 1.13.0. Both executables report version `1.14.0`.
- **TightVNC compatibility:** against an in-memory TightVNC server the handshake bytes are the same as those of the v1.13.0 viewer and no `0xFC0004xx` message is sent, also when chat, privacy mode or the lock are asked for. Against a local fake TightVNC server the published v1.13.0 viewer and this one sent the same handshake bytes and the same message types, with no FarSight message, even when the chat, privacy and lock commands were posted to the session; no chat, privacy or lock button appeared.
- **Against the FarSight server built from this tree, run as an application on 127.0.0.1 (never as a service):** a message typed in the chat panel of the viewer appeared in the chat window of the server, the answer typed there came back to the panel, and the window was gone when the viewer left. Privacy mode, turned on for about two seconds each time, put one black window on the monitor (visible, topmost, click-through, display affinity `WDA_EXCLUDEFROMCAPTURE`); with desktop duplication and with GDI capture, a red window opened under the black screen showed up in the frame the server sent, so the capture reads the desktop below it. The black screen went away when privacy mode was turned off from the viewer, when the viewer disconnected and when the server process was killed, and the server log shows the keyboard and mouse locked and released with it.
- **Viewer with a local fake FarSight server:** the chat panel with messages both ways, the unread counter on the Chat button and the dot on the tab, the privacy and lock buttons pressed with the accent color, the renewals every 5 s, the "..." menu with the three entries and the refusal message for an old Windows. `tools/window-close-test.ps1` passed all seven cases.
- **Screenshots:** the chat panel and the server chat window in light and dark, English and Portuguese, the toolbar with the lock and privacy buttons off and on, their tooltips and the "..." menu. The registry keys of the viewer were restored byte for byte after every check.
- **Not verified:** the end-to-end install over v1.13.0, because a FarSightVNC viewer was running on the test machine and the script refuses to start while one is open; the FarSight server as a Windows service, so the chat window and the black screen through the desktop server (`ASSIST_*` requests over the pipe, the re-send after the desktop server restarts, the language and theme read under the SYSTEM account) were built but not run; the look of the black screen and its message on a physical monitor (a screenshot cannot show it, by design); several monitors and a monitor change while privacy mode is on; the mirror driver refusal on a machine that has the driver; Windows older than 10 version 2004; a real network and a remote machine; the chat window with a screen reader; real typing in the chat boxes (text was set with window messages); the lease expiry with a real viewer that hangs (covered only by the unit tests).

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.14.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- Chat, privacy mode and the keyboard and mouse lock need the FarSight server on the remote computer; the FarSight server is not part of this ZIP. Against a TightVNC server these features are not offered.
- Privacy mode needs Windows 10 version 2004 or later on the remote computer and is refused with the mirror driver capture. The remote user can still press Ctrl+Alt+Del.
- With several viewers on one FarSight server, the chat window of the remote user mixes the messages of all of them, each shown as "Technician".
- Chat messages, tab groups and windows made by dragging tabs are not kept for the next start. Pinned tabs still come back only in the first window.
- The Settings tab and a session that is reconnecting cannot move to another window.
- The file transfer runs one operation at a time, as in TightVNC, and its error messages stay in English.
- Some windows inherited from TightVNC stay in English: the Options dialog, connection information, About, help, the authentication dialog, the system menu of a session and the tray icon menu.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Nicknames, machine names, favorites, their order, pinned tabs, the Home settings and the language are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.14.0.md`
- **Previous release:** `docs/updater/release-notes-v1.13.0.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `third_party/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
