# Brief do projeto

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
