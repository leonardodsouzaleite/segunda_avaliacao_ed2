#include "playback.h"

int pb_init(PlaybackController *controller, size_t frame_count, uint32_t fps)
{
    if (controller == NULL || frame_count == 0 || fps == 0)
        return -1;

    controller->frame_count = frame_count;
    controller->current_frame = 0;
    controller->fps = fps;
    controller->elapsed_units = 0;
    controller->playing = true;
    controller->reverse = false;
    return 0;
}

static int pb_is_valid(const PlaybackController *controller)
{
    return controller != NULL && controller->frame_count > 0 &&
           controller->current_frame < controller->frame_count && controller->fps > 0;
}

int pb_play(PlaybackController *controller)
{
    if (!pb_is_valid(controller)) return -1;
    controller->playing = true;
    return 0;
}

int pb_pause(PlaybackController *controller)
{
    if (!pb_is_valid(controller)) return -1;
    controller->playing = false;
    return 0;
}

int pb_toggle(PlaybackController *controller)
{
    if (!pb_is_valid(controller)) return -1;
    controller->playing = !controller->playing;
    return 0;
}

int pb_set_reverse(PlaybackController *controller, bool reverse)
{
    if (!pb_is_valid(controller)) return -1;
    controller->reverse = reverse;
    return 0;
}

int pb_set_fps(PlaybackController *controller, uint32_t fps)
{
    if (!pb_is_valid(controller) || fps == 0) return -1;
    controller->fps = fps;
    controller->elapsed_units = 0;
    return 0;
}

int pb_seek(PlaybackController *controller, size_t frame_index)
{
    if (!pb_is_valid(controller) || frame_index >= controller->frame_count) return -1;
    controller->current_frame = frame_index;
    controller->elapsed_units = 0;
    return 0;
}

int pb_step(PlaybackController *controller, int64_t frame_delta)
{
    int64_t count, offset, next;
    if (!pb_is_valid(controller)) return -1;
    count = (int64_t)controller->frame_count;
    offset = frame_delta % count;
    next = ((int64_t)controller->current_frame + offset) % count;
    if (next < 0) next += count;
    controller->current_frame = (size_t)next;
    controller->elapsed_units = 0;
    return 0;
}

int pb_update(PlaybackController *controller, uint32_t elapsed_ms)
{
    uint64_t accumulated, frames;
    size_t movement;
    if (!pb_is_valid(controller)) return -1;
    if (!controller->playing || elapsed_ms == 0) return 0;

    accumulated = controller->elapsed_units + (uint64_t)elapsed_ms * controller->fps;
    frames = accumulated / 1000;
    controller->elapsed_units = accumulated % 1000;
    movement = (size_t)(frames % controller->frame_count);

    if (controller->reverse)
        controller->current_frame = (controller->current_frame + controller->frame_count - movement) % controller->frame_count;
    else
        controller->current_frame = (controller->current_frame + movement) % controller->frame_count;
    return 0;
}

int pb_get_frame_index(const PlaybackController *controller, size_t *out_frame_index)
{
    if (!pb_is_valid(controller) || out_frame_index == NULL) return -1;
    *out_frame_index = controller->current_frame;
    return 0;
}
