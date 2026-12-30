# FarSightVNC — nova UI dos diálogos e abas: relatório

Branch: `develop`, a partir de `df6befb` (v1.4.0a). Versão ainda não incrementada: o próximo shipping seria `v1.5.0a`.
Commits: `git log df6befb..HEAD`.

## Diálogos com a nova UI

- **`DialogTheme`** (`tvnviewer/DialogTheme.*`): o tema dos diálogos clássicos num lugar só. Cobre a paleta Auto/Claro/Escuro com troca ao vivo, Segoe UI 9, quadro escuro, caixas de seleção, campos, group boxes, abas, rótulos desabilitados e list views. O `UpdateDialog` passou a usá-lo.
- **Tela de senha**: título FarSightVNC, "Password required", uma linha com o host, campo de senha, "Show password" e Connect/Cancel à direita. Ela vem para a frente sozinha, com o cursor no campo. Os valores de retorno e o cancelamento não mudaram, e a senha nunca vai para o log.
- **Diálogos pequenos**: aviso de tela cheia (o botão "ОК" em cirílico virou "OK"), colagem de arquivos e ajuda da linha de comando.
- **Reconexão**: o TaskDialog não tem tema escuro, então foi trocado por um diálogo próprio (`IDD_RECONNECT`). O contrato de `show()`, os IDs 1001/1002/1003, a contagem regressiva e o "Stop retrying" foram mantidos.
- **Opções de conexão** e **transferência de arquivos** (janela principal, Nova pasta, Renomear, Arquivo existe).
- Correção de passagem: `Theme::customDrawButton` agora só desenha controles BUTTON. Antes, uma list view escura aparecia como botão de rádio.

## Abas

- `TabModel` aceita N abas, com testes. Uma aba nova entra à direita da ativa e já fica ativa. Ao fechar uma aba, a vizinha da direita assume, ou a da esquerda.
- Cada sessão tem o seu `SessionHost`, que é a própria aba. O título da janela segue a aba ativa. Tamanho, exibição e maximização só valem para uma janela nova ou com uma aba só. Só a aba ativa entra em tela cheia, e trocar ou fechar essa aba sai da tela cheia antes.
- Barra de título: todas as abas aparecem, com "×" (Lucide `x`) na aba ativa e no hover. Clicar ativa a aba; o "×" ou o botão do meio fecham. O "+" abre uma aba Home ("New tab (Ctrl+T)").
- Desde a 1.13 (parte 1): cada janela tem exatamente uma Home fixada, sempre a primeira aba, com um pino discreto no lugar do "×"; ela não fecha (×, botão do meio, Ctrl+W) e o menu da aba só mostra "Fixada" desabilitado. "+" e Ctrl+T: numa aba Home (a fixada ou uma "Nova aba") o campo de endereço ganha o foco com o texto selecionado; em outra aba abre uma "Nova aba" (Home comum, que fecha) depois da última sessão. Conectar a partir de uma "Nova aba" transforma essa aba na sessão; conectar a partir da Home fixada abre a sessão numa aba própria. `TabKind::PinnedHome`/`NewTabHome` e `normalizePinnedHome()` ficam em `TabPlacement.h`.
- Desde a 1.13 (parte 2): abas entre janelas, como num navegador. Arrastar uma aba de sessão para fora da faixa (ou "Mover para nova janela" no menu da aba) abre uma janela nova sob o ponteiro, com a sua própria Home fixada no índice 0; arrastar para a faixa de outra janela (linha de destino) ou "Mover para a janela ▸" junta a aba àquela janela. A sessão muda de janela sem reconectar: a view é reparentada e `SessionTab::moveTo()` aponta a sessão para a nova janela, então a conexão RFB, o listener de clipboard e o hook de teclado seguem pelo caminho normal de cobrir/descobrir a aba. "Juntar esta janela com ▸" leva todas as abas, inclusive a Home fixada; a janela de destino conta duas Homes e `normalizePinnedHome()` remove a mais recente, mantendo a nativa no índice 0. Uma janela que fica só com a Home depois de mover a última aba fecha. A Home fixada, as Configurações e uma sessão em reconexão não mudam de janela. As abas também são arrastadas dentro da própria faixa (a Home fica primeiro, abas fixadas ficam entre as fixadas).
- Desde a 1.14 (parte 1): o modelo do navegador substitui a Home fixada. Não há aba permanente nem pino: uma janela começa com uma Home; "+" e Ctrl+T sempre abrem uma Home nova no fim da faixa, ativa e com o campo de endereço focado. Conectar a partir de uma Home (campo, cartão ou linha das recentes, em qualquer vista) transforma aquela aba na sessão; linha de comando, arquivo .vnc e conexão recebida abrem uma aba de sessão própria no fim. Fechar uma aba: com outras abas ela só fecha (a vizinha da direita assume); a única aba de uma conexão (ou as Configurações) vira Home; a única aba Home fecha a janela, e a última janela encerra o processo (`afterTabClosed()` em `TabClosePolicy.h`). Fechar a janela (X, Alt+F4, barra de tarefas, `WM_CLOSE`) fecha todas as abas e destrói a janela mesmo quando a sessão termina depois do `WM_CLOSE` (`m_closeRequested`); isso corrige a 1.13, em que a Home fixada recusava fechar e a janela nunca saía. Destacar uma aba abre uma janela só com ela; juntar janelas só move as abas; uma janela que fica sem abas fecha. `TabPlacement.h` tem um único `TabKind::Home`; `normalizePinnedHome()` saiu. Uma Home pode entrar em grupo.
- Grupos de abas (estilo Chrome/Edge), em `TabGroups.h`: "Adicionar a um novo grupo", "Adicionar ao grupo ▸" e "Remover do grupo" no menu da aba; nome editado no próprio chip, cor de uma paleta de 8 (versões clara e escura, contraste testado), chip antes da primeira aba e uma linha da cor sob as abas. Clicar no chip recolhe ou expande; o menu do chip renomeia, muda a cor, recolhe, move o grupo para nova janela, desagrupa ou fecha o grupo. As abas de um grupo ficam sempre juntas; a Home e abas fixadas nunca entram em grupo. Os grupos não são guardados para a próxima execução (as sessões também não são).
- Uma aba inativa fica oculta. A sessão dela continua rodando, mas fica "coberta" como acontece sob as Configurações: sem foco e sem o hook de teclado.
- Uma sessão que termina sozinha vira uma Home na mesma posição. Uma aba que o usuário fecha some quando a sessão acaba (a sessão pode recusar durante uma transferência). A reconexão fica na mesma aba (`ReconnectTab`), e conectar a partir de uma Home a substitui. Fechar a janela fecha todas as abas.
- Atalhos (só com o foco na Home ou nas Configurações): Ctrl+T, Ctrl+W, Ctrl+Tab e Ctrl+Shift+Tab. Na sessão, toda tecla continua indo para o remoto. Ctrl+N ainda abre uma janela nova.
- No modo escuta, uma conexão recebida abre como aba na última janela ativa visível e fora de tela cheia; se não houver, abre uma janela nova.

## Verificação (x64 Release, 2026-11-23)

- O build do viewer e dos seis projetos de teste terminou sem `warning C`.
- Testes unitários, todos sem falha:

  | Teste | Resultado |
  |---|---|
  | `viewer-favorites` (inclui `TabStripLayout` e atalhos) | 235 passaram |
  | `viewer-keyboard` | 548 passaram |
  | `viewer-input-queue` | 39 passaram |
  | `viewer-clipboard-files` | 171 passaram |
  | `viewer-security` | 418 passaram |
  | `updater-test` | 2384 verificações |

- Diálogos: capturas em Claro e Escuro de senha, ajuda, reconexão, aviso de tela cheia e Opções (as 3 abas). Os diálogos de transferência e de colagem foram vistos só por um harness temporário, que não foi commitado.
- Abas: teste manual com o exe real e dois `fake-rfb-server.py` em 127.0.0.1 (portas 5941/5942), dirigido por mensagens de janela (`PostMessage`). Funcionaram:
  - Home → sessão na mesma aba;
  - "+" em várias posições e duas sessões em abas;
  - troca de aba, com a sessão oculta continuando a rodar;
  - servidor morto → reconexão → Close → a aba virou Home;
  - botão do meio, "×" e Configurações sobre uma aba seguidas de clique em outra aba (as Configurações fecham);
  - fechar a janela com várias abas, inclusive com uma em reconexão: o processo saiu.

## Pendências e não verificado

- **Resíduo visual**: uma aba de sessão em reconexão ("connecting...") não pinta a área da tela remota. Ao ativar essa aba, aparece o conteúdo da aba mostrada antes (por exemplo a Home). É só visual; a aba funciona. Uma primeira tentativa (pintar de preto no `DesktopWindow::onPaint` quando não há framebuffer) não resolveu e foi revertida. A causa ainda não foi isolada.
- Não verificados:
  - tela cheia com várias abas;
  - os atalhos Ctrl+T/W/Tab com teclado real (o teste só usou mensagens, porque a injeção de entrada estava bloqueada por um prompt de firewall de outro programa);
  - o modo escuta abrindo aba;
  - a recusa de fechar durante uma transferência de arquivos;
  - DPI e monitores múltiplos;
  - a troca ao vivo de tema com um diálogo aberto;
  - Windows 10.
- Os `MessageBox` nativos (cerca de 30 chamadas) continuam sem tema.
