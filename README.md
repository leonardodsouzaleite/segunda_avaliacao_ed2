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

## 5. Executar o vídeo diretamente da árvore B+

Compile (se necessário) e execute o player, substituindo `NUMERO_DE_FRAMES`
pelo número informado pela ferramenta anterior:

```bash
make player-bplus-demo
./build/player-bplus-demo \
  dados_reais/arquivo.dat \
  dados_reais/raizABM.dat \
  3840 2160 NUMERO_DE_FRAMES
```

O player lê os frames diretamente da árvore B+ e usa cache em memória. Ele
não precisa de um arquivo YUV previamente extraído. A taxa original indicada
pelo enunciado é 30 FPS; os controles do player permitem alterar a velocidade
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

## Controles do player

| Ação | Teclado | Mouse |
|---|---|---|
| Frame anterior / próximo | Setas esquerda/direita | Botões de navegação |
| Play / pause | Espaço | Botão central |
| Reprodução reversa | R | Botão de reverso |
| Diminuir / aumentar FPS | - / + | Botões - / + |
| Original / P&B / negativo / contraste | 0 / 1 / 2 / 3 | Botões de filtro |
| Estatísticas do cache | I | Botão de diagnóstico |
| Buscar um frame | — | Clique na barra de progresso |
| Sair | Esc | Fechar a janela |
