# Lucide icons (vendored)

Icons of [Lucide](https://lucide.dev), embedded in the viewer as `RCDATA`
resources (`apps/viewer/tvnviewer.rc`) and drawn with Direct2D
(`libs/gui/d2d/SvgIcons.cpp`; in the native popup menus as 32-bit item
bitmaps, `libs/gui/d2d/MenuIcons.cpp`).

- Package: `lucide-static`, version **0.468.0** (pinned).
- Source: `https://unpkg.com/lucide-static@0.468.0/icons/<name>.svg` and
  `https://unpkg.com/lucide-static@0.468.0/LICENSE`, downloaded on 2026-11-12
  (later icons of the same version on the day they were added).
- Files are unmodified. At run time the viewer replaces `stroke="currentColor"`
  with the theme color before parsing.
- License: ISC, with portions from Feather (MIT); see `LICENSE`, which must
  ship with the notice in the About section and in `LEIAME.txt`/`README.txt`.

| File | Icon |
|------|------|
| `icons/plus.svg` | `plus` (new connection button of the title bar) |
| `icons/monitor.svg` | `monitor` (host cards and empty state of the Home page) |
| `icons/star.svg` | `star` (favorite toggle of a host card and of the session toolbar, empty Favorites) |
| `icons/settings.svg` | `settings` (Settings entry of the Home brand panel) |
| `icons/sliders-horizontal.svg` | `sliders-horizontal` ("Connection options" link of the Home page) |
| `icons/radio.svg` | `radio` (listening mode of the Home brand panel) |
| `icons/history.svg` | `history` (empty Recent list of the Home page) |
| `icons/lock.svg` | `lock` (password panel of a session tab, "Block user input" of the session toolbar) |
| `icons/eye.svg` | `eye` ("Show password" toggle of the password panel) |
| `icons/eye-off.svg` | `eye-off` ("Hide password" toggle of the password panel) |
| `icons/house.svg` | `house` (Home entry of the Home brand panel) |
| `icons/info.svg` | `info` (version line of the Home brand panel) |
| `icons/log-in.svg` | `log-in` (Connect button of the Home page) |
| `icons/chevron-down.svg` | `chevron-down` ("Connection options" row of the Home page) |
| `icons/clock.svg` | `clock` (Recent tab and last-connected chip of the Home page) |
| `icons/ellipsis-vertical.svg` | `ellipsis-vertical` (menu button of a host card) |
| `icons/tag.svg` | `tag` (label chip of a host card) |
| `icons/chevron-up.svg` | `chevron-up` (expanded "Connection options" row of the Home page) |
| `icons/refresh-cw.svg` | `refresh-cw` (reconnect panel of a session tab) |
| `icons/wifi-off.svg` | `wifi-off` (connection lost state of the reconnect panel) |
| `icons/circle-alert.svg` | `circle-alert` (authentication error panel of a session tab) |
| `icons/arrow-right.svg` | `arrow-right` (Connect button and "See All" link of the Home page) |
| `icons/play.svg` | `play` (connect button of a favorite card) |
| `icons/search.svg` | `search` (search boxes of the Favorites and Recent lists) |
| `icons/filter.svg` | `filter` (status filter button of the Favorites and Recent lists) |
| `icons/chevrons-up-down.svg` | `chevrons-up-down` (sortable column that is not the sort key in the Recent table) |
| `icons/copy.svg` | `copy` ("Copy address" of the menu of a card or a row) |
| `icons/trash-2.svg` | `trash-2` ("Remove from history" of the menu of a card or a row) |
| `icons/pencil.svg` | `pencil` ("Set nickname" and "Edit nickname" of the menu of a card or a row) |
| `icons/star-off.svg` | `star-off` ("Remove from favorites" of the menu of a card or a row) |
| `icons/save.svg` | `save` ("Save session" of the session "More" menu) |
| `icons/eraser.svg` | `eraser` ("Remove nickname" of the menu of a card or a row) |
| `icons/keyboard.svg` | `keyboard` (key combinations of the session "Special keys" menu) |
| `icons/sun.svg` | `sun` (theme button of the title bar in the dark theme: switches to light) |
| `icons/moon.svg` | `moon` (theme button of the title bar in the light theme: switches to dark) |
| `icons/pin.svg` | `pin` ("Pin tab" of the menu of a tab, the content of a pinned tab that is not connected) |
| `icons/pin-off.svg` | `pin-off` ("Unpin tab" of the menu of a tab) |
| `icons/arrow-left.svg` | `arrow-left` (back button of a file transfer pane, the Receive arrow and the receiving transfers) |
| `icons/arrow-up.svg` | `arrow-up` (up one level button of a file transfer pane) |
| `icons/folder-plus.svg` | `folder-plus` (new folder button and menu item of the file transfer window) |
| `icons/hard-drive.svg` | `hard-drive` ("This PC" pane and path bar of the file transfer window) |
| `icons/folder-open.svg` | `folder-open` ("Open" in the menu of the file transfer lists) |
| `icons/circle-check.svg` | `circle-check` (a finished transfer of the file transfer window) |
| `icons/app-window.svg` | `app-window` ("Move to new window" of the menu of a tab) |
| `icons/group.svg` | `group` ("Add to new group" of the menu of a tab) |
| `icons/ungroup.svg` | `ungroup` ("Remove from group" of the menu of a tab, "Ungroup" of the menu of a group) |
| `icons/palette.svg` | `palette` ("Color" of the menu of a group) |
| `icons/message-square.svg` | `message-square` (Chat button of the session toolbar and the "Chat" entry of the session "More" menu) |
