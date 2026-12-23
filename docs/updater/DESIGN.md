# FarSightVNC auto-updater — design

Status: approved for implementation; first released in v1.0.0a. Owner of this document: the updater work stream.
Public interfaces: `libs/updater/*.h` (the contract; change them only through the manager).

## Goals and non-goals

- Portable updates from the official GitHub Releases of `TheSampaio/FarSightVNC` (confirmed from `git remote`).
- Users choose to accept, postpone or skip a release, and can read the release notes before updating.
- Updates never interrupt a VNC session. Installation runs only after every viewer process of that installation has exited.
- No installer, service, scheduled task, daemon, admin requirement or new runtime dependency. Only Windows system DLLs are used (winhttp, bcrypt, version, shell32).
- No change to the RFB protocol, the VNC server or existing TightVNC settings. The updater is optional: if it is disabled or GitHub is unreachable, the viewer works exactly as before.

## Reference: PCSX2 (UX only, no code)

PCSX2 is GPLv3. None of its code is copied; FarSightVNC is GPLv2-or-later.

What we keep from it:
- The three-button dialog: Install Update / Skip This Version / Remind Me Later (PCSX2 says "Download and Install").
- Skip is persisted per version.
- Background checks stay quiet on errors and do not pop up over a running session.

What we do differently, because PCSX2 lacks it:
- Authenticity and integrity verification. PCSX2 has none.
- Backup and rollback. PCSX2 replaces files without either.
- The updater waits for the application processes. PCSX2's helper does not.
- A manual check re-offers a skipped version. PCSX2 does not do this.

## Components

| Component | Kind | Responsibility |
|---|---|---|
| `updater-lib` | static lib, no viewer deps, links vendor zlib | Version, JSON, Releases selection, Crypto (CNG), signed Manifest, ZipReader, FsUtil, WinHTTP client, UpdateService (settings/policy/check/stage), Installer (journal + rollback), process scan |
| `farsight-updater` → `fsvncupdater.exe` | Windows exe (x64) | wait for viewer processes, re-verify staged update, permission check + conditional UAC, install, rollback, recovery, cleanup. No network code is called. |
| `tvnviewer` (integration) → `fsvncviewer.exe` | existing exe (x64) | `UpdateController` (worker threads, posts results to the hidden main window), `UpdateDialog` (modeless), "Check for Updates..." entries, launching the updater at process exit |
| `updater-test` | console test exe | deterministic tests for all of the above (exit code 0 = pass) |
| `tools/release/*.ps1` | PowerShell 5.1 | key generation, manifest creation + signing + self-verification |

Why a separate updater exe: the files must be replaced after the viewer exits, the elevated part must be a separate process (UAC works per process), and keeping network and parsing in the unelevated viewer means the elevated process only handles authenticated data.

## Authenticity (security-critical decision)

- A SHA-256 published next to the zip on the same release is not proof of authenticity: anyone who can change the release can change both.
- There is no Authenticode certificate, so neither publisher signatures nor WinVerifyTrust are available.
- **Chosen:** a signed manifest using ECDSA P-256 over SHA-256, verified with Windows CNG. The public key is compiled in (`libs/updater/TrustedKeys.cpp`). The private key stays offline with the owner (`%USERPROFILE%\.farsightvnc-signing\`), never in the repository.
- This is minisign-like. It needs no new dependency and no new infrastructure, only the PowerShell signing script.
- The manifest pins the package and every installed file by size and SHA-256.
- The manifest is verified before it is parsed.
- The manifest version must equal the release tag and be strictly greater than the running version. This blocks replay and downgrade attacks: an old signed manifest cannot be attached to a new tag, and nothing older than the running version is accepted.
- Releases without a valid manifest are never installed automatically. The dialog offers the release page instead.
- Key rotation: add the new key to `TrustedKeys.cpp` and ship a release signed with the old key. Later releases are signed with the new key.
- Key loss means affected users must update manually once. Back up the private key offline.

## Release assets (per GitHub release)

- `FarSightVNC-v<ver>.zip`, flat layout (only these five entries, at the zip root; the same five files make up the shipping folder):
  ```
  fsvncviewer.exe
  fsvncupdater.exe
  LEIAME.txt
  LICENSE.txt
  README.txt
  ```
  FarSightVNC is 64-bit only (Windows 10/11 x64): there is no 32-bit distribution. The CMake target names (`tvnviewer`, `farsight-updater`; the folders are now `apps/viewer/` and `apps/updater/`) and the output folders `build\bin\x64\<Config>\` are unchanged; only the output file names and the distribution layout use the names above.
- `farsightvnc-update.manifest`: the grammar is in `libs/updater/Manifest.h`.
- `farsightvnc-update.manifest.sig`: a raw 64-byte P1363 signature over the exact manifest bytes.

## Version and channel rules (`Releases.h`)

- `vMAJOR.MINOR.FIX[a|b]`. Comparison is numeric, then by channel: alpha < beta < stable. Lexicographic comparison is never used.
- A release counts as a prerelease if it has an `a`/`b` suffix or GitHub flags it as a prerelease. The two are checked together; the more conservative answer wins.
- `includePrereleases` defaults to the running build's channel. An alpha/beta build sees prereleases; a stable build does not. The user can override it in the dialog.
- Selection picks the highest eligible release newer than the running version, excluding drafts.
- Automatic checks suppress any version at or below the skipped version, so a newer release resumes notifications.
- Manual checks ignore the skip.

## Check policy (`UpdateService.h`)

- Automatic checks run only when the policy is due (`isAutomaticCheckDue`, schedule in `NextCheckNotBefore`):
  - every 24 h after an up-to-date result;
  - every 6 h after a failure;
  - after a rate limit, respecting the `X-RateLimit-Reset` time.
- The viewer evaluates the policy 5 s after start and then every 30 min (`TvnViewer::TIMER_UPDATE_STARTUP`, re-armed with `TIMER_UPDATE_PERIOD`), so a viewer left open for days still checks once a day. Only one check runs at a time per process.
- Cross-process: `runCheck` takes the named mutex `Local\FarSightVNC-UpdateCheck` without waiting (held by another viewer process: this tick is skipped), re-reads the settings from the registry and re-evaluates the policy just before the request, and records the outcome before releasing it. Several viewer processes therefore make one request per interval in total. Recording re-reads the settings right before saving, so only `LastCheck`/`NextCheckNotBefore`/`PendingRelease` change; the dialog's Skip and option toggles likewise reload, change one value and save. If the mutex itself cannot be created or waited on, the tick is skipped and the Win32 error is logged (not reported as "another process"). A request cancelled because the viewer is exiting records nothing (the next launch checks again).
- An update found by a check also schedules the next request 24 h later. The release (tag, notes capped at 64 KiB, assets) is cached as GitHub-style JSON in `PendingRelease` (REG_BINARY, at most 128 KiB). If it is not acted on ("Remind Me Later"), every later launch, and every other viewer process, offers it again from that cache without a request (`CheckRun::Status::Cached`), as long as it is still newer than the running version, allowed by the channel and not skipped; otherwise the cache is dropped. An up-to-date result clears it. The same process does not offer it again for 24 h.
- Manual checks ("Check for Updates" in Settings > Updates) ignore the interval, the lock and the skipped version; their outcome is recorded the same way.
- Every automatic outcome is written to the viewer log (`Update: automatic check ...`: up to date, found vX, failed with the reason, skipped because it is not due or because another process is checking).
- Requests send only the User-Agent `FarSightVNC-Updater/<ver>` and `Accept`. There is no telemetry.
- Administrator kill switch: `HKLM\SOFTWARE\Policies\FarSightVNC\Viewer\Updater\DisableUpdateCheck = 1`.
- Settings are stored in `HKCU\Software\FarSightVNC\Viewer\Updater`, alongside the existing FarSightVNC key `...\Viewer\Favorites`. The TightVNC keys are untouched.
- Network rules:
  - WinHTTP uses automatic proxy detection (WPAD/PAC), falling back to the default proxy;
  - certificate validation is always on;
  - HTTPS→HTTP redirects are refused;
  - timeouts: resolve/connect 10 s, send 15 s, receive 30 s;
  - size caps: API 2 MiB, manifest 64 KiB, package 128 MiB.

## Install target (`Installer.h`)

- The install root is always the directory of the running viewer.
- **Full** layout: that directory contains `LICENSE.txt` (the marker of an extracted release folder). The whole package is updated there, mapping manifest paths 1:1 (executables and docs). The `fsvncviewer.exe` target is waited for.
- **Standalone** layout: no `LICENSE.txt`, for example a lone `fsvncviewer.exe` moved to a folder shared with other things. Only the `.exe` files of the manifest (`fsvncviewer.exe`, `fsvncupdater.exe`) are installed; the documents (`README.txt`, ...) are never written, so a file of the user's with the same name stays untouched.
- `--arch` takes only `x64` (`buildArchitecture()`). A non-x64 build reports `""` and updates are unavailable (32-bit is unsupported).
- There is no migration from the pre-1.0 layout (`x64\tvnviewer.exe`, `Win32\tvnviewer.exe`): v0.3.0a and older are replaced by a manual extraction once.
- Files not listed in the manifest are never touched. This covers user `.vnc` files, other tools and logs.
- v1.0.0a renamed the executables (`tvnviewer.exe` → `fsvncviewer.exe`); from then on the names are stable, so shortcuts and scripts keep working across updates.

## Flow

1. **Check** (viewer worker thread): `checkForUpdate`, then `PostMessage` to the TvnViewer hidden window, then `UpdateDialog`.
   - Automatic results are shown without activation (no focus stealing) and only when an update exists. The dialog is owned by the foreground shell window of this process (else the first visible shell; unowned when only the tray icon is left), raised with `SetWindowPos(HWND_TOP, SWP_NOACTIVATE)`, and the taskbar button flashes (`FLASHW_TRAY | FLASHW_TIMERNOFG`) until FarSightVNC comes to the foreground. An owned dialog always stays above its shell, so it cannot be hidden behind it.
   - Never over a full screen session: while any visible shell is in full screen, the notification waits (a 2 s timer, `TIMER_UPDATE_DEFERRED`) and appears when no shell is in full screen any more. Polling was chosen over a hook in `ShellWindow` because it needs no change to the shell and costs nothing measurable. A dialog that was already open when the user enters full screen stays where it is.
   - Closing the shell that owns the dialog does not close it: a thread `WH_CBT` hook (`HCBT_DESTROYWND`) re-owns the dialog to another visible shell, or to none, before the shell is destroyed, so a Downloading or Ready dialog survives closing one session window. The dialog also forgets its window handle in `WM_DESTROY`.
   - Automatic failures are not shown; they are logged. Only manual checks report errors.
2. **Install Update** (viewer worker thread): `stageUpdate` into `%LOCALAPPDATA%\FarSightVNC\Updates\<hash(root)>\pending`. The dialog shows progress and a Cancel button. Sessions keep running.
   - Before downloading, the viewer probes `canWriteDirectory(root)`. If the folder is not writable, the dialog says administrator approval will be requested at install time.
3. **Ready**: the dialog offers **Restart and Install Now**, **Install When I Close FarSightVNC** (the default; it only closes the dialog) and **Cancel Update** (discards the staged update).
   - Restart and Install Now: if any shell shows a session, a confirmation names how many connections will be closed (default No). Then the viewer stops listening and posts `WM_CLOSE` to every shell window, the normal close path (a session that refuses to close, for example during a file transfer, keeps the process alive; the update then installs whenever it exits). When the process exits, step 4 adds `--relaunch`. Nothing is terminated forcibly, and other viewer processes are not touched: the updater waits for them by image path, so with a second viewer process open the install (and the relaunch) happens when that one exits too.
4. **Viewer exit** (`main.cpp`, after `TvnViewer::run()` returns), if `pending\ready` exists:
   - copy `fsvncupdater.exe` from the viewer folder to `<state>\bin\` (if it is missing there, use the verified staged copy `pending\files\fsvncupdater.exe`);
   - launch it detached:
     `fsvncupdater.exe --protocol 1 --install --state "<stateDir>" --viewer "<full path of fsvncviewer.exe>" --arch x64 --parent-pid <pid> [--relaunch]`
   - The grammar is parsed by `libs/updater/UpdaterCommandLine.h` (covered by updater-test). `--relaunch` together with `--elevated` is refused.
5. **fsvncupdater** (unelevated):
   1. take the per-root mutex `Local\FarSightVNC-Updater-<hash>` (a second instance exits);
   2. run `loadStagedUpdate`, which re-verifies the signature and file hashes;
   3. refuse if the manifest version is not greater than the target's `readExecutableVersion` (downgrade check at install time);
   4. `detectInstallTarget`, then `planInstall`;
   5. `waitForProcessesToExit` on the viewer exes, matched by full image path only, so unrelated processes with the same name are ignored;
   6. if `canWriteDirectory`/`canReplaceFile` fails, relaunch itself with `ShellExecuteEx("runas")` and the same arguments plus `--elevated`, then wait for it.
      - UAC cancelled: a message offers to open the release page, and the staged update is kept. The next viewer start shows "ready" again.
   7. `applyInstall`;
   8. on success, delete `pending` (guarded `removeTree`) and write `<state>\last-result.txt` (`ok <version>`). No dialog is shown by the updater on success. With `--relaunch`, the unelevated updater then starts `<root>\fsvncviewer.exe` with no arguments (`CreateProcess`, working directory = root), also when the elevated child did the install, and also after a failure, a declined UAC prompt or nothing to install (the previous version is intact); only a failed rollback or repair (exit 6, `kExitBroken`) leaves it closed. If `<root>\fsvncviewer.exe` is missing, the relaunch is skipped and logged. The viewer must run as the user: the `--elevated` child never starts it, and the updater also checks its own token (`TokenElevation`) and skips the relaunch when it is elevated. The command line parser refuses duplicate options, a second mode flag and option values that start with `--`.
   - Every step and failure (with the install error name and detail) is appended to `<state>\updater.log` (reset above 256 KiB); failures also write `failed <error>` to `last-result.txt`.
   9. on failure, show a message box with the error, "previous version restored", and an offer to open the release page.
6. **Confirmation**: on the first timer tick after start the viewer reads `<state>\last-result.txt`. If it records a successful install of exactly the running version, a small notice "FarSightVNC was updated to vX." is shown without activation (the update dialog in its Updated state, same ownership and full screen rules as step 1), and the file is renamed to `last-result.ack`, so the notice appears once.
7. **Recovery**: if the viewer starts and `<root>\.fsv-update\journal` exists, an install was interrupted. The viewer schedules `fsvncupdater --recover` at exit, the same way as step 4.

## Install transaction (`applyInstall`)

Journal: `<root>\.fsv-update\journal`, a text file flushed after each line.

| Line | Meaning |
|---|---|
| `begin <n>` | transaction started for n files |
| `swap <i> <had-old:0/1>` | written before swap i |
| `done <i>` | written after swap i |
| `committed` | all swaps verified |

1. Preconditions, with nothing changed if any fails:
   - no pending journal;
   - free space ≥ Σsize + 1 MiB;
   - no target in use, checked with an exclusive open;
   - the target directories are writable.
2. Copy the sources to `.fsv-update\new\<rel>` and verify SHA-256 on the copy.
3. Per file:
   - move the old target to `.fsv-update\backup\<rel>` with `MoveFileExW`;
   - move `new\<rel>` to the target with `MoveFileExW` (`MOVEFILE_WRITE_THROUGH`; same volume, so it is a rename).
4. Verify every installed file (size + SHA-256). Write `committed` and delete `.fsv-update`.
5. On failure, undo in reverse order: delete each new target and move its backup back. If a restore fails, the result is `RollbackFailed` and the journal is kept for `recoverInstall`.

## Threats considered

| Threat | Mitigation |
|---|---|
| Malicious release or asset (GitHub account or CDN compromise) | ECDSA-signed manifest with a compiled-in key; per-file hashes |
| Downgrade / replay | Manifest version must equal the tag and be greater than the running version; rechecked against the installed exe at install time |
| MITM / TLS stripping | HTTPS only, system certificate validation, no HTTPS→HTTP redirect, asset URL prefix pinned |
| Zip bomb / path traversal | Sizes bounded by the signed manifest; output paths come from the validated manifest, never from zip entry names |
| Corrupt or partial download | Size + SHA-256 checks; temp file, then rename; `ready` marker written last |
| TOCTOU between verification and install | The updater copies files into the install folder's work dir and verifies the copy before swapping |
| Elevated parsing of untrusted data | The elevated process only parses the signed manifest after signature verification. It parses no zip and makes no network calls |
| Concurrent updates | Per-root named mutex; the journal refuses a second transaction |
| Unrelated process with the same name | Process matching uses the full image path |
| DLL planting next to the updater | `SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)` at start; `/DEPENDENTLOADFLAG:0x800`; only system DLLs are imported |

## Known limitations (accepted)

- Same-user attackers are out of scope. Anyone running as the user can already replace a portable exe in a user-writable folder. The elevated case launches the updater from `%LOCALAPPDATA%`, which is the standard "UAC is not a security boundary for same-user" caveat.
- v0.2.1a and older have no updater. v1.0.0a (the first release with it; v0.3.0a was never published) must be installed manually once, into a new folder because the layout changed (flat, 64-bit only).
- The `fsvncupdater` waiting process stays alive while other viewer processes of the same installation are still open. It does so by design and uses negligible resources.
- No GUI progress during install; replacing the few files takes well under a second.
- The full screen deferral only sees the shells of the viewer process that shows the notice; a full screen session in another viewer process does not delay it.
- Elevated install path (pre-existing, not changed by the restart work): the unelevated viewer copies `fsvncupdater.exe` into the user-writable `<state>\bin` and starts it there, and the elevated child writes `last-result.txt` and removes `pending` in the user-writable state directory. A same-user attacker is out of scope (see above), but over-the-shoulder UAC (a standard user approving with an administrator's credentials) weakens that assumption: the administrator elevates a binary the standard user could have replaced. Unattended or silent installs stay out of scope until this is closed (for example by running the elevated part from a protected location).
- With `--relaunch`, the viewer is started again after every outcome except a failed rollback or repair (exit 6); if another updater of the same installation is already waiting, the relaunched viewer keeps it waiting and the update installs when that viewer exits.
