#include "bplus_source.h"
#include "cache_source.h"
#include "playback.h"
#include "yuv_source.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define PLAYER_CACHE_CAPACITY 12U

int player_app_run(FrameSource *source, FrameSource *alternate_source,
                   PlaybackController *playback);

static void print_usage(const char *program_name)
{
    fprintf(stderr,
            "Uso: %s <dados.dat> <raiz.dat> <largura> <altura> <frames> [video.yuv]\n",
            program_name);
}

static int parse_positive_size(const char *text, size_t *out_value)
{
    const unsigned char *cursor;
    char *end;
    uintmax_t value;

    if (text == NULL || text[0] == '\0' || out_value == NULL)
        return -1;

    for (cursor = (const unsigned char *)text; *cursor != '\0'; ++cursor) {
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9')
            return -1;
    }

    errno = 0;
    value = strtoumax(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || value == 0 ||
        value > (uintmax_t)SIZE_MAX)
        return -1;

    *out_value = (size_t)value;
    return 0;
}

int main(int argc, char **argv)
{
    size_t width;
    size_t height;
    size_t frame_count;
    size_t frame_size;
    FrameSource *bplus_raw = NULL;
    FrameSource *bplus_cached = NULL;
    FrameSource *yuv_raw = NULL;
    FrameSource *yuv_cached = NULL;
    PlaybackController playback;
    int result = EXIT_FAILURE;

    if (argc != 6 && argc != 7) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (parse_positive_size(argv[3], &width) != 0) {
        fprintf(stderr, "Erro: largura deve ser um inteiro positivo sem overflow.\n");
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (parse_positive_size(argv[4], &height) != 0) {
        fprintf(stderr, "Erro: altura deve ser um inteiro positivo sem overflow.\n");
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (parse_positive_size(argv[5], &frame_count) != 0) {
        fprintf(stderr, "Erro: frames deve ser um inteiro positivo sem overflow.\n");
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (width > (size_t)INT_MAX || height > (size_t)INT_MAX) {
        fprintf(stderr, "Erro: largura e altura devem caber no limite do SDL2.\n");
        return EXIT_FAILURE;
    }
    if (frame_source_yuv420p_size(width, height, &frame_size) != 0) {
        fprintf(stderr,
                "Erro: dimensoes YUV420p invalidas (devem ser positivas, pares "
                "e sem overflow).\n");
        return EXIT_FAILURE;
    }

    bplus_raw = bplus_source_create(argv[1], argv[2], width, height, frame_count);
    if (bplus_raw == NULL) {
        fprintf(stderr,
                "Erro: nao foi possivel criar a fonte B+; verifique os arquivos "
                "e a quantidade de frames.\n");
        goto cleanup;
    }

    bplus_cached = cache_source_create(bplus_raw, PLAYER_CACHE_CAPACITY);
    if (bplus_cached == NULL) {
        fprintf(stderr, "Erro: nao foi possivel inicializar o cache da arvore B+.\n");
        goto cleanup;
    }
    bplus_raw = NULL; /* O cache assumiu a propriedade da fonte B+. */

    if (argc == 7) {
        yuv_raw = yuv_source_create(argv[6], width, height, frame_count);
        if (yuv_raw == NULL) {
            fprintf(stderr,
                    "Erro: nao foi possivel abrir o YUV. Confira se o arquivo "
                    "tem exatamente %zu bytes e corresponde a %zu frames.\n",
                    frame_size * frame_count, frame_count);
            goto cleanup;
        }

        yuv_cached = cache_source_create(yuv_raw, PLAYER_CACHE_CAPACITY);
        if (yuv_cached == NULL) {
            fprintf(stderr, "Erro: nao foi possivel inicializar o cache do YUV.\n");
            goto cleanup;
        }
        yuv_raw = NULL; /* O cache assumiu a propriedade da fonte YUV. */
    }

    if (pb_init(&playback, frame_count, PB_DEFAULT_FPS) != 0) {
        fprintf(stderr, "Erro: nao foi possivel inicializar o playback.\n");
        goto cleanup;
    }

    if (yuv_cached != NULL) {
        puts("Controles: ESPACO = play/pause | SETAS = navegar | R = reverso | "
             "+/- = FPS | TAB ou botao SRC = alternar B+/YUV | "
             "1/2/3 = filtros | 0 = original | I = diagnostico");
    } else {
        puts("Controles: ESPACO = play/pause | SETAS = navegar | R = reverso | "
             "+/- = FPS | 1/2/3 = filtros | 0 = original | I = diagnostico");
        puts("Dica: informe um arquivo YUV ao iniciar para habilitar o seletor SRC no HUD.");
    }

    result = player_app_run(bplus_cached, yuv_cached, &playback) == 0
                 ? EXIT_SUCCESS : EXIT_FAILURE;

cleanup:
    frame_source_destroy(yuv_cached);
    frame_source_destroy(yuv_raw);
    frame_source_destroy(bplus_cached);
    frame_source_destroy(bplus_raw);
    return result;
}
