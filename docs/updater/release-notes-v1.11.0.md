# FarSightVNC v1.11.0

This is the fourteenth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.10.0**. It puts the tabs in a fixed order, adds a favorite star to the session toolbar and, with the FarSight server, a notice when the person at the remote computer is using it and a button that blocks their keyboard and mouse.
> - Use **Settings > Updates > Check now** when v1.11.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites, nicknames and `.vnc` files.

## What's new

- **Favorite star in the session toolbar.** A star next to Refresh adds the connected computer to your favorites, or removes it. It is filled while the computer is a favorite. Home and the star follow each other both ways: a change on Home updates the star of an open session, and a click on the star updates Home at once. The star uses the same rule as Home for the address, so `nds-004`, `NDS-004:0` and `nds-004::5900` stay one favorite. An incoming connection has no star.
- **The local user has priority (FarSight server).** The FarSight server now turns on local input priority by default, with a 3 second timeout: while the person at the remote computer types or moves the mouse, the input of the viewers is ignored. A FarSight viewer shows **The local user is using this computer** (**O usuário local está usando a máquina** in Portuguese) in the session toolbar, and in the full screen bar, until the timeout passes. A server configuration that already stores the option keeps its value.
- **Block user input (FarSight server).** A padlock button in the session toolbar locks the physical keyboard and mouse of the remote computer while you work. Your own keyboard and mouse keep working. The button turns blue only after the server confirms the lock. The server releases it when you click again, when the session ends, when the session becomes view-only, and when the viewer stops renewing it for 15 seconds (the viewer renews it every 5 seconds). A view-only session cannot ask for it, and the server logs every request, refusal and release.
- **TightVNC servers.** The notice and the padlock need the FarSight server. With a TightVNC server neither appears and the viewer sends the same messages as v1.10.0. To give the person at the machine priority on a TightVNC server, turn on **Local input priority** in the TightVNC server settings. That blocks the remote input there too, without the notice.

## Fixes

- **Tabs in the wrong order.** After a few connections the tabs could read Home, session, Home, session. Ctrl+T and the **+** button always opened another Home tab, and each new tab went right after the active one, so a session opened from the first Home also landed before the older sessions. Now there is one Home tab, always first. Each connection opens after the sessions that are already open, whether it starts from the address field, a card, a recent row or an incoming connection. Ctrl+T and **+** show the Home tab, and add it back first when you closed it. A session that ends never turns into a second Home tab.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. The handshake bytes of the viewer against a TightVNC server are the same as before, and no new message goes to it.
- The new protocol messages are optional capabilities with the FarSight vendor signature `FSVC` (codes `0xFC000401` to `0xFC000403`). The viewer uses them only when the server announces them, and the server sends nothing before the viewer asked.
- **Block user input** locks only physical input on the remote computer, with the same hooks as the "Block local input" option of the server. Ctrl+Alt+Del on that computer still works. The server never keeps a lock for a session that is gone.
- The favorite star writes the same `HKCU\Software\FarSightVNC\Viewer\Favorites` key as Home; nothing new is written to the TightVNC key.
- The updater protocol, the signed manifest check and `fsvncupdater.exe` are unchanged.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-24:** seven automated test programs passed: viewer-favorites (717 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (171), the new input-control-test (71) and updater-test (14 suites, 2397 checks). The new checks cover the tab order (one Home first, sessions in opening order, Ctrl+T, a closed Home, a command line window), the favorite toggle with every spelling of an address, the decisions of the server lock (lease, view-only, disconnect, two sessions), and the real viewer core against an in-memory server: identical TightVNC handshake bytes and no new message to a TightVNC server. A full rebuild has the same 51 compiler warnings as v1.10.0. The release script checks passed, and the end-to-end install over v1.10.0 passed its 43 checks. Both executables report version `1.11.0`.
- **Against the FarSight server:** the server built from this release ran as an application (not a service) on 127.0.0.1 with its own settings. It announced the four capabilities, answered a lock request, installed its keyboard and mouse hooks and released them when the connection closed 2 seconds later without a release message. The installed TightVNC server was not touched.
- **Against test servers:** a local test server with the TightVNC handshake saw the same messages from v1.10.0 and from v1.11.0. A second one with the FarSight capabilities showed the notice, confirmed the padlock and received a renewal every 5 seconds.
- **Screenshots:** the session toolbar with the star and the padlock, the notice, the padlock on, a TightVNC session, Home after a star click, and the tab order before and after the fix, in light and dark, in English and Portuguese. The registry keys of the viewer were restored byte for byte after the checks.
- **Still to verify:** the FarSight server running as a service, where the lock goes through the desktop server process; the notice triggered by a real person at the remote computer (a test can only inject input, which never counts as local); the lease expiring with a real server; a view-only session against the real server; the notice in the full screen bar; the tab order when connecting from a card, a recent row or an incoming connection (the same code path as the address field, covered by unit tests, not driven in the window); Windows 10, DPI scales other than 100 %, a screen reader, and acceptance against an official TightVNC server on a separate computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.11.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- The local user notice and **Block user input** need the FarSight server. The FarSight server is not part of this download.
- The notice appears only after the person at the remote computer touched the keyboard or the mouse, and stays until the 3 second timeout passes.
- **Block user input** cannot block Ctrl+Alt+Del on the remote computer, and it does not hide the screen.
- Some windows inherited from TightVNC stay in English: File Transfer, the Options dialog, connection information, About, help, the authentication dialog, the system menu of a session and the tray icon menu.
- File Transfer, the update window, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Nicknames, machine names, favorites and the language are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.11.0.md`
- **Previous release:** `docs/updater/release-notes-v1.10.0.md`
- **Protocol of the input control:** `libs/rfb/MsgDefs.h` (`InputControlDefs`)
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `third_party/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
