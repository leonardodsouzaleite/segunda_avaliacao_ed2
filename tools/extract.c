#include "bmais.h"
#include "frame_source.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define BLOCK_BYTES 1024U

static int parse_size(const char *text, size_t *out)
{
    char *end = NULL;
    unsigned long long value;
    if (text == NULL || out == NULL || *text == '\\0' || *text == '-')
        return 0;
    errno = 0;
    value = strtoull(text, &end, 10);
    if (errno != 0 || end == text || *end != '\\0' ||
        value > (unsigned long long)SIZE_MAX)
        return 0;
    *out = (size_t)value;
    return 1;
}

static int input_file_exists(const char *path)
{
    struct stat info;
    return path != NULL && stat(path, &info) == 0 && info.st_size > 0;
}

static int output_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return 0;
    fclose(file);
    return 1;
}

int main(int argc, char **argv)
{
    const char *data_path;
    const char *root_path;
    const char *output_path;
    size_t width, height, frame_count, frame_size = 0;
    size_t blocks_per_frame, total_blocks, block;
    BMais tree = {0};
    FILE *output = NULL;
    int tree_open = 0;
    int status = EXIT_FAILURE;

    if (argc != 7) {
        fprintf(stderr, "Uso: %s <arvore.dat> <raiz.dat> <largura> <altura> <frames> <saida.yuv>\\n", argv[0]);
        return EXIT_FAILURE;
    }
    data_path = argv[1];
    root_path = argv[2];
    output_path = argv[6];
    if (!parse_size(argv[3], &width) || !parse_size(argv[4], &height) ||
        !parse_size(argv[5], &frame_count) || frame_count == 0 ||
        frame_source_yuv420p_size(width, height, &frame_size) != 0) {
        fprintf(stderr, "Erro: dimensoes ou quantidade de frames invalidas.\\n");
        return EXIT_FAILURE;
    }
    if (strcmp(output_path, data_path) == 0 || strcmp(output_path, root_path) == 0 ||
        !input_file_exists(data_path) || !input_file_exists(root_path) ||
        output_exists(output_path)) {
        fprintf(stderr, "Erro: entrada inexistente/vazia ou arquivo de saida ja existe.\\n");
        return EXIT_FAILURE;
    }

    blocks_per_frame = frame_size / BLOCK_BYTES + (frame_size % BLOCK_BYTES != 0U);
    if (blocks_per_frame == 0 ||
        frame_count > ((size_t)INT_MAX + 1U) / blocks_per_frame) {
        fprintf(stderr, "Erro: quantidade de blocos excede o limite de chaves da B+.\\n");
        return EXIT_FAILURE;
    }
    total_blocks = blocks_per_frame * frame_count;

    if (!bmais_abrir(&tree, data_path, root_path)) {
        fprintf(stderr, "Erro: nao foi possivel abrir a arvore B+.\\n");
        return EXIT_FAILURE;
    }
    tree_open = 1;
    output = fopen(output_path, "wb");
    if (output == NULL) {
        fprintf(stderr, "Erro ao criar %s\\n", output_path);
        goto cleanup;
    }

    for (block = 0; block < total_blocks; ++block) {
        size_t frame_offset = (block % blocks_per_frame) * BLOCK_BYTES;
        size_t remaining = frame_size - frame_offset;
        size_t expected_size = remaining < BLOCK_BYTES ? remaining : BLOCK_BYTES;
        tItem item;
        if (block > (size_t)INT_MAX ||
            !bmais_buscar(&tree, (int)block, &item) ||
            item.chave != (int)block || item.tamanhoDados < 0 ||
            (size_t)item.tamanhoDados != expected_size) {
            fprintf(stderr, "Erro: bloco %zu ausente ou com tamanho inesperado.\\n", block);
            goto cleanup;
        }
        if (fwrite(item.dados, 1U, expected_size, output) != expected_size) {
            fprintf(stderr, "Erro ao escrever os bytes recuperados.\\n");
            goto cleanup;
        }
    }

    if (fclose(output) != 0) {
        output = NULL;
        fprintf(stderr, "Erro ao finalizar o arquivo YUV.\\n");
        goto cleanup;
    }
    output = NULL;
    printf("Extraidos %zu frames (%zu bytes) para %s\\n",
           frame_count, frame_size * frame_count, output_path);
    status = EXIT_SUCCESS;

cleanup:
    if (output != NULL)
        fclose(output);
    if (tree_open)
        bmais_fechar(&tree);
    if (status != EXIT_SUCCESS)
        remove(output_path);
    return status;
}
