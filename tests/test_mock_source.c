#include "mock_source.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    FrameSource *source = mock_source_create(64, 48, 3);
    const uint8_t *frame0 = NULL;
    const uint8_t *frame1 = NULL;
    const uint8_t *frame0_again = NULL;
    uint8_t expected_frame0[64U * 48U * 3U / 2U];

    assert(source != NULL);
    assert(source->frame_size == 4608U);
    assert(frame_source_acquire(source, 0, &frame0) == 0);
    assert(frame_source_acquire(source, 1, &frame1) == 0);
    assert(frame0 != NULL && frame1 != NULL);
    assert(memcmp(frame0, frame1, source->frame_size) != 0);
    memcpy(expected_frame0, frame0, sizeof(expected_frame0));
    assert(frame_source_release(source, frame0) == 0);
    assert(frame_source_acquire(source, 0, &frame0_again) == 0);
    assert(memcmp(frame0_again, expected_frame0, source->frame_size) == 0);
    assert(frame_source_release(source, frame0_again) == 0);
    assert(frame_source_release(source, frame0_again) < 0);
    assert(frame_source_release(source, frame1) == 0);
    assert(frame_source_acquire(source, 3, &frame0) < 0);
    frame_source_destroy(source);

    assert(mock_source_create(63, 48, 3) == NULL);
    assert(mock_source_create(64, 48, 0) == NULL);
    puts("PASS: mock_source deterministico, acquire/release e validacao de dimensoes.");
    return 0;
}
