#include "mock_source.h"

#include <stdlib.h>

typedef struct MockLease {
    uint8_t *pixels;
    struct MockLease *next;
} MockLease;

typedef struct {
    MockLease *leases;
} MockImpl;

static void mock_fill_frame(const FrameSource *source, size_t index, uint8_t *dst)
{
    const size_t y_size = source->width * source->height;
    const size_t uv_size = y_size / 4U;
    const uint8_t y_base[3] = {82U, 145U, 41U};
    const uint8_t u_base[3] = {90U, 54U, 240U};
    const uint8_t v_base[3] = {240U, 34U, 110U};
    size_t x;
    size_t y;

    for (y = 0; y < source->height; ++y) {
        for (x = 0; x < source->width; ++x) {
            const size_t offset = y * source->width + x;
            const unsigned variation = (unsigned)((x * 3U + y * 5U) % 24U);
            dst[offset] = (uint8_t)(y_base[index % 3U] + variation);
        }
    }

    for (y = 0; y < source->height / 2U; ++y) {
        for (x = 0; x < source->width / 2U; ++x) {
            const size_t offset = y * (source->width / 2U) + x;
            const unsigned variation = (unsigned)((x * 2U + y * 3U) % 9U);
            dst[y_size + offset] = (uint8_t)(u_base[index % 3U] + variation);
            dst[y_size + uv_size + offset] =
                (uint8_t)(v_base[index % 3U] - variation);
        }
    }
}

static int mock_acquire(FrameSource *source, size_t frame_index,
                        const uint8_t **out_frame)
{
    MockImpl *impl;
    MockLease *lease;

    if (source == NULL || out_frame == NULL || frame_index >= source->frame_count)
        return -1;
    *out_frame = NULL;

    impl = (MockImpl *)source->impl;
    lease = (MockLease *)malloc(sizeof(*lease));
    if (lease == NULL)
        return -2;
    lease->pixels = (uint8_t *)malloc(source->frame_size);
    if (lease->pixels == NULL) {
        free(lease);
        return -2;
    }

    mock_fill_frame(source, frame_index, lease->pixels);
    lease->next = impl->leases;
    impl->leases = lease;
    *out_frame = lease->pixels;
    return 0;
}

static int mock_release(FrameSource *source, const uint8_t *frame)
{
    MockImpl *impl;
    MockLease **cursor;

    if (source == NULL || frame == NULL)
        return -1;
    impl = (MockImpl *)source->impl;
    cursor = &impl->leases;
    while (*cursor != NULL) {
        if ((*cursor)->pixels == frame) {
            MockLease *released = *cursor;
            *cursor = released->next;
            free(released->pixels);
            free(released);
            return 0;
        }
        cursor = &(*cursor)->next;
    }
    return -1;
}

static void mock_destroy(FrameSource *source)
{
    MockImpl *impl;
    MockLease *lease;

    if (source == NULL)
        return;
    impl = (MockImpl *)source->impl;
    if (impl != NULL) {
        lease = impl->leases;
        while (lease != NULL) {
            MockLease *next = lease->next;
            free(lease->pixels);
            free(lease);
            lease = next;
        }
        free(impl);
    }
    free(source);
}

static const FrameSourceOps MOCK_OPS = {
    mock_acquire,
    mock_release,
    mock_destroy
};

FrameSource *mock_source_create(size_t width, size_t height, size_t frame_count)
{
    FrameSource *source;
    MockImpl *impl;
    size_t frame_size = 0;

    if (frame_count == 0 ||
        frame_source_yuv420p_size(width, height, &frame_size) != 0)
        return NULL;

    source = (FrameSource *)calloc(1, sizeof(*source));
    impl = (MockImpl *)calloc(1, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        free(source);
        free(impl);
        return NULL;
    }

    source->impl = impl;
    source->ops = &MOCK_OPS;
    source->width = width;
    source->height = height;
    source->frame_count = frame_count;
    source->frame_size = frame_size;
    return source;
}
