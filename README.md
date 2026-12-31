<p align="center">
  <img src="assets/images/logo-far-sigh-vnc.png" alt="FarSightVNC logo — a white falcon on a blue background" width="180">
</p>

<h1 align="center">FarSightVNC</h1>

<p align="center">
  A native Windows VNC viewer, built on TightVNC and refined for everyday remote work.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.14.0-blue" alt="Version 1.14.0">
  <img src="https://img.shields.io/badge/status-alpha-orange" alt="Alpha status">
  <img src="https://img.shields.io/badge/platform-Windows-0078D4" alt="Platform: Windows">
  <img src="https://img.shields.io/badge/language-C%2B%2B-00599C" alt="Language: C++">
  <a href="packaging/wix/LICENSE.txt"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-green" alt="License: GPL-2.0-or-later"></a>
</p>

<p align="center">
  <a href="#what-is-farsightvnc">About</a> ·
  <a href="#highlights">Highlights</a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#building-from-source">Build</a> ·
  <a href="#license-and-credits">License</a>
</p>

## Showcase

![FarSightVNC home screen with favorite and recent connections](docs/media/showcase-home.webp)

## What is FarSightVNC?

FarSightVNC is a **fork of TightVNC 2.8.90**, focused on improving the Windows Viewer: keyboard handling, display scaling, input responsiveness, connection management and stability.

It keeps the native C++/Win32 foundation and RFB protocol implementation of TightVNC, with targeted changes rather than a rewrite. The repository also retains the upstream server, shared libraries and installer projects; FarSightVNC development currently centers on the **Viewer**.

**Current version: v1.14.0.** The original TightVNC version remains the upstream baseline, separate from FarSightVNC's own version number. See [MODIFICATIONS.md](MODIFICATIONS.md) for the dated modification history.

## Highlights

| Area | What FarSightVNC adds |
| --- | --- |
| **Keyboard** | Physical key tracking, balanced key releases, dead-key and AltGr handling, and fixes for ABNT2 and US-International layouts. System shortcuts can be forwarded while the connected Viewer window is active, including in windowed mode. |
| **Display** | Per-monitor DPI handling, scaling based on the remote framebuffer, monitor selection for full screen and horizontal mouse-wheel support. Sessions start scaled to the window. |
| **Responsiveness** | A dedicated input-sending thread keeps network writes off the UI thread. Ordered input delivery and `TCP_NODELAY` address avoidable input delays. |
| **Rendering** | GDI by default, with an optional Direct3D 11 / Direct2D presentation path for GPU scaling and automatic fallback to GDI. |
| **Everyday use** | Tabbed connection options, favorite hosts, recent connections, a floating full-screen toolbar and assisted reconnection with bounded retries. |
| **Stability** | zlib 1.3.2, decoder fuzzing tools, a framebuffer bounds fix and regression harnesses for input, rendering and connection behavior. |

The Viewer also retains TightVNC capabilities such as multiple RFB encodings, view-only sessions, clipboard exchange and file transfer where supported by the server.

The session toolbar can release keyboard input to the local computer. Local shortcuts are configurable in Settings > Input; Print Screen is local by default. Favorites stay fixed above the scrolling recent connections.

Clipboard **file** paste is an optional FSVC extension requiring FarSightVNC support on both ends. It is dormant with existing TightVNC servers, which keep their normal Ctrl+V behavior. Only the viewer and updater are distributed.

Per-user installer sources and build prerequisites are in [docs/installer/README.md](docs/installer/README.md). The installer still needs compilation and installation testing before publication; the portable package remains available as before.

## Getting started

You need a running VNC server and a built Viewer executable. To build your own, follow [Building from source](#building-from-source).

Launch `fsvncviewer.exe` (at the root of the release zip; 64-bit Windows 10/11 only), enter the server address and connect. **Breaking change in v1.0.0a:** the executable was `tvnviewer.exe` in earlier versions and the 32-bit version is no longer provided; update shortcuts and scripts that point to it. Settings, `.vnc` files and command-line options are unchanged.

```powershell
# Open the connection dialog
.\build\bin\x64\Release\fsvncviewer.exe

# Connect using an explicit TCP port (double colon)
.\build\bin\x64\Release\fsvncviewer.exe 192.168.1.20::5900

# Try the optional GPU presentation path
.\build\bin\x64\Release\fsvncviewer.exe -renderer=gpu 192.168.1.20::5900
```

Renderer modes are `gdi`, `auto` and `gpu`. **GDI is the default**; GPU presentation does not move RFB decoding to the GPU. See [RenderSettings.h](apps/viewer/RenderSettings.h) for mode selection and configuration sources.

### Connection security

The current Viewer has **no native TLS/VeNCrypt support**. For remote access across untrusted networks, use an SSH tunnel or VPN; VNC authentication alone does not encrypt the session.

The repository includes a [secure connection guide](docs/seguranca/tunel-ssh-vpn.md) and a [VeNCrypt assessment](docs/seguranca/avaliacao-vencrypt.md), both in Portuguese.

## Architecture

FarSightVNC is a native C++ desktop application. Win32 windows and dialogs handle the interface, the Viewer core manages the RFB session, and shared libraries provide transport, framebuffer operations, configuration and platform services.

```mermaid
flowchart LR
    User[User] --> UI["tvnviewer + gui<br/>Win32 interface and input"]
    UI --> Queue["InputEventSender<br/>Dedicated input queue"]
    Queue --> Transport["network + io-lib<br/>TCP transport"]
    Transport <-->|RFB| Server[VNC server]
    Transport --> Core["viewer-core + rfb<br/>Session, decoding, framebuffer"]
    Core --> Display["DesktopWindow<br/>GDI or optional D3D11 / D2D"]
    Display --> User
```

The diagram shows the main session paths; configuration, file transfer and platform helpers support these components.

| Directory | Responsibility |
| --- | --- |
| [`apps/viewer/`](apps/viewer/) | Application entry point, connection windows, keyboard integration, scaling, full-screen UI and presentation. |
| [`libs/viewer-core/`](libs/viewer-core/) | Client session lifecycle, authentication, incoming RFB messages and queued outgoing input. |
| [`libs/rfb/`](libs/rfb/) | Shared RFB definitions, keysyms, framebuffer primitives and encoding support. |
| [`libs/network/`](libs/network/), [`libs/io/`](libs/io/) | Sockets and stream I/O. |
| [`libs/gui/`](libs/gui/), [`libs/win-system/`](libs/win-system/) | Native UI helpers, DPI utilities, keyboard hooks and Windows integration. |
| [`libs/client-config/`](libs/client-config/), [`libs/config/`](libs/config/) | Viewer options, favorites, connection history and configuration infrastructure. |
| [`libs/ft-client/`](libs/ft-client/), [`libs/ft-common/`](libs/ft-common/) | Client-side file transfer and shared transfer protocol code. |
| [`third_party/zlib/`](third_party/zlib/), [`third_party/libjpeg/`](third_party/libjpeg/) | Bundled compression and JPEG dependencies. |
| [`apps/updater/`](apps/updater/), [`libs/updater/`](libs/updater/) | The updater executable (`fsvncupdater.exe`) and the update library (manifest, signature, staging, install). |
| `apps/server/`, `libs/server-app/`, `libs/control-app/`, `libs/rfb-sconn/` | Retained upstream server implementation. |
| [`tests/`](tests/) | Native regression programs (one folder per test executable). |
| [`packaging/`](packaging/) | Installers: the Inno Setup viewer installer and the upstream WiX sources. |
| [`tools/`](tools/), [`docs/`](docs/) | Build scripts, test servers, regression tools, measurements and engineering reports. |

The layout (`apps/`, `libs/`, `tests/`, `third_party/`, ...) and the build are described in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

For compatibility, much of the Viewer configuration still uses `HKCU\Software\TightVNC\Viewer`. FarSightVNC favorites use the separate `HKCU\Software\FarSightVNC\Viewer\Favorites` key.

## Building from source

### Prerequisites

- Windows with Visual Studio or Visual Studio Build Tools and the **Desktop development with C++** workload.
- **MSVC v145** and a **Windows 10/11 SDK**.
- **CMake 4.2** or later (the `Visual Studio 18 2026` generator; Visual Studio ships one). The `CMakeLists.txt` files themselves need 3.25.
- PowerShell for the build and test scripts.
- Python 3 for the Python-based test servers and probes; it is not required to run the Viewer.

Windows XP is no longer a supported build target.

From the repository root:

```powershell
# Build everything (viewer, updater, server, libraries, tests): Release, 64-bit
.\tools\build.ps1

# Debug, or both configurations, or a clean rebuild
.\tools\build.ps1 -Configuration Debug
.\tools\build.ps1 -Configurations Release, Debug -Target Rebuild

# Some targets only, then their tests
.\tools\build.ps1 -Project tvnviewer, farsight-updater, updater-test -Test
```

CMake is the only build system. `tools\build.ps1` configures and builds the presets of [`CMakePresets.json`](CMakePresets.json) (`x64-release`, `x64-debug`, Visual Studio 18 2026 generator). The same presets work directly:

```powershell
cmake --preset x64-release
cmake --build --preset x64-release --parallel
ctest --preset x64-release
```

Visual Studio opens the repository folder as a CMake project (File > Open > Folder) and offers the same presets, plus `ninja-x64-release` and `ninja-x64-debug`.

| Configuration | Viewer output |
| --- | --- |
| Release / x64 | `build\bin\x64\Release\fsvncviewer.exe` |
| Debug / x64 | `build\bin\x64\Debug\fsvncviewer.exe` |

Every binary (`fsvncviewer.exe`, `fsvncupdater.exe`, `tvnserver.exe`, the test programs) lands in `build\bin\x64\<Configuration>\`; the CMake build trees are in `build\cmake\<preset>\`. FarSightVNC is 64-bit only: the `win32-*` presets remain, but they are unsupported (not built, tested or shipped, and a 32-bit build has the updater unavailable).

Precompiled headers (`cmake/fsv_pch.h`: `util/winhdr.h` plus the STL headers in use) are on by default; pass `-DFSV_USE_PCH=OFF` at configure time to compare. Sources whose include order the header would change are excluded from it, listed in each `CMakeLists.txt`. Each PCH target keeps its own `.pch` (about 100 MB per library in Debug), so a Debug build needs roughly 2 GB of disk.

Build logs are written to `build-logs/`.

## Testing

The repository includes native regression projects and integration scripts. Choose the checks relevant to your change; GUI and GPU checks require an interactive Windows session.

```powershell
# Build and run the keyboard regression executable
.\tools\build.ps1 -Project viewer-keyboard-test
.\build\bin\x64\Release\viewer-keyboard-test.exe

# Build everything and run all CTest tests
.\tools\build.ps1 -Test

# Keyboard end-to-end check against a local recording RFB server (Python 3)
.\tools\keyboard-e2e-test.ps1 -Viewer .\build\bin\x64\Release\fsvncviewer.exe

# GPU presenter regression check (requires an existing Release/x64 build)
.\tools\gpu-presenter-test.ps1

# Decoder bounds regressions against a local fuzzing server (Python 3)
.\tools\fuzz-test.ps1 -Regression -Viewer .\build\bin\x64\Release\fsvncviewer.exe
```

Additional programs in [`tests/`](tests/) cover input queue behavior (`viewer-input-queue-test`), keysyms (`viewer-keysym-test`), favorites, toolbar and reconnection policies (`viewer-favorites-test`), clipboard files, security limits, the server identity and the updater. Other scripts cover real-input keyboard checks, DPI/display behavior, connection smoke tests, latency measurements and long-running sessions.

See [`tools/`](tools/) for parameters and prerequisites, and [`docs/reports/`](docs/reports/) for recorded results and limitations. Historical reports describe their tested revisions, not a guarantee for every later build.

## Contributing

Issues and focused pull requests are welcome. For bug reports, include the FarSightVNC version, Windows version, server implementation/version and steps to reproduce. For keyboard or display issues, also include the keyboard layout, DPI settings and renderer mode.

Keep changes aligned with the existing C++/Win32 structure, preserve upstream copyright and license notices, and document modifications in [MODIFICATIONS.md](MODIFICATIONS.md). Run the relevant regression checks and report what was tested.

FarSightVNC versions follow `vMAJOR.MINOR.FIX` with an optional `a` (alpha) or `b` (beta) suffix. Shipped builds increment the appropriate version component; the Windows version resource lives in [`apps/viewer/tvnviewer.rc`](apps/viewer/tvnviewer.rc).

## License and credits

FarSightVNC is distributed under the **GNU General Public License, version 2 or (at your option) any later version** (`GPL-2.0-or-later`). The full license is included in [`packaging/wix/LICENSE.txt`](packaging/wix/LICENSE.txt).

This project is derived from **[TightVNC](https://www.tightvnc.com/) 2.8.90**, Copyright © GlavSoft LLC and the respective upstream contributors. FarSightVNC modifications are credited to the FarSightVNC contributors. Original copyright and license notices are preserved; the fork's changes are documented in [MODIFICATIONS.md](MODIFICATIONS.md).

Bundled third-party components retain their own license terms:

- **zlib** — see [`third_party/zlib/LICENSE`](third_party/zlib/LICENSE).
- **Independent JPEG Group's JPEG library** — see the **LEGAL ISSUES** section of [`third_party/libjpeg/README`](third_party/libjpeg/README).

The software is provided **without warranty**, as described in the license. Thanks to the TightVNC authors and the open-source projects that make this fork possible.
