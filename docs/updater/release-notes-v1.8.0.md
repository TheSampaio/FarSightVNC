# FarSightVNC v1.8.0

This is the eleventh numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.7.0**. It fixes the window covering the taskbar, keeps Home open when you connect, and shows the name of the computer even when you connect by IP address.
> - Use **Settings > Updates > Check for Updates** when v1.8.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites and `.vnc` files.

## What's new

- **The Home version opens Updates.** The **Version** row at the bottom of the Home sidebar is now a button. It opens Settings on the Updates section, or switches an open Settings tab to it.
- **The computer name shows even when you connect by IP.** The viewer keeps the name that the server sends when a session starts (TightVNC servers send the computer name). For an IP address without that name, it asks the reverse DNS in the background, at most once a day. The name appears as the card title, in the tab title (`NDS-004 (192.168.0.10)`) and in the connecting, password and reconnect panels. A nickname still comes first, and the card then shows the machine name before the address.
- **A session opens in its own tab.** Connecting from Home opens a new tab to the right of the Home tab, and Home stays open. Connect again and you get another tab. When a session closes, Home becomes the active tab.
- **Inactive tabs have their own background.** They no longer blend into the title bar. The light and dark themes both have the new colors.
- **Full screen starts without a warning.** The "Entering Full-Screen Mode" message and its check box are gone. Ctrl+Alt+Shift+F and the full screen toolbar still work.

## Fixes

- **The window no longer covers the taskbar.** v1.7.0 opened over the whole monitor. The window now fills the work area, so the taskbar stays visible. If the taskbar is set to auto-hide, the window leaves 2 pixels at that edge and the taskbar still appears when you move the pointer there. The window follows changes to the taskbar and the display. Full screen in a session still covers the whole monitor, and leaving it returns to the framed window.
- **One computer is listed once.** `nds-004` and `NDS-004:5900` showed up as two cards with the same star and nickname. Favorites and Recent now treat the same host name and port as one computer, with or without the default port. Adding a connection replaces the old entry and moves it to the top.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. The machine name uses a field that every RFB server already sends. The viewer writes nothing to the TightVNC registry key for it.
- The reverse DNS lookup sends the IP address of a saved computer to your DNS server. It runs only for IP addresses that have no name from the server.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-23:** six automated test programs passed: viewer-favorites (493 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (171) and updater-test (14 suites, 2384 checks). The release script checks passed. Both executables report version `1.8.0`.
- **Window checks:** on a 1920 × 1080 monitor with the taskbar at the bottom, the window measured 1920 × 1032, equal to the work area, and the taskbar stayed visible. Restore down and maximize worked. Full screen in a session covered the whole monitor and leaving it returned to the framed window. Ctrl+T and Ctrl+W worked on Home, and the close button closed the window.
- **Session checks:** against a local test server on 127.0.0.1, connecting from Home gave two tabs with the session active, a second connection gave three, closing a session made Home active, and a reconnection stayed in its own tab. The server's name appeared on the card, in the tab and in the reconnect panel. The reverse DNS fallback ran on 127.0.0.1.
- **Duplicates:** Home showed one card for a history with `nds-004`, `NDS-004:0`, `nds-004::5900` and `nds-004:5900`. The registry keys of the viewer were restored byte for byte after the checks.
- **Screenshots:** the tab bar was checked in the light and dark themes, with an active and an inactive tab.
- **Still to verify:** a taskbar at the top, left or right of a real screen, and the auto-hide taskbar (covered by unit tests of the window rectangle only), several monitors with different taskbars, Windows 10, and acceptance against an official TightVNC server on a separate computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.8.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- File Transfer, the update dialog, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. The machine names are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.
- The setting that skipped the full screen warning is still stored for compatibility, but the viewer never shows the warning now.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.8.0.md`
- **Single-window redesign report:** `docs/reports/ui-janela-unica.md`
- **Previous release:** `docs/updater/release-notes-v1.7.0.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `vendor/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
