# FarSightVNC v1.13.0

This is the sixteenth numbered release of FarSightVNC, a Windows VNC viewer based on TightVNC Viewer 2.8.90 (GPLv2-or-later).

> **Stable release.** This release replaces **v1.12.0**. It fixes Ctrl+C and Ctrl+V that stopped reaching the remote computer, gives every window one pinned Home, lets you trim Home and reorder your favorites, and brings a new file transfer window, tabs that move between windows and tab groups.
> - Use **Settings > Updates > Check now** when v1.13.0 is available there, or extract the ZIP over the old folder. The update preserves your settings, favorites, nicknames and `.vnc` files.

## What's new

- **Ctrl+C and Ctrl+V fixed.** After a while, copying on your computer no longer reached the remote one, so Ctrl+V there pasted an old text. Two things caused it. The session window joined the old Windows clipboard viewer chain (`SetClipboardViewer`) and never left it (`ChangeClipboardChain`), so closing or reconnecting the newest tab cut every other tab off the chain. And a hidden tab ignored whatever was copied while it was hidden. Each session now listens to the clipboard on its own (`AddClipboardFormatListener`), and a hidden tab keeps the copy and sends it when it is shown again. The server still receives the same `ClientCutText` message.
- **One pinned Home per window.** Every window has exactly one Home, always the first tab, with a small pin where the close button would be. It cannot be closed. **+** and Ctrl+T on a session tab open a **New tab** (an ordinary Home that can be closed) after the sessions; connecting from it turns that tab into the session. On a Home tab they put the cursor in the address field. A window opened from the command line or a `.vnc` file gets its pinned Home behind the session.
- **Trim Home.** Right-click Home, or open **Settings > Appearance > Customize**, to hide Favorites, Recent connections, the status bar and the Favorites, Recent and Listening Mode entries of the side panel. Hidden parts leave no gap.
- **Reorder favorites.** Drag a favorite card to a new place, press Alt+arrows on it, or use Move left, right, up or down in its menu. The filter menu sorts by custom order (the default), by name or by last connection.
- **Search from the address field.** What you type in the address field of Home filters the favorites and the recent connections by nickname, name or address. Enter still connects to the address you typed; Down moves into the results.
- **New file transfer window.** The TightVNC dialog is replaced by a two-pane file manager in the FarSightVNC style. **This PC** and **Remote PC** sit side by side, each with back, up, refresh and new folder buttons and a path bar whose folders you can click (click its empty part, Ctrl+L or F4 to type a path). The lists show Windows icons, sizes like `12.4 MB`, dates in your language, sort by Name, Size or Modified, and take several items at once. Double-click or Enter opens a folder. Send and Receive arrows sit between the panes, you can drag items from one pane to the other (onto a folder too) or drop files from Windows Explorer on the remote pane, and the right-click menu has Open, Send or Receive, Rename, Delete, New folder, Copy path and Refresh. Transfers wait in a list under the panes and run one after the other, each with its progress, sizes, speed, time left, a cancel button and the error the server reported. Keys: Tab switches sides, Enter, Backspace, F2, F5, Del (it asks first), Alt+Left, Ctrl+A, Ctrl+Shift+N, Ctrl+Shift+C, Ctrl+Right sends and Ctrl+Left receives. Light and dark, English and Portuguese, the "file already exists" question included.
- **Tabs between windows.** Drag a session tab out of the tab bar, or choose **Move to new window** in its menu, and it opens in a window of its own with its own pinned Home. Drag it onto the tab bar of another window (a line shows where it will land), or choose **Move to window**, to join that window. The session is not reconnected: the connection, the clipboard and the keyboard keep working. **Merge this window into** moves every tab of a window into another one; the target keeps its own Home and removes the one that came along. A window left with nothing but its Home closes. Tabs can also be dragged to a new place in their own tab bar.
- **Tab groups.** **Add to new group**, **Add to group** and **Remove from group** in the tab menu, as in Chrome and Edge. A group has a name, typed right on its label when it is created, and one of eight colors that suit both themes. Click the label to collapse or expand the group. Right-click it to rename it, change its color, collapse it, move the whole group to a new window, ungroup it or close its tabs. The tabs of a group stay together, a tab dragged among them joins the group, and Home and pinned tabs never join one.

## Security

- Existing TightVNC servers use the same RFB protocol, authentication and encodings. The file transfer window sends exactly the requests the TightVNC dialog sent, through the same code (`FileTransferCore`): the same listings, paths, overwrite question and one operation at a time. The only change below the window is a callback that tells it how many bytes were copied; nothing new goes on the wire.
- Moving a tab to another window moves its window, not its connection: nothing reconnects and nothing new is sent.
- The new Home settings live in `HKCU\Software\FarSightVNC\Viewer` (`ShowHomeFavorites`, `ShowHomeRecent`, `ShowStatusBar`, `ShowSideFavorites`, `ShowSideRecent`, `ShowSideListening`, `FavoriteOrder`, `FavoriteSort`); nothing new is written to the TightVNC key. Tab groups and detached windows are not saved.
- The updater protocol, the signed manifest check and `fsvncupdater.exe` are unchanged.
- The TightVNC-compatible connection is unencrypted and provides no server authentication. Use a VPN or an SSH tunnel on an untrusted network.
- The updater verifies a signed manifest before installing the ZIP. Windows SmartScreen may warn on first launch because the executables lack an Authenticode signature.

## Tests

- **Release x64, 2026-12-29:** seven automated test programs passed: viewer-favorites (918 checks), viewer-keyboard (548), viewer-input-queue (39), viewer-security (464), viewer-clipboard-files (185), input-control-test (71) and updater-test (14 suites, 2407 checks). The new checks cover the clipboard gate of hidden tabs, the pinned Home of a window and the removal of the newer one when windows join, the favorites order, the sizes, speeds, times and paths of the file transfer window, the order of tabs with groups, pins and Home (joining, leaving, dragging, collapsing, detaching and merging a window back), the group chips of the tab bar and the contrast of the group colors in both themes. A full rebuild has the same 51 compiler warnings as v1.12.0. The release script checks passed; one of four runs of them failed once in the same intermittent updater-test check seen before, and passed again unchanged. The signed assets were accepted by the production staging path (`--stage-local`). Both executables report version `1.13.0`.
- **File transfer against a local test server:** a test server on 127.0.0.1 that speaks the TightVNC file transfer over a sandbox folder, in light and dark, English and Portuguese. A 24 MB file was sent and arrived with the same SHA-256, a folder of three files was sent, an 8 MB file was received, a file the server refused showed **Failed** with the server's message, Delete asked first and the No answer kept the file, F2 opened the rename question, and Enter, Backspace, F5 and Tab worked in the lists. The server only saw TightVNC file transfer requests (file list, upload start, data and end, folder create, download start and data) and no unknown message.
- **Tabs between windows, against two local test servers:** a tab dragged out of the tab bar opened a new window with its own Home, dragged onto the first window it came back, a second detach was merged back through the menu of the Home of its window, and the window ended with one Home at index 0. Each server saw one connection and no disconnection the whole time, and a text copied on this computer reached the moved session after each move.
- **Tab groups, against four local test servers:** two groups made from the tab menu and named in place, a tab added to a group, a color changed from the menu of the label, a tab dragged into a group with the drop line showing, and a group collapsed and expanded by clicking its label.
- **Screenshots:** the file transfer window with transfers running and finished in light and dark, English and Portuguese, a detached window, the window after the merge, and groups expanded, collapsed and during a drag. The registry keys of the viewer were restored byte for byte after the checks.
- **Not verified:** the end-to-end install over v1.12.0, because a FarSightVNC viewer was running on the test machine and the script refuses to start while one is open; every drag and click was sent as window messages, so a drag with a real mouse, a drop from Windows Explorer on the remote pane and the drag between the two file panes were not tried; the file transfer shortcuts that need Ctrl or Alt, and the keyboard hook of a moved session with a physical keyboard (the low-level hook path was not tested); the "file already exists" question; the file transfer against an official TightVNC server on a separate computer; tabs moved between monitors with different scales; Windows 10, DPI scales other than 100 % and a screen reader.

## Downloads

| File | Content |
|---|---|
| `FarSightVNC-v1.13.0.zip` | Windows 64-bit viewer, updater and documentation |
| `farsightvnc-update.manifest` | Signed update manifest used by the updater |
| `farsightvnc-update.manifest.sig` | Manifest signature used by the updater |

Attach both manifest files alongside the ZIP when publishing the release. The updater needs both files to install it automatically.

## Known limitations

- Tab groups and windows made by dragging tabs are not kept for the next start, like the sessions themselves. Pinned tabs still come back only in the first Home window.
- The pinned Home, the Settings tab and a session that is reconnecting cannot move to another window.
- The file transfer runs one operation at a time, as in TightVNC: while a transfer runs, the remote pane can be read but not browsed, and new transfers wait in the list.
- Error messages of the file transfer come from the TightVNC code and stay in English.
- Dropping files from Windows Explorer does not work when the viewer runs as administrator and Explorer does not (Windows blocks it).
- Some windows inherited from TightVNC stay in English: the Options dialog, connection information, About, help, the authentication dialog, the system menu of a session and the tray icon menu.
- File Transfer, the update window, help and connection information open in separate windows.
- Updating from **v1.2.0a or older** can require restarting the viewer manually after the update.
- Pasting files with Ctrl+V requires FarSightVNC at both ends. The **File Transfer** window works with existing TightVNC servers that offer the feature.
- Viewer settings are shared with TightVNC Viewer under `HKCU\Software\TightVNC\Viewer`. Nicknames, machine names, favorites, their order, pinned tabs, the Home settings and the language are kept in `HKCU\Software\FarSightVNC\Viewer`. Existing profiles and `.vnc` files remain compatible.

## Documentation

- **Portuguese:** `LEIAME.txt`
- **English:** `README.txt`
- **Full release notes:** `docs/updater/release-notes-v1.13.0.md`
- **Previous release:** `docs/updater/release-notes-v1.12.0.md`
- **Security audit:** `docs/security/FARSIGHT_SECURITY_AUDIT.md`

**Source:** based on TightVNC Viewer 2.8.90 (GPLv2-or-later). TightVNC copyright © GlavSoft LLC is retained. Icons by Lucide (ISC License, see `third_party/lucide/LICENSE`). The full list of modifications is in `MODIFICATIONS.md`.
