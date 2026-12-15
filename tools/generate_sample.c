#include "bmais.h"
#include "mock_source.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLE_WIDTH 64U
#define SAMPLE_HEIGHT 48U
#define SAMPLE_FRAMES 3U
#define BLOCK_BYTES 1024U

static int path_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return 0;
    fclose(file);
    return 1;
}

int main(int argc, char **argv)
{
    const char *yuv_path = argc > 1 ? argv[1] : "build/sample_64x48_3frames.yuv";
    const char *data_path = argc > 2 ? argv[2] : "build/sample_tree.dat";
    const char *root_path = argc > 3 ? argv[3] : "build/sample_root.dat";
    const size_t frame_size = SAMPLE_WIDTH * SAMPLE_HEIGHT * 3U / 2U;
    const size_t blocks_per_frame = frame_size / BLOCK_BYTES +
                                    (frame_size % BLOCK_BYTES != 0U);
    FILE *yuv = NULL;
    BMais tree = {0};
    FrameSource *mock = NULL;
    uint32_t frame;
    int tree_open = 0;
    int result = EXIT_FAILURE;

    if (argc > 4) {
        fprintf(stderr, "Uso: %s [saida.yuv [arvore.dat [raiz.dat]]]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (path_exists(yuv_path) || path_exists(data_path) || path_exists(root_path)) {
        fprintf(stderr, "Erro: um arquivo de saida ja existe. Remova-o ou escolha outro caminho.\n");
        return EXIT_FAILURE;
    }
    if (blocks_per_frame * SAMPLE_FRAMES > (size_t)INT_MAX + 1U) {
        fprintf(stderr, "Erro: conjunto excede o limite de chaves int da B+.\n");
        return EXIT_FAILURE;
    }

    mock = mock_source_create(SAMPLE_WIDTH, SAMPLE_HEIGHT, SAMPLE_FRAMES);
    if (mock == NULL) {
        fprintf(stderr, "Erro: nao foi possivel criar a fonte mock.\n");
        goto cleanup;
    }
    yuv = fopen(yuv_path, "wb");
    if (yuv == NULL) {
        fprintf(stderr, "Erro ao criar %s\n", yuv_path);
        goto cleanup;
    }
    if (!bmais_abrir(&tree, data_path, root_path)) {
        fprintf(stderr, "Erro ao criar/abrir a arvore B+.\n");
        goto cleanup;
    }
    tree_open = 1;

    for (frame = 0; frame < SAMPLE_FRAMES; ++frame) {
        const uint8_t *pixels = NULL;
        size_t block;
        if (frame_source_acquire(mock, frame, &pixels) != 0) {
            fprintf(stderr, "Erro ao gerar frame %u.\n", frame);
            goto cleanup;
        }
        if (fwrite(pixels, 1U, frame_size, yuv) != frame_size) {
            frame_source_release(mock, pixels);
            fprintf(stderr, "Erro ao escrever o YUV.\n");
            goto cleanup;
        }

        for (block = 0; block < blocks_per_frame; ++block) {
            size_t offset = block * BLOCK_BYTES;
            size_t remaining = frame_size - offset;
            size_t chunk_size = remaining < BLOCK_BYTES ? remaining : BLOCK_BYTES;
            size_t key_value = (size_t)frame * blocks_per_frame + block;
            tItem item;
            memset(&item, 0, sizeof(item));
            item.chave = (int)key_value;
            item.tamanhoDados = (int)chunk_size;
            memcpy(item.dados, pixels + offset, chunk_size);
            if (!bmais_inserir(&tree, item)) {
                frame_source_release(mock, pixels);
                fprintf(stderr, "Erro ao inserir bloco %zu na B+.\n", key_value);
                goto cleanup;
            }
        }
        if (frame_source_release(mock, pixels) != 0) {
            fprintf(stderr, "Erro ao liberar frame %u do mock.\n", frame);
            goto cleanup;
        }
    }

    if (fclose(yuv) != 0) {
        yuv = NULL;
        fprintf(stderr, "Erro ao finalizar o arquivo YUV.\n");
        goto cleanup;
    }
    yuv = NULL;
    bmais_fechar(&tree);
    tree_open = 0;
    printf("Conjunto sintetico criado com sucesso.\n");
    printf("Resolucao: %ux%u | Frames: %u | Bytes/frame: %zu\n",
           SAMPLE_WIDTH, SAMPLE_HEIGHT, SAMPLE_FRAMES, frame_size);
    printf("Blocos/frame: %zu | Itens B+: %zu | Tamanho YUV: %zu bytes\n",
           blocks_per_frame, blocks_per_frame * SAMPLE_FRAMES,
           frame_size * SAMPLE_FRAMES);
    printf("YUV: %s\nArvore: %s\nRaiz: %s\n", yuv_path, data_path, root_path);
    result = EXIT_SUCCESS;

cleanup:
    if (yuv != NULL)
        fclose(yuv);
    if (tree_open)
        bmais_fechar(&tree);
    frame_source_destroy(mock);
    if (result != EXIT_SUCCESS) {
        remove(yuv_path);
        remove(data_path);
        remove(root_path);
    }
    return result;
}
