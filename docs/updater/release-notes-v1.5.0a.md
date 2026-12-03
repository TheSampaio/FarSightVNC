FarSightVNC v1.5.0a (alpha)

This is the eighth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> ⚠️ **Alpha build: browser-style tabs and the new look across the classic dialogs.**
> - This release replaces **v1.4.0a** and keeps its features and security fixes.
> - Update with **Check for Updates** (Settings > Updates), or download the zip and extract it over the old folder. Your settings, favorites and `.vnc` files are not affected.
> - **This release changes what you see.** Several connections can share one window, and the password, reconnection, connection options and file transfer dialogs follow the Light/Dark theme. A reconnecting tab can still show the previous tab's contents until the connection returns. Read *What's new* and *Known limitations* before updating a machine someone else depends on.

## What's new

- **Several connections in one window.** Browser-style tabs let you keep sessions together. Click **+** for a Home tab, then connect from it. A new tab opens to the right of the active one. Click a tab to switch; its close button or the middle mouse button closes it. Ctrl+N still opens a separate window.
- **Background sessions stay connected.** An inactive session is hidden and does not receive keyboard input. The window title follows the active tab. When a session ends by itself, its tab becomes Home in the same position; reconnection keeps the tab in place.
- **Tab shortcuts on Home and Settings.** Ctrl+T opens a tab, Ctrl+W closes the current tab (or the Settings page when it covers the tab), and Ctrl+Tab / Ctrl+Shift+Tab switch tabs. Inside a remote session these keys continue to reach the remote computer.
- **Incoming connections can join a window.** Listening mode places an incoming connection in the most recently active visible window that is outside full screen, or opens a new window when none is available.
- **A new password prompt.** It shows the server address, a **Show password** option and Connect/Cancel buttons, with focus in the password field.
- **The classic dialogs follow the theme.** Reconnection, the full-screen notice, clipboard file paste, command-line help, connection options and file transfer now use the shared Light/Dark dialog styling. The reconnection countdown and Stop retrying behaviour remain available.

## Fixes

- **Dark list views show their rows again.** The theme code previously treated some list-view styles as radio-button styles. It now checks the control type before drawing a button. List views and their headers also use the theme palette.
- **Connection options leave room for their tabs.** The page layout now accounts for the tab strip instead of placing the pages over it.
- **The full-screen notice uses the correct OK label**, replacing a visually similar Cyrillic label.

## Security

- The security fixes and file transfer confirmation policy from **v1.4.0a** remain in place. This release introduces no new security claim.
- No change to the VNC protocol, authentication, encodings or server requirements. Existing TightVNC servers remain supported; optional clipboard file paste still requires the FarSightVNC FSVC capability at both ends.
- **This release adds no encryption.** The existing TightVNC-compatible connection has no encryption or server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The signed-manifest updater mechanism is unchanged. The executables are not Authenticode-signed, so Windows SmartScreen may warn on first launch.

## Tests

- Recorded for the **2026-11-23 x64 Release build preceding the version bump**: favorites (including tab layout and shortcuts) 235 passed, keyboard 548, input queue 39, clipboard file paste 171, security 418, updater 2384 checks; no failures reported. Viewer and six test projects built without `warning C`.
- Light/Dark screenshots were checked for password, help, reconnection, full-screen notice and all three connection-option pages. File transfer and clipboard paste dialogs were inspected through a temporary harness that was not committed.
- A manual check with the real viewer and two loopback fake RFB servers, driven through window messages, covered connecting from Home, multiple tabs and sessions, switching tabs, background sessions, reconnection returning to Home, tab close buttons, middle-click, switching away from Settings and closing a window containing several tabs.
- **These are recorded results, not tests rerun for this changelog or against the final packaged executables.**
- **Not verified in that report:** full screen with several tabs, tab shortcuts with a real keyboard, listening mode opening a tab, refusal to close during a file transfer, DPI and multiple monitors, live theme changes with a dialog open, and Windows 10. The loopback checks do not establish interoperability with a real TightVNC Server or another computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.5.0a.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Keep the manifest and its signature attached to the release. Without them the updater cannot install this version automatically. This table describes the required release assets; their publication was not verified while preparing these notes.

## Known limitations

- **A reconnecting tab can show stale contents.** Its remote-screen area may show what the previous tab left behind. This is a visual issue and clears when the session returns; its cause has not yet been isolated.
- Native Windows message boxes still use their system appearance rather than the custom dialog theme.
- **No encryption.** See *Security*.
- Updating **from v1.2.0a or older** uses the old updater, so the viewer may not restart automatically after that one update.
- A Ctrl or Shift held before activating the viewer reaches the remote computer with its first key repeat. A Ctrl+click immediately after Alt+Tab can therefore arrive as a plain click.
- Local shortcuts match individual keys; modifier combinations are not kept local and Numpad digits depend on Num Lock. Use **Release keyboard** when local modifiers are needed.
- Clipboard file paste needs FarSightVNC on both ends and stays dormant against a TightVNC server.
- A refusal of file transfer lasts for the session. Reconnect or choose **Allow** if you refused by mistake. Download targets that are existing folders or junctions are refused, and invalid Windows file names are dropped from remote listings. **Overwrite All** applies to the whole download.
- A remote server running with lower privileges than the focused remote application may fail to release a key; this server behaviour is unchanged.
- Viewer settings remain shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer\`. Existing profiles and `.vnc` files remain compatible.
- Installation into a protected folder can require Windows administrator approval. The portable zip retains its five-file flat layout. Setup is not included in the download list above.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.5.0a.md`
- **UI and tab verification report:** `docs/reports/ui-abas.md`
- **Previous security release:** `docs/updater/release-notes-v1.4.0a.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`
- **Remediation matrix:** `docs/security/REMEDIACAO.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `vendor/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
