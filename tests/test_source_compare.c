#include "bplus_source.h"
#include "frame_source.h"
#include "yuv_source.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t parse_size(const char *text)
{
    char *end = NULL;
    unsigned long long value = strtoull(text, &end, 10);
    assert(text != NULL && *text != '\0');
    assert(end != text && *end == '\0' && value > 0);
    return (size_t)value;
}

int main(int argc, char **argv)
{
    size_t width, height, frame_count, index;
    FrameSource *bplus;
    FrameSource *yuv;

    assert(argc == 7);
    width = parse_size(argv[4]);
    height = parse_size(argv[5]);
    frame_count = parse_size(argv[6]);

    bplus = bplus_source_create(argv[1], argv[2], width, height, frame_count);
    assert(bplus != NULL);
    yuv = yuv_source_create(argv[3], width, height, frame_count);
    assert(yuv != NULL);

    assert(bplus->frame_size == yuv->frame_size);
    assert(bplus->frame_count == yuv->frame_count);

    for (index = 0; index < frame_count; ++index) {
        const uint8_t *bplus_frame = NULL;
        const uint8_t *yuv_frame = NULL;

        assert(frame_source_acquire(bplus, index, &bplus_frame) == 0);
        assert(frame_source_acquire(yuv, index, &yuv_frame) == 0);
        assert(memcmp(bplus_frame, yuv_frame, bplus->frame_size) == 0);
        assert(frame_source_release(yuv, yuv_frame) == 0);
        assert(frame_source_release(bplus, bplus_frame) == 0);
    }

    frame_source_destroy(yuv);
    frame_source_destroy(bplus);
    puts("PASS: todos os frames da fonte B+ sao identicos aos frames da fonte YUV.");
    return 0;
}
