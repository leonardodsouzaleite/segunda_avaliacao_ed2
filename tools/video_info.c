#include "bmais.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>

#define BLOCK_BYTES 1024U

static int parse_size(const char *text, size_t *value)
{
    char *end = NULL;
    unsigned long long parsed;

    if (text == NULL || value == NULL || *text == '\0' || *text == '-')
        return 0;
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        parsed == 0 || parsed > (unsigned long long)SIZE_MAX)
        return 0;
    *value = (size_t)parsed;
    return 1;
}

static int file_has_minimum_size(const char *path, off_t minimum)
{
    struct stat info;
    return path != NULL && stat(path, &info) == 0 &&
           S_ISREG(info.st_mode) && info.st_size >= minimum;
}

static int key_exists(BMais *tree, int key)
{
    return bmais_buscar(tree, key, NULL) ? 1 : 0;
}

/*
 * As chaves do trabalho sao sequenciais e comecam em zero.
 * A busca binaria encontra a maior chave em O(log N), sem ler
 * todos os blocos do video.
 */
static int count_video_frames(BMais *tree, size_t frame_size,
                              size_t *frame_count, size_t *block_count)
{
    int low = 0;
    int high = INT_MAX;
    size_t blocks_per_frame;
    size_t blocks;
    size_t expected_last;
    tItem last_item;

    if (tree == NULL || frame_count == NULL || block_count == NULL ||
        frame_size == 0 || !key_exists(tree, 0))
        return 0;

    blocks_per_frame = frame_size / BLOCK_BYTES +
                       (frame_size % BLOCK_BYTES != 0U);
    if (blocks_per_frame == 0)
        return 0;

    while (low < high) {
        int middle = low + (int)(((unsigned int)(high - low) + 1U) / 2U);
        if (key_exists(tree, middle))
            low = middle;
        else
            high = middle - 1;
    }

    blocks = (size_t)low + 1U;
    if (blocks % blocks_per_frame != 0U)
        return 0;

    expected_last = frame_size % BLOCK_BYTES;
    if (expected_last == 0U)
        expected_last = BLOCK_BYTES;

    if (!bmais_buscar(tree, low, &last_item) ||
        last_item.chave != low || last_item.tamanhoDados < 0 ||
        (size_t)last_item.tamanhoDados != expected_last)
        return 0;

    *block_count = blocks;
    *frame_count = blocks / blocks_per_frame;
    return *frame_count > 0;
}

int main(int argc, char **argv)
{
    const char *data_path;
    const char *root_path;
    size_t width, height, pixels, frame_size, frames, blocks;
    struct stat data_info;
    BMais tree = {0};

    if (argc != 5) {
        fprintf(stderr,
                "Uso: %s <arquivo.dat> <raizABM.dat> <largura> <altura>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    data_path = argv[1];
    root_path = argv[2];

    if (!parse_size(argv[3], &width) || !parse_size(argv[4], &height) ||
        width % 2U != 0U || height % 2U != 0U ||
        width > SIZE_MAX / height) {
        fprintf(stderr, "Erro: largura/altura devem ser positivas e pares.\n");
        return EXIT_FAILURE;
    }

    pixels = width * height;
    if (pixels > SIZE_MAX - pixels / 2U) {
        fprintf(stderr, "Erro: dimensoes excedem o limite de memoria.\n");
        return EXIT_FAILURE;
    }
    frame_size = pixels + pixels / 2U;

    if (stat(data_path, &data_info) != 0 || !S_ISREG(data_info.st_mode) ||
        data_info.st_size <= 0) {
        fprintf(stderr, "Erro: arquivo de dados inexistente ou vazio: %s\n",
                data_path);
        return EXIT_FAILURE;
    }

    if (!file_has_minimum_size(root_path, (off_t)sizeof(int))) {
        struct stat root_info;
        if (stat(root_path, &root_info) == 0) {
            fprintf(stderr,
                    "Erro: %s tem %lld bytes; sao necessarios pelo menos %zu bytes para ler o indice da raiz.\\n",
                    root_path, (long long)root_info.st_size, sizeof(int));
        } else {
            fprintf(stderr, "Erro: arquivo da raiz inexistente: %s\\n", root_path);
        }
        return EXIT_FAILURE;
    } else {
        struct stat root_info;
        if (stat(root_path, &root_info) == 0 &&
            root_info.st_size > (off_t)sizeof(int)) {
            fprintf(stderr,
                    "Aviso: o arquivo da raiz tem %lld bytes; a implementacao B+ le apenas os primeiros %zu bytes.\\n",
                    (long long)root_info.st_size, sizeof(int));
        }
    }

    if (!bmais_abrir(&tree, data_path, root_path)) {
        fprintf(stderr, "Erro: nao foi possivel abrir a arvore B+.\n");
        return EXIT_FAILURE;
    }

    if (!count_video_frames(&tree, frame_size, &frames, &blocks) ||
        frames > SIZE_MAX / frame_size) {
        fprintf(stderr,
                "Erro: nao foi possivel determinar um numero inteiro de frames. "
                "Verifique as chaves sequenciais e o tamanho dos blocos.\n");
        bmais_fechar(&tree);
        return EXIT_FAILURE;
    }

    bmais_fechar(&tree);

    printf("Inspecao concluida.\n");
    printf("Resolucao: %zu x %zu (YUV420p)\n", width, height);
    printf("Bytes por frame: %zu\n", frame_size);
    printf("Blocos por frame: %zu\n",
           frame_size / BLOCK_BYTES + (frame_size % BLOCK_BYTES != 0U));
    printf("Blocos encontrados: %zu\n", blocks);
    printf("Bytes de video: %zu\n", frames * frame_size);
    printf("Quantidade de frames: %zu\n", frames);
    return EXIT_SUCCESS;
}
