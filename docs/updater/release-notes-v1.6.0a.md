FarSightVNC v1.6.0a (alpha)

This is the ninth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> ⚠️ **Alpha build: the viewer now works in a single window, in the style of AnyDesk and RustDesk.**
> - This release replaces **v1.5.0a** and keeps its features and security fixes.
> - Update with **Check for Updates** (Settings > Updates), or download the zip and extract it over the old folder. Your settings, favorites and `.vnc` files are not affected.
> - **This release changes what you see and how a few things behave.** Home has a new layout, a single click on a saved computer now selects it instead of connecting, and the password, connection options, reconnection and error prompts open inside the window. Read *What's new* and *Known limitations* before updating a machine someone else depends on.

## What's new

- **A new Home.** A sidebar in the blue of the FarSightVNC logo holds the app name, Home, the Listening mode switch, Settings and the version. To its right are the address field with a Connect button and your saved computers, shown as cards under two tabs, Favorites and Recent. The cards reflow with the window width. Double-click a card or press Enter to connect.
- **Labels, status and last connection on the cards.** You can give a favorite a label such as "Office" or "Server"; choose **Edit label…** in its ⋮ menu and type it on the card. Favorites show whether the computer answers on its VNC port (Online or Offline), and recent connections show when you last connected ("2 min ago"). Labels and times are stored under `HKCU\Software\FarSightVNC\Viewer`; the TightVNC registry key is untouched.
- **Addresses use a single colon.** Cards, tabs, the window title and the prompts show `host:port`. In the Home address field, `host:N` below 100 is still a display number as in TightVNC (`host:1` is port 5901), while 100 and above is a port (`host:5901` is port 5901). `host::port`, the command line and `.vnc` files work as before.
- **Connection options open in place.** On Home, the Connection options row expands under the address field, and the choices apply to the next connection made from that field. During a session they open in a drawer on the right, with the remote screen still visible; OK applies them, Esc or Cancel discards them.
- **The password prompt lives in the tab.** It shows the server address, has an eye button to reveal the password, and a wrong password is reported right there, with the field cleared for another try. Two tabs can wait for a password at the same time.
- **Connecting, reconnecting and errors stay in the tab.** While connecting you see the progress and can cancel the attempt, which was not possible before. A lost connection shows a countdown with Reconnect now, Stop retrying and Close. Disconnections and connection errors show a message with Close, which turns the tab back into Home.

## Fixes

- **A reconnecting tab no longer shows another tab's contents.** The connecting and reconnect panel paints the whole tab, so the leftover image reported in v1.5.0a is gone.
- **Check boxes and disabled labels read correctly in the dark theme.** Check boxes on a card no longer show a black square, and the "Fast/Best" captions of the compression slider no longer look doubled. This also fixes the Settings page.

## Security

- No change to the VNC protocol, authentication, encodings or server requirements. Existing TightVNC servers remain supported.
- The online status check opens a TCP connection to the saved computer's VNC port and closes it at once without sending anything. A TightVNC server may log it as a dropped connection. It only runs for favorites shown on Home, and you can turn it off in Settings > General > "Show online status of saved computers".
- The password is never written to the log. The new prompt also wipes its field and temporary copies after use.
- **This release adds no encryption.** The TightVNC-compatible connection has no encryption or server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The signed-manifest updater is unchanged. The executables are not Authenticode-signed, so Windows SmartScreen may warn on first launch.

## Tests

- x64 Release build of 2026-12-05: favorites 350 passed (including the new card grid, address rule, host labels and online-check schedule), keyboard 548, input queue 39, security 464 (including the password prompt between threads), updater 2384 checks. No failures. The shipped `fsvncviewer.exe` and `fsvncupdater.exe` report version 1.6.0a.
- Manual runs of the real viewer against loopback fake RFB servers covered: options chosen on Home and in the session drawer reaching the server (8-bit pixel format with 256 colors), correct and wrong passwords, cancelling a connection, losing the server and reconnecting automatically after it came back, Stop retrying and Close, the online status with the setting on and off, and closing the window with each panel open.
- Light and Dark screenshots were checked for Home at several widths, the expanded options, the drawer, the password, connecting, reconnect and error panels.
- **Not verified:** a physical keyboard and mouse (the runs used window messages), DPI other than 100% and multiple monitors, full screen with a panel open, switching the theme with a panel open, screen readers, Windows 10, an incoming connection in listening mode that fails authentication, and a real TightVNC Server on another computer.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.6.0a.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Keep the manifest and its signature attached to the release. Without them the updater cannot install this version automatically.

## Known limitations

- **Some windows are still separate:** file transfer, the update dialog, help, the full-screen notice, connection info and about 25 native Windows message boxes. File transfer as a tab is planned for a later version.
- If a server rejects a connection for a reason other than the password after you typed one, the prompt can still say "Wrong password".
- The Windows/Linux icon of the mockup is not shown: the VNC protocol does not tell the viewer which system the server runs.
- **No encryption.** See *Security*.
- Updating **from v1.2.0a or older** uses the old updater, so the viewer may not restart automatically after that one update.
- A Ctrl or Shift held before activating the viewer reaches the remote computer with its first key repeat.
- Clipboard file paste needs FarSightVNC on both ends and stays dormant against a TightVNC server.
- Viewer settings remain shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer\`. Existing profiles and `.vnc` files remain compatible.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.6.0a.md`
- **Single-window redesign report:** `docs/reports/ui-janela-unica.md`
- **Previous release:** `docs/updater/release-notes-v1.5.0a.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `vendor/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
