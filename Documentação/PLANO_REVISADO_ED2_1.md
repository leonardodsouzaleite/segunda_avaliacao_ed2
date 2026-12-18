# ED II — Plano Revisado: Recuperação de Vídeo em Árvore B+

**Equipe:** 3 integrantes | **Fluxo:** paralelo + assíncrono via GitHub | **Alvo:** vídeo 4K YUV420p (3840×2160, 30 FPS)
**Premissa:** cada integrante pode usar uma LLM diferente. O repositório precisa se manter estável mesmo assim.

## Legenda de prioridade

| Marca | Significado | Pontuação ligada |
|---|---|---|
| 🔴 **P0** | Obrigatória. Sem ela, um marco de nota não fecha. | 6,0 e 8,0 |
| 🟡 **P1** | Importante. Fecha o marco de 10,0. | 10,0 |
| ⚪ **P2** | Opcional. Só se sobrar tempo. | Bônus |
| 🔵 **COND** | Condicional. Depende do resultado do spike S0.2. | — |

---

## 1. Princípios (o porquê do plano)

### 1.1 Cada módulo depende de uma interface, nunca de outro módulo concreto

O problema do plano original era que tarefas esperavam umas pelas outras sem necessidade (o cache esperava a B+, os filtros esperavam o SDL). Aqui, tudo conversa por `include/frame_source.h`. Quem implementa testa contra um **mock** (frames falsos), e a integração vira trocar uma linha no `main.c`.

### 1.2 Estabilidade com várias LLMs vem de regras mecânicas, não de confiança

LLMs diferentes têm estilos, convenções e tipos de erro diferentes. Não adianta pedir "escrevam parecido". Adotamos quatro travas:

1. **Contratos (`.h`) congelados.** A LLM implementa o `.c`; ela não decide a interface.
2. **Dono por arquivo.** Cada tarefa só pode editar os arquivos listados nela. LLMs adoram "melhorar" arquivos vizinhos, e isso gera conflitos.
3. **Um árbitro neutro: o CI.** O GitHub Actions compila e roda `make test` em todo PR. A discussão "o meu código funciona" vira "o CI passou".
4. **Um `LLM_BRIEF.md` único**, colado no início de qualquer sessão com qualquer LLM (modelo no Anexo A). Todas partem das mesmas regras de estilo.

### 1.3 Assíncrono de verdade

Nada depende de reunião. Estado do trabalho vive em **Issues + Project board + descrição do PR**, e não na cabeça de ninguém (nem no histórico de chat de uma LLM, que os outros não veem).

---

## 2. Arquitetura

```
                        main.c  (raiz de composição: só monta as peças)
                           │
        ┌──────────────────┼───────────────────────┐
        ▼                  ▼                       ▼
   player_app         PIPELINE DE EFEITOS      HUD (SDL_RenderFillRect)
  (loop SDL, teclas)  filters → enigma overlay
        │ usa
        ▼
   PlaybackController  (lógica pura, sem SDL: play/pause/reverso/
        │               velocidade/seek → decide QUAL frame mostrar)
        │ pede frames
        ▼
   FrameSource  ◄─────────── INTERFACE (frame_source.h)
        ▲
        ├── mock_source     (gera padrões de cor, sem arquivo)
        ├── bplus_source    (frame → chunks → busca na B+)
        └── cache_source    (DECORATOR: embrulha qualquer FrameSource
                             com Tabela Hash + LRU)
```

| Peça | Por que existe |
|---|---|
| `FrameSource` (struct de ponteiros de função) | É o `interface` do C. O player não sabe se o frame veio do mock, da B+ ou do cache. |
| `cache_source` como *decorator* | Embrulha qualquer `FrameSource`, então pode ser feito e testado antes da B+ existir. |
| `PlaybackController` sem SDL | Recebe "passou X ms, tecla Y" e devolve "mostre o frame N". Testável sem janela. |
| Filtros como funções puras | `entrada → saída`, sem estado. Testar é comparar buffers. |
| `main.c` como único ponto de montagem | É o único arquivo que conhece todas as peças concretas. Reduz conflito de merge. |

### Estrutura do repositório

```
/
├── include/            # Contratos (.h). Mudança só via PR com label `contract-change`
├── src/                # Implementações (.c). Dono por arquivo (ver tabela abaixo)
├── third_party/bplus/  # Código da B+ do professor. NÃO editar (ver regra R7)
├── tests/              # test_<modulo>.c, um por módulo
├── tools/              # extract.c, scripts de apoio ao enigma
├── docs/               # LLM_BRIEF.md, relatório, diagramas
├── assets/             # imagens do enigma (arquivo.dat fica FORA do Git)
├── .github/workflows/ci.yml
├── .gitignore          # *.dat, *.yuv, build/, executáveis
├── Makefile
└── README.md
```

### Dono de cada arquivo

| Arquivo | Tarefa dona |
|---|---|
| `include/*.h` | S0.1 (depois, só via PR `contract-change`) |
| `src/mock_source.c` | S0.4 |
| `src/bplus_source.c` | A1 |
| `tools/extract.c` | A2 |
| `src/prefetch.c` | A4 |
| `src/player_app.c` | B1 |
| `src/playback.c` | B2 |
| `src/hud.c` | B4 |
| `src/frame_cache.c` | C1 |
| `src/filters.c` | C2 |
| `src/enigma.c`, `tools/` do enigma | C3, C4 |
| `src/main.c` | **Só nos pontos de integração I1, I2, I3** |

---

## 3. Regras de trabalho (valem para pessoas e LLMs)

| # | Regra | Por quê |
|---|---|---|
| R1 | Um PR = uma tarefa = uma branch (`feat/B2-playback`). | PR pequeno é revisável. PR gigante gerado por LLM não é lido por ninguém. |
| R2 | Só edite os arquivos que a sua tarefa possui. | Evita que duas LLMs "arrumem" o mesmo arquivo em paralelo. |
| R3 | Mudou um `.h`? Abra PR separado com label `contract-change` e avise no grupo. | Contrato muda, mas de forma visível. |
| R4 | PR só é aberto com `make` e `make test` passando localmente. | Economiza tempo de revisão. |
| R5 | **Nenhum PR é mergeado sem o CI verde e sem 1 revisão humana.** | A revisão humana é o filtro contra erro plausível de LLM. |
| R6 | Cada módulo usa prefixo nos símbolos públicos (`cache_`, `pb_`, `filt_`, `enigma_`, `bps_`). Funções internas são `static`. | LLMs diferentes escolhem nomes parecidos (`init`, `update`) e o linker explode. |
| R7 | Nunca editar `third_party/bplus/`. Se precisar de algo, escreva um wrapper em `bplus_source.c`. | Alterar o código do professor pode quebrar a leitura do `arquivo.dat`. |
| R8 | Sem variáveis globais mutáveis. Estado vai dentro de structs (`impl`). | Global é o tipo de atalho que LLM faz sem avisar, e só quebra na integração. |
| R9 | Funções retornam `0` em sucesso e `<0` em erro. Quem aloca, libera. | Uma convenção só. Sem isso, cada LLM inventa a sua. |
| R10 | Todo PR de código gerado por LLM declara no corpo: qual LLM, e o que o autor **leu e entendeu**. | Quem submete responde pelo código. Isso também ajuda na entrega ("use LLM para auxílio"). |

### Como as tarefas são tocadas de forma assíncrona

1. **Pegar:** comente "pego" na Issue e atribua a si. Mova no board para *In progress*.
2. **Travou:** label `blocked` e um comentário dizendo **no quê**. Pegue outra tarefa livre da mesma faixa.
3. **Passar adiante:** a Issue/PR deve ter uma seção **"Handoff"** (o que já está feito, o que falta, decisões tomadas). Outra pessoa, com outra LLM, retoma só lendo isso.
4. **Status geral:** uma Issue fixada "Status" onde cada um escreve 2 linhas quando termina algo. Substitui reunião de acompanhamento.

---

## 4. Backlog

### Sprint 0: Fundação (os três em paralelo, mesmo dia)

| ID | Prio | Tarefa | Entrega / critério de aceite | Depende |
|---|---|---|---|---|
| **S0.1** | 🔴 | Escrever e congelar os `.h`: `frame_source.h`, `playback.h`, `filters.h`, `enigma.h` | PR pequeno, **revisado pelos três**. É o passo mais importante do projeto. | — |
| **S0.2** | 🔴 | **Spike da B+:** ler o código do professor e responder: tamanho do chunk? como abrir o `.dat`? assinatura da busca? a busca retorna cópia ou ponteiro? | `docs/BPLUS_NOTES.md`: **concluída** — fontes preservados, respostas documentadas e compilação/testes funcionais sintéticos aprovados. Dados reais de produção não foram anexados e permanecem não validados. | — |
| **S0.3** | 🔴 | Repo, `.gitignore`, Makefile (`wildcard src/*.c`, alvos `all`, `test`, `debug` com `-fsanitize=address,undefined`), `ci.yml`, `docs/LLM_BRIEF.md` | Repo compila "hello world" no CI | — |
| **S0.4** | 🔴 | `mock_source.c`: `FrameSource` que gera padrões de cor YUV | Destrava B e C. Quem terminar o S0.1 primeiro faz. | S0.1 |

> **Status atual da S0.2 (14/12/2026):** a auditoria do repositório está documentada em `docs/BPLUS_NOTES.md`, mas a tarefa técnica não pode ser concluída sem os fontes da B+ do professor. Não inferir tamanho de chunk, API de abertura/busca ou semântica do retorno.\n>\n> **Por que o S0.2 é crítico:** ele responde a maior incógnita do projeto (quantas buscas na B+ custa um frame). Se o chunk for pequeno, tempo real depende de cache e pré-carga. Se for grande, é tranquilo. O resultado decide se a tarefa A4 existe.

### Faixa A: Dados (B+ → frames)

| ID | Prio | Tarefa | Critério de aceite | Depende |
|---|---|---|---|---|
| **A1** | 🔴 | `bplus_source.c`: implementa `FrameSource` sobre a B+. Mapeia frame `i` → bytes `[i·FRAME_SIZE, (i+1)·FRAME_SIZE)` → chunks. | Teste lê o frame 0 e um frame do meio; compara com `extract`. | S0.1, S0.2 |
| **A2** | 🔴 | `tools/extract.c`: percorre chaves de 0 a N e recria o `.yuv`. **Marco 6,0.** | `.yuv` gerado abre no `ffplay`/VLC | S0.2 (pode usar a B+ direto, sem A1) |
| **A3** | 🔴 | Validar: checksum do `.yuv` extraído vs. frames lidos por `bplus_source` | Checksums idênticos | A1, A2 |
| **A4** | 🔵 | `prefetch.c`: thread que pré-carrega os próximos frames. **Só se o S0.2 mostrar que ler direto não sustenta 30 FPS.** | Reprodução sem engasgo | A1, C1 |

> **Armadilha do A1:** chunks são "partes do arquivo", não frames. Os limites de um frame quase nunca coincidem com os de um chunk, então o primeiro e o último chunk de um frame são aproveitados só em parte. Esse cálculo mora **dentro** do `bplus_source.c`; ninguém mais precisa saber.
> **Armadilha do A4:** `FILE*` não é thread-safe. Só a thread leitora pode tocar a B+.

### Faixa B: Player (SDL)

| ID | Prio | Tarefa | Critério de aceite | Depende |
|---|---|---|---|---|
| **B1** | 🔴 | `player_app.c`: janela SDL2, textura YUV (`SDL_PIXELFORMAT_IYUV`), loop de eventos, usando `mock_source` | Mostra os padrões do mock a 30 FPS | S0.1, S0.3, S0.4 |
| **B2** | 🔴 | `playback.c`: máquina de estados (play/pause/avançar/retroceder frame) + `tests/test_playback.c` | Testes passam sem abrir janela | S0.1 |
| **B3** | 🔴 | Teclas básicas: Espaço (play/pause), ←/→ (±1 frame), Esc (sair) | Funciona com o mock | B1, B2 |
| **B3b** | 🟡 | Reverso (`R`) e taxa de FPS (`+`/`-`: 15, 30, 60) | Funciona com o mock | B3 |
| **B4** | 🟡 | `hud.c`: barra de progresso + frame atual + FPS + estado, com `SDL_RenderFillRect` | Visível sobre o vídeo | B3 |

### Faixa C: Cache e efeitos

| ID | Prio | Tarefa | Critério de aceite | Depende |
|---|---|---|---|---|
| **C1** | 🟡 | `frame_cache.c`: `cache_source_create(inner, capacidade)`. **Tabela Hash + LRU**, com refcount (um frame emprestado por `acquire` não pode ser despejado). | Testes com `mock_source`: hit, miss, despejo, frame em uso | S0.1, S0.4 |
| **C2** | 🟡 | `filters.c`: P&B (U=V=128), Negativo (`255 - Y`), Contraste/Sépia. Escrevem em **buffer de saída separado** (R12 abaixo). | Testes comparam buffers | S0.1 |
| **C2b** | 🟡 | Integrar filtros ao player (teclas `1`, `2`, `3`, `0` para desligar) | Funciona com o mock | C2, B3 |
| **C3** | ⚪ | Injetor offline de pistas (Cifra de César): script auxiliar converte 2 imagens pequenas para YUV420p, `enigma.c` as sobrepõe em 2 frames sorteados | Pistas visíveis nos frames | S0.1, B3 |
| **C4** | ⚪ | Tecla `E` pausa, captura texto (`SDL_StartTextInput`), valida a senha, exibe `SDL_ShowSimpleMessageBox` | Mensagem de vitória aparece | C3 |

### Faixa D: Documentação e gestão (pode começar no dia 1)

| ID | Prio | Tarefa | Quando |
|---|---|---|---|
| **D1** | 🔴 | `README.md`: como instalar SDL2 (por SO), compilar e rodar | Junto com S0.3, atualizar ao fim |
| **D2** | 🔴 | Manter o board e a Issue "Status" em dia | Contínuo |
| **D3** | 🔴 | Rascunho do relatório (1–2 parágrafos: B+, `FrameSource`, cache hash, filtros) | Esqueleto no dia 1; fecha depois de I3 |
| **D4** | 🔴 | Gravar o vídeo de demonstração | Só depois de I3 |
| **D5** | 🟡 | Diagrama da arquitetura em `docs/` (a seção 2 deste arquivo serve de base) | Dia 1 |

### Pontos de integração (cada um é um PR minúsculo no `main.c`)

| ID | Prio | Integração | Critério de aceite | Marco |
|---|---|---|---|---|
| **I1** | 🔴 | `extract` + `bplus_source` reais | `.yuv` completo e correto, checksum ok | **6,0** |
| **I2** | 🔴 | `player_app` + `bplus_source` (troca `mock_source` por `bplus_source`) | Vídeo real toca com Espaço, ←, → | **8,0** |
| **I3** | 🟡 | Integrar no ponto de montagem do player (`tools/player_bplus_demo.c`, pois ainda nao existe `src/main.c`): `cache_source(bplus_source)` + filtros + HUD + reverso/FPS e controles de mouse | Funcionalidades extras e Tabela Hash em uso | **10,0** |

---

## 5. Ordem de corte (se o tempo apertar)

Corte de baixo para cima, nesta ordem:

1. C4 e C3 (enigma): é bônus, não pontua por si.
2. D5 (diagrama bonito).
3. B4 (HUD): útil, mas pouco impacto técnico.
4. C2 (só deixar 1 filtro, o Negativo, que é o mais simples).
5. **Nunca cortar:** A1, A2, A3, B1, B2, B3, I1, I2, D3, D4.

> **Dica sobre o marco 10,0:** o enunciado aceita "funcionalidades extras, outras aplicações **e/ou** uso de tabelas de dispersão". O cache com Hash (C1) mais reverso/FPS (B3b) já é uma entrega forte. O enigma é diferencial, não requisito.

---

## 6. Boas práticas e armadilhas (para não se arrepender na integração)

| # | Armadilha | Como evitar |
|---|---|---|
| R11 | **Cache de 60–90 frames = ~0,75–1,1 GB de RAM** (cada frame tem ~12,4 MB). | Começar com 12–24 frames, configurável. |
| R12 | **Filtro in-place corrompe o cache.** Se o negativo alterar o buffer do cache, o próximo acesso vê o frame já invertido. | Filtros leem de `const` e escrevem em buffer próprio. `acquire` devolve `const uint8_t*`. |
| R13 | **Ler disco na thread de render engasga a imagem** (é como fazer I/O no `Update`). | Medir no S0.2. Se necessário, A4. |
| R14 | **Vazamento de memória com buffers de 12 MB.** Um `malloc` por frame esgota a RAM em segundos. | Buffers reutilizados; `acquire`/`release` pareados; testes rodam com AddressSanitizer. |
| R15 | **Arquivos de 5+ GB no Git bloqueiam o push.** | `.gitignore` no primeiro commit. Cada um tem o `arquivo.dat` local. |
| R16 | **Makefile no Windows é frágil.** | Se alguém usa Windows: MSYS2 + SDL2, ou trocar o Makefile por CMake (decidir no S0.3). |
| R17 | **Código "plausível" de LLM que compila mas está errado** (off-by-one no cálculo de chunks, por exemplo). | Teste com checksum (A3) e revisão humana obrigatória (R5). |

---

## Anexo A: `docs/LLM_BRIEF.md` (modelo para colar em qualquer LLM)

```markdown
# Brief do projeto (cole isto no início de toda sessão)

Projeto: player de vídeo 4K YUV420p (3840x2160) que lê frames de uma árvore B+
(arquivo.dat). Linguagem: C99. Biblioteca gráfica: SDL2.

## Regras
- Implemente SOMENTE o que a tarefa pede, SOMENTE nos arquivos listados.
- NÃO altere arquivos em include/ nem em third_party/.
- NÃO crie variáveis globais mutáveis. Estado vai em structs.
- Funções públicas têm o prefixo do módulo (cache_, pb_, filt_, enigma_, bps_).
  Funções internas são `static`.
- Retorno: 0 = sucesso, <0 = erro. Quem aloca, libera.
- Compile limpo com: -std=c99 -Wall -Wextra -pedantic
- Sem dependências além de libc e SDL2.
- Escreva testes em tests/test_<modulo>.c (assert, sem framework).
- Comente o PORQUÊ das decisões não óbvias, não o óbvio.
- Se algo no contrato (.h) parecer errado, PARE e me avise em vez de alterá-lo.

## Fatos do domínio
- FRAME_SIZE = 3840*2160*3/2 = 12.441.600 bytes (planos Y, depois U, depois V).
- Frames NÃO alinham com os chunks da B+.
- FrameSource.acquire devolve ponteiro somente leitura. Nunca modifique.
```

## Anexo B: prompt padrão por tarefa

```text
[Cole o LLM_BRIEF.md]

Tarefa: <ID e nome, ex.: C1 - frame_cache.c>
Contrato: <cole o(s) .h relevante(s)>
Arquivos que você pode criar/editar: <lista>
Critério de aceite: <copie da tabela>

Implemente exclusivamente o que está declarado no contrato.
Entregue o .c e o teste. Antes do código, liste em 3 linhas as decisões
de design que você tomou e por quê.
```

## Anexo C: checklist de revisão de PR (use no template do GitHub)

```markdown
- [ ] Só toca nos arquivos da minha tarefa
- [ ] `make` e `make test` passam localmente; CI verde
- [ ] Sem alteração em include/ (ou tem label `contract-change`)
- [ ] Sem globais mutáveis; funções internas são `static`
- [ ] Todo `acquire` tem seu `release`; todo `malloc` tem seu `free`
- [ ] Rodei com AddressSanitizer sem erros
- [ ] Declarei qual LLM usei e o que eu li/entendi
- [ ] Seção "Handoff" preenchida (o que falta, decisões tomadas)
```


---

## Status de implementacao da I3

A implementacao da I3 foi organizada em `docs/I3_IMPLEMENTACAO.md`. O ponto de montagem atualmente existente e `tools/player_bplus_demo.c`, que envolve `bplus_source` com `cache_source` antes de iniciar o player.

O cache atual armazena frames completos por indice, usando Tabela Hash para busca e LRU para substituicao. Ele nao antecipa folhas vizinhas da B+. Uma estrategia de pre-busca de folhas deve ser avaliada separadamente, conforme o criterio condicional da tarefa A4 e com medicao de memoria e desempenho.

Os controles visuais sao desenhados com primitivas SDL2 em `src/hud.c`, sem dependencia externa de icones. Os cliques sao encaminhados pelo loop de eventos em `src/player_app.c`; o teclado permanece disponivel.
