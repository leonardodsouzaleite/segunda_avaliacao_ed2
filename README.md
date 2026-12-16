# Segunda Avaliação — Estrutura de Dados II

Projeto de um player de vídeo 4K YUV420p com leitura de frames por uma árvore B+,
conforme o [plano revisado](Documentação/PLANO_REVISADO_ED2_1.md).

## Organização

| Diretório | Responsabilidade |
|---|---|
| `include/` | Contratos e interfaces em arquivos `.h`. Alterações somente conforme R3. |
| `src/` | Implementações em C, separadas por módulo. |
| `third_party/bplus/` | Código original da B+ fornecida pelo professor. Não editar (R7). |
| `tests/` | Testes unitários por módulo (`test_<modulo>.c`). |
| `tools/` | Ferramentas auxiliares, incluindo `extract.c`. |
| `docs/` | Brief para LLMs, notas técnicas e documentação do projeto. |
| `assets/` | Imagens pequenas usadas pelo enigma; não armazenar o vídeo bruto aqui. |

## Arquivos de dados

Os arquivos de dados e vídeo usados localmente não devem ser versionados. O
`.gitignore` já exclui `*.dat` e `*.yuv`. Em particular, mantenha
`arquivo.dat`, `raizABM.dat` e o vídeo YUV na máquina de cada integrante.

O código-fonte da B+ deve ser extraído de `bmais_c.zip` para
`third_party/bplus/`, preservando os arquivos originais. Não é necessário
versionar o ZIP depois da extração.

O código do player deve ficar em `src/`. Antes de dividir um arquivo legado
em módulos, confira suas responsabilidades e faça a adaptação respeitando os
contratos congelados em `include/`.

## Desenvolvimento

Consulte `Documentação/PLANO_REVISADO_ED2_1.md` para prioridades, donos por
arquivo, critérios de aceite e regras de integração. O brief obrigatório para
sessões com LLMs está em `docs/LLM_BRIEF.md`.

Os alvos completos de compilação e teste serão definidos na tarefa S0.3,
quando os contratos e as primeiras implementações estiverem disponíveis.

## Demos do player SDL2

`make player-demo` compila o demo com a fonte mock. Para abrir frames de uma
árvore B+ existente, use `make player-bplus-demo` e execute:

```sh
./build/player-bplus-demo <dados.dat> <raiz.dat> <largura> <altura> <frames>
```

As dimensões precisam ser pares para YUV420p. O pipeline sintético cria uma
árvore de teste 64x48 com 3 frames em `build/`; os arquivos podem ser recriados
com `bash tests/run_data_pipeline.sh`.
