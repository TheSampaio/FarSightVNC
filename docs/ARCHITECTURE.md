# FarSightVNC — estrutura do repositório e build

O FarSightVNC é um fork do TightVNC 2.8.90 em Win32/C++20. Cada projeto (um
executável, uma DLL, uma biblioteca estática ou um programa de teste) tem a sua
pasta e o seu `CMakeLists.txt`. O build é só CMake; não há solução nem projetos
do Visual Studio.

## Pastas

```
apps/          projetos que geram um .exe ou uma .dll
  viewer/        fsvncviewer.exe (alvo tvnviewer), o viewer
  updater/       fsvncupdater.exe (alvo farsight-updater), o atualizador
  server/        tvnserver.exe (alvo tvnserver), servidor e interface de controle
  hookldr/       hookldr.exe, carregador dos ganchos do servidor
  screen-hooks/  screenhooks64.dll (alvo screenhooks), ganchos globais do servidor
  setup-helper/  setup-helper.dll, ações customizadas do instalador MSI do servidor
libs/          bibliotecas estáticas (sem o sufixo -lib)
  util, thread, io, file, network, region, rfb, gui, win-system, log-writer,
  log-server, config, client-config, ft-common, ft-client, viewer-core,
  updater                                    (viewer e atualizador)
  server-app, control-app, server-config, wsconfig, ft-server, http-server,
  desktop, desktop-ipc, fb-update-sender, rfb-sconn, win-event-log  (servidor)
tests/         programas de teste nativos, um por pasta (sem o sufixo -test)
  viewer-keyboard, viewer-input-queue, viewer-favorites, viewer-clipboard-files,
  viewer-security, viewer-keysym, server-identity, input-control,
  session-assist, updater
third_party/   código de terceiros sem modificação: zlib, libjpeg, lucide (ícones)
packaging/     instaladores: inno/ (Setup do viewer), wix/ (fontes WiX herdados,
               com o LICENSE.txt que vai no shipping)
cmake/         funções comuns (FsvTargets.cmake) e o cabeçalho pré-compilado
tools/         build.ps1, scripts de teste, servidores falsos, release/
docs/          documentação e relatórios
assets/        ícones e imagens da marca
```

`server-app` e `control-app` (antes `tvnserver-app` e `tvncontrol-app`) são
código do servidor, mas ficam em `libs/` porque não geram binário próprio: são
ligadas a `tvnserver.exe`, `hookldr.exe`, `screenhooks64.dll` e
`setup-helper.dll`.

Os alvos CMake mantêm os nomes antigos dos executáveis e testes (`tvnviewer`,
`farsight-updater`, `tvnserver`, `viewer-keyboard-test`, `updater-test`, ...); as
bibliotecas usam o nome da pasta (`io`, `config`, `updater`, ...).

## Includes

O código inclui cabeçalhos pelo nome da pasta do projeto, por exemplo
`#include "network/socket/SocketIPv4.h"` ou `#include "viewer/resource.h"`.
Por isso `libs/`, `apps/` e a raiz do repositório (para
`"third_party/zlib/zlib.h"`) são raízes de include de todos os alvos
(`FSV_INCLUDE_ROOTS` no `CMakeLists.txt` da raiz). Uma pasta nova em `libs/` ou
`apps/` fica acessível do mesmo jeito. Cabeçalhos e fontes ficam juntos na pasta
do projeto (não há separação `include/` e `src/`).

Os arquivos seguem o nome da classe em PascalCase. Ficam em minúsculas só os
nomes convencionais ou herdados: `main.cpp`, `resource.h`, `cmake/fsv_pch.h`,
`util/winhdr.h`, `util/inttypes.h`, `network/socket/sockdefs.h`,
`rfb/keysymdef.h`, `region/x11region.*` e `util/md5.*`.

## Build

Requisitos: Visual Studio 2026 (ou Build Tools) com MSVC v145 e Windows SDK
10/11, e CMake 4.2 ou mais novo (gerador `Visual Studio 18 2026`; o Visual Studio
traz um).

```powershell
.\tools\build.ps1                                   # tudo, x64 Release
.\tools\build.ps1 -Configuration Debug
.\tools\build.ps1 -Target Rebuild -Test             # do zero, depois o CTest
.\tools\build.ps1 -Project tvnviewer,farsight-updater,updater-test
```

O script usa os presets de `CMakePresets.json` (`x64-release`, `x64-debug`) e
grava os logs em `build-logs/`. Os mesmos presets funcionam direto:

```powershell
cmake --preset x64-release
cmake --build --preset x64-release --parallel
ctest --preset x64-release
```

No Visual Studio, File > Open > Folder na raiz do repositório abre o projeto
CMake com esses presets e também com `ninja-x64-release` e `ninja-x64-debug`
(Ninja precisa do ambiente do Visual Studio ou de um Developer PowerShell).

Saídas:

- binários (`.exe`, `.dll`, `.lib`, `.pdb`): `build/bin/x64/<Config>/`, a pasta
  que os scripts de `tools/release/` e a documentação usam;
- árvores do CMake: `build/cmake/<preset>/`;
- `win-event-log` gera `MessageProvider.h`, `.rc` e `MSG00409.bin` com `mc.exe`
  dentro da árvore do CMake (`generated/win-event-log/`).

Todos os alvos usam CRT estática (`/MT`, `/MTd`), C++20, `/W3` (o atualizador
usa `/W4 /WX`) e, em Release, `/GL` e `/LTCG`. O viewer e as bibliotecas dele
usam cabeçalho pré-compilado (`FSV_USE_PCH`, ligado por padrão); os alvos do
servidor e do atualizador compilam sem.

FarSightVNC é só 64 bits. Os presets `win32-*` continuam no arquivo, mas não são
compilados, testados nem distribuídos.

## Testes

`ctest --preset x64-release` (ou `tools\build.ps1 -Test`) roda os testes
registrados: viewer-keyboard-test, viewer-input-queue-test,
viewer-favorites-test, viewer-clipboard-files-test, viewer-security-test,
input-control-test, session-assist-test (chat e modo privacidade),
server-identity-test, server-identity-strings (varre os
binários do servidor) e updater-test. `viewer-keysym-test` é um conversor de
sequências de teclas e não entra no CTest. Os testes de integração (teclado, DPI, fuzzing, sessão longa,
fechamento da janela em `window-close-test.ps1`)
são scripts em `tools/`; os de release ficam em `tools/release/`.
