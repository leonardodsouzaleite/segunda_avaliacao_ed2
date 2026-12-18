# Segunda Avaliação — Estrutura de Dados II

Projeto de um player de vídeo 4K YUV420p com leitura de frames por uma árvore B+,
conforme o [plano revisado](Documentação/PLANO_REVISADO_ED2_1.md).

## Organização

| Diretório | Responsabilidade |
|---|---|
| \`include/\` | Contratos e interfaces em arquivos \`.h\`. Alterações somente conforme R3. |
| \`src/\` | Implementações em C, separadas por módulo. |
| \`third_party/bplus/\` | Código original da B+ fornecida pelo professor. Não editar (R7). |
| \`tests/\` | Testes unitários por módulo (\`test_<modulo>.c\`). |
| \`tools/\` | Ferramentas auxiliares, incluindo \`extract.c\`. |
| \`docs/\` | Brief para LLMs, notas técnicas e documentação do projeto. |
| \`assets/\` | Imagens pequenas usadas pelo enigma; não armazenar o vídeo bruto aqui. |

## Arquivos de dados

Os arquivos de dados e vídeo usados localmente não devem ser versionados. O
\`.gitignore\` já exclui \`*.dat\` e \`*.yuv\`. Em particular, mantenha
\`arquivo.dat\`, \`raizABM.dat\` e o vídeo YUV na máquina de cada integrante.

O código-fonte da B+ deve ser extraído de \`bmais_c.zip\` para
\`third_party/bplus/\`, preservando os arquivos originais. Não é necessário
versionar o ZIP depois da extração.

O código do player deve ficar em \`src/\`. Antes de dividir um arquivo legado
em módulos, confira suas responsabilidades e faça a adaptação respeitando os
contratos congelados em \`include/\`.

## Desenvolvimento

Consulte \`Documentação/PLANO_REVISADO_ED2_1.md\` para prioridades, donos por
arquivo, critérios de aceite e regras de integração. O brief obrigatório para
sessões com LLMs está em \`docs/LLM_BRIEF.md\`.

Os alvos completos de compilação e teste serão definidos na tarefa S0.3,
quando os contratos e as primeiras implementações estiverem disponíveis.

## Demos do player SDL2

\`make player-demo\` compila o demo com a fonte mock. Para abrir frames de uma
árvore B+ existente, use \`make player-bplus-demo\` e execute:

\`\`\`sh
./build/player-bplus-demo <dados.dat> <raiz.dat> <largura> <altura> <frames>
\`\`\`

As dimensões precisam ser pares para YUV420p. O pipeline sintético cria uma
árvore de teste 64x48 com 3 frames em \`build/\`; os arquivos podem ser recriados
com \`bash tests/run_data_pipeline.sh\`.

## Player com cache e controles visuais (I3)

O demo baseado na B+ envolve a fonte de dados com \`cache_source\` antes de iniciar o player. A capacidade inicial e de 12 frames:

\`\`\`sh
make player-bplus-demo
./build/player-bplus-demo <dados.dat> <raiz.dat> <largura> <altura> <frames>
\`\`\`

A memoria ocupada pelo cache depende da resolucao. Em 4K YUV420p, cada frame tem 12.441.600 bytes; 12 frames representam cerca de 142,4 MiB, sem contar estruturas auxiliares e o restante do programa.

### Controles

| Acao | Teclado | Mouse |
|---|---|---|
| Frame anterior / proximo | Setas esquerda/direita | Botoes de navegacao |
| Play / pause | Espaco | Botao central |
| Reproducao reversa | R | Botao de reverso |
| Diminuir / aumentar FPS | - / + | Botoes - / + |
| Original / P&B / negativo / contraste | 0 / 1 / 2 / 3 | Botoes de filtro |
| Estatisticas do cache | I | Botao de diagnostico |
| Buscar um frame | — | Clique na barra de progresso |
| Sair | Esc | Fechar a janela |

Os icones sao desenhados com primitivas da SDL2 em \`src/hud.c\`; nao ha dependencia de biblioteca externa de icones. O tratamento dos cliques tambem fica nesse modulo, enquanto \`src/player_app.c\` encaminha os eventos de teclado e mouse.

As estatisticas do cache ficam ocultas inicialmente. Use \`I\` ou o botao de diagnostico para abrir o painel com hits, misses, evictions, entradas, capacidade e taxa de hits.

Para detalhes da arquitetura, do algoritmo Hash + LRU, dos controles e dos limites da validacao, consulte [docs/I3_IMPLEMENTACAO.md](docs/I3_IMPLEMENTACAO.md).

## Testes com vídeos sintéticos configuráveis

O pipeline de teste agora permite escolher a resolução e a quantidade de frames do vídeo sintético. A configuração padrão continua pequena (\`64x48\`, 3 frames), para manter \`make test\` e a CI rápidos.

Para gerar, extrair e validar outro conjunto:

\`\`\`sh
make test-video WIDTH=1920 HEIGHT=1080 FRAMES=100
\`\`\`

O comando usa o mock: ele **não importa nem altera o vídeo real do professor**. Os três valores são aplicados de ponta a ponta na geração do YUV, na inserção dos blocos na árvore B+, na extração e na leitura/cache de validação.

Os arquivos são nomeados pela configuração, por exemplo:

- \`build/sample_1920x1080_100frames.yuv\`
- \`build/sample_1920x1080_100frames_tree.dat\`
- \`build/sample_1920x1080_100frames_root.dat\`
- \`build/sample_1920x1080_100frames_extracted.yuv\`

Para abrir esse conjunto no player, use os mesmos arquivos e parâmetros:

\`\`\`sh
make player-bplus-demo
./build/player-bplus-demo \\
  build/sample_1920x1080_100frames_tree.dat \\
  build/sample_1920x1080_100frames_root.dat \\
  1920 1080 100
\`\`\`

Também é possível chamar o script diretamente:

\`\`\`sh
TEST_WIDTH=1920 TEST_HEIGHT=1080 TEST_FRAMES=100 \\
  bash tests/run_data_pipeline.sh
\`\`\`

O script remove e recria somente os quatro artefatos sintéticos com o mesmo nome
da configuração selecionada. Para preservar uma execução anterior, copie esses
arquivos para outro local antes de repetir o mesmo conjunto. Dimensões precisam
ser pares e positivas, e a quantidade de frames precisa ser positiva. A geração
também verifica os limites de tamanho e de chaves inteiras da árvore B+.
