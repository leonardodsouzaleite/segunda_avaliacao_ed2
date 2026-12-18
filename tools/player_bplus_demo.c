#include "bplus_source.h"
#include "cache_source.h"
#include "playback.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define PLAYER_CACHE_CAPACITY 12U

int player_app_run(FrameSource *source, PlaybackController *playback);

static void print_usage(const char *program_name)
{
    fprintf(stderr,
            "Uso: %s <dados.dat> <raiz.dat> <largura> <altura> <frames>\n",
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
    FrameSource *source = NULL;
    PlaybackController playback;
    int result = EXIT_FAILURE;

    if (argc != 6) {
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

    source = bplus_source_create(argv[1], argv[2], width, height, frame_count);
    if (source == NULL) {
        fprintf(stderr,
                "Erro: nao foi possivel criar a fonte B+; verifique os arquivos "
                "e a quantidade de frames.\n");
        goto cleanup;
    }

    {
        FrameSource *cached_source = cache_source_create(
            source, PLAYER_CACHE_CAPACITY);
        if (cached_source == NULL) {
            fprintf(stderr, "Erro: nao foi possivel inicializar o cache.\\n");
            goto cleanup;
        }
        source = cached_source;
    }

    if (pb_init(&playback, frame_count, PB_DEFAULT_FPS) != 0) {
        fprintf(stderr, "Erro: nao foi possivel inicializar o playback.\n");
        goto cleanup;
    }

    puts("Controles: ESPACO = play/pause | SETAS = navegar | R = reverso | "
         "+/- = FPS | 1/2/3 = filtros | 0 = original | I = diagnostico | "
         "clique nos icones para controlar");
    result = player_app_run(source, &playback) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;

cleanup:
    frame_source_destroy(source);
    return result;
}
