# Arquitetura do player de vídeo 4K

> **Tarefa:** D5 — Diagrama da arquitetura  
> **Referência:** seção 2 do [plano revisado](../Documentação/PLANO_REVISADO_ED2_1.md).  
> **Status:** representa a arquitetura planejada do projeto. A presença de um módulo no diagrama não significa que sua implementação já esteja concluída.

## Visão geral

O projeto separa a interface gráfica, o controle temporal da reprodução, a origem dos frames e os efeitos aplicados ao vídeo. Essa divisão permite desenvolver e testar os módulos de forma independente e trocar a origem dos dados sem reescrever o player.

O ponto de composição é `main.c`: ele reúne as implementações concretas e entrega ao restante da aplicação as dependências necessárias. O player conversa com a origem dos frames por meio do contrato comum `FrameSource`, sem conhecer os detalhes de armazenamento.

## Diagrama

```mermaid
flowchart TB
    MAIN["main.c<br/>Ponto de composição"]

    subgraph APP["Aplicação e interface gráfica"]
        PLAYER["player_app.c<br/>Loop de eventos e coordenação"]
        HUD["hud.c<br/>HUD: progresso, frame, FPS e estado"]
        TEXTURE["Textura SDL2<br/>Renderização do frame YUV420p"]
    end

    subgraph CONTROL["Controle de reprodução"]
        PLAYBACK["PlaybackController<br/>playback.c<br/>play/pause, seek, direção e FPS"]
    end

    subgraph SOURCE["Origem dos frames"]
        CONTRACT["FrameSource<br/>include/frame_source.h<br/>acquire / release / destroy"]
        MOCK["mock_source.c<br/>Padrões YUV para testes"]
        BPLUS["bplus_source.c<br/>Frame → intervalos de bytes → chunks"]
        CACHE["cache_source.c<br/>Decorator: Tabela Hash + LRU"]
        INNER["FrameSource interno<br/>mock_source ou bplus_source"]
    end

    subgraph STORAGE["Armazenamento"]
        LIB["third_party/bplus/<br/>Implementação original do professor"]
        FILES[("arquivo de dados .dat<br/>e metadados da raiz")]
    end

    subgraph EFFECTS["Pipeline de efeitos (opcional)"]
        FILTERS["filters.c<br/>Filtros YUV420p"]
        ENIGMA["enigma.c<br/>Sobreposição e validação das pistas"]
    end

    MAIN --> PLAYER
    MAIN --> PLAYBACK
    MAIN --> CONTRACT
    MAIN --> HUD
    MAIN --> FILTERS
    MAIN --> ENIGMA

    PLAYER -->|"eventos e tempo decorrido"| PLAYBACK
    PLAYBACK -->|"índice do frame atual"| PLAYER

    PLAYER -->|"acquire(frame_index)"| CONTRACT
    CONTRACT -->|"ponteiro const para o frame"| PLAYER
    PLAYER -->|"release(frame)"| CONTRACT

    MOCK -.->|"implementa"| CONTRACT
    BPLUS -.->|"implementa"| CONTRACT
    CACHE -.->|"implementa"| CONTRACT
    CACHE -->|"envolve uma fonte"| INNER

    BPLUS --> LIB
    LIB --> FILES

    PLAYER -->|"se habilitado"| FILTERS
    FILTERS -->|"buffer de saída separado"| ENIGMA
    ENIGMA -->|"frame resultante"| TEXTURE
    PLAYER -.->|"sem efeitos ou após o pipeline"| TEXTURE
    PLAYER --> HUD
```

## Responsabilidade de cada parte

| Componente | Responsabilidade |
|---|---|
| `main.c` | Montar as peças concretas e realizar os pontos de integração. |
| `player_app.c` | Executar o loop SDL2, receber eventos e coordenar aquisição, efeitos e renderização. |
| `playback.c` | Controlar o estado temporal: reprodução, pausa, avanço, retrocesso, velocidade e busca por frame. Não depende da SDL. |
| `FrameSource` | Definir a interface comum para adquirir, liberar e destruir uma fonte de frames. |
| `mock_source.c` | Fornecer frames artificiais para desenvolvimento e testes sem depender dos dados reais. |
| `bplus_source.c` | Adaptar a árvore B+ para fornecer frames ao player, traduzindo o índice do frame em intervalos dos dados armazenados. |
| `cache_source.c` | Decorar outra implementação de `FrameSource`, mantendo frames em cache com Tabela Hash e política LRU. |
| `filters.c` | Aplicar filtros de imagem aos frames YUV420p. |
| `enigma.c` | Compor as pistas visuais nos frames correspondentes e validar a senha. |
| `hud.c` | Exibir informações de reprodução sobre a janela SDL2. |

## Fluxo principal de um frame

1. A interface recebe eventos e mede o tempo decorrido.
2. O `PlaybackController` atualiza o estado e informa qual índice de frame deve ser exibido.
3. O player solicita esse frame à implementação ativa de `FrameSource`, por meio de `acquire`.
4. A fonte retorna um ponteiro `const uint8_t *`. O player usa os dados sem modificar o buffer emprestado.
5. Quando habilitados, os filtros e o enigma produzem a saída em buffer separado.
6. O player atualiza a textura SDL2 e desenha o HUD.
7. Depois de terminar o uso do frame, o player chama `release` para devolver o recurso à fonte.

## Decisões e cuidados arquiteturais

- **Independência da SDL:** a lógica de reprodução fica em `playback.c`; ela não deve depender de eventos, janelas ou tipos da SDL.
- **Troca da origem dos dados:** o player conhece somente `FrameSource`. A fonte pode ser o mock, a árvore B+ ou o decorator de cache.
- **Cache como decorator:** o cache envolve outra fonte, em vez de obrigar o player a conhecer uma implementação específica de armazenamento.
- **Dados somente para leitura:** o ponteiro obtido por `acquire` é tratado como imutável e cada aquisição bem-sucedida deve ter seu `release` correspondente.
- **Buffers separados para efeitos:** filtros e enigma não devem sobrescrever o frame original, evitando corromper dados emprestados ou armazenados em cache.
- **Biblioteca B+ preservada:** `third_party/bplus/` é código fornecido pelo professor e não deve ser modificado; adaptações ficam no wrapper `bplus_source.c`.

## Referência do formato de vídeo

O vídeo-alvo utiliza YUV420p, resolução de 3840 × 2160 e taxa de 30 FPS. Um frame completo ocupa **12.441.600 bytes** (3840 × 2160 × 1,5), distribuídos nos planos Y, U e V.

---

Este diagrama documenta a arquitetura prevista e serve como referência para implementação, integração e apresentação. As setas mostram relações e fluxo conceitual; não representam, por si só, funcionalidades já implementadas.
