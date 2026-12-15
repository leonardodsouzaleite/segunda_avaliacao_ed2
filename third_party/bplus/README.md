# Implementação original da árvore B+

Esta pasta contém os arquivos originais fornecidos pelo professor:

- `bmais.c` / `bmais.h`: implementação e interface da árvore B+.
- `pilha.c` / `pilha.h`: pilha auxiliar usada pelo algoritmo.
- `examples/main.c`: programa de demonstração original.

**Regra R7:** não editar os arquivos originais desta pasta. Adaptações devem ficar em wrappers do projeto, por exemplo `src/bplus_source.c`.

## Compilação independente

Na raiz do repositório:

```sh
gcc -std=c99 -Wall -Wextra -pedantic -g \
  -fsanitize=address,undefined \
  -Ithird_party/bplus \
  -o /tmp/bplus-exemplo \
  third_party/bplus/bmais.c \
  third_party/bplus/pilha.c \
  third_party/bplus/examples/main.c
```

O exemplo chama `bmais_limpar()`, que trunca/reinicializa os arquivos de dados informados no próprio `main.c`. Execute-o somente em diretório temporário, nunca apontando para os dados reais do projeto.

Os testes específicos da S0.2 estão em `docs/bplus_spike_teste.c`; instruções e conclusões estão em `docs/BPLUS_NOTES.md`.
