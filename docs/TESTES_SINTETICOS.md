# Testes sintéticos — S0.4, C1, C2 e caminho de dados A1/A2/A3

Este conjunto permite desenvolver e validar módulos sem os arquivos de vídeo reais. Os arquivos binários são gerados localmente e ficam em `build/`, que não deve ser versionada.

## Contrato usado

Os módulos foram escritos para o `include/frame_source.h` da branch `feat/S0.1-contratos-headers` (a mesma versão enviada para revisão nesta atividade). A S0.1 ainda precisa ser aprovada pela equipe antes de integrar o código à `main`.

## Componentes descritos neste documento

- `src/mock_source.c`: gera frames YUV420p determinísticos, sob demanda, e controla os buffers emprestados até `release`.
- `src/frame_cache.c`: decorator Hash + LRU. Entradas emprestadas não são removidas.
- `src/filters.c`: implementa grayscale, negative, contrast e sepia conforme `include/filters.h`.
- `src/bplus_source.c`: adapta a B+ para `FrameSource`. No formato sintético, cada item representa até 1024 bytes e as chaves são sequenciais a partir de zero.
- `tools/generate_sample.c`: gera três frames 64x48 a partir do mock, grava o YUV bruto e constrói a B+ usando `bmais_inserir`.
- `tools/extract.c`: percorre as chaves esperadas da B+ e reconstrói o arquivo YUV.
- `tests/test_synthetic_pipeline.c`: compara os bytes do original, da extração e dos frames fornecidos pela fonte A1; também compara o hash FNV-1a de 64 bits.

## Formato do pequeno conjunto

- Dimensões: 64x48 pixels.
- Formato: YUV420p planar (Y, U, V).
- Frames: 3.
- Bytes por frame: `64 * 48 * 3 / 2 = 4608`.
- YUV completo: `4608 * 3 = 13824` bytes.
- Payload máximo por item: 1024 bytes.
- Blocos por frame: 5 (quatro blocos de 1024 bytes e um de 512 bytes).
- Total: 15 itens; as chaves ficam de 0 a 14.

Para cada frame `f` e bloco `b`, a chave é `f * 5 + b`. O último bloco de cada frame tem apenas 512 bytes e seu campo `tamanhoDados` registra esse tamanho real.

## Como executar a parte de dados

Na raiz do repositório:

```sh
bash tests/run_data_pipeline.sh
```

O script compila o mock, a B+ original, o gerador, o extrator e o teste de integração. Ele gera:

- `build/sample_64x48_3frames.yuv` — referência original;
- `build/sample_tree.dat` — nós da B+;
- `build/sample_root.dat` — metadados da raiz;
- `build/sample_extracted.yuv` — resultado da extração A2.

Ao final, o teste A3 confirma igualdade byte a byte e hash igual entre o YUV original, a extração e a sequência de frames lida pela fonte A1.

Os testes unitários isolados de C1 e C2 ficam em `tests/test_cache_source.c` e `tests/test_filters.c`; eles devem ser compilados junto de seus respectivos módulos.

## Limites importantes

Este formato de chaves sequenciais é a convenção adotada para o conjunto sintético de teste; ele não prova que o `arquivo.dat` real do professor use a mesma organização ou a mesma correspondência entre chave e fragmento de vídeo. A integração com os arquivos reais ainda depende de verificar como eles foram construídos e qual é a convenção de chaves usada.

A biblioteca B+ usa `FILE*` e não oferece sincronização interna. A fonte A1 e o gerador não devem ser usados simultaneamente por várias threads sobre a mesma instância da árvore. A versão atual lê cada fragmento com uma busca pela chave; a medição de desempenho em 4K deve ser feita separadamente antes de afirmar que sustenta 30 FPS.

Os arquivos reais `.dat`/`.yuv` não são incluídos no Git; o `.gitignore` já exclui essas extensões. Os binários sintéticos são descartáveis e podem ser recriados com o script acima.
