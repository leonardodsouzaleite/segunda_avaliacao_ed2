# S0.2 — Spike da árvore B+

**Status: CONCLUÍDO.** Os arquivos de implementação B+ enviados nesta conversa foram inspecionados e preservados sem modificações em `third_party/bplus/`. A implementação foi compilada com GCC e executada com AddressSanitizer e UndefinedBehaviorSanitizer. Um teste independente verificou abertura/criação de arquivos, inserções que provocam splits, buscas, persistência e semântica de cópia.

Arquivos preservados:
- `third_party/bplus/bmais.c`
- `third_party/bplus/bmais.h`
- `third_party/bplus/pilha.c`
- `third_party/bplus/pilha.h`
- `third_party/bplus/examples/main.c` (exemplo fornecido)

Teste reproduzível: `docs/bplus_spike_teste.c`.

## 1. Qual é o tamanho do chunk?

É importante separar o **nó/página física** gravado no arquivo de dados e o **item lógico** guardado dentro de uma folha.

Em `bmais.h`, `BMAIS_MAX = 100` e cada `tItem` tem:
- chave do tipo `int`;
- vetor de payload `dados[1024]`;
- campo `tamanhoDados` do tipo `int`.

Logo, no ambiente testado (GCC, Linux x86-64, ABI padrão, sem packing):
- `sizeof(tItem) = 1032` bytes;
- `sizeof(tNo) = 104016` bytes;
- payload útil máximo por item: 1024 bytes.

O tipo privado `tNo`, declarado em `bmais.c` (linhas 11–18), contém os campos `eh_folha`, `n`, `proxima`, `chaves[100]`, `itens[100]` e `filhos[101]`. As funções `posicao()`, `ler_no()`, `salvar_no()` e `novo_no()` usam `sizeof(tNo)` para calcular o offset e ler/gravar um nó inteiro. Portanto, o **chunk de I/O por nó é 104016 bytes** nesse ambiente. A medição de layout foi feita com um programa C usando a mesma definição da struct, e foi corroborada pelo arquivo criado pelo exemplo: um nó gravado produziu `arvore.dat` com exatamente 104016 bytes.

O arquivo de metadados da raiz é separado: `salvar_raiz()` grava apenas `a->raiz`, um `int`; no ambiente testado, isso ocupa **4 bytes**. O arquivo de dados e o arquivo da raiz precisam ser usados como um par.

**Cuidado de portabilidade:** a implementação grava structs diretamente com `fwrite`, sem serialização campo a campo. Assim, o layout depende do tamanho/alinhamento dos tipos, ABI, compilador e arquitetura. Os valores 1032/104016 foram medidos no ambiente indicado; não devem ser tratados como formato portável universal entre plataformas.

## 2. Como abrir o arquivo .dat?

A assinatura pública, em `bmais.h`, é:

> bool bmais_abrir(BMais *arvore, const char *dados, const char *raiz);

São dois caminhos:
- `dados`: arquivo contendo os nós da árvore, por exemplo `arquivo.dat`;
- `raiz`: arquivo separado contendo o índice do nó raiz, por exemplo `raizABM.dat`.

Conforme `bmais.c`, linhas 370–396:
1. tenta abrir `dados` com `fopen(..., "r+b")`; se não existir/abrir, tenta criar com `"w+b"`;
2. tenta abrir `raiz` com `"r+b"`; se não existir/abrir, cria com `"w+b"`, define a raiz como `NULO (-1)` e grava esse inteiro;
3. se o arquivo da raiz já existir, lê um `int` do início dele;
4. retorna `true` se os passos necessários funcionarem e `false` em caso de falha de abertura/leitura/gravação.

**Comportamento importante confirmado em teste:** chamar `bmais_abrir` com dois caminhos inexistentes cria dois arquivos novos e retorna `true`. Portanto, a função é “abrir ou criar”, não “validar e abrir obrigatoriamente uma árvore existente”. O wrapper A1 deve verificar previamente se os dois arquivos esperados existem e são os arquivos pareados corretos; caso contrário, pode criar silenciosamente uma árvore vazia ou um par inconsistente.

A função também não valida a integridade do conteúdo do arquivo de nós: ela lê o índice da raiz, mas não verifica cabeçalho, magic number, versão ou checksum dos nós. Um arquivo de dados arbitrário pode passar pela abertura; isso não significa que seja uma árvore válida. Um arquivo de raiz truncado (1 byte, quando um `int` é esperado) foi rejeitado no teste.

## 3. Qual é a assinatura da busca?

Em `bmais.h`:

> bool bmais_buscar(BMais *arvore, int chave, tItem *item);

- `arvore`: endereço da estrutura BMais previamente aberta;
- `chave`: chave inteira procurada;
- `item`: ponteiro de saída para um `tItem` que pertence ao chamador;
- retorno: `true` se a chave for encontrada; `false` caso contrário.

O parâmetro `item` pode ser `NULL`: o código só copia o resultado quando `if (item)`, permitindo usar a busca apenas para verificar existência. Esse comportamento está implementado, embora não esteja explicado no header.

Limitação da API: `false` representa tanto “chave não encontrada” quanto falha ao conseguir ler um nó durante a travessia; a função não oferece um código de erro separado para distinguir esses casos.

## 4. A busca retorna cópia ou ponteiro?

**Retorna uma cópia para o buffer apontado pelo chamador; não retorna um ponteiro para dentro da árvore.**

Em `bmais.c`, dentro de `bmais_buscar`, o nó é lido para a variável local `noAtual`. Quando encontra a chave, executa:

> *item = noAtual.itens[teto];

Isso é uma atribuição de struct `tItem` para o objeto fornecido pelo chamador. A função não aloca nem devolve um ponteiro para o item interno. O buffer de saída continua pertencendo ao chamador e não exige `free`.

O teste manteve o resultado da chave 42 em uma variável, inseriu mais itens e realizou outras buscas; o conteúdo da variável original permaneceu intacto. Isso confirma a semântica de cópia observada no código.

## 5. Compilação da implementação fornecida

Comando executado, sem modificar os fontes:

```sh
gcc -std=c99 -Wall -Wextra -pedantic -g \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Ithird_party/bplus -o /tmp/bplus-exemplo \
  third_party/bplus/bmais.c \
  third_party/bplus/pilha.c \
  third_party/bplus/examples/main.c
```

Resultado:
- compilação concluída;
- nenhum aviso com `-Wall -Wextra -pedantic`;
- nenhuma dependência externa além da libc;
- execução do exemplo do professor imprimiu: `Encontrado: 10`;
- o exemplo gerou um nó em `arvore.dat` (104016 bytes) e metadados em `raiz.dat` (4 bytes);
- execução com ASan/UBSan sem relatório de erro.

**Atenção:** o exemplo fornecido chama `bmais_limpar()`, que reinicializa/trunca o arquivo de dados. Por isso, ele foi executado em diretório temporário, nunca sobre os dados reais do projeto.

## 6. Testes funcionais executados

Programa reproduzível: `docs/bplus_spike_teste.c`.

Compilação:

```sh
gcc -std=c99 -Wall -Wextra -pedantic -g \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Ithird_party/bplus -o /tmp/bplus-s02 \
  third_party/bplus/bmais.c \
  third_party/bplus/pilha.c \
  docs/bplus_spike_teste.c
```

Executado em diretório temporário com:

```sh
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 /tmp/bplus-s02
```

Cenários verificados:
- abertura inicial com arquivos inexistentes e confirmação de que são criados;
- busca em árvore vazia retorna `false`;
- inserção de 750 chaves, provocando splits de folhas;
- busca da primeira, de uma chave intermediária e de chaves nas extremidades;
- busca de chave inexistente retorna `false`;
- busca com `item == NULL` retorna presença sem copiar item;
- buffer de saída permanece intacto após novas inserções e buscas;
- fechamento e reabertura preservam os dados;
- após reabrir, a última chave inserida é encontrada e a seguinte, inexistente, não é;
- arquivo de metadados da raiz truncado é rejeitado;
- nenhum relatório de AddressSanitizer, UndefinedBehaviorSanitizer ou vazamento foi emitido.

Saída observada:
- todos os asserts passaram;
- arquivo de nós após 750 inserções: **1560240 bytes** (15 nós de 104016 bytes);
- arquivo da raiz: **4 bytes**;
- processo terminou com código 0.

Os arquivos de teste foram criados em diretório temporário e não foram adicionados ao repositório.

## 7. Limitações

- Os arquivos de dados reais de produção do usuário (`arquivo.dat` e `raizABM.dat`) não foram anexados nesta etapa. Portanto, não foi possível verificar se esse par específico corresponde ao formato da implementação, nem testar o conteúdo real do vídeo. Os testes acima usam arquivos gerados pela própria biblioteca.
- Não foi medida a latência do caminho completo de recuperação de um frame. Isso depende da implementação A1 (`bplus_source.c`) e do mapeamento efetivo de chaves.
- A biblioteca usa `FILE*` compartilhados sem sincronização; não foi testado acesso concorrente. A4 e qualquer outra thread de leitura devem respeitar essa limitação ou introduzir uma estratégia de sincronização/serialização de acesso fora dos fontes originais.

## 8. Consequência para a tarefa A4 (pré-carga)

Cada item armazena no máximo 1024 bytes de payload. Um frame 4K YUV420p tem 12.441.600 bytes; se os itens estiverem totalmente preenchidos, isso corresponde a pelo menos **12.150 itens por frame**. Como cada folha comporta até 100 itens, são aproximadamente **122 páginas-folha por frame**, no mínimo, caso o frame ocupe uma sequência contígua de itens. Cada página física lida continua tendo 104016 bytes.

Isso torna importante evitar uma chamada independente de busca desde a raiz para cada fragmento, se A1 puder percorrer os itens em sequência. A API pública atual expõe busca por chave, mas não uma operação pública de leitura sequencial/range scan das folhas; esse desenho deverá ser considerado em A1.

**Conclusão sobre A4:** os números justificam medir desempenho e considerar pré-carga, mas não provam sozinhos que A4 é obrigatória. A decisão correta deve ser tomada após medir o tempo de `acquire()` em A1 com os arquivos reais e o armazenamento-alvo. A recomendação é instrumentar A1 desde o primeiro teste e implementar A4 se a leitura direta não sustentar 30 FPS.

---

**Resultado da S0.2:** as quatro perguntas exigidas foram respondidas com base nos fontes e verificações executadas; a implementação original compila e os testes funcionais sintéticos passaram. A validação do par de dados real de produção permanece fora do escopo executado nesta etapa e está explicitamente registrada como limitação.
