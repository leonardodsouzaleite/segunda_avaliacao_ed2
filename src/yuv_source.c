#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L

#include "yuv_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/types.h>

typedef struct YuvLease {
    uint8_t *pixels;
    struct YuvLease *next;
} YuvLease;

typedef struct {
    FILE *file;
    YuvLease *leases;
} YuvImpl;

static int yuv_acquire(FrameSource *source, size_t frame_index,
                       const uint8_t **out_frame)
{
    YuvImpl *impl;
    YuvLease *lease;
    uintmax_t offset_value;
    off_t offset;

    if (source == NULL || out_frame == NULL ||
        frame_index >= source->frame_count)
        return -1;

    *out_frame = NULL;
    impl = (YuvImpl *)source->impl;

    if ((uintmax_t)frame_index > UINTMAX_MAX / (uintmax_t)source->frame_size)
        return -1;
    offset_value = (uintmax_t)frame_index * (uintmax_t)source->frame_size;
    if (offset_value > (uintmax_t)INT64_MAX)
        return -1;

    offset = (off_t)offset_value;
    if (offset < 0 || (uintmax_t)offset != offset_value)
        return -1;

    lease = (YuvLease *)calloc(1, sizeof(*lease));
    if (lease == NULL)
        return -2;

    lease->pixels = (uint8_t *)malloc(source->frame_size);
    if (lease->pixels == NULL) {
        free(lease);
        return -2;
    }

    if (fseeko(impl->file, offset, SEEK_SET) != 0 ||
        fread(lease->pixels, 1U, source->frame_size, impl->file) !=
            source->frame_size) {
        free(lease->pixels);
        free(lease);
        return -3;
    }

    lease->next = impl->leases;
    impl->leases = lease;
    *out_frame = lease->pixels;
    return 0;
}

static int yuv_release(FrameSource *source, const uint8_t *frame)
{
    YuvImpl *impl;
    YuvLease **cursor;

    if (source == NULL || frame == NULL)
        return -1;

    impl = (YuvImpl *)source->impl;
    cursor = &impl->leases;
    while (*cursor != NULL) {
        if ((*cursor)->pixels == frame) {
            YuvLease *released = *cursor;
            *cursor = released->next;
            free(released->pixels);
            free(released);
            return 0;
        }
        cursor = &(*cursor)->next;
    }
    return -1;
}

static void yuv_destroy(FrameSource *source)
{
    YuvImpl *impl;
    YuvLease *lease;

    if (source == NULL)
        return;

    impl = (YuvImpl *)source->impl;
    if (impl != NULL) {
        lease = impl->leases;
        while (lease != NULL) {
            YuvLease *next = lease->next;
            free(lease->pixels);
            free(lease);
            lease = next;
        }
        if (impl->file != NULL)
            fclose(impl->file);
        free(impl);
    }
    free(source);
}

static const FrameSourceOps YUV_OPS = {
    yuv_acquire,
    yuv_release,
    yuv_destroy
};

FrameSource *yuv_source_create(const char *path, size_t width,
                               size_t height, size_t frame_count)
{
    FrameSource *source = NULL;
    YuvImpl *impl = NULL;
    struct stat info;
    size_t frame_size = 0;
    uintmax_t expected_size;

    if (path == NULL || frame_count == 0 ||
        frame_source_yuv420p_size(width, height, &frame_size) != 0 ||
        frame_count > UINTMAX_MAX / (uintmax_t)frame_size)
        return NULL;

    expected_size = (uintmax_t)frame_size * (uintmax_t)frame_count;
    if (stat(path, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < 0 || (uintmax_t)info.st_size != expected_size)
        return NULL;

    source = (FrameSource *)calloc(1, sizeof(*source));
    impl = (YuvImpl *)calloc(1, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        free(source);
        free(impl);
        return NULL;
    }

    impl->file = fopen(path, "rb");
    if (impl->file == NULL) {
        free(impl);
        free(source);
        return NULL;
    }

    source->impl = impl;
    source->ops = &YUV_OPS;
    source->width = width;
    source->height = height;
    source->frame_count = frame_count;
    source->frame_size = frame_size;
    return source;
}
