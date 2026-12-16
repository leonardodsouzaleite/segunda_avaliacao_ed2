#include "frame_source.h"
#include "playback.h"

#include <SDL2/SDL.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

int hud_draw(SDL_Renderer *renderer,
             const PlaybackController *playback,
             int window_width,
             int window_height);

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
    if (renderer == NULL)
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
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
                SDL_Keycode key = event.key.keysym.sym;

                switch (key) {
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
                case SDLK_r:
                    control_result = pb_set_reverse(playback, !playback->reverse);
                    break;
                case SDLK_PLUS:
                case SDLK_EQUALS:
                case SDLK_KP_PLUS:
                    switch (playback->fps) {
                    case 15U:
                        control_result = pb_set_fps(playback, 30U);
                        break;
                    case 30U:
                        control_result = pb_set_fps(playback, 60U);
                        break;
                    case 60U:
                        control_result = pb_set_fps(playback, 15U);
                        break;
                    default:
                        control_result = -1;
                        break;
                    }
                    break;
                case SDLK_MINUS:
                case SDLK_KP_MINUS:
                    switch (playback->fps) {
                    case 15U:
                        control_result = pb_set_fps(playback, 60U);
                        break;
                    case 30U:
                        control_result = pb_set_fps(playback, 15U);
                        break;
                    case 60U:
                        control_result = pb_set_fps(playback, 30U);
                        break;
                    default:
                        control_result = -1;
                        break;
                    }
                    break;
                default:
                    break;
                }

                if (control_result != 0) {
                    fprintf(stderr, "Falha ao processar controle do playback.\n");
                    goto cleanup;
                }

                /*
                 * Evita contar como tempo de reproducao o intervalo em que
                 * a aplicacao aguardou o comando do usuario.
                 */
                if (key == SDLK_SPACE || key == SDLK_LEFT || key == SDLK_RIGHT ||
                    key == SDLK_r || key == SDLK_PLUS || key == SDLK_EQUALS ||
                    key == SDLK_KP_PLUS || key == SDLK_MINUS ||
                    key == SDLK_KP_MINUS)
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
        {
            int window_width;
            int window_height;

            SDL_GetWindowSize(window, &window_width, &window_height);
            if (hud_draw(renderer, playback, window_width, window_height) != 0) {
                fprintf(stderr, "Falha ao desenhar o HUD: %s\n", SDL_GetError());
                goto cleanup;
            }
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
