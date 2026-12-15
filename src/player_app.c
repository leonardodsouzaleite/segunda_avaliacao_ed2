#include "frame_source.h"
#include "playback.h"

#include <SDL2/SDL.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

/*
 * Executa a janela do player usando uma fonte de frames e um controlador
 * preparados pela camada de composicao. O frame emprestado e liberado assim
 * que seus planos sao copiados para a textura SDL.
 */
int player_app_run(FrameSource *source, PlaybackController *playback)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    const uint8_t *frame = NULL;
    size_t current_frame = SIZE_MAX;
    size_t expected_size = 0;
    size_t y_size;
    uint32_t previous_ticks;
    int running = 1;
    int result = -1;

    if (source == NULL || playback == NULL || source->ops == NULL ||
        source->width == 0 || source->height == 0 ||
        source->width > INT_MAX || source->height > INT_MAX ||
        source->frame_count == 0 ||
        source->frame_count == FRAME_SOURCE_UNKNOWN_COUNT ||
        frame_source_yuv420p_size(source->width, source->height,
                                  &expected_size) != 0 ||
        source->frame_size != expected_size ||
        playback->frame_count != source->frame_count)
        return -1;

    y_size = source->width * source->height;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return -1;
    }

    window = SDL_CreateWindow(
        "ED2 - Player YUV420p",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN);
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        goto cleanup;
    }

    renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (renderer == NULL) {
        /* O renderer por software permite executar sem aceleracao de hardware. */
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        goto cleanup;
    }

    texture = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_IYUV, SDL_TEXTUREACCESS_STREAMING,
        (int)source->width, (int)source->height);
    if (texture == NULL) {
        fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError());
        goto cleanup;
    }

    previous_ticks = SDL_GetTicks();
    while (running) {
        SDL_Event event;
        uint32_t now;
        uint32_t elapsed;
        size_t next_frame;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            } else if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
                int control_result = 0;

                switch (event.key.keysym.sym) {
                case SDLK_ESCAPE:
                    running = 0;
                    break;
                case SDLK_SPACE:
                    control_result = pb_toggle(playback);
                    break;
                case SDLK_LEFT:
                    control_result = pb_step(playback, -1);
                    break;
                case SDLK_RIGHT:
                    control_result = pb_step(playback, 1);
                    break;
                default:
                    break;
                }

                if (control_result != 0) {
                    fprintf(stderr, "Falha ao processar controle do playback.\n");
                    goto cleanup;
                }

                /*
                 * Nao contabiliza como tempo de reproducao o intervalo em
                 * que a aplicacao aguardou o evento de teclado.
                 */
                if (event.key.keysym.sym == SDLK_SPACE ||
                    event.key.keysym.sym == SDLK_LEFT ||
                    event.key.keysym.sym == SDLK_RIGHT)
                    previous_ticks = SDL_GetTicks();
            }
        }
        if (!running)
            break;

        now = SDL_GetTicks();
        elapsed = now - previous_ticks;
        previous_ticks = now;

        if (pb_update(playback, elapsed) != 0 ||
            pb_get_frame_index(playback, &next_frame) != 0) {
            fprintf(stderr, "Falha ao atualizar o playback.\n");
            goto cleanup;
        }

        if (next_frame != current_frame) {
            const uint8_t *y_plane;
            const uint8_t *u_plane;
            const uint8_t *v_plane;

            if (frame_source_acquire(source, next_frame, &frame) != 0) {
                fprintf(stderr, "Falha ao adquirir o frame %zu.\n", next_frame);
                goto cleanup;
            }

            y_plane = frame;
            u_plane = frame + y_size;
            v_plane = u_plane + y_size / 4U;

            if (SDL_UpdateYUVTexture(
                    texture, NULL,
                    y_plane, (int)source->width,
                    u_plane, (int)(source->width / 2U),
                    v_plane, (int)(source->width / 2U)) != 0) {
                fprintf(stderr, "SDL_UpdateYUVTexture: %s\n", SDL_GetError());
                frame_source_release(source, frame);
                frame = NULL;
                goto cleanup;
            }

            if (frame_source_release(source, frame) != 0) {
                frame = NULL;
                fprintf(stderr, "Falha ao liberar o frame adquirido.\n");
                goto cleanup;
            }
            frame = NULL;
            current_frame = next_frame;
        }

        if (SDL_RenderClear(renderer) != 0 ||
            SDL_RenderCopy(renderer, texture, NULL, NULL) != 0) {
            fprintf(stderr, "Falha ao renderizar: %s\n", SDL_GetError());
            goto cleanup;
        }
        SDL_RenderPresent(renderer);
        SDL_Delay(1);
    }

    result = 0;

cleanup:
    if (frame != NULL)
        frame_source_release(source, frame);
    if (texture != NULL)
        SDL_DestroyTexture(texture);
    if (renderer != NULL)
        SDL_DestroyRenderer(renderer);
    if (window != NULL)
        SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
