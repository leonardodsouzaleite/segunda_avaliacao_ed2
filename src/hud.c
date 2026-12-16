#include "playback.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

static const uint8_t HUD_FONT[36][5] = {
    {7U, 5U, 5U, 5U, 7U}, /* 0 */
    {2U, 6U, 2U, 2U, 7U}, /* 1 */
    {7U, 1U, 7U, 4U, 7U}, /* 2 */
    {7U, 1U, 7U, 1U, 7U}, /* 3 */
    {5U, 5U, 7U, 1U, 1U}, /* 4 */
    {7U, 4U, 7U, 1U, 7U}, /* 5 */
    {3U, 4U, 7U, 5U, 7U}, /* 6 */
    {7U, 1U, 2U, 2U, 2U}, /* 7 */
    {7U, 5U, 7U, 5U, 7U}, /* 8 */
    {7U, 5U, 7U, 1U, 6U}, /* 9 */
    {2U, 5U, 7U, 5U, 5U}, /* A */
    {6U, 5U, 6U, 5U, 6U}, /* B */
    {3U, 4U, 4U, 4U, 3U}, /* C */
    {6U, 5U, 5U, 5U, 6U}, /* D */
    {7U, 4U, 6U, 4U, 7U}, /* E */
    {7U, 4U, 6U, 4U, 4U}, /* F */
    {3U, 4U, 5U, 5U, 3U}, /* G */
    {5U, 5U, 7U, 5U, 5U}, /* H */
    {7U, 2U, 2U, 2U, 7U}, /* I */
    {1U, 1U, 1U, 5U, 2U}, /* J */
    {5U, 5U, 6U, 5U, 5U}, /* K */
    {4U, 4U, 4U, 4U, 7U}, /* L */
    {5U, 7U, 7U, 5U, 5U}, /* M */
    {5U, 7U, 7U, 7U, 5U}, /* N */
    {2U, 5U, 5U, 5U, 2U}, /* O */
    {6U, 5U, 6U, 4U, 4U}, /* P */
    {2U, 5U, 5U, 7U, 3U}, /* Q */
    {6U, 5U, 6U, 5U, 5U}, /* R */
    {3U, 4U, 2U, 1U, 6U}, /* S */
    {7U, 2U, 2U, 2U, 2U}, /* T */
    {5U, 5U, 5U, 5U, 7U}, /* U */
    {5U, 5U, 5U, 5U, 2U}, /* V */
    {5U, 5U, 7U, 7U, 5U}, /* W */
    {5U, 5U, 2U, 5U, 5U}, /* X */
    {5U, 5U, 2U, 2U, 2U}, /* Y */
    {7U, 1U, 2U, 4U, 7U}  /* Z */
};

static const uint8_t HUD_COLON[5] = {0U, 2U, 0U, 2U, 0U};
static const uint8_t HUD_SPACE[5] = {0U, 0U, 0U, 0U, 0U};

static const uint8_t *hud_glyph(char character)
{
    if (character >= '0' && character <= '9')
        return HUD_FONT[(size_t)(character - '0')];
    if (character >= 'A' && character <= 'Z')
        return HUD_FONT[10U + (size_t)(character - 'A')];
    if (character == ':')
        return HUD_COLON;
    return HUD_SPACE;
}

static int hud_set_color(SDL_Renderer *renderer,
                         uint8_t red,
                         uint8_t green,
                         uint8_t blue)
{
    return SDL_SetRenderDrawColor(renderer, red, green, blue, 255U) == 0
               ? 0
               : -1;
}

static int hud_fill(SDL_Renderer *renderer,
                    const SDL_Rect *rect,
                    uint8_t red,
                    uint8_t green,
                    uint8_t blue)
{
    if (hud_set_color(renderer, red, green, blue) != 0 ||
        SDL_RenderFillRect(renderer, rect) != 0)
        return -1;
    return 0;
}

static int hud_draw_text(SDL_Renderer *renderer,
                         const char *text,
                         int x,
                         int y,
                         int scale,
                         int right_edge,
                         uint8_t red,
                         uint8_t green,
                         uint8_t blue)
{
    size_t character_index;

    if (hud_set_color(renderer, red, green, blue) != 0)
        return -1;

    for (character_index = 0; text[character_index] != '\0';
         ++character_index) {
        const uint8_t *glyph = hud_glyph(text[character_index]);
        int character_x = x + (int)character_index * 4 * scale;
        size_t row;

        if (character_x > right_edge - 3 * scale)
            break;

        for (row = 0; row < 5U; ++row) {
            int column = 0;

            while (column < 3) {
                int start;
                SDL_Rect pixel;

                if ((glyph[row] & (uint8_t)(1U << (2 - column))) == 0U) {
                    ++column;
                    continue;
                }

                start = column;
                do {
                    ++column;
                } while (column < 3 &&
                         (glyph[row] &
                          (uint8_t)(1U << (2 - column))) != 0U);

                pixel.x = character_x + start * scale;
                pixel.y = y + (int)row * scale;
                pixel.w = (column - start) * scale;
                pixel.h = scale;
                if (SDL_RenderFillRect(renderer, &pixel) != 0)
                    return -1;
            }
        }
    }

    return 0;
}

int hud_draw(SDL_Renderer *renderer,
             const PlaybackController *playback,
             int window_width,
             int window_height)
{
    char frame_text[64];
    char fps_text[32];
    const char *status_text;
    const char *direction_text;
    size_t longest_line;
    int panel_height;
    int panel_top;
    int horizontal_margin;
    int vertical_margin;
    int scale;
    int minimum_dimension;
    int text_x;
    int text_y;
    int text_bottom;
    int progress_height;
    int progress_y;
    int track_width;
    int progress_width;
    double progress;
    SDL_Rect panel;
    SDL_Rect progress_track;
    SDL_Rect progress_fill;

    if (renderer == NULL || playback == NULL || window_width <= 0 ||
        window_height <= 0 || playback->frame_count == 0 ||
        playback->current_frame >= playback->frame_count || playback->fps == 0)
        return -1;

    if (snprintf(frame_text, sizeof(frame_text), "FRAME: %zu",
                 playback->current_frame) < 0 ||
        snprintf(fps_text, sizeof(fps_text), "FPS: %u",
                 playback->fps) < 0)
        return -1;

    status_text = playback->playing ? "PLAY" : "PAUSE";
    direction_text = playback->reverse ? "REVERSE" : "NORMAL";
    longest_line = strlen(status_text) + 2U + strlen(direction_text);
    if (strlen(frame_text) > longest_line)
        longest_line = strlen(frame_text);
    if (strlen(fps_text) > longest_line)
        longest_line = strlen(fps_text);

    panel_height = window_height / 6;
    if (panel_height < 32)
        panel_height = window_height < 32 ? window_height : 32;
    if (panel_height > 144)
        panel_height = 144;
    panel_top = window_height - panel_height;

    horizontal_margin = window_width / 60;
    if (horizontal_margin < 2)
        horizontal_margin = 2;
    if (horizontal_margin * 2 >= window_width)
        horizontal_margin = (window_width - 1) / 2;

    vertical_margin = window_height / 80;
    if (vertical_margin < 1)
        vertical_margin = 1;
    if (vertical_margin * 8 > panel_height)
        vertical_margin = panel_height / 8;

    minimum_dimension = window_width < window_height
                            ? window_width
                            : window_height;
    scale = minimum_dimension / 240;
    if (scale < 1)
        scale = 1;
    if (scale > 8)
        scale = 8;
    if (longest_line > 0U) {
        int available_width = window_width - 2 * horizontal_margin;
        int width_scale = available_width / (4 * (int)longest_line);
        if (width_scale > 0 && scale > width_scale)
            scale = width_scale;
    }

    progress_height = 2 * scale;
    if (progress_height < 2)
        progress_height = 2;
    if (progress_height > panel_height)
        progress_height = panel_height;
    if (progress_height > window_height)
        progress_height = window_height;
    if (vertical_margin * 2 > panel_height - progress_height)
        vertical_margin = (panel_height - progress_height) / 2;
    progress_y = window_height - vertical_margin - progress_height;
    text_x = horizontal_margin;
    text_y = panel_top + vertical_margin;
    text_bottom = progress_y - vertical_margin;

    panel.x = 0;
    panel.y = panel_top;
    panel.w = window_width;
    panel.h = panel_height;
    if (hud_fill(renderer, &panel, 18U, 24U, 36U) != 0)
        return -1;

    if (text_bottom - text_y >= 17 * scale) {
        int direction_x =
            text_x + ((int)strlen(status_text) + 2) * 4 * scale;

        if (hud_draw_text(renderer, status_text, text_x, text_y, scale,
                          window_width - horizontal_margin,
                          playback->playing ? 90U : 255U,
                          playback->playing ? 220U : 190U,
                          playback->playing ? 130U : 90U) != 0 ||
            hud_draw_text(renderer, direction_text, direction_x, text_y,
                          scale, window_width - horizontal_margin,
                          110U, 190U, 255U) != 0 ||
            hud_draw_text(renderer, frame_text, text_x, text_y + 6 * scale,
                          scale, window_width - horizontal_margin,
                          245U, 245U, 245U) != 0 ||
            hud_draw_text(renderer, fps_text, text_x, text_y + 12 * scale,
                          scale, window_width - horizontal_margin,
                          245U, 245U, 245U) != 0)
            return -1;
    }

    horizontal_margin = horizontal_margin < window_width / 2
                            ? horizontal_margin
                            : 0;
    track_width = window_width - 2 * horizontal_margin;
    if (track_width <= 0)
        return 0;

    if (playback->frame_count == 1U)
        progress = 1.0;
    else
        progress = (double)playback->current_frame /
                   (double)(playback->frame_count - 1U);
    if (progress < 0.0 || progress > 1.0)
        return -1;
    progress_width = (int)(progress * (double)track_width);

    progress_track.x = horizontal_margin;
    progress_track.y = progress_y;
    progress_track.w = track_width;
    progress_track.h = progress_height;
    if (hud_fill(renderer, &progress_track, 67U, 78U, 96U) != 0)
        return -1;

    if (progress_width > 0) {
        progress_fill = progress_track;
        progress_fill.w = progress_width;
        if (hud_fill(renderer, &progress_fill, 75U, 170U, 250U) != 0)
            return -1;
    }

    return 0;
}
