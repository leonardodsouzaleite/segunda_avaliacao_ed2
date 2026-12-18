#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
mkdir -p build

CC="${CC:-cc}"
CFLAGS="${CFLAGS:--std=c11 -Wall -Wextra -Werror -pedantic -g}"
BPLUS_FLAGS="${BPLUS_FLAGS:--std=c99 -Wall -Wextra -Werror -pedantic -g}"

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

rm -f build/sample_64x48_3frames.yuv build/sample_tree.dat \
      build/sample_root.dat build/sample_extracted.yuv

./build/generate_sample build/sample_64x48_3frames.yuv \
    build/sample_tree.dat build/sample_root.dat
./build/extract build/sample_tree.dat build/sample_root.dat \
    64 48 3 build/sample_extracted.yuv
./build/test_synthetic_pipeline build/sample_tree.dat build/sample_root.dat \
    build/sample_64x48_3frames.yuv build/sample_extracted.yuv

printf '\nArquivos sinteticos gerados em build/:\n'
ls -lh build/sample_64x48_3frames.yuv build/sample_tree.dat \
       build/sample_root.dat build/sample_extracted.yuv
