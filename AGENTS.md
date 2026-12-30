# FarSightVNC — instruções para agentes

## Compatibilidade com a infraestrutura TightVNC (obrigatório)

- **O FarSightVNC substitui o TightVNC na infraestrutura existente do dono, sem mudança nenhuma do outro lado.** O viewer tem de conectar e funcionar contra os servidores TightVNC já instalados: protocolo RFB, tipos de segurança, autenticação, codificações, arquivos `.vnc`, chaves de registro `HKCU\Software\TightVNC\Viewer` e opções de linha de comando continuam compatíveis. Essa regra vence conveniência, desempenho e funcionalidade nova.
- Extensão de protocolo é permitida, mas **só como capacidade negociada e opcional**, nunca como requisito. O servidor anuncia, o viewer habilita apenas o que foi anunciado (`RemoteViewerCore::readCapabilities`), e quando a capacidade está ausente o comportamento tem de ser **idêntico ao anterior**, sem erro, sem aviso e sem caminho degradado visível.
- Toda extensão nova usa a assinatura de fornecedor própria `VendorDefs::FARSIGHT` (`"FSVC"`), nunca `"TGHT"` nem `"STDV"`: `CapsContainer::enable` casa código, fornecedor e nome juntos, e um fornecedor privado impede que um par TightVNC case os mesmos códigos por acidente, hoje ou se o TightVNC passar a usá-los. Códigos novos ficam na faixa `0xFC0004xx` em diante.
- Funcionalidade que exige as duas pontas FarSightVNC (ex.: colagem de arquivos pelo clipboard) é **dormente** enquanto o remoto for TightVNC. Isso é aceitável; quebrar a conexão com TightVNC não é.
- **O shipping atual contém somente o viewer** (`fsvncviewer.exe` + `fsvncupdater.exe`), mais o Setup opcional como asset separado. Nada do TightVNC instalado é tocado.
- **Servidor FarSightVNC: autorizado pelo dono em 2026-11-17, com identidade própria e convivendo com o TightVNC.** Ele NUNCA pode disputar recurso com o servidor TightVNC instalado: precisa de nome de serviço próprio, chave de registro própria (não `HKLM\SOFTWARE\TightVNC\Server`), porta padrão própria (não 5900) e regra de firewall própria. Instalar o servidor FarSight não pode desinstalar, reconfigurar, parar nem migrar o TightVNC existente; as duas coisas ficam de pé na mesma máquina. Substituir o TightVNC server exigiria nova decisão explícita do dono.
- O servidor é asset de instalação separado do viewer: o zip portátil e o manifesto do atualizador continuam com os cinco arquivos na raiz, sem servidor.

## Estrutura e build

- O layout do repositório está em `docs/ARCHITECTURE.md`: executáveis em `apps/`, bibliotecas estáticas em `libs/`, testes em `tests/`, código de terceiros em `third_party/`, instaladores em `packaging/`, scripts em `tools/`.
- O build é só CMake: `tools/build.ps1` (presets `x64-release`/`x64-debug` de `CMakePresets.json`, gerador Visual Studio 18 2026). Os binários ficam em `build/bin/x64/<Config>/`. Não existem mais `.sln` nem `.vcxproj`.
- Os nomes dos alvos CMake continuam os antigos (`tvnviewer`, `farsight-updater`, `tvnserver`, `updater-test`, ...), assim como os nomes de saída (`fsvncviewer.exe`, `fsvncupdater.exe`).

## Versionamento (obrigatório)

- Formato: `vMAJOR.MINOR.FIXs`, onde o sufixo `s` é `a` (alpha), `b` (beta) ou nenhum (estável). Ex.: `v1.2.5a`.
- **Toda mudança entregue (build enviado ao dono / shipping) incrementa a versão**: correção → FIX, funcionalidade → MINOR, quebra de compatibilidade → MAJOR (zera os campos à direita).
- A versão fica em `apps/viewer/tvnviewer.rc` (UTF-16 LE): `FILEVERSION`/`PRODUCTVERSION` numéricos `MAJOR,MINOR,FIX,0` e as strings `FileVersion`/`ProductVersion` com a versão completa (ex.: `0.1.0a`). O texto "Based on TightVNC Viewer 2.8.90" continua indicando a base.
- Registre a versão na mensagem de commit, no `MODIFICATIONS.md` e no `LEIAME.txt` (português) e no `README.txt` (inglês) do shipping, que acompanham os executáveis e o `LICENSE.txt`.
- Shipping na área de trabalho do dono: `Desktop\FarSightVNC-v<versão>\` + `.zip` (substitui a pasta/zip anterior), com apenas `fsvncviewer.exe`, `fsvncupdater.exe`, `LEIAME.txt`, `LICENSE.txt` e `README.txt` na raiz (layout plano; só 64 bits, sem versão 32 bits). Ao lado da pasta e do zip, também no Desktop, ficam `farsightvnc-update.manifest`, `farsightvnc-update.manifest.sig` e `release-notes-v<versão>.md` (o texto da release do GitHub, cópia de `docs/updater/`), substituindo os da versão anterior.
- Toda versão publicada no GitHub DEVE anexar, além do `.zip`, os assets `farsightvnc-update.manifest` e `farsightvnc-update.manifest.sig` gerados por `tools/release/New-UpdateManifest.ps1` a partir do zip exato que foi publicado; sem eles o atualizador do app não instala a versão e só oferece a página de releases. Depois do upload, `tools/release/Test-ReleaseAssets.ps1 -Tag v<versão>` tem de passar (procedimento em `docs/updater/RELEASING.md`).
- Versão atual: `v1.14.0`.

## Publicação no GitHub (padrão do dono)

Quando o dono pedir para publicar ("publica a release"), siga estes passos sem pedir de novo o formato. Só publique com o pedido do dono.

1. Antes de publicar: `develop` limpo, `ctest --preset x64-release` passando, o zip, `farsightvnc-update.manifest`, `.sig` e `release-notes-v<versão>.md` no Desktop, e os exes reportando a versão. Rode `tools/release/Test-EndToEndInstall.ps1` a partir da versão anterior; se ele recusar porque o viewer do dono está aberto, não feche o app do dono, publique e avise que o teste não rodou. Com teste falhando ou build quebrado, não publique.
2. `git push origin develop`.
3. PR de `develop` para `main` com título `chore(release): merge develop into main for FarSightVNC v<versão>`. Corpo em português com duas seções, `## Mudanças` (o que mudou, em linguagem de usuário, terminando com "Inclui a versão v<versão> e o texto da release.") e `## Verificação` (build e warnings, contagens dos testes, testes manuais, e o que falta testar), terminando com a linha de atribuição do Claude Code. Passe o corpo por `--body-file` gravado em UTF-8 sem BOM (no PowerShell 5.1, `--body` com aspas quebra os argumentos).
4. `gh pr merge <n> --merge` (merge commit, sem squash).
5. `git fetch origin` e pegue o SHA completo com `git rev-parse origin/main` (o `--target` abreviado dá HTTP 422).
6. Corpo da release: `docs/updater/release-notes-v<versão>.md` sem a primeira linha (o título `# FarSightVNC v<versão>`), gravado em UTF-8 sem BOM.
7. `gh release create v<versão> --target <SHA> --title "FarSightVNC v<versão>" --notes-file <corpo> --latest` com os três assets do Desktop: `FarSightVNC-v<versão>.zip`, `farsightvnc-update.manifest` e `farsightvnc-update.manifest.sig`.
8. `tools/release/Test-ReleaseAssets.ps1 -Tag v<versão>` tem de terminar com "all checks passed".
9. Sincronize: `git merge --ff-only origin/main` no `develop` e `git push origin develop`.
10. Grave o checkpoint no Brain e responda ao dono com o link da release, o PR, o SHA do merge e o que não foi verificado.

## Commits (obrigatório)

- **Commits atômicos**: cada commit contém uma única mudança lógica e coesa (uma correção, uma funcionalidade, um refactor, uma atualização de docs ou um bump de versão), que compila e passa nos testes sozinha. Não misture mudanças não relacionadas no mesmo commit; divida o trabalho em vários commits quando necessário.
- Mensagens no padrão Conventional Commits (`tipo(escopo): resumo`), com corpo explicando o quê e o porquê quando não for óbvio.
- Mudanças do dono que estejam no working tree vão em commits próprios, separados do trabalho dos agentes.
