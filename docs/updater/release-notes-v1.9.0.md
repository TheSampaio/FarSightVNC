# FarSightVNC v1.9.0

This is the twelfth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.8.0**. It brings a new Home page: favorites as cards with search and a status filter, a table of recent connections, a side panel with Favorites and Recent views, and a status bar.
> - Use **Settings > Updates > Check for Updates** when v1.9.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites, nicknames and `.vnc` files.

## What's new

- **A new side panel.** The blue gradient is gone. The panel now uses neutral colors and holds the logo, **Home**, **Favorites** and **Recent**, then **Settings**. The view you are on is highlighted. **Listening Mode** sits at the bottom with a switch.
- **A status bar.** It runs along the bottom of the Home tab. On the left, **FarSightVNC v1.9.0** opens Settings on the Updates section, as the old Version row did. On the right, **Listening on :port** appears in green while listening mode is on.
- **Favorites as cards.** Each card shows the computer's name (nickname, machine name or host), its address, an **Online** or **Offline** chip, a play button that connects and a menu. The star removes the favorite. Cards fill three columns at the reference size and reflow when the window changes.
- **Search and filter.** A search box above the favorites filters as you type, by nickname, machine name, host or address. The filter button picks **All**, **Online** or **Offline**.
- **Recent connections in a table.** Home lists the five most recent computers with their name, address, last connection (for example `Today, 23:37`, with the date in your Windows format) and status. Click **Name** or **Last Connected** to sort. **See All** opens the full list.
- **Favorites and Recent views.** The side panel entries show every favorite or every recent computer, with search and filter, in the same Home tab.
- **Tabs with icons.** The Home tab is now called **FarSightVNC** and shows the logo. Session tabs show a monitor icon. Every tab has its own close button.
- **New colors.** The light and dark themes use cool gray tones. All text keeps a contrast of at least 4.5:1, checked by a test.

## Fixes

- **Connect always looks ready.** The button stays blue. With an empty address it moves the cursor to the address field instead of looking disabled.
- **Online status in more places.** The online check now also covers the recent connections on screen, and it still follows the setting in Settings.
- **Keyboard focus is shown only when you use the keyboard.** Clicking no longer leaves a focus ring behind. Tab, the arrow keys, Enter, the menu key, Ctrl+T, Ctrl+W and Ctrl+Tab work in all three views.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. The new Home page reads the same registry keys as before and writes nothing new to the TightVNC key.
- The online check opens a TCP connection to the port of each favorite or recent computer on screen, as it did for favorites before. Turn it off in Settings to stop it.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-23:** six automated test programs passed: viewer-favorites (637 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (171) and updater-test (14 suites, 2384 checks). The new checks cover search, filter, sorting, the five recent rows, the last connection text, the table and card layout, and text contrast in both themes. The release script checks passed. Both executables report version `1.9.0`.
- **Screenshots:** Home, Favorites and Recent were compared with the reference design in the light and dark themes, at 800 × 760 and 1650 × 940, with three favorites (online and offline) and six recent computers served by local test servers on 127.0.0.1.
- **Interaction checks:** search on both views, the Online filter, sorting by name, renaming a computer from the menu of a row, connecting with a double click on a card, the listening switch and the status bar, keyboard focus through the field, the cards and the table, and a session tab with its icon. The registry keys of the viewer were restored byte for byte after the checks.
- **Still to verify:** Windows 10, other DPI scales than 100 %, a screen reader, very long lists, and acceptance against an official TightVNC server on a separate computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.9.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- File Transfer, the update dialog, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Nicknames and machine names are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.
- The **Online** and **Offline** filters need the online status setting. With it off, the filter shows all computers.
- The labels of the viewer are in English. The last connection date follows your Windows format.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.9.0.md`
- **Single-window redesign report:** `docs/reports/ui-janela-unica.md`
- **Previous release:** `docs/updater/release-notes-v1.8.0.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `third_party/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
