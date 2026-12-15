#include "filters.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

int filt_frame_size(size_t width, size_t height, size_t *out_size)
{
    size_t y_size;
    if (out_size == NULL)
        return -1;
    *out_size = 0;
    if (width == 0 || height == 0 || (width & 1U) != 0 || (height & 1U) != 0)
        return -1;
    if (width > SIZE_MAX / height)
        return -1;
    y_size = width * height;
    if (y_size > SIZE_MAX - y_size / 2U)
        return -1;
    *out_size = y_size + y_size / 2U;
    return 0;
}

static int validate_buffers(const uint8_t *src, uint8_t *dst, size_t buffer_size,
                            size_t width, size_t height, size_t *frame_size)
{
    uintptr_t source_address;
    uintptr_t destination_address;
    if (src == NULL || dst == NULL ||
        filt_frame_size(width, height, frame_size) != 0 ||
        buffer_size < *frame_size)
        return -1;
    source_address = (uintptr_t)src;
    destination_address = (uintptr_t)dst;
    if (source_address > UINTPTR_MAX - *frame_size ||
        destination_address > UINTPTR_MAX - *frame_size)
        return -1;
    if (source_address < destination_address + *frame_size &&
        destination_address < source_address + *frame_size)
        return -1;
    return 0;
}

static uint8_t clamp_byte(int value)
{
    if (value < 0) return 0U;
    if (value > 255) return 255U;
    return (uint8_t)value;
}

int filt_grayscale_yuv420p(const uint8_t *src, uint8_t *dst,
                           size_t buffer_size, size_t width, size_t height)
{
    size_t frame_size;
    size_t y_size;
    if (validate_buffers(src, dst, buffer_size, width, height, &frame_size) != 0)
        return -1;
    y_size = width * height;
    memcpy(dst, src, y_size);
    memset(dst + y_size, 128, frame_size - y_size);
    return 0;
}

int filt_negative_yuv420p(const uint8_t *src, uint8_t *dst,
                          size_t buffer_size, size_t width, size_t height)
{
    size_t frame_size;
    size_t y_size;
    size_t i;
    if (validate_buffers(src, dst, buffer_size, width, height, &frame_size) != 0)
        return -1;
    y_size = width * height;
    for (i = 0; i < y_size; ++i)
        dst[i] = (uint8_t)(255U - src[i]);
    memcpy(dst + y_size, src + y_size, frame_size - y_size);
    return 0;
}

int filt_contrast_yuv420p(const uint8_t *src, uint8_t *dst,
                          size_t buffer_size, size_t width, size_t height,
                          float factor)
{
    size_t frame_size;
    size_t y_size;
    size_t i;
    if (!isfinite(factor) || factor <= 0.0f ||
        validate_buffers(src, dst, buffer_size, width, height, &frame_size) != 0)
        return -1;
    y_size = width * height;
    for (i = 0; i < y_size; ++i) {
        double value = ((double)src[i] - 128.0) * (double)factor + 128.0;
        if (value <= 0.0)
            dst[i] = 0U;
        else if (value >= 255.0)
            dst[i] = 255U;
        else
            /* Arredonda para o inteiro mais proximo, evitando truncamento tendencioso. */
            dst[i] = (uint8_t)lround(value);
    }
    memcpy(dst + y_size, src + y_size, frame_size - y_size);
    return 0;
}

int filt_sepia_yuv420p(const uint8_t *src, uint8_t *dst,
                       size_t buffer_size, size_t width, size_t height)
{
    size_t frame_size;
    size_t y_size;
    size_t uv_size;
    size_t i;
    if (validate_buffers(src, dst, buffer_size, width, height, &frame_size) != 0)
        return -1;
    y_size = width * height;
    uv_size = y_size / 4U;
    memcpy(dst, src, y_size);
    for (i = 0; i < uv_size; ++i) {
        dst[y_size + i] = clamp_byte((int)src[y_size + i] - FILT_SEPIA_U_SHIFT);
        dst[y_size + uv_size + i] =
            clamp_byte((int)src[y_size + uv_size + i] + FILT_SEPIA_V_SHIFT);
    }
    return 0;
}
