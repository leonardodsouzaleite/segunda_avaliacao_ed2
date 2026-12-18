#include "bmais.h"
#include "mock_source.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_WIDTH 64U
#define DEFAULT_HEIGHT 48U
#define DEFAULT_FRAMES 3U
#define BLOCK_BYTES 1024U

static int path_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return 0;
    fclose(file);
    return 1;
}

static int parse_positive_size(const char *text, size_t *out_value)
{
    const unsigned char *cursor;
    char *end = NULL;
    uintmax_t value;

    if (text == NULL || text[0] == '\0' || out_value == NULL)
        return 0;

    for (cursor = (const unsigned char *)text; *cursor != '\0'; ++cursor) {
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9')
            return 0;
    }

    errno = 0;
    value = strtoumax(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || value == 0 ||
        value > (uintmax_t)SIZE_MAX)
        return 0;

    *out_value = (size_t)value;
    return 1;
}

static void print_usage(const char *program_name)
{
    fprintf(stderr,
            "Uso: %s [largura altura frames [saida.yuv arvore.dat raiz.dat]]\n"
            "     %s [saida.yuv arvore.dat raiz.dat]  (compatibilidade)\n",
            program_name, program_name);
}

int main(int argc, char **argv)
{
    size_t width = DEFAULT_WIDTH;
    size_t height = DEFAULT_HEIGHT;
    size_t frame_count = DEFAULT_FRAMES;
    size_t frame_size = 0;
    size_t blocks_per_frame;
    const char *yuv_path;
    const char *data_path;
    const char *root_path;
    char default_yuv[160];
    char default_data[160];
    char default_root[160];
    FILE *yuv = NULL;
    BMais tree = {0};
    FrameSource *mock = NULL;
    size_t frame;
    int tree_open = 0;
    int result = EXIT_FAILURE;
    int legacy_paths = 0;

    if (argc == 4) {
        size_t parsed_width;
        size_t parsed_height;
        size_t parsed_frames;

        if (parse_positive_size(argv[1], &parsed_width) &&
            parse_positive_size(argv[2], &parsed_height) &&
            parse_positive_size(argv[3], &parsed_frames)) {
            width = parsed_width;
            height = parsed_height;
            frame_count = parsed_frames;
        } else {
            /* Mantem a chamada antiga que aceitava somente os tres caminhos. */
            legacy_paths = 1;
        }
    } else if (argc == 7) {
        if (!parse_positive_size(argv[1], &width) ||
            !parse_positive_size(argv[2], &height) ||
            !parse_positive_size(argv[3], &frame_count)) {
            fprintf(stderr, "Erro: largura, altura e frames devem ser inteiros positivos.\n");
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    } else if (argc != 1) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (frame_source_yuv420p_size(width, height, &frame_size) != 0) {
        fprintf(stderr,
                "Erro: dimensoes YUV420p invalidas (devem ser positivas, pares "
                "e sem overflow).\n");
        return EXIT_FAILURE;
    }

    blocks_per_frame = frame_size / BLOCK_BYTES +
                       (frame_size % BLOCK_BYTES != 0U);
    if (blocks_per_frame == 0 ||
        frame_count > ((size_t)INT_MAX + 1U) / blocks_per_frame ||
        frame_count > SIZE_MAX / frame_size) {
        fprintf(stderr,
                "Erro: conjunto excede os limites de tamanho ou de chaves da B+.\n");
        return EXIT_FAILURE;
    }

    if (legacy_paths) {
        yuv_path = argv[1];
        data_path = argv[2];
        root_path = argv[3];
    } else if (argc == 7) {
        yuv_path = argv[4];
        data_path = argv[5];
        root_path = argv[6];
    } else if (width == DEFAULT_WIDTH && height == DEFAULT_HEIGHT &&
               frame_count == DEFAULT_FRAMES) {
        yuv_path = "build/sample_64x48_3frames.yuv";
        data_path = "build/sample_tree.dat";
        root_path = "build/sample_root.dat";
    } else {
        (void)snprintf(default_yuv, sizeof(default_yuv),
                       "build/sample_%zux%zu_%zuframes.yuv",
                       width, height, frame_count);
        (void)snprintf(default_data, sizeof(default_data),
                       "build/sample_%zux%zu_%zuframes_tree.dat",
                       width, height, frame_count);
        (void)snprintf(default_root, sizeof(default_root),
                       "build/sample_%zux%zu_%zuframes_root.dat",
                       width, height, frame_count);
        yuv_path = default_yuv;
        data_path = default_data;
        root_path = default_root;
    }

    if (strcmp(yuv_path, data_path) == 0 ||
        strcmp(yuv_path, root_path) == 0 ||
        strcmp(data_path, root_path) == 0) {
        fprintf(stderr, "Erro: os tres caminhos de saida devem ser diferentes.\n");
        return EXIT_FAILURE;
    }
    if (path_exists(yuv_path) || path_exists(data_path) ||
        path_exists(root_path)) {
        fprintf(stderr,
                "Erro: um arquivo de saida ja existe. Remova-o ou escolha outros caminhos.\n");
        return EXIT_FAILURE;
    }

    mock = mock_source_create(width, height, frame_count);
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

    for (frame = 0; frame < frame_count; ++frame) {
        const uint8_t *pixels = NULL;
        size_t block;

        if (frame_source_acquire(mock, frame, &pixels) != 0) {
            fprintf(stderr, "Erro ao gerar frame %zu.\n", frame);
            goto cleanup;
        }
        if (fwrite(pixels, 1U, frame_size, yuv) != frame_size) {
            (void)frame_source_release(mock, pixels);
            fprintf(stderr, "Erro ao escrever o YUV.\n");
            goto cleanup;
        }

        for (block = 0; block < blocks_per_frame; ++block) {
            const size_t offset = block * BLOCK_BYTES;
            const size_t remaining = frame_size - offset;
            const size_t chunk_size =
                remaining < BLOCK_BYTES ? remaining : BLOCK_BYTES;
            const size_t key_value = frame * blocks_per_frame + block;
            tItem item;

            memset(&item, 0, sizeof(item));
            item.chave = (int)key_value;
            item.tamanhoDados = (int)chunk_size;
            memcpy(item.dados, pixels + offset, chunk_size);
            if (!bmais_inserir(&tree, item)) {
                (void)frame_source_release(mock, pixels);
                fprintf(stderr, "Erro ao inserir bloco %zu na B+.\n", key_value);
                goto cleanup;
            }
        }
        if (frame_source_release(mock, pixels) != 0) {
            fprintf(stderr, "Erro ao liberar frame %zu do mock.\n", frame);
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
    printf("Resolucao: %zux%zu | Frames: %zu | Bytes/frame: %zu\n",
           width, height, frame_count, frame_size);
    printf("Blocos/frame: %zu | Itens B+: %zu | Tamanho YUV: %zu bytes\n",
           blocks_per_frame, blocks_per_frame * frame_count,
           frame_size * frame_count);
    printf("YUV: %s\nArvore: %s\nRaiz: %s\n",
           yuv_path, data_path, root_path);
    result = EXIT_SUCCESS;

cleanup:
    if (yuv != NULL)
        (void)fclose(yuv);
    if (tree_open)
        bmais_fechar(&tree);
    frame_source_destroy(mock);
    if (result != EXIT_SUCCESS) {
        (void)remove(yuv_path);
        (void)remove(data_path);
        (void)remove(root_path);
    }
    return result;
}
