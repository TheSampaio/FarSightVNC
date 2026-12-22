# FarSightVNC v1.7.0

FarSightVNC is a portable 64-bit Windows VNC viewer for existing TightVNC servers.

## Changes

- The viewer starts in full screen with tabs visible and returns to Home when the last connection closes.
- Home shows four columns at 1920 × 1080 with Windows display scaling at 100% or 125%.
- Rename computers from their card menu. Nicknames are displayed on Home and on session tabs.
- Start a view-only session from a computer card. Keyboard, mouse and clipboard are disabled for that session.
- Settings opens in its own tab from the Home sidebar.
- File Transfer has a resizable window with local and remote lists, explicit send and receive actions, folder navigation, progress and activity.

## Verification

Release x64 automated tests and local RFB tests covered startup, tab navigation and file transfer, including verification of the transferred bytes. Acceptance against a TightVNC server on a separate computer is pending.

## Assets

- FarSightVNC-v1.7.0.zip contains the viewer, updater, license and English and Portuguese instructions.
- farsightvnc-update.manifest and farsightvnc-update.manifest.sig allow the updater to verify the package.
