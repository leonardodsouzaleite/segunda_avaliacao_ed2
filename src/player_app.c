#include "frame_source.h"
#include "filters.h"
#include "cache_source.h"
#include "playback.h"

#include <SDL2/SDL.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int hud_draw(SDL_Renderer *renderer,
             const PlaybackController *playback,
             int window_width,
             int window_height,
             int active_filter,
             const CacheSourceStats *cache_stats,
             int diagnostics_visible,
             int source_available,
             int source_is_yuv);
int hud_handle_mouse_click(int mouse_x, int mouse_y,
                           int window_width, int window_height,
                           PlaybackController *playback,
                           int *active_filter,
                           int *diagnostics_visible,
                           int source_available,
                           int *source_is_yuv);

int player_app_run(FrameSource *source, FrameSource *alternate_source,
                   PlaybackController *playback)
{
    enum {
        PLAYER_FILTER_NONE,
        PLAYER_FILTER_GRAYSCALE,
        PLAYER_FILTER_NEGATIVE,
        PLAYER_FILTER_CONTRAST
    };
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    const uint8_t *frame = NULL;
    FrameSource *active_source = source;
    uint8_t *filtered_frame = NULL;
    size_t current_frame = SIZE_MAX;
    size_t expected_size = 0;
    size_t y_size;
    uint32_t previous_ticks;
    int active_filter = PLAYER_FILTER_NONE;
    int filter_changed = 0;
    int diagnostics_visible = 0;
    int source_is_yuv = 0;
    int running = 1;
    int result = -1;

    if (source == NULL || playback == NULL || source->ops == NULL ||
        active_source->width == 0 || active_source->height == 0 ||
        source->width > INT_MAX || source->height > INT_MAX ||
        source->frame_count == 0 ||
        source->frame_count == FRAME_SOURCE_UNKNOWN_COUNT ||
        frame_source_yuv420p_size(source->width, source->height,
                                  &expected_size) != 0 ||
        active_source->frame_size != expected_size ||
        playback->frame_count != source->frame_count ||
        (alternate_source != NULL &&
         (alternate_source->ops == NULL || alternate_source->width != source->width ||
          alternate_source->height != source->height ||
          alternate_source->frame_count != source->frame_count ||
          alternate_source->frame_size != source->frame_size)))
        return -1;

    y_size = source->width * source->height;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return -1;
    }

    filtered_frame = (uint8_t *)malloc(source->frame_size);
    if (filtered_frame == NULL) {
        fprintf(stderr, "Nao foi possivel alocar o buffer para filtros.\n");
        goto cleanup;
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
                case SDLK_1:
                    active_filter = PLAYER_FILTER_GRAYSCALE;
                    filter_changed = 1;
                    break;
                case SDLK_2:
                    active_filter = PLAYER_FILTER_NEGATIVE;
                    filter_changed = 1;
                    break;
                case SDLK_3:
                    active_filter = PLAYER_FILTER_CONTRAST;
                    filter_changed = 1;
                    break;
                case SDLK_0:
                    active_filter = PLAYER_FILTER_NONE;
                    filter_changed = 1;
                    break;
                case SDLK_i:
                    diagnostics_visible = !diagnostics_visible;
                    break;
                case SDLK_TAB:
                    if (alternate_source != NULL) {
                        source_is_yuv = !source_is_yuv;
                        active_source = source_is_yuv ? alternate_source : source;
                        current_frame = SIZE_MAX;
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
                    key == SDLK_KP_MINUS || key == SDLK_1 || key == SDLK_2 ||
                    key == SDLK_3 || key == SDLK_0 || key == SDLK_i ||
                    (key == SDLK_TAB && alternate_source != NULL))
                    previous_ticks = SDL_GetTicks();
            } else if (event.type == SDL_MOUSEBUTTONDOWN &&
                       event.button.button == SDL_BUTTON_LEFT) {
                int window_width;
                int window_height;
                int click_result;
                int previous_filter = active_filter;
                int previous_source_is_yuv = source_is_yuv;
                SDL_GetWindowSize(window, &window_width, &window_height);
                click_result = hud_handle_mouse_click(
                    event.button.x, event.button.y, window_width, window_height,
                    playback, &active_filter, &diagnostics_visible,
                    alternate_source != NULL, &source_is_yuv);
                if (click_result < 0) {
                    fprintf(stderr, "Falha ao processar controle do mouse.\n");
                    goto cleanup;
                }
                if (click_result > 0) {
                    if (previous_filter != active_filter)
                        filter_changed = 1;
                    if (previous_source_is_yuv != source_is_yuv) {
                        active_source = source_is_yuv ? alternate_source : source;
                        current_frame = SIZE_MAX;
                    }
                    previous_ticks = SDL_GetTicks();
                }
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

        if (next_frame != current_frame || filter_changed) {
            const uint8_t *display_frame;
            const uint8_t *y_plane;
            const uint8_t *u_plane;
            const uint8_t *v_plane;

            if (frame_source_acquire(active_source, next_frame, &frame) != 0) {
                fprintf(stderr, "Falha ao adquirir o frame %zu.\n", next_frame);
                goto cleanup;
            }

            display_frame = frame;
            if (active_filter != PLAYER_FILTER_NONE) {
                int filter_result;

                switch (active_filter) {
                case PLAYER_FILTER_GRAYSCALE:
                    filter_result = filt_grayscale_yuv420p(
                        frame, filtered_frame, active_source->frame_size,
                        active_source->width, active_source->height);
                    break;
                case PLAYER_FILTER_NEGATIVE:
                    filter_result = filt_negative_yuv420p(
                        frame, filtered_frame, active_source->frame_size,
                        active_source->width, active_source->height);
                    break;
                case PLAYER_FILTER_CONTRAST:
                    filter_result = filt_contrast_yuv420p(
                        frame, filtered_frame, active_source->frame_size,
                        active_source->width, active_source->height, 1.5f);
                    break;
                default:
                    filter_result = -1;
                    break;
                }

                if (filter_result < 0) {
                    fprintf(stderr, "Falha ao aplicar o filtro selecionado.\n");
                    goto cleanup;
                }
                display_frame = filtered_frame;
            }

            y_plane = display_frame;
            u_plane = display_frame + y_size;
            v_plane = u_plane + y_size / 4U;

            if (SDL_UpdateYUVTexture(
                    texture, NULL,
                    y_plane, (int)active_source->width,
                    u_plane, (int)(active_source->width / 2U),
                    v_plane, (int)(active_source->width / 2U)) != 0) {
                int release_result;

                fprintf(stderr, "SDL_UpdateYUVTexture: %s\n", SDL_GetError());
                release_result = frame_source_release(active_source, frame);
                frame = NULL;
                if (release_result != 0)
                    fprintf(stderr, "Falha ao liberar o frame adquirido.\n");
                goto cleanup;
            }

            if (frame_source_release(active_source, frame) != 0) {
                frame = NULL;
                fprintf(stderr, "Falha ao liberar o frame adquirido.\n");
                goto cleanup;
            }
            frame = NULL;
            current_frame = next_frame;
            filter_changed = 0;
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
            CacheSourceStats cache_stats;
            const CacheSourceStats *stats_pointer = NULL;

            if (cache_source_get_stats(active_source, &cache_stats) == 0)
                stats_pointer = &cache_stats;
            if (hud_draw(renderer, playback, window_width, window_height,
                         active_filter, stats_pointer, diagnostics_visible,
                         alternate_source != NULL, source_is_yuv) != 0) {
                fprintf(stderr, "Falha ao desenhar o HUD: %s\n", SDL_GetError());
                goto cleanup;
            }
        }
        SDL_RenderPresent(renderer);
        SDL_Delay(1);
    }

    result = 0;

cleanup:
    if (frame != NULL && frame_source_release(active_source, frame) != 0) {
        fprintf(stderr, "Falha ao liberar o frame adquirido no cleanup.\n");
        result = -1;
    }
    free(filtered_frame);
    if (texture != NULL)
        SDL_DestroyTexture(texture);
    if (renderer != NULL)
        SDL_DestroyRenderer(renderer);
    if (window != NULL)
        SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
