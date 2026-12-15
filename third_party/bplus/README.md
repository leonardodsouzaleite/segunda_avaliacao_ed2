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

## Teste reproduzível da S0.2

Execute a partir da raiz do repositório. Os arquivos de teste são criados no diretório temporário para não tocar nos dados do projeto.

```sh
mkdir -p /tmp/ed2-bplus-s02
cd /tmp/ed2-bplus-s02
gcc -std=c99 -Wall -Wextra -pedantic -g \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$OLDPWD/third_party/bplus" -o bplus_spike_teste \
  "$OLDPWD/third_party/bplus/bmais.c" \
  "$OLDPWD/third_party/bplus/pilha.c" \
  "$OLDPWD/docs/bplus_spike_teste.c"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 ./bplus_spike_teste
```

Consulte `docs/BPLUS_NOTES.md` para as respostas da S0.2, evidências, resultados e limitações.
