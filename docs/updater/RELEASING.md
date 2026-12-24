# Releasing FarSightVNC (owner procedure)

Every release that the in-app updater can install is a GitHub release of
`TheSampaio/FarSightVNC` with three required update assets, one of them signed by the
owner's offline key. **Every shipped release must have all three.** A release
with only the zip is not installable: the viewer says "This release cannot be
installed automatically" and offers only the releases page. (v1.0.0a to
v1.2.0a were published without the manifest and signature, so they had to be
installed by hand.) The design and the threat model are in `DESIGN.md`; the
manifest grammar is in `libs/updater/Manifest.h`; the scripts are described in
`tools/release/README.md`.

The public key that the viewer trusts is compiled into
`libs/updater/TrustedKeys.cpp`. The private key never enters the repository.

An optional viewer-only installer may be attached as a fourth asset, after
compilation and install/uninstall validation described in
[`docs/installer/README.md`](../installer/README.md). It stays outside the
portable shipping folder, zip and update manifest. Installer sources alone
do not mean that a tested Setup is available.

## 1. Prepare the version

1. Bump the version as `CLAUDE.md` requires (`apps/viewer/tvnviewer.rc` and
   `apps/updater/farsight-updater.rc`, both numeric and string fields;
   `CLAUDE.md`, `AGENTS.md`, `README.md`, `MODIFICATIONS.md`).
2. Commit. The tag of the release must be exactly `v<version>` (for example
   `v1.0.0a`). The signed manifest version must equal the tag without the `v`,
   otherwise the viewer refuses the update.

## 2. Build

Release builds of the three CMake targets. FarSightVNC is 64-bit only: x64 is the
default platform of `tools\build.ps1` and the only one that is built, tested and
shipped (the `win32-*` presets of `CMakePresets.json` remain but are unsupported).

```powershell
powershell -NoProfile -File .\tools\build.ps1 -Project updater-test,farsight-updater,tvnviewer -Configuration Release
```

(`-Project` takes a list of CMake targets; a comma separated string also works
with `-File`. `tools\build.ps1` with no arguments builds every target in x64
Release.) Run
`build\bin\x64\Release\updater-test.exe` and
`tools\release\Test-ReleaseScripts.ps1`. All must pass before signing.

## 3. Shipping folder

```
FarSightVNC-v<version>\
  fsvncviewer.exe
  fsvncupdater.exe
  LEIAME.txt      (Portuguese)
  LICENSE.txt
  README.txt      (English)
```

The layout is flat (no sub-folders) and 64-bit only; there is no `bin\x86`.

`README.txt` and `LEIAME.txt` carry the version and the changes of this release;
their sources are in `docs/shipping/`. Copy `fsvncviewer.exe` and
`fsvncupdater.exe` from `build\bin\x64\Release` and `LICENSE.txt` from
`packaging\wix\LICENSE.txt`. Do not add any other
file: every file in the folder is listed in the signed manifest and, in a folder
that holds a `LICENSE.txt`, installed on the user's machine (at most 64 files,
each at most 64 MiB, paths of at most four segments of `A-Z a-z 0-9 . _ -`).
The same five files are the entire zip.

## 4. Zip

The zip must be named `FarSightVNC-v<version>.zip`, with the five files as
entries at the root (no sub-folders; the signed manifest and its signature are
separate release assets next to the zip, because the manifest pins the zip's
hash) and `/` separators. Do not use
`Compress-Archive` (it writes `\` separators on Windows PowerShell 5.1).

```powershell
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$dir = "$env:USERPROFILE\Desktop\FarSightVNC-v1.0.0a"
$zip = "$dir.zip"
if (Test-Path $zip) { Remove-Item $zip }
$archive = [IO.Compression.ZipFile]::Open($zip, 'Create')
try {
  foreach ($file in Get-ChildItem $dir -Recurse -File) {
    $name = $file.FullName.Substring($dir.Length + 1).Replace('\', '/')
    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $file.FullName, $name, 'Optimal')
  }
} finally { $archive.Dispose() }
```

## 5. Sign

```powershell
.\tools\release\New-UpdateManifest.ps1 `
  -ShippingDirectory $env:USERPROFILE\Desktop\FarSightVNC-v1.0.0a `
  -ZipPath $env:USERPROFILE\Desktop\FarSightVNC-v1.0.0a.zip `
  -Version 1.0.0a `
  -PrivateKeyPath $env:USERPROFILE\.farsightvnc-signing\update-key-1.private.blob `
  -OutDirectory $env:USERPROFILE\Desktop
```

It writes `farsightvnc-update.manifest` and `farsightvnc-update.manifest.sig`
(64-byte raw signature), re-verifies the signature and checks that the zip holds
exactly the manifest's files with identical hashes. Never sign a version or a
package you did not build yourself, and never copy or print the private key.

## 6. Verify locally before publishing

The script already self-verifies. The strongest check is the production code
path against the real files, with no network:

```powershell
build\bin\x64\Release\updater-test.exe --stage-local v1.0.0a <folder with the three assets> <empty state dir> <previous version>
```

It runs `stageUpdate` with the compiled-in production keys on the local files and
exits 0 only if the signature, the version binding and every hash are accepted.
`tools\release\Test-EndToEndInstall.ps1` goes further: it installs the real
release over a copy of the previous shipping folder (waiting for a running
viewer, keeping user files, rejecting a tampered staging, refusing a downgrade).
Run it with `-ReleaseDir` (the folder holding the three assets) and
`-OldShipping` (an older shipping folder, in the flat layout or in the legacy
`x64\tvnviewer.exe` layout, whose x64 executable the script copies as
`fsvncviewer.exe`). It runs a Full layout install (`LICENSE.txt` next to the
viewer), a Standalone install (only the two executables are written; a user's
`README.txt` in the folder stays untouched), the tamper test and the downgrade test.

The script starts no server and connects nowhere, and it fails if the old viewer
it starts opens any TCP connection. It also keeps the viewers it starts away from
your own settings, saved computers and history:

- It refuses to run (exit 2) while any `fsvncviewer.exe` or `tvnviewer.exe` is
  running, because such a viewer reads and writes the same registry keys. Close
  them first.
- The viewer has no option for another settings location, so before any viewer
  or updater starts the script exports `HKCU\Software\TightVNC\Viewer` and
  `HKCU\Software\FarSightVNC\Viewer` with `reg export` to
  `%TEMP%\FarSightVNC-e2e-registry-backup\` (it prints the path) and replaces
  both with a minimal fixture: no history, no favorites, no saved hosts,
  `ShowOnlineStatus=0`, `Updater\AutoCheck=0` and a `FarSightE2EFixture=1`
  marker value. Nothing is left to probe, resolve by DNS or check for updates.
- At the end, in a `finally` block that also runs after a failure, a timeout or
  Ctrl+C, it stops the processes it started, deletes the fixture, imports the
  backup, exports the keys again and compares that export byte for byte with
  the backup (check "real viewer registry keys restored and byte-identical to
  the backup"). A key that did not exist before is deleted. The backup folder
  is removed only when the comparison passed; otherwise the script prints
  "REGISTRY NOT RESTORED" and keeps it.
- If the backup folder already exists, or a key still holds the
  `FarSightE2EFixture` marker, the script refuses to start, so that it never
  backs up the fixture in place of your settings.

### Recovering the viewer settings after a crashed run

If the run was killed (closed console, `Stop-Process`, power loss) the `finally`
block did not run: the registry still holds the fixture and
`%TEMP%\FarSightVNC-e2e-registry-backup\` holds your settings. Restore them by
hand:

1. Close every viewer, including the ones the test started (their path is under
   `%TEMP%\fsv-e2e-*` or `%LOCALAPPDATA%\FarSightVNC\Updates\*\bin`). A viewer
   that is still running would write the fixture back when it exits.
2. Read `state.txt` in the backup folder. For each key with `existed=True`,
   delete the key and import its file; for a key with `existed=False`, only
   delete it:

   ```powershell
   $b = "$env:TEMP\FarSightVNC-e2e-registry-backup"
   Get-Content "$b\state.txt"
   reg delete HKCU\Software\TightVNC\Viewer /f
   reg import "$b\TightVNC-Viewer.reg"
   reg delete HKCU\Software\FarSightVNC\Viewer /f
   reg import "$b\FarSightVNC-Viewer.reg"
   ```

3. Check the result: each new export must be identical to the backup
   (`fc.exe /b` prints "no differences encountered"):

   ```powershell
   reg export HKCU\Software\TightVNC\Viewer "$b\check-TightVNC.reg" /y
   fc.exe /b "$b\TightVNC-Viewer.reg" "$b\check-TightVNC.reg"
   reg export HKCU\Software\FarSightVNC\Viewer "$b\check-FarSightVNC.reg" /y
   fc.exe /b "$b\FarSightVNC-Viewer.reg" "$b\check-FarSightVNC.reg"
   ```

4. Only then delete the backup folder. `state.txt` also names the run's temp
   folder (`%TEMP%\fsv-e2e-<id>`), which can be deleted as well.

## 7. Publish on GitHub

1. Create the release with the tag exactly `v<version>`. Mark it **pre-release**
   for `a` and `b` versions; never for a stable version.
2. Upload the three assets with these exact names:
   - `FarSightVNC-v<version>.zip`
   - `farsightvnc-update.manifest`
   - `farsightvnc-update.manifest.sig`
3. Paste the release notes (template below). The viewer shows them in the update
   dialog, so keep them readable as plain text.
4. Do not edit or replace an asset after publishing; publish a new version
   instead (a replaced zip would no longer match the signed manifest).
5. Check the published assets (read-only, needs the `gh` CLI):

   ```powershell
   .\tools\release\Test-ReleaseAssets.ps1 -Tag v<version> -DownloadZip
   ```

   It verifies that the three assets are attached, that the signature verifies
   with a key compiled into the viewer (`libs/updater/TrustedKeys.cpp`), that
   the manifest version equals the tag, and that the manifest's package size
   (and, with `-DownloadZip`, its SHA-256) matches the uploaded zip. It must
   pass; if it fails, fix the release before announcing it.

### Release notes template

```markdown
## Security fixes
- ...

## Bug fixes
- ...

## Improvements
- ...

Updating: Help > Check for Updates (tray menu, window menu or About dialog), or
download the zip and extract it over the old folder. Versions older than the
first release with the updater must be updated manually once.
```

Omit an empty section, but keep the order. Describe security fixes for users, not
as an exploit recipe.

## 8. Key management

- **Backup.** Keep at least two offline copies of
  `%USERPROFILE%\.farsightvnc-signing\update-key-<id>.private.blob` (for example two
  encrypted USB drives kept in different places). Never store it in the repository,
  in cloud sync folders, in CI or in chat. The file is ACL-restricted to the owner
  with no inherited entry, and a key directory created by the script is restricted
  the same way (`New-UpdateSigningKey.ps1` does this and fails if an inherited ACE
  remains). `.gitignore` ignores `*.private.blob` and `.farsightvnc-signing/` as a
  second line of defence.
- **Rotation.** Generate the next key with `tools\release\New-UpdateSigningKey.ps1
  -Id 2 -OutDirectory <outside the repository>`. Add the printed public key to
  `libs/updater/TrustedKeys.cpp` as id 2 next to key 1, and ship one release that
  is still signed with key 1. Releases after that can be signed with key 2; key 1
  can be removed from the code in a later release.
- **Suspected leak.** Treat it as lost (below) and rotate as soon as possible,
  because whoever holds the key can sign an update that every installed viewer
  accepts.
- **Lost key.** Installed viewers only trust keys compiled into them, so they can
  not be moved to a new key by an update signed with a key you no longer have. Generate
  a new key, publish a release whose `TrustedKeys.cpp` contains it, and tell users
  to download that release manually once (the viewer cannot install it; it
  shows the release page when a signature does not verify). From that release on,
  automatic updates work again with the new key.

## Release checklist

- [ ] Version bumped everywhere, committed, tag `v<version>` matches
- [ ] Release builds of `tvnviewer`, `farsight-updater`, `updater-test` (x64 only), tests pass
- [ ] Shipping folder has exactly the five files of section 3
- [ ] Zip made with `/` separators, the five entries at the root
- [ ] Manifest and signature created with the offline key, script reports verified
- [ ] `--stage-local` (and, if possible, the end-to-end script, with every viewer closed) accepted the real assets
- [ ] GitHub release (pre-release for a/b) with the three assets and the notes
- [ ] `Test-ReleaseAssets.ps1 -Tag v<version> -DownloadZip` passes against the published release
