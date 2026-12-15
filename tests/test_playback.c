#include "playback.h"
#include <assert.h>
#include <stdio.h>

static size_t frame(const PlaybackController *pb)
{
    size_t result = 999;
    assert(pb_get_frame_index(pb, &result) == 0);
    return result;
}

int main(void)
{
    PlaybackController pb;
    assert(pb_init(&pb, 5, 10) == 0);
    assert(frame(&pb) == 0 && pb.playing && !pb.reverse);
    assert(pb_update(&pb, 100) == 0 && frame(&pb) == 1);
    assert(pb_update(&pb, 250) == 0 && frame(&pb) == 3);

    assert(pb_pause(&pb) == 0);
    assert(pb_update(&pb, 500) == 0 && frame(&pb) == 3);
    assert(pb_toggle(&pb) == 0 && pb.playing);
    assert(pb_toggle(&pb) == 0 && !pb.playing);
    assert(pb_play(&pb) == 0);

    assert(pb_seek(&pb, 4) == 0);
    assert(pb_update(&pb, 100) == 0 && frame(&pb) == 0);
    assert(pb_set_reverse(&pb, true) == 0);
    assert(pb_update(&pb, 100) == 0 && frame(&pb) == 4);
    assert(pb_step(&pb, 2) == 0 && frame(&pb) == 1);
    assert(pb_step(&pb, -2) == 0 && frame(&pb) == 4);

    assert(pb_set_fps(&pb, 20) == 0);
    assert(pb_update(&pb, 50) == 0 && frame(&pb) == 3);

    /* Preserva a fracao de frame entre chamadas. */
    assert(pb_init(&pb, 10, 30) == 0);
    assert(pb_update(&pb, 16) == 0 && frame(&pb) == 0);
    assert(pb_update(&pb, 18) == 0 && frame(&pb) == 1);

    assert(pb_pause(&pb) == 0);
    assert(pb_step(&pb, 1) == 0 && frame(&pb) == 2);
    assert(pb_update(&pb, 1000) == 0 && frame(&pb) == 2);

    assert(pb_init(NULL, 5, 30) == -1);
    assert(pb_init(&pb, 0, 30) == -1);
    assert(pb_init(&pb, 5, 0) == -1);
    assert(pb_seek(&pb, 10) == -1);
    assert(pb_set_fps(&pb, 0) == -1);
    assert(pb_get_frame_index(&pb, NULL) == -1);

    assert(pb_init(&pb, 1, 30) == 0);
    assert(pb_update(&pb, 1000) == 0);
    assert(pb_step(&pb, -7) == 0 && frame(&pb) == 0);
    puts("Todos os testes de playback passaram.");
    return 0;
}
