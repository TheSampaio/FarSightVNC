# FarSightVNC v1.10.0

This is the thirteenth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.9.0**. It adds the interface in Brazilian Portuguese, makes the nickname searchable from Home, makes the Home page larger and brings a new update window.
> - Use **Settings > Updates > Check now** when v1.10.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites, nicknames and `.vnc` files.

## What's new

- **Brazilian Portuguese.** **Settings > General** starts with a **Language** box: **Automatic**, **English** or **Português (Brasil)**. Automatic follows the display language of Windows: Portuguese for any Portuguese display language, English otherwise. The change applies at once to Home, Settings, the tab titles and the session toolbar. The choice is stored in `HKCU\Software\FarSightVNC\Viewer` (value `Language`), not in the TightVNC key.
- **Search by nickname from Home.** The search box on Home now filters the recent connections table as well as the favorites, and while it has text the table shows every match in the history, not only the five most recent computers. The placeholder says what it searches: nickname, name or address.
- **Easier nicknames.** The menu of a card or a table row has **Set nickname...**, or **Edit nickname...** and **Remove nickname** when the computer has one.
- **A larger Home page.** Cards, text, the table, the address field, the Connect button and the side panel are about 1.3 times larger at 100 % scaling. Card names are 17 px semibold, table rows are 44 px tall and the play and menu buttons are 36 px. The side panel is 255 px wide, a little wider than the FarSightVNC tab above it.
- **A new update window.** It follows the light and dark themes and shows the installed and the new version side by side, the release notes, and the download, verify and install steps with a progress bar and a status line. The buttons depend on the state: **Update now**, **Later**, **View release** and **Skip this version** for a new version, **Try again** after an error, **Restart and install**, **Install later** and **Discard the update** when it is ready.
- **Settings > Updates.** The section shows the channel of the installed version, the last check in your Windows date format and a button for the releases page, with a short note on how an update is installed.

## Fixes

- **Nicknames were hard to find.** The search on Home matched nicknames, but only among the favorites. A nickname of a computer that was not a favorite, or older than the fifth connection, never showed up from Home.
- **Narrow windows.** Below 640 px the recent connections table puts the address under the name and shows the status as a dot, so names are no longer cut. Placeholders switch to a short form instead of being cut.
- **Add key and Press a key.** In Settings > Input the ellipsis of these two labels showed as three wrong characters. Both labels are now correct.
- **Release notes box.** A hidden release notes box could reappear in the update window after a theme or DPI change.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. The new Language value is written to `HKCU\Software\FarSightVNC\Viewer`; nothing new is written to the TightVNC key.
- The updater protocol, the signed manifest check and `fsvncupdater.exe` are unchanged. **Try again** only repeats the check or the download through the same path.
- The online check still opens a TCP connection to the port of each favorite or recent computer on screen. Turn it off in Settings to stop it.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-23:** six automated test programs passed: viewer-favorites (679 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (171) and updater-test (14 suites, 2392 checks). The new checks cover the 255 px panel against the tab width, the larger card grid and the compact table, the nickname search from Home, every text having both translations with the same placeholders, the accented letters, the Language setting and `1.10.0` being newer than `1.9.0`. A full rebuild has the same 51 compiler warnings as v1.9.0. The release script checks passed, and the end-to-end install over v1.9.0 passed its 41 checks on a second run (in the first run the updater did not exit within 60 s after the old viewer was stopped; this was not reproduced). Both executables report version `1.10.0`.
- **Screenshots:** Home, Favorites, Recent, a Home search and Settings > General and > Updates in English and Portuguese, light and dark, at 800 × 760 and 1650 × 940, with three favorites and six recent computers served by local test servers on 127.0.0.1. The update window was checked in all of its states, in both languages and themes, with sample data in a Debug build.
- **Interaction checks:** switching the language from Settings while the window was open, a session with its toolbar, the password panel, a lost connection and a failed connection in both languages. The registry keys of the viewer were restored byte for byte after the checks.
- **Still to verify:** a real download and install from GitHub through the new window, Windows 10, DPI scales other than 100 %, a screen reader, very long lists, and acceptance against an official TightVNC server on a separate computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.10.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- Some windows inherited from TightVNC stay in English: File Transfer, the Options dialog, connection information, About, help, the authentication dialog, the system menu of a session and the tray icon menu. Error messages from Windows and from the connection are shown as they come. The license notices in Settings > About stay in English.
- Automatic follows the display language of Windows, not the regional format. On an English Windows with Brazilian date settings, choose **Português (Brasil)** by hand.
- A panel already on screen when the language changes (a reconnect prompt, the update window) keeps its text until it shows its next state.
- File Transfer, the update window, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Nicknames, machine names and the language are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.
- The **Online** and **Offline** filters need the online status setting. With it off, the filter shows all computers.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.10.0.md`
- **Single-window redesign report:** `docs/reports/ui-janela-unica.md`
- **Previous release:** `docs/updater/release-notes-v1.9.0.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `third_party/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
