# Segunda Avaliação — Estrutura de Dados e Algoritmos II

Aplicação em C/SDL2 para recuperar e reproduzir um vídeo sem compressão
YUV420p armazenado em uma árvore B+, conforme o enunciado da avaliação.

## 1. Preparar o ambiente

É necessário ter Git, GCC, Make, pkg-config e SDL2 instalados.

**Arch Linux:**

```bash
sudo pacman -S --needed git base-devel pkgconf sdl2
```

**Ubuntu/Debian:**

```bash
sudo apt update
sudo apt install -y git build-essential pkg-config libsdl2-dev
```

## 2. Baixar e compilar o projeto

```bash
git clone https://github.com/leonardodsouzaleite/segunda_avaliacao_ed2.git
cd segunda_avaliacao_ed2
make
```

O comando `make` compila os programas, incluindo o player B+ e a ferramenta
que calcula automaticamente a quantidade de frames.

Para executar os testes automatizados:

```bash
make test
```

## 3. Colocar os arquivos fornecidos pelo professor

Crie a pasta `dados_reais/` na raiz do projeto e coloque nela os dois arquivos
originais fornecidos pelo professor, sem renomeá-los:

```text
segunda_avaliacao_ed2/
├── dados_reais/
│   ├── arquivo.dat
│   └── raizABM.dat
├── build/
├── src/
├── tools/
└── README.md
```

Se os arquivos estiverem em `~/Downloads`, por exemplo:

```bash
mkdir -p dados_reais
cp ~/Downloads/arquivo.dat dados_reais/
cp ~/Downloads/raizABM.dat dados_reais/
```

Não coloque os arquivos reais em `build/`: `make clean` apaga essa pasta.
Os arquivos `.dat` e `.yuv` locais são ignorados pelo Git e não são enviados
ao repositório.

## 4. Descobrir automaticamente a quantidade de frames

O enunciado informa que o vídeo é YUV420p, tem resolução 3840x2160 e 30 FPS.
A quantidade total de frames não é informada. Use:

```bash
make video-info DATA=dados_reais/arquivo.dat ROOT=dados_reais/raizABM.dat WIDTH=3840 HEIGHT=2160
```

A ferramenta procura a maior chave da árvore B+ por busca binária. Como o
enunciado garante que as chaves começam em zero e são sequenciais, ela calcula
o número de blocos e divide pelo número de blocos necessários para formar um
frame completo. O arquivo da raiz precisa ter pelo menos `sizeof(int)` bytes
(4 bytes nas plataformas usuais), pois a biblioteca lê o índice da raiz no
início do arquivo. Se houver bytes adicionais, a ferramenta emite um aviso:
a implementação B+ utiliza somente os primeiros 4 bytes. A ferramenta não
extrai nem modifica o vídeo.

O resultado informa `Quantidade de frames`. Anote esse número para o próximo
passo. Caso `raizABM.dat` tenha vários gigabytes, confira se esse é mesmo o
arquivo de índice da raiz enviado pelo professor: o formato usado pela
implementação grava apenas um inteiro nesse arquivo.

## 5. Alternar entre a árvore B+ e um arquivo YUV

O player continua iniciando pela árvore B+ por padrão. Também é possível
fornecer um arquivo YUV420p extraído da mesma árvore e alternar a fonte durante
a reprodução pelo HUD.

### 5.1. Extrair o YUV da árvore B+

O comando abaixo recupera os 300 frames informados pelo inspetor e grava um
arquivo separado. O destino não pode existir: a ferramenta de extração recusa
sobrescrever arquivos existentes.

```bash
make extract-real \
  DATA=dados_reais/arquivo.dat \
  ROOT=dados_reais/raizABM.dat \
  WIDTH=3840 HEIGHT=2160 FRAMES=300 \
  OUTPUT=dados_reais/video_recuperado.yuv
```

Essa etapa lê a árvore B+ e cria `dados_reais/video_recuperado.yuv`. Ela não
altera os dois arquivos originais do professor.

### 5.2. Abrir o player com as duas fontes disponíveis

```bash
make player-bplus-demo
./build/player-bplus-demo \
  dados_reais/arquivo.dat \
  dados_reais/raizABM.dat \
  3840 2160 300 \
  dados_reais/video_recuperado.yuv
```

O player começa pela árvore B+. Quando o caminho do YUV é informado, o HUD
mostra o botão `SRC` (atalho `TAB`), que alterna entre:

- **B+**: busca os blocos diretamente na árvore B+.
- **YUV**: lê os frames do arquivo `.yuv` já extraído.

O HUD identifica a fonte ativa no indicador `SRC B+` ou `SRC YUV`. A posição
atual do vídeo, os filtros, a navegação e a taxa de reprodução são preservados
ao alternar. Cada fonte possui seu próprio cache.

Para iniciar somente com a árvore B+, mantenha o comando antigo e omita o
último argumento:

```bash
./build/player-bplus-demo \
  dados_reais/arquivo.dat \
  dados_reais/raizABM.dat \
  3840 2160 300
```

Nesse modo, o botão de alternância não aparece. A taxa original indicada pelo
enunciado é 30 FPS; os controles do player permitem alterar a velocidade
durante a execução.

## 6. Testes sintéticos (opcional)

Os testes sintéticos não usam os arquivos reais do professor. Para executar os
testes automatizados e o pipeline padrão:

```bash
make test
```

Para gerar um conjunto sintético com dimensões e quantidade de frames próprias:

```bash
make test-video WIDTH=128 HEIGHT=96 FRAMES=180
```

Esse comando cria os arquivos de teste em `build/`. Para reproduzir esse
conjunto sintético:

```bash
./build/player-bplus-demo \
  build/sample_128x96_180frames_tree.dat \
  build/sample_128x96_180frames_root.dat \
  128 96 180
```

## 7. Comandos principais do Makefile

| Comando | Função |
|---|---|
| `make` | Compila os programas. |
| `make test` | Executa os testes automatizados. |
| `make video-info` | Inspeciona os dados e identifica a quantidade de frames. Requer os parâmetros `DATA`, `ROOT`, `WIDTH` e `HEIGHT`. |
| `make extract-real` | Extrai o vídeo da árvore B+ para um arquivo YUV. Requer os parâmetros `DATA`, `ROOT`, `WIDTH`, `HEIGHT`, `FRAMES` e `OUTPUT`. |
| `make debug` | Compila e executa os testes com AddressSanitizer e UndefinedBehaviorSanitizer. |
| `make clean` | Remove os arquivos de compilação da pasta `build/`. |

**Atenção:** `make clean` remove somente os arquivos de compilação de `build/`.
Mantenha os arquivos reais do professor e o YUV extraído em `dados_reais/`.

## 8. Controles do player

| Tecla | Função |
|---|---|
| Espaço | Play / pause |
| ← | Frame anterior |
| → | Próximo frame |
| R | Reprodução reversa |
| + | Aumentar FPS |
| - | Diminuir FPS |
| 0 | Imagem original |
| 1 | Escala de cinza |
| 2 | Negativo |
| 3 | Contraste |
| I | Estatísticas do cache |
| TAB | Alternar entre B+ e YUV (quando um arquivo YUV é fornecido) |
| ESC | Sair |

Também é possível utilizar os botões do HUD com o mouse e clicar na barra
de progresso para buscar um frame específico.
