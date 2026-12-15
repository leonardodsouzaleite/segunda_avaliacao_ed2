#include "filters.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const size_t width = 4U;
    const size_t height = 2U;
    const size_t size = 12U;
    const uint8_t original[12] = {
        0U, 64U, 128U, 192U, 255U, 100U, 50U, 200U,
        10U, 250U, 230U, 240U
    };
    const uint8_t expected_negative_y[8] = {
        255U, 191U, 127U, 63U, 0U, 155U, 205U, 55U
    };
    uint8_t output[12];
    size_t calculated = 0;

    assert(filt_frame_size(width, height, &calculated) == 0 && calculated == size);
    assert(filt_frame_size(0U, height, &calculated) < 0);
    assert(filt_frame_size(3U, height, &calculated) < 0);
    assert(filt_frame_size(width, 3U, &calculated) < 0);

    assert(filt_grayscale_yuv420p(original, output, size, width, height) == 0);
    assert(memcmp(output, original, 8U) == 0);
    assert(output[8] == 128U && output[9] == 128U &&
           output[10] == 128U && output[11] == 128U);

    assert(filt_negative_yuv420p(original, output, size, width, height) == 0);
    assert(memcmp(output, expected_negative_y, 8U) == 0);
    assert(output[8] == 10U && output[9] == 250U &&
           output[10] == 230U && output[11] == 240U);

    assert(filt_contrast_yuv420p(original, output, size, width, height, 2.0f) == 0);
    assert(output[0] == 0U && output[1] == 0U &&
           output[2] == 128U && output[3] == 255U);
    assert(output[4] == 255U && output[5] == 72U &&
           output[6] == 0U && output[7] == 255U);
    assert(memcmp(output + 8U, original + 8U, 4U) == 0);

    assert(filt_sepia_yuv420p(original, output, size, width, height) == 0);
    assert(memcmp(output, original, 8U) == 0);
    assert(output[8] == 0U && output[9] == 230U &&
           output[10] == 255U && output[11] == 255U);

    assert(filt_grayscale_yuv420p(original, output, size - 1U, width, height) < 0);
    assert(filt_negative_yuv420p(original, (uint8_t *)original,
                                 size, width, height) < 0);
    assert(filt_contrast_yuv420p(original, output, size, width, height, 0.0f) < 0);
    assert(filt_contrast_yuv420p(original, output, size, width, height, NAN) < 0);
    assert(memcmp(original,
                  (const uint8_t[]){0U,64U,128U,192U,255U,100U,50U,200U,10U,250U,230U,240U},
                  size) == 0);

    puts("PASS: filtros YUV420p, validacao, imutabilidade e buffer separado.");
    return 0;
}
