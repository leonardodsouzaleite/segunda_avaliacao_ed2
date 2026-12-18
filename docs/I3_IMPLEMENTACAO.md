# I3 — Integracao do cache, filtros e HUD

## Objetivo

A I3 integra a fonte B+ com o cache Hash + LRU e reune os recursos de reproducao, filtros e HUD em um player demonstravel. A interface permite usar teclado e mouse.

## Arquitetura implementada

```
player_bplus_demo
      |
      v
bplus_source (FrameSource)
      |
      v
cache_source (Hash + LRU)
      |
      v
player_app (loop SDL2)
      |                    |
      v                    v
filters.c                hud.c
      |                    |
      +---- frame YUV -----+
                           |
                     video + controls
```

O repositorio ainda nao possui `src/main.c`. Por isso, o ponto de montagem do demo B+ e `tools/player_bplus_demo.c`, que cria a fonte B+, envolve essa fonte com o cache e entrega a `FrameSource` resultante ao player.

## Como o cache atual funciona

O cache guarda **frames completos**, identificados pelo indice do frame. Ele nao guarda folhas da arvore B+ nem copia automaticamente os vizinhos.

1. Em `frame_source_acquire(cache, i)`, a Tabela Hash procura uma entrada com a chave `i`.
2. Em um **hit**, o frame ja esta na memoria: o cache incrementa a contagem de referencias e atualiza a posicao do frame na lista LRU.
3. Em um **miss**, o cache pede o frame a fonte interna B+, copia os bytes para um buffer proprio, libera o frame interno e guarda a copia.
4. Quando a capacidade esta cheia, o cache procura a entrada menos recentemente usada que nao esteja emprestada a nenhum consumidor.
5. Se todas as entradas estiverem emprestadas, o cache nao remove um frame em uso e retorna erro. O consumidor deve parear cada acquire com um release.

A Tabela Hash localiza o frame; a lista duplamente ligada LRU mantem a ordem de uso. A lista tem um lado mais recente (MRU) e outro menos recente (LRU). Um acesso bem-sucedido move a entrada para o inicio da lista.

### Estatisticas

`cache_source_get_stats()` expoe:

- `hits`: pedidos atendidos pela memoria;
- `misses`: pedidos que precisaram consultar a fonte interna;
- `evictions`: frames removidos para abrir espaco;
- `entries`: frames atualmente guardados;
- `capacity`: limite de frames.

A taxa de hits mostrada pela HUD e calculada por `hits / (hits + misses)`. Os contadores sao cumulativos durante a execucao do cache.

## Capacidade de memoria

O demo usa inicialmente 12 frames. Em YUV420p, cada frame ocupa `largura * altura * 3 / 2` bytes.

Para 3840 x 2160:

- 12.441.600 bytes por frame;
- 12 frames = 149.299.200 bytes, aproximadamente 142,4 MiB;
- a memoria real do processo tambem inclui a textura SDL, buffers de filtros, estruturas da B+ e outras alocacoes.

A capacidade e um ponto inicial conservador e deve ser ajustada com medicao no ambiente de demonstracao.

## Sobre a estrategia de folhas vizinhas

A estrategia relatada por outro grupo — carregar a folha encontrada e tambem algumas folhas vizinhas antes/depois — parece ser uma forma de **read-ahead/prefetch** ou cache por janela de folhas. Ela tenta antecipar acessos sequenciais, por exemplo, quando o video avanca para frames proximos.

Isso e diferente do cache deste projeto:

| Cache atual | Cache/pre-busca de folhas vizinhas |
|---|---|
| Armazena frames completos | Armazena paginas/folhas da arvore, conforme a implementacao |
| Chave: indice do frame | Chave: pagina/folha ou intervalo de chaves |
| Carrega sob demanda (miss) | Pode carregar vizinhos antes de serem pedidos |
| Hash para localizar frames e LRU para remover | Depende da estrutura de paginas, vizinhanca e politica escolhida |
| Nao antecipa frames futuros | Tenta antecipar acessos sequenciais |

Nao devemos copiar automaticamente a ideia de 35 folhas para cada lado. Primeiro e necessario verificar se a B+ do projeto expoe navegacao entre folhas, quanto cada folha ocupa, se as folhas contem chaves contiguas e qual e o padrao real de acesso. Tambem seria necessario medir a memoria e o tempo de leitura.

O plano revisado ja trata prefetch como a tarefa A4 condicional: ela so deve ser considerada se a leitura direta nao sustentar a taxa de reproducao necessaria. A I3 implementa o cache exigido no marco de 10,0 sem adicionar uma pre-busca nao medida.

## Icones e eventos de mouse

Nao foi adicionada uma biblioteca externa de icones. Os simbolos sao desenhos vetoriais simples feitos com primitivas SDL2:

- `SDL_RenderDrawLine`: setas, sinais, grafico e contornos;
- `SDL_RenderFillRect`: fundo dos botoes e barras;
- `SDL_RenderDrawRect`: contornos de icones e botoes.

Os desenhos e as regioes clicaveis estao juntos em `src/hud.c`. Isso evita que a aparencia e o clique usem coordenadas diferentes. `hud_handle_mouse_click()` identifica o botao e chama as mesmas funcoes de playback usadas pelo teclado.

`src/player_app.c` encaminha `SDL_MOUSEBUTTONDOWN` para a HUD e continua processando as teclas ja existentes. O botao de diagnostico e a tecla `I` abrem/fecham as estatisticas; o clique na barra de progresso executa seek.

## Mapa de controles

| Funcao | Teclado | Mouse |
|---|---|---|
| Play/Pause | Espaco | Botao central |
| Frame anterior/proximo | Setas esquerda/direita | Setas de navegacao |
| Reverso | R | Botao de reverso |
| Reduzir/aumentar FPS | - / + | Botoes - / + |
| Original | 0 | Botao original |
| Preto e branco | 1 | Botao P&B |
| Negativo | 2 | Botao negativo |
| Contraste | 3 | Botao contraste |
| Estatisticas | I | Botao de diagnostico |
| Seek | — | Barra de progresso |
| Sair | Esc | Fechar janela |

## Testes acrescentados

- `tests/test_hud_controls.c`: exercita os botoes de mouse, troca de filtro, velocidade, reverso, painel de diagnostico e seek, sem exigir abrir uma janela.
- `tests/test_synthetic_pipeline.c`: le os frames sinteticos pela B+, solicita os mesmos frames novamente e verifica que a segunda passagem gera hits no cache.
- `tests/run_data_pipeline.sh`: agora compila o teste sintetico com `src/frame_cache.c`.

Os testes sinteticos validam o encadeamento de software. Eles nao comprovam que os arquivos reais `arquivo.dat` e `raizABM.dat` obedecem ao mesmo layout assumido pelo adaptador B+; essa validacao continua dependendo dos dados reais do projeto.

## Como executar

```sh
make
make test
make debug
make player-bplus-demo
./build/player-bplus-demo <dados.dat> <raiz.dat> <largura> <altura> <frames>
```

Use `I` ou o icone de diagnostico para mostrar as estatisticas. Os controles por mouse ficam na barra inferior da HUD.
