# S0.2 — Spike da árvore B+

**Status: AUDITORIA DE DISPONIBILIDADE CONCLUÍDA; SPIKE TÉCNICO BLOQUEADO (aguardando o código original da B+).**

Este documento registra a auditoria realizada no repositório em 14/12/2026. A etapa de auditoria do repositório está concluída. A tarefa S0.2, porém, exige ler o código do professor e responder quatro perguntas: tamanho do chunk, abertura do arquivo `.dat`, assinatura da busca e propriedade/forma do valor retornado.

Não foi possível responder essas perguntas sem inventar detalhes: o código-fonte da B+ e o arquivo compactado original não estão presentes na árvore Git inspecionada.

## 1. Inventário do repositório

A inspeção da árvore recursiva da branch `main` encontrou:

- `third_party/bplus/README.md`: apenas instruções para extrair o código original nesse diretório.
- `include/video_repo.h`: declara `video_repo_init(const char *path)`, `get_frame(int frame_id, uint8_t *buf, size_t buf_size)` e `video_repo_close(void)`. Esse header descreve a interface do repositório de vídeo; não revela a API interna da B+.
- Nenhum arquivo `.c` ou `.h` dentro de `third_party/bplus/`.
- Nenhum `bmais_c.zip` versionado na árvore do repositório.
- Nenhum `arquivo.dat` ou `raizABM.dat` versionado. A ausência é esperada: `.gitignore` ignora `*.dat` e `*.yuv`.

O `bmais_c.zip` também está listado explicitamente no `.gitignore`. Portanto, a ausência do ZIP na árvore Git não prova que ele não exista na máquina dos integrantes; apenas significa que não foi disponibilizado no repositório.

## 2. Respostas exigidas pela S0.2

| Pergunta | Resultado atual | Evidência necessária |
|---|---|---|
| Qual é o tamanho do chunk/registro? | **Não determinado.** | Constantes, `struct`s e rotinas de serialização/leitura da implementação original. |
| Como abrir o `.dat`? | **Não determinado.** | Função de abertura, modo de `fopen`, cabeçalho/metadados e inicialização da árvore. |
| Qual é a assinatura da busca? | **Não determinada.** | Declaração e implementação da rotina de busca, incluindo tipo da chave e parâmetros. |
| A busca retorna cópia ou ponteiro? | **Não determinado.** | Tipo de retorno, alocação/cópia interna e regras de vida útil/liberação do resultado. |

Não deduzir essas respostas a partir do nome dos arquivos, do header `video_repo.h` ou da descrição arquitetural do plano. O plano descreve o que o wrapper deverá fazer, mas não substitui a inspeção da implementação do professor.

## 3. Verificações realizadas

1. **Inventário remoto da árvore Git:** consultada a árvore recursiva de `main`; não foram encontrados fontes da B+ em `third_party/bplus/`, nem o ZIP ou arquivos de dados versionados.
2. **Inspeção dos contratos disponíveis:** lidos `include/video_repo.h`, `README.md`, `.gitignore`, `Makefile`, `docs/LLM_BRIEF.md` e o plano revisado.
3. **Tentativa de clonagem para teste local:** `git clone` não pôde ser concluído porque o ambiente de execução falhou ao resolver `github.com` (erro DNS: `Could not resolve host: github.com`). Portanto, não houve compilação nem execução de teste da biblioteca B+.
4. **Teste funcional da B+: NÃO EXECUTADO.** Não existe código-fonte acessível nesta revisão para compilar, abrir um arquivo de dados ou realizar buscas.

A auditoria confirmou a falta dos insumos, mas **não valida o funcionamento da B+**.

## 4. Plano de testes após receber o código

Executar os testes abaixo sem alterar os arquivos do professor:

1. Compilar a biblioteca original com as flags compatíveis com o projeto, registrando dependências e avisos.
2. Abrir uma cópia de um `.dat` válido; verificar o retorno de erro para caminho inexistente e arquivo inválido.
3. Inspecionar o código e registrar tamanho, layout e endianness dos registros/chunks, se aplicável.
4. Inserir ou usar chaves conhecidas e executar buscas para: primeira chave, chave intermediária, última chave e chave ausente.
5. Verificar se o retorno é cópia ou ponteiro, quem é responsável por liberar a memória e por quanto tempo o resultado permanece válido.
6. Executar com AddressSanitizer/UndefinedBehaviorSanitizer quando a implementação permitir e conferir vazamentos, leituras fora dos limites e comportamento de fechamento.
7. Registrar um pequeno programa de teste reproduzível e os comandos/saídas reais, sem alterar `third_party/bplus/`.

Só depois desses passos será possível responder com segurança às quatro perguntas e decidir, com dados, se a pré-carga A4 é necessária.

## 5. Como desbloquear

Disponibilizar o arquivo `bmais_c.zip` (ou adicionar seu conteúdo extraído em `third_party/bplus/`, preservando os arquivos originais). Para validar a abertura e as buscas com dados reais, disponibilizar também os arquivos `.dat` localmente; eles devem continuar fora do Git, conforme R15.

Quando os fontes estiverem disponíveis, substituir este status parcial pelas conclusões verificadas e anexar os resultados dos testes.

---

**Conclusão:** a investigação de disponibilidade e os limites da evidência foram documentados. A entrega principal da S0.2 — compreender e testar a implementação da B+ do professor — permanece **bloqueada** até o código original estar acessível.
