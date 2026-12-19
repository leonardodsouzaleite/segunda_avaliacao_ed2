#include "cache_source.h"
#include "playback.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

enum {
    HUD_FILTER_NONE = 0,
    HUD_FILTER_GRAYSCALE,
    HUD_FILTER_NEGATIVE,
    HUD_FILTER_CONTRAST
};

enum {
    HUD_BUTTON_PREVIOUS = 0, HUD_BUTTON_PLAY, HUD_BUTTON_NEXT,
    HUD_BUTTON_REVERSE, HUD_BUTTON_FPS_DOWN, HUD_BUTTON_FPS_UP,
    HUD_BUTTON_ORIGINAL, HUD_BUTTON_GRAYSCALE, HUD_BUTTON_NEGATIVE,
    HUD_BUTTON_CONTRAST, HUD_BUTTON_STATS, HUD_BUTTON_SOURCE,
    HUD_BUTTON_COUNT
};

typedef struct {
    SDL_Rect panel;
    SDL_Rect buttons[HUD_BUTTON_COUNT];
    SDL_Rect progress;
    SDL_Rect progress_hit_area;
    int button_count;
} HudLayout;

static const uint8_t HUD_FONT[36][5] = {
    {7U,5U,5U,5U,7U},{2U,6U,2U,2U,7U},{7U,1U,7U,4U,7U},
    {7U,1U,7U,1U,7U},{5U,5U,7U,1U,1U},{7U,4U,7U,1U,7U},
    {3U,4U,7U,5U,7U},{7U,1U,2U,2U,2U},{7U,5U,7U,5U,7U},
    {7U,5U,7U,1U,6U},{2U,5U,7U,5U,5U},{6U,5U,6U,5U,6U},
    {3U,4U,4U,4U,3U},{6U,5U,5U,5U,6U},{7U,4U,6U,4U,7U},
    {7U,4U,6U,4U,4U},{3U,4U,5U,5U,3U},{5U,5U,7U,5U,5U},
    {7U,2U,2U,2U,7U},{1U,1U,1U,5U,2U},{5U,5U,6U,5U,5U},
    {4U,4U,4U,4U,7U},{5U,7U,7U,5U,5U},{5U,7U,7U,7U,5U},
    {2U,5U,5U,5U,2U},{6U,5U,6U,4U,4U},{2U,5U,5U,7U,3U},
    {6U,5U,6U,5U,5U},{3U,4U,2U,1U,6U},{7U,2U,2U,2U,2U},
    {5U,5U,5U,5U,7U},{5U,5U,5U,5U,2U},{5U,5U,7U,7U,5U},
    {5U,5U,2U,5U,5U},{5U,5U,2U,2U,2U},{7U,1U,2U,4U,7U}
};
static const uint8_t HUD_COLON[5] = {0U,2U,0U,2U,0U};
static const uint8_t HUD_MINUS[5] = {0U,0U,7U,0U,0U};
static const uint8_t HUD_PLUS[5] = {0U,2U,7U,2U,0U};
static const uint8_t HUD_SPACE[5] = {0U,0U,0U,0U,0U};
static const char *HUD_BUTTON_HINTS[HUD_BUTTON_COUNT] = {
    "LEFT", "SPACE", "RGHT", "R", "-", "+", "0", "1", "2", "3", "I", "TAB"
};

static const uint8_t *hud_glyph(char character)
{
    if (character >= '0' && character <= '9')
        return HUD_FONT[(size_t)(character - '0')];
    if (character >= 'A' && character <= 'Z')
        return HUD_FONT[10U + (size_t)(character - 'A')];
    if (character == ':')
        return HUD_COLON;
    if (character == '-')
        return HUD_MINUS;
    if (character == '+')
        return HUD_PLUS;
    return HUD_SPACE;
}

static int hud_set_color(SDL_Renderer *renderer,
                         uint8_t red, uint8_t green, uint8_t blue)
{
    return SDL_SetRenderDrawColor(renderer, red, green, blue, 255U) == 0
               ? 0 : -1;
}

static int hud_fill(SDL_Renderer *renderer, const SDL_Rect *rect,
                    uint8_t red, uint8_t green, uint8_t blue)
{
    if (hud_set_color(renderer, red, green, blue) != 0 ||
        SDL_RenderFillRect(renderer, rect) != 0)
        return -1;
    return 0;
}

static int hud_draw_text(SDL_Renderer *renderer, const char *text,
                         int x, int y, int scale, int right_edge,
                         uint8_t red, uint8_t green, uint8_t blue)
{
    size_t character_index;
    if (hud_set_color(renderer, red, green, blue) != 0)
        return -1;

    for (character_index = 0; text[character_index] != '\0'; ++character_index) {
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
                         (glyph[row] & (uint8_t)(1U << (2 - column))) != 0U);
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

static void hud_build_layout(int width, int height, int source_available,
                             HudLayout *layout)
{
    int button_size;
    int gap = 5;
    int total_width;
    int first_x;
    int button_y;
    int index;

    layout->panel.x = 0;
    layout->panel.w = width;
    layout->panel.h = height / 5;
    if (layout->panel.h < 76) layout->panel.h = 76;
    if (layout->panel.h > 150) layout->panel.h = 150;
    if (layout->panel.h > height) layout->panel.h = height;
    layout->panel.y = height - layout->panel.h;
    layout->button_count = source_available ? HUD_BUTTON_COUNT : HUD_BUTTON_COUNT - 1;

    button_size = width / 24;
    if (button_size > 38) button_size = 38;
    if (button_size < 20) button_size = 20;
    while (button_size > 18 &&
           layout->button_count * button_size +
               (layout->button_count - 1) * gap > width - 16)
        --button_size;

    total_width = layout->button_count * button_size +
                  (layout->button_count - 1) * gap;
    first_x = (width - total_width) / 2;
    if (first_x < 4) first_x = 4;
    button_y = layout->panel.y + 25 +
               (layout->panel.h - 42 - button_size) / 2;

    for (index = 0; index < layout->button_count; ++index) {
        layout->buttons[index].x = first_x + index * (button_size + gap);
        layout->buttons[index].y = button_y;
        layout->buttons[index].w = button_size;
        layout->buttons[index].h = button_size;
    }

    layout->progress.x = width > 24 ? 12 : 0;
    layout->progress.y = height - 9;
    layout->progress.w = width - 2 * layout->progress.x;
    if (layout->progress.w < 1) layout->progress.w = width;
    layout->progress.h = 3;
    layout->progress_hit_area.x = layout->progress.x;
    layout->progress_hit_area.y = layout->progress.y - 7;
    layout->progress_hit_area.w = layout->progress.w;
    layout->progress_hit_area.h = 17;
}

static int hud_point_in_rect(int x, int y, const SDL_Rect *rect)
{
    return x >= rect->x && y >= rect->y &&
           x < rect->x + rect->w && y < rect->y + rect->h;
}

static int hud_line(SDL_Renderer *renderer, int x1, int y1, int x2, int y2)
{
    return SDL_RenderDrawLine(renderer, x1, y1, x2, y2) == 0 ? 0 : -1;
}

static int hud_draw_icon(SDL_Renderer *renderer, int button,
                         const SDL_Rect *rect, int active)
{
    int cx = rect->x + rect->w / 2;
    int cy = rect->y + rect->h / 2;
    int radius = rect->w / 4;
    SDL_Rect shape;
    if (hud_set_color(renderer, 238U, 244U, 252U) != 0)
        return -1;

    switch (button) {
    case HUD_BUTTON_PREVIOUS:
        if (hud_line(renderer,cx-radius-3,cy-radius,cx-radius-3,cy+radius) ||
            hud_line(renderer,cx+radius,cy-radius,cx-2,cy) ||
            hud_line(renderer,cx-2,cy,cx+radius,cy+radius)) return -1;
        break;
    case HUD_BUTTON_PLAY:
        if (active) {
            SDL_Rect left_bar = {cx - radius / 2 - 3, cy - radius, 3, radius * 2};
            SDL_Rect right_bar = {cx + 2, cy - radius, 3, radius * 2};
            if (SDL_RenderFillRect(renderer, &left_bar) != 0 ||
                SDL_RenderFillRect(renderer, &right_bar) != 0) return -1;
        } else if (hud_line(renderer,cx-radius,cy-radius,cx+radius,cy) ||
                   hud_line(renderer,cx+radius,cy,cx-radius,cy+radius) ||
                   hud_line(renderer,cx-radius,cy+radius,cx-radius,cy-radius)) {
            return -1;
        }
        break;
    case HUD_BUTTON_NEXT:
        if (hud_line(renderer,cx+radius+3,cy-radius,cx+radius+3,cy+radius) ||
            hud_line(renderer,cx-radius,cy-radius,cx+2,cy) ||
            hud_line(renderer,cx+2,cy,cx-radius,cy+radius)) return -1;
        break;
    case HUD_BUTTON_REVERSE:
        if (hud_line(renderer,cx+radius,cy-radius,cx-radius,cy-radius) ||
            hud_line(renderer,cx-radius,cy-radius,cx-radius,cy+radius) ||
            hud_line(renderer,cx-radius,cy+radius,cx+radius,cy+radius) ||
            hud_line(renderer,cx-radius,cy,cx-radius-4,cy-4) ||
            hud_line(renderer,cx-radius,cy,cx-radius+4,cy-4)) return -1;
        break;
    case HUD_BUTTON_FPS_DOWN:
    case HUD_BUTTON_FPS_UP:
        if (hud_line(renderer,cx-radius,cy,cx+radius,cy)) return -1;
        if (button == HUD_BUTTON_FPS_UP &&
            hud_line(renderer,cx,cy-radius,cx,cy+radius)) return -1;
        break;
    case HUD_BUTTON_ORIGINAL:
        shape.x=cx-radius; shape.y=cy-radius; shape.w=radius*2; shape.h=radius*2;
        if (SDL_RenderDrawRect(renderer,&shape) != 0 ||
            hud_line(renderer,cx-radius+2,cy,cx+radius-2,cy)) return -1;
        break;
    case HUD_BUTTON_GRAYSCALE:
        shape.x=cx-radius; shape.y=cy-radius; shape.w=3; shape.h=radius*2;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        shape.x+=5; shape.y+=radius/2; shape.h=radius+radius/2;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        shape.x+=5; shape.y+=radius; shape.h=radius;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        break;
    case HUD_BUTTON_NEGATIVE:
        shape.x=cx-radius; shape.y=cy-radius; shape.w=radius*2; shape.h=radius*2;
        if (SDL_RenderDrawRect(renderer,&shape) != 0) return -1;
        shape.x+=2; shape.y+=2; shape.w=radius-2; shape.h-=4;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        break;
    case HUD_BUTTON_CONTRAST:
        if (hud_line(renderer,cx-radius,cy+radius,cx-radius,cy-radius) ||
            hud_line(renderer,cx-radius,cy+radius,cx+radius,cy+radius) ||
            hud_line(renderer,cx-radius+2,cy+radius-2,cx-1,cy+2) ||
            hud_line(renderer,cx-1,cy+2,cx+radius,cy-radius)) return -1;
        break;
    case HUD_BUTTON_STATS:
        shape.x=cx-radius; shape.y=cy; shape.w=3; shape.h=radius;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        shape.x+=6; shape.y-=radius/2; shape.h=radius+radius/2;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        shape.x+=6; shape.y-=radius/2; shape.h=radius*2;
        if (SDL_RenderFillRect(renderer,&shape) != 0) return -1;
        break;
    case HUD_BUTTON_SOURCE:
        if (hud_line(renderer, cx-radius, cy-radius/2, cx+radius, cy-radius/2) ||
            hud_line(renderer, cx+radius, cy-radius/2, cx+radius-4, cy-radius/2-4) ||
            hud_line(renderer, cx+radius, cy-radius/2, cx+radius-4, cy-radius/2+4) ||
            hud_line(renderer, cx+radius, cy+radius/2, cx-radius, cy+radius/2) ||
            hud_line(renderer, cx-radius, cy+radius/2, cx-radius+4, cy+radius/2-4) ||
            hud_line(renderer, cx-radius, cy+radius/2, cx-radius+4, cy+radius/2+4))
            return -1;
        break;
    default:
        return -1;
    }
    return 0;
}

static int hud_draw_button(SDL_Renderer *renderer, int button,
                           const SDL_Rect *rect, int active)
{
    SDL_Rect background = *rect;
    uint8_t red = active ? 48U : 39U;
    uint8_t green = active ? 112U : 51U;
    uint8_t blue = active ? 174U : 68U;
    if (hud_fill(renderer,&background,red,green,blue) != 0 ||
        hud_set_color(renderer,active ? 130U : 74U,
                      active ? 190U : 88U,active ? 245U : 108U) != 0 ||
        SDL_RenderDrawRect(renderer,&background) != 0)
        return -1;
    return hud_draw_icon(renderer,button,rect,active);
}

static int hud_draw_stats(SDL_Renderer *renderer, int width,
                          const CacheSourceStats *stats)
{
    SDL_Rect panel;
    char line[64];
    int x, y, right_edge;
    size_t total;

    panel.w = width < 250 ? width - 16 : 234;
    if (panel.w < 120) panel.w = width;
    panel.h = 82;
    panel.x = width - panel.w - 12;
    if (panel.x < 4) panel.x = 4;
    panel.y = 12;
    if (hud_fill(renderer,&panel,18U,24U,36U) != 0 ||
        hud_set_color(renderer,68U,100U,138U) != 0 ||
        SDL_RenderDrawRect(renderer,&panel) != 0) return -1;

    x=panel.x+8; y=panel.y+6; right_edge=panel.x+panel.w-6;
    if (hud_draw_text(renderer,"CACHE STATS",x,y,1,right_edge,150U,205U,255U))
        return -1;
    if (stats == NULL)
        return hud_draw_text(renderer,"CACHE NOT ACTIVE",x,y+12,1,right_edge,
                             235U,235U,235U);

    if (snprintf(line,sizeof(line),"HIT %zu MISS %zu",stats->hits,stats->misses) < 0 ||
        hud_draw_text(renderer,line,x,y+12,1,right_edge,235U,235U,235U))
        return -1;
    if (snprintf(line,sizeof(line),"EVICT %zu ENTRY %zu",
                 stats->evictions,stats->entries) < 0 ||
        hud_draw_text(renderer,line,x,y+24,1,right_edge,235U,235U,235U))
        return -1;
    if (snprintf(line,sizeof(line),"CAPACITY %zu",stats->capacity) < 0 ||
        hud_draw_text(renderer,line,x,y+36,1,right_edge,235U,235U,235U))
        return -1;

    total = stats->hits + stats->misses;
    if (total > 0U) {
        size_t hit_percent =
            (size_t)((double)stats->hits * 100.0 / (double)total);
        if (snprintf(line,sizeof(line),"HIT RATE %zu",hit_percent) < 0 ||
            hud_draw_text(renderer,line,x,y+48,1,right_edge,140U,220U,165U))
            return -1;
    }
    return 0;
}

int hud_draw(SDL_Renderer *renderer, const PlaybackController *playback,
             int window_width, int window_height, int active_filter,
             const CacheSourceStats *cache_stats, int diagnostics_visible,
             int source_available, int source_is_yuv)
{
    HudLayout layout;
    char status_text[96], frame_text[64], fps_text[64];
    const char *direction_text, *filter_text = "ORIGINAL";
    size_t frame_number;
    int scale, index;

    if (renderer == NULL || playback == NULL || window_width <= 0 ||
        window_height <= 0 || playback->frame_count == 0 ||
        playback->current_frame >= playback->frame_count || playback->fps == 0 ||
        active_filter < HUD_FILTER_NONE || active_filter > HUD_FILTER_CONTRAST)
        return -1;

    hud_build_layout(window_width,window_height,source_available,&layout);
    direction_text = playback->reverse ? "REVERSE" : "NORMAL";
    if (active_filter == HUD_FILTER_GRAYSCALE) filter_text = "GRAYSCALE";
    else if (active_filter == HUD_FILTER_NEGATIVE) filter_text = "NEGATIVE";
    else if (active_filter == HUD_FILTER_CONTRAST) filter_text = "CONTRAST";
    if (hud_fill(renderer,&layout.panel,18U,24U,36U) != 0) return -1;

    if (snprintf(status_text,sizeof(status_text),"%s %s",
                 playback->playing ? "PLAY" : "PAUSE",direction_text) < 0)
        return -1;
    frame_number = playback->current_frame + 1U;
    if (snprintf(frame_text,sizeof(frame_text),"FRAME %zu OF %zu",
                 frame_number,playback->frame_count) < 0 ||
        snprintf(fps_text,sizeof(fps_text),"FPS %u SRC %s FILTER %s",
                 playback->fps,source_is_yuv ? "YUV" : "B+",filter_text) < 0) return -1;

    scale = window_height >= 600 ? 2 : 1;
    if (hud_draw_text(renderer,status_text,12,layout.panel.y+5,scale,
                      window_width-12,playback->playing ? 110U : 245U,
                      playback->playing ? 220U : 205U,
                      playback->playing ? 145U : 220U) != 0 ||
        hud_draw_text(renderer,frame_text,150,layout.panel.y+5,scale,
                      window_width-12,238U,238U,245U) != 0 ||
        hud_draw_text(renderer,fps_text,window_width/2,layout.panel.y+5,scale,
                      window_width-12,170U,195U,225U) != 0) return -1;

    for (index=0; index<layout.button_count; ++index) {
        int active = 0;
        if (index == HUD_BUTTON_PLAY) active = playback->playing ? 1 : 0;
        else if (index == HUD_BUTTON_REVERSE) active = playback->reverse ? 1 : 0;
        else if (index == HUD_BUTTON_ORIGINAL) active = active_filter == HUD_FILTER_NONE;
        else if (index == HUD_BUTTON_GRAYSCALE) active = active_filter == HUD_FILTER_GRAYSCALE;
        else if (index == HUD_BUTTON_NEGATIVE) active = active_filter == HUD_FILTER_NEGATIVE;
        else if (index == HUD_BUTTON_CONTRAST) active = active_filter == HUD_FILTER_CONTRAST;
        else if (index == HUD_BUTTON_STATS) active = diagnostics_visible;
        else if (index == HUD_BUTTON_SOURCE) active = source_is_yuv;
        int hint_width = (int)strlen(HUD_BUTTON_HINTS[index]) * 4;
        int hint_x = layout.buttons[index].x +
                     (layout.buttons[index].w - hint_width) / 2;
        int hint_y = layout.buttons[index].y + layout.buttons[index].h + 1;

        if (hud_draw_button(renderer,index,&layout.buttons[index],active) != 0 ||
            hud_draw_text(renderer,HUD_BUTTON_HINTS[index],hint_x,hint_y,1,
                          layout.buttons[index].x + layout.buttons[index].w,
                          170U,185U,205U) != 0)
            return -1;
    }

    if (hud_fill(renderer,&layout.progress,67U,78U,96U) != 0) return -1;
    {
        SDL_Rect fill = layout.progress;
        double fraction = playback->frame_count == 1U ? 1.0 :
            (double)playback->current_frame/(double)(playback->frame_count-1U);
        fill.w = (int)(fraction*(double)layout.progress.w);
        if (fill.w > 0 && hud_fill(renderer,&fill,75U,170U,250U) != 0)
            return -1;
    }
    if (diagnostics_visible &&
        hud_draw_stats(renderer,window_width,cache_stats) != 0) return -1;
    return 0;
}

/* 1 = clique tratado; 0 = nenhum controle; -1 = erro na acao. */
int hud_handle_mouse_click(int mouse_x, int mouse_y, int window_width,
                           int window_height, PlaybackController *playback,
                           int *active_filter, int *diagnostics_visible,
                           int source_available, int *source_is_yuv)
{
    HudLayout layout;
    int index;
    if (playback == NULL || active_filter == NULL || diagnostics_visible == NULL ||
        source_is_yuv == NULL ||
        window_width <= 0 || window_height <= 0) return -1;
    hud_build_layout(window_width,window_height,source_available,&layout);

    for (index=0; index<layout.button_count; ++index) {
        if (!hud_point_in_rect(mouse_x,mouse_y,&layout.buttons[index]))
            continue;
        switch (index) {
        case HUD_BUTTON_PREVIOUS: return pb_step(playback,-1) == 0 ? 1 : -1;
        case HUD_BUTTON_PLAY: return pb_toggle(playback) == 0 ? 1 : -1;
        case HUD_BUTTON_NEXT: return pb_step(playback,1) == 0 ? 1 : -1;
        case HUD_BUTTON_REVERSE:
            return pb_set_reverse(playback,!playback->reverse) == 0 ? 1 : -1;
        case HUD_BUTTON_FPS_DOWN:
            if (playback->fps == 60U) return pb_set_fps(playback,30U) == 0 ? 1 : -1;
            if (playback->fps == 30U) return pb_set_fps(playback,15U) == 0 ? 1 : -1;
            return pb_set_fps(playback,60U) == 0 ? 1 : -1;
        case HUD_BUTTON_FPS_UP:
            if (playback->fps == 15U) return pb_set_fps(playback,30U) == 0 ? 1 : -1;
            if (playback->fps == 30U) return pb_set_fps(playback,60U) == 0 ? 1 : -1;
            return pb_set_fps(playback,15U) == 0 ? 1 : -1;
        case HUD_BUTTON_ORIGINAL: *active_filter=HUD_FILTER_NONE; return 1;
        case HUD_BUTTON_GRAYSCALE: *active_filter=HUD_FILTER_GRAYSCALE; return 1;
        case HUD_BUTTON_NEGATIVE: *active_filter=HUD_FILTER_NEGATIVE; return 1;
        case HUD_BUTTON_CONTRAST: *active_filter=HUD_FILTER_CONTRAST; return 1;
        case HUD_BUTTON_STATS: *diagnostics_visible=!*diagnostics_visible; return 1;
        case HUD_BUTTON_SOURCE:
            if (!source_available) return 0;
            *source_is_yuv = !*source_is_yuv;
            return 1;
        default: return -1;
        }
    }

    if (hud_point_in_rect(mouse_x,mouse_y,&layout.progress_hit_area)) {
        size_t target;
        double fraction;
        if (playback->frame_count == 0U || layout.progress.w <= 0) return -1;
        fraction = (double)(mouse_x-layout.progress.x)/(double)layout.progress.w;
        if (fraction < 0.0) fraction=0.0;
        if (fraction > 1.0) fraction=1.0;
        target = playback->frame_count == 1U ? 0U :
            (size_t)(fraction*(double)(playback->frame_count-1U));
        return pb_seek(playback,target) == 0 ? 1 : -1;
    }
    return 0;
}
