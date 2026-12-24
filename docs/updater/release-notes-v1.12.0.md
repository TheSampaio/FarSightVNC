# FarSightVNC v1.12.0

This is the fifteenth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.11.0**. It adds pinned tabs that come back at the next start, a theme button in the title bar, a way to hide that button and the Connection options row, icons in the context menus and a real round-trip time in the session toolbar.
> - Use **Settings > Updates > Check now** when v1.12.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites, nicknames and `.vnc` files.

## What's new

- **Pinned tabs.** Right-click a session tab and choose **Pin tab** (**Fixar aba** in Portuguese). The tab shrinks to its icon, shows its name as a tooltip, moves right after Home and loses its close button. Pinned tabs keep the order in which you pinned them; new sessions still open after the last session. The middle button does not close a pinned tab. **Close tab** in the same menu closes it, and so does Ctrl+W while Home, Settings or a pinned tab without a session has the keyboard, as in Chrome. **Unpin tab** puts it back as the first tab after the pinned ones. Home has no Pin entry and stays first.
- **Pinned tabs at the next start.** Closing the window keeps the pinned tabs; closing a pinned tab forgets it. At the next start the first Home window shows them again, but they do not connect: a pinned tab connects, with the saved options of that computer, only when you click it. A pinned session that ends (the server closed it and you closed its panel) stays as a pinned tab that you can click to connect again.
- **Theme button.** A sun or moon button right before the minimize button switches between light and dark at once. In Auto it switches to the opposite of the theme on screen. **Settings > Appearance** follows the change while it is open.
- **Hide the theme button or Connection options.** Right-click the theme button, or the empty part of the title bar (it opens the window menu, also Alt+Space), for **Show theme button**. Right-click the connect area of Home (the heading, Connect or the options row) for **Show Connection options**. Both come back in **Settings > Appearance > Customize**.
- **Icons in the context menus.** The menu of a Home card or row (Connect, view-only, favorite, nickname, history) and the monitor, special keys and More menus of a session show Lucide icons that follow the light and dark theme. The menus are still the Windows menus, so the keyboard works as before. The card and row menu also gets **Copy address**.
- **Round-trip time.** The "ms" counter of the session toolbar shows the round-trip time of the connection, for example `12 ms`, in green below 50 ms, yellow below 150 ms and red above, with the tooltip **Round-trip time** (**Latência (ida e volta)**). Windows measures it for the TCP connection (Windows 10 1703 or later) and the viewer reads it once a second. On the same computer or a fast local network it reads `<1 ms`. Without a value it stays `— ms`.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. The round-trip time sends nothing: the viewer reads a counter of the Windows TCP stack (`SIO_TCP_INFO`), so the bytes on the wire are the same as with v1.11.0.
- Restored pinned tabs connect to nothing at start up: no connection, no online probe and no name lookup happens until you click one.
- The new settings live in `HKCU\Software\FarSightVNC\Viewer` (`PinnedTabs`, `ShowThemeButton`, `ShowConnectionOptions`); nothing new is written to the TightVNC key. The theme button stores the theme where Settings > Appearance already stored it.
- The updater protocol, the signed manifest check and `fsvncupdater.exe` are unchanged.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-24:** seven automated test programs passed: viewer-favorites (780 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (171), input-control-test (71) and updater-test (14 suites, 2402 checks). The new checks cover the order of pinned tabs (pin, unpin, new sessions, Settings, restored tabs, a window without Home), the compact tabs of the title bar, the saved list of pinned tabs, the text and color of the round-trip time and the contrast of its colors in both themes. A full rebuild has the same 51 compiler warnings as v1.11.0. The release script checks passed, and the end-to-end install over v1.11.0 passed its 43 checks. Both executables report version `1.12.0`.
- **Against test servers:** a local test server with the TightVNC handshake on 127.0.0.1 saw the same handshake bytes and the same kinds of messages from v1.11.0 and from v1.12.0 during 8 seconds of each session, eight readings of the round-trip time included. The counter showed `<1 ms` in green.
- **Pinned tabs, driven with window messages against three local test servers:** pinning two sessions from the tab menu, the compact tabs after Home, the menu of a pinned tab, a middle click that does not close it, closing the window, the next start with the two pinned tabs and no connection to any server, a click that connected the first one in its tab, **Close tab** that removed the second one from the saved list, and a pinned session whose server went away going back to a pinned tab after the reconnect panel was closed.
- **Screenshots:** pinned tabs, the tab menu, the theme button in light and dark, Settings following it, the right-click menus, Home without the options row, Settings > Appearance > Customize, the context menus with icons in light and dark, in English and Portuguese, and the round-trip time. The registry keys of the viewer were restored byte for byte after the checks.
- **Still to verify:** a real right click with the mouse on the empty part of the title bar (the test opened the same window menu with Alt+Space) and the tooltips of the pinned tabs and of the counter, which need a real pointer; Ctrl+W on a pinned tab, pressed on a real keyboard; the round-trip time over a real network, where it should read more than `<1 ms`; several shell windows with pinned tabs at the same time; Windows 10, DPI scales other than 100 %, a screen reader, and acceptance against an official TightVNC server on a separate computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.12.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- Ctrl+W inside a connected session goes to the remote computer, as every key does; close a pinned session tab from its menu.
- The pinned tabs come back only in the first Home window of a start. With several windows, the saved list is the pinned tabs of every open window at the last change.
- The round-trip time is the one Windows measured for the TCP connection. It follows the traffic of the session, so a paused or idle session can show an older value. Before Windows 10 1703 it stays `— ms`.
- The local user notice and **Block user input** need the FarSight server. The FarSight server is not part of this download.
- Some windows inherited from TightVNC stay in English: File Transfer, the Options dialog, connection information, About, help, the authentication dialog, the system menu of a session and the tray icon menu.
- File Transfer, the update window, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Nicknames, machine names, favorites, pinned tabs and the language are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.12.0.md`
- **Previous release:** `docs/updater/release-notes-v1.11.0.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `third_party/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
