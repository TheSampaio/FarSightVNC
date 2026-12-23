# FarSightVNC v1.7.0

This is the tenth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.6.0a**. It improves the Home page, session tabs and file transfer window.
> - Use **Settings > Updates > Check for Updates** when v1.7.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites and `.vnc` files.

## What's new

- **Full-screen startup.** The viewer opens in full screen with the tab bar visible. Use the restore button to switch back to a window.
- **Four columns on Home at Full HD.** At 1920 × 1080 with Windows display scaling at 100% or 125%, Favorites and Recent fit four computer cards per row. The grid adapts as you resize the window.
- **Computer nicknames.** Choose **Rename computer…** in the ⋮ menu of a favorite or recent computer. The nickname appears on the card and the session tab. The card still shows the address below it.
- **Connect in view-only mode.** Choose this option in a computer card's ⋮ menu to watch the remote desktop with keyboard, mouse and clipboard sharing disabled for that session.
- **Settings in its own tab.** Open **Settings** from the Home sidebar and switch back to your other tabs whenever you need them. The sidebar replaces the Settings button in the title bar.
- **Redesigned File Transfer window.** The resizable window shows local and remote folders side by side, uses the viewer's theme and includes **Send to remote**, **Receive on this PC**, folder navigation, progress, cancellation and activity history. File Transfer is available when the server supports it.

## Fixes

- **Closing the last connection returns to Home.** The viewer stays open so you can start another session.
- **File Transfer actions follow the selection.** Send and receive become available once you select eligible items and choose a destination folder. The parent-folder row is reserved for navigation.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. File transfer uses the server's existing TightVNC capability and follows the viewer's file transfer policy.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-22:** all eight automated test suites passed. Both executables report version `1.7.0`.
- **Viewer checks:** local RFB sessions covered full-screen startup, Settings tab navigation and the return to Home after closing the last connection. A local server fixture using the TightVNC file transfer protocol covered directory listings, resizing, sending and receiving files, checking the transferred bytes and reopening the transfer window. The visual inspection of File Transfer used the light theme.
- **Update checks:** the release scripts passed. The updater accepted the production-signed package when staging from `1.6.0a`. Installing over a temporary copy of `1.4.0a` passed all 41 checks, including preservation of user files.
- **Still to verify:** acceptance against an official TightVNC server on a separate computer and a visual check of the redesigned File Transfer window in the dark theme.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.7.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- File Transfer, the update dialog, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.7.0.md`
- **Single-window redesign report:** `docs/reports/ui-janela-unica.md`
- **Previous release:** `docs/updater/release-notes-v1.6.0a.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `vendor/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
