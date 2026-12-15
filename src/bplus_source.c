#include "bplus_source.h"

#include "bmais.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

typedef struct BPlusLease {
    uint8_t *pixels;
    struct BPlusLease *next;
} BPlusLease;

typedef struct {
    BMais tree;
    size_t blocks_per_frame;
    BPlusLease *leases;
} BPlusImpl;

static int existing_nonempty_file(const char *path, int require_int)
{
    struct stat info;
    if (path == NULL || stat(path, &info) != 0 || info.st_size <= 0)
        return 0;
    if (require_int && info.st_size < (off_t)sizeof(int))
        return 0;
    return 1;
}

static int bps_acquire(FrameSource *source, size_t frame_index,
                       const uint8_t **out_frame)
{
    BPlusImpl *impl;
    BPlusLease *lease;
    size_t block_index;

    if (source == NULL || out_frame == NULL || frame_index >= source->frame_count)
        return -1;
    *out_frame = NULL;
    impl = (BPlusImpl *)source->impl;

    lease = (BPlusLease *)calloc(1, sizeof(*lease));
    if (lease == NULL)
        return -2;
    lease->pixels = (uint8_t *)malloc(source->frame_size);
    if (lease->pixels == NULL) {
        free(lease);
        return -2;
    }

    for (block_index = 0; block_index < impl->blocks_per_frame; ++block_index) {
        size_t offset = block_index * 1024U;
        size_t remaining = source->frame_size - offset;
        size_t expected = remaining < 1024U ? remaining : 1024U;
        size_t key_value = frame_index * impl->blocks_per_frame + block_index;
        tItem item;

        if (key_value > (size_t)INT_MAX ||
            !bmais_buscar(&impl->tree, (int)key_value, &item) ||
            item.chave != (int)key_value || item.tamanhoDados < 0 ||
            (size_t)item.tamanhoDados != expected) {
            free(lease->pixels);
            free(lease);
            return -3;
        }
        memcpy(lease->pixels + offset, item.dados, expected);
    }

    lease->next = impl->leases;
    impl->leases = lease;
    *out_frame = lease->pixels;
    return 0;
}

static int bps_release(FrameSource *source, const uint8_t *frame)
{
    BPlusImpl *impl;
    BPlusLease **cursor;
    if (source == NULL || frame == NULL)
        return -1;
    impl = (BPlusImpl *)source->impl;
    cursor = &impl->leases;
    while (*cursor != NULL) {
        if ((*cursor)->pixels == frame) {
            BPlusLease *released = *cursor;
            *cursor = released->next;
            free(released->pixels);
            free(released);
            return 0;
        }
        cursor = &(*cursor)->next;
    }
    return -1;
}

static void bps_destroy(FrameSource *source)
{
    BPlusImpl *impl;
    BPlusLease *lease;
    if (source == NULL)
        return;
    impl = (BPlusImpl *)source->impl;
    if (impl != NULL) {
        lease = impl->leases;
        while (lease != NULL) {
            BPlusLease *next = lease->next;
            free(lease->pixels);
            free(lease);
            lease = next;
        }
        bmais_fechar(&impl->tree);
        free(impl);
    }
    free(source);
}

static const FrameSourceOps BPS_OPS = {
    bps_acquire,
    bps_release,
    bps_destroy
};

FrameSource *bplus_source_create(const char *data_path, const char *root_path,
                                 size_t width, size_t height, size_t frame_count)
{
    FrameSource *source;
    BPlusImpl *impl;
    size_t frame_size = 0;
    size_t blocks_per_frame;
    size_t total_blocks;

    if (data_path == NULL || root_path == NULL || frame_count == 0 ||
        strlen(data_path) >= sizeof(((BMais *)0)->nome_dados) ||
        !existing_nonempty_file(data_path, 0) ||
        !existing_nonempty_file(root_path, 1) ||
        frame_source_yuv420p_size(width, height, &frame_size) != 0)
        return NULL;

    blocks_per_frame = frame_size / 1024U + (frame_size % 1024U != 0U);
    if (blocks_per_frame == 0 ||
        frame_count > ((size_t)INT_MAX + 1U) / blocks_per_frame)
        return NULL;
    total_blocks = blocks_per_frame * frame_count;
    if (total_blocks == 0 || total_blocks - 1U > (size_t)INT_MAX)
        return NULL;

    source = (FrameSource *)calloc(1, sizeof(*source));
    impl = (BPlusImpl *)calloc(1, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        free(source);
        free(impl);
        return NULL;
    }

    if (!bmais_abrir(&impl->tree, data_path, root_path)) {
        free(impl);
        free(source);
        return NULL;
    }

    impl->blocks_per_frame = blocks_per_frame;
    source->impl = impl;
    source->ops = &BPS_OPS;
    source->width = width;
    source->height = height;
    source->frame_count = frame_count;
    source->frame_size = frame_size;
    return source;
}
