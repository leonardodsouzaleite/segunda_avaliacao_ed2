#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
mkdir -p build

CC="$(printenv CC 2>/dev/null || printf '%s' 'cc')"
CFLAGS="$(printenv CFLAGS 2>/dev/null || printf '%s' '-std=c11 -Wall -Wextra -Werror -pedantic -g')"
BPLUS_FLAGS="$(printenv BPLUS_FLAGS 2>/dev/null || printf '%s' '-std=c99 -Wall -Wextra -Werror -pedantic -g')"
TEST_WIDTH="$(printenv TEST_WIDTH 2>/dev/null || printf '%s' '64')"
TEST_HEIGHT="$(printenv TEST_HEIGHT 2>/dev/null || printf '%s' '48')"
TEST_FRAMES="$(printenv TEST_FRAMES 2>/dev/null || printf '%s' '3')"

for value in "$TEST_WIDTH" "$TEST_HEIGHT" "$TEST_FRAMES"; do
    if [[ ! "$value" =~ ^[0-9]+$ ]]; then
        printf 'Erro: largura, altura e frames devem ser inteiros positivos.\n' >&2
        exit 1
    fi
done

SAMPLE_PREFIX="build/sample_"$TEST_WIDTH"x"$TEST_HEIGHT"_"$TEST_FRAMES"frames"
YUV_PATH="$SAMPLE_PREFIX.yuv"

# Mantem os nomes historicos do conjunto padrao para nao quebrar comandos existentes.
if [[ "$TEST_WIDTH" == "64" && "$TEST_HEIGHT" == "48" && "$TEST_FRAMES" == "3" ]]; then
    TREE_PATH="build/sample_tree.dat"
    ROOT_PATH="build/sample_root.dat"
    EXTRACTED_PATH="build/sample_extracted.yuv"
else
    TREE_PATH="$SAMPLE_PREFIX"_tree.dat
    ROOT_PATH="$SAMPLE_PREFIX"_root.dat
    EXTRACTED_PATH="$SAMPLE_PREFIX"_extracted.yuv
fi

$CC $CFLAGS -Iinclude -Ithird_party/bplus \
    src/mock_source.c third_party/bplus/bmais.c third_party/bplus/pilha.c \
    tools/generate_sample.c -o build/generate_sample

$CC $BPLUS_FLAGS -Iinclude -Ithird_party/bplus \
    third_party/bplus/bmais.c third_party/bplus/pilha.c tools/extract.c \
    -o build/extract

$CC $BPLUS_FLAGS -Iinclude -Ithird_party/bplus \
    third_party/bplus/bmais.c third_party/bplus/pilha.c \
    src/bplus_source.c src/frame_cache.c tests/test_synthetic_pipeline.c \
    -o build/test_synthetic_pipeline

# Estes nomes sao artefatos gerados pelo proprio pipeline para esta configuracao.
rm -f -- "$YUV_PATH" "$TREE_PATH" "$ROOT_PATH" "$EXTRACTED_PATH"

./build/generate_sample "$TEST_WIDTH" "$TEST_HEIGHT" "$TEST_FRAMES" \
    "$YUV_PATH" "$TREE_PATH" "$ROOT_PATH"
./build/extract "$TREE_PATH" "$ROOT_PATH" \
    "$TEST_WIDTH" "$TEST_HEIGHT" "$TEST_FRAMES" "$EXTRACTED_PATH"
./build/test_synthetic_pipeline "$TREE_PATH" "$ROOT_PATH" \
    "$YUV_PATH" "$EXTRACTED_PATH" \
    "$TEST_WIDTH" "$TEST_HEIGHT" "$TEST_FRAMES"

printf '\nArquivos sinteticos gerados em build/:\n'
ls -lh "$YUV_PATH" "$TREE_PATH" "$ROOT_PATH" "$EXTRACTED_PATH"
