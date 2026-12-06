# FarSightVNC — UI de janela única: relatório

Branch: `develop`, a partir de `2ee6984` (v1.5.0a). Versão ainda não incrementada neste relatório: o próximo shipping é `v1.6.0a`.
Commits: `git log 2ee6984..HEAD`.

## O que mudou

Uma janela só, no estilo AnyDesk/RustDesk, com a identidade do FarSightVNC. Quase tudo o que antes abria como diálogo separado agora aparece dentro da janela.

### Identidade visual

- Cores da marca: barra lateral com o gradiente azul do logo, destaque em azul da marca, temas Claro e Escuro (`b72ce75`, `dbf248f`).
- `ChromeRenderer` ganhou gradientes, caminhos, traços pontilhados, sombras, preenchimento vertical e alinhamento de parágrafo, para desenhar o novo chrome.
- Ícones Lucide embutidos para a Home, os painéis, o cadeado e o olho da senha.

### Home

- Barra lateral da marca: logo, Home, alternador do modo escuta, Configurações e a versão.
- Cabeçalho com ilustração vetorial, campo de endereço com ícone e botão Connect.
- Grade de cartões de Favoritos e Recentes, com rótulo editável, menu ⋮ e "última conexão" em tempo relativo.
- Status online: o viewer testa cada endereço salvo (todos os endereços de um nome ao mesmo tempo). A opção fica em Settings › General e vem ligada por padrão.
- Endereços aparecem como `host:porta`. No campo da Home, `host:N` com N < 100 é o número do display e N ≥ 100 é a porta. A linha de comando e os arquivos `.vnc` não mudaram.

### Painéis dentro da janela

- Senha: painel na aba da sessão, com o erro de senha errada na própria linha. O pedido passa por um intermediário entre a thread do core e a da janela.
- Opções de conexão: embutidas na Home e, numa sessão, numa gaveta à direita. O formulário de Configurações também foi embutido num painel.
- Conectando e reconexão: painel com contagem regressiva. Isso corrige o resíduo de pixels de uma aba que estava reconectando (o problema conhecido da v1.5.0a).
- Desconexão e erro de conexão: painel explicando, no lugar da caixa de mensagem. Erros de autenticação (Retry/Cancel) também aparecem na aba.

### O que continua em janela separada

Transferência de arquivos, atualização, ajuda, aviso de tela cheia, informações da conexão e cerca de 25 `MessageBox` nativos.

## Verificação (x64 Release, 2026-12-05)

- Testes unitários, todos sem falha:

  | Teste | Resultado |
  |---|---|
  | `viewer-favorites` | 350 passaram |
  | `viewer-keyboard` | 548 passaram |
  | `viewer-input-queue` | 39 passaram |
  | `viewer-security` | 464 passaram |

- Testes reais com o exe contra `tools/fake-rfb-server.py` em 127.0.0.1 (o servidor falso ganhou VNC Authentication), feitos durante o desenvolvimento dos painéis.

## Pendências e não verificado

- Teclado físico (os testes usaram mensagens de janela).
- DPI diferente de 100% e monitores múltiplos.
- Windows 10.
- Servidor TightVNC real (só o servidor falso foi usado).
- Tela cheia com painéis.
- Leitores de tela.
- Troca ao vivo de tema com um painel aberto.
- Erro de autenticação no modo escuta.
- As janelas que continuam separadas e os `MessageBox` nativos, que seguem sem tema.
