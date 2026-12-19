#define _POSIX_C_SOURCE 200809L

#include "yuv_source.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char path[] = "/tmp/ed2-yuv-source-XXXXXX";
    int fd = mkstemp(path);
    FILE *file;
    uint8_t content[36];
    const uint8_t *frame = NULL;
    FrameSource *source;
    size_t index;

    assert(fd >= 0);
    file = fdopen(fd, "wb");
    assert(file != NULL);

    for (index = 0; index < sizeof(content); ++index)
        content[index] = (uint8_t)index;
    assert(fwrite(content, 1U, sizeof(content), file) == sizeof(content));
    assert(fclose(file) == 0);

    /* 4x2 em YUV420p = 12 bytes por frame; o arquivo contém 3 frames. */
    source = yuv_source_create(path, 4U, 2U, 3U);
    assert(source != NULL);
    assert(source->frame_size == 12U);
    assert(source->frame_count == 3U);

    assert(frame_source_acquire(source, 0U, &frame) == 0);
    assert(memcmp(frame, content, 12U) == 0);
    assert(frame_source_release(source, frame) == 0);

    assert(frame_source_acquire(source, 2U, &frame) == 0);
    assert(memcmp(frame, content + 24U, 12U) == 0);
    assert(frame_source_release(source, frame) == 0);

    assert(frame_source_acquire(source, 3U, &frame) != 0);
    frame_source_destroy(source);

    /* Quantidade de frames ou dimensoes incompatíveis devem ser rejeitadas. */
    assert(yuv_source_create(path, 4U, 2U, 2U) == NULL);
    assert(yuv_source_create(path, 3U, 2U, 3U) == NULL);

    assert(unlink(path) == 0);
    puts("PASS: fonte YUV, leitura aleatoria, limites e validacao do tamanho.");
    return 0;
}
