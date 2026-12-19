#include "playback.h"

#include <assert.h>
#include <stdio.h>

int hud_handle_mouse_click(int mouse_x, int mouse_y,
                           int window_width, int window_height,
                           PlaybackController *playback,
                           int *active_filter,
                           int *diagnostics_visible,
                           int source_available,
                           int *source_is_yuv);

#define TEST_WIDTH 1280
#define TEST_HEIGHT 720
#define BUTTON_FIRST_X 384
#define BUTTON_Y 633
#define BUTTON_STEP 43
#define BUTTON_SIZE 38

static int click_button(PlaybackController *playback,
                        int *active_filter,
                        int *diagnostics_visible,
                        int *source_is_yuv,
                        int button_index)
{
    int x = BUTTON_FIRST_X + button_index * BUTTON_STEP + BUTTON_SIZE / 2;
    int y = BUTTON_Y + BUTTON_SIZE / 2;
    return hud_handle_mouse_click(x, y, TEST_WIDTH, TEST_HEIGHT,
                                  playback, active_filter,
                                  diagnostics_visible, 1, source_is_yuv);
}

int main(void)
{
    PlaybackController playback;
    int active_filter = 0;
    int diagnostics_visible = 0;
    int source_is_yuv = 0;

    assert(pb_init(&playback, 10U, 30U) == 0);

    /* Play/Pause. */
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 1) == 1);
    assert(playback.playing == false);

    /* Previous/next frame, including wrap at the beginning. */
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 0) == 1);
    assert(playback.current_frame == 9U);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 2) == 1);
    assert(playback.current_frame == 0U);

    /* Reverse and FPS controls. */
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 3) == 1);
    assert(playback.reverse == true);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 4) == 1);
    assert(playback.fps == 15U);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 5) == 1);
    assert(playback.fps == 30U);

    /* Filter buttons and the original-frame button. */
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 7) == 1);
    assert(active_filter == 1);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 8) == 1);
    assert(active_filter == 2);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 9) == 1);
    assert(active_filter == 3);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 6) == 1);
    assert(active_filter == 0);

    /* Seletor entre a arvore B+ e o arquivo YUV. */
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 11) == 1);
    assert(source_is_yuv == 1);
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 11) == 1);
    assert(source_is_yuv == 0);

    /* Cache statistics panel toggle. */
    assert(click_button(&playback, &active_filter, &diagnostics_visible,
                        &source_is_yuv, 10) == 1);
    assert(diagnostics_visible == 1);

    /* Timeline click seeks to approximately the middle frame. */
    assert(hud_handle_mouse_click(640, 711, TEST_WIDTH, TEST_HEIGHT,
                                  &playback, &active_filter,
                                  &diagnostics_visible, 1,
                                  &source_is_yuv) == 1);
    assert(playback.current_frame == 4U);

    /* Clicking outside the HUD is ignored. */
    assert(hud_handle_mouse_click(10, 10, TEST_WIDTH, TEST_HEIGHT,
                                  &playback, &active_filter,
                                  &diagnostics_visible, 1,
                                  &source_is_yuv) == 0);

    puts("PASS: controles do HUD, filtros, FPS, reverso, cache, origem e timeline.");
    return 0;
}
