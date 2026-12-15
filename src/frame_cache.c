#include "cache_source.h"

#include <stdlib.h>
#include <string.h>

typedef struct CacheEntry {
    size_t frame_index;
    uint8_t *pixels;
    size_t references;
    struct CacheEntry *hash_next;
    struct CacheEntry *newer;
    struct CacheEntry *older;
} CacheEntry;

typedef struct {
    FrameSource *inner;
    CacheEntry **buckets;
    size_t bucket_count;
    size_t capacity;
    size_t count;
    CacheEntry *most_recent;
    CacheEntry *least_recent;
    CacheSourceStats stats;
} CacheImpl;

static size_t cache_hash(size_t key, size_t bucket_count)
{
    key ^= key >> 17U;
    key *= (size_t)0xed5ad4bbU;
    key ^= key >> 11U;
    key *= (size_t)0xac4c1b51U;
    key ^= key >> 15U;
    return key % bucket_count;
}

static CacheEntry *cache_find(CacheImpl *impl, size_t frame_index)
{
    CacheEntry *entry = impl->buckets[cache_hash(frame_index, impl->bucket_count)];
    while (entry != NULL) {
        if (entry->frame_index == frame_index)
            return entry;
        entry = entry->hash_next;
    }
    return NULL;
}

static void lru_unlink(CacheImpl *impl, CacheEntry *entry)
{
    if (entry->newer != NULL)
        entry->newer->older = entry->older;
    else
        impl->most_recent = entry->older;

    if (entry->older != NULL)
        entry->older->newer = entry->newer;
    else
        impl->least_recent = entry->newer;

    entry->newer = NULL;
    entry->older = NULL;
}

static void lru_push_front(CacheImpl *impl, CacheEntry *entry)
{
    entry->newer = NULL;
    entry->older = impl->most_recent;
    if (impl->most_recent != NULL)
        impl->most_recent->newer = entry;
    else
        impl->least_recent = entry;
    impl->most_recent = entry;
}

static void lru_touch(CacheImpl *impl, CacheEntry *entry)
{
    if (impl->most_recent == entry)
        return;
    lru_unlink(impl, entry);
    lru_push_front(impl, entry);
}

static void hash_insert(CacheImpl *impl, CacheEntry *entry)
{
    size_t bucket = cache_hash(entry->frame_index, impl->bucket_count);
    entry->hash_next = impl->buckets[bucket];
    impl->buckets[bucket] = entry;
}

static void hash_remove(CacheImpl *impl, CacheEntry *entry)
{
    size_t bucket = cache_hash(entry->frame_index, impl->bucket_count);
    CacheEntry **cursor = &impl->buckets[bucket];
    while (*cursor != NULL) {
        if (*cursor == entry) {
            *cursor = entry->hash_next;
            entry->hash_next = NULL;
            return;
        }
        cursor = &(*cursor)->hash_next;
    }
}

static void cache_evict(CacheImpl *impl, CacheEntry *entry)
{
    hash_remove(impl, entry);
    lru_unlink(impl, entry);
    free(entry->pixels);
    free(entry);
    impl->count--;
    impl->stats.evictions++;
}

static int cache_acquire(FrameSource *source, size_t frame_index,
                         const uint8_t **out_frame)
{
    CacheImpl *impl;
    CacheEntry *entry;

    if (source == NULL || out_frame == NULL || frame_index >= source->frame_count)
        return -1;
    *out_frame = NULL;
    impl = (CacheImpl *)source->impl;

    entry = cache_find(impl, frame_index);
    if (entry != NULL) {
        if (entry->references == (size_t)-1)
            return -2;
        entry->references++;
        lru_touch(impl, entry);
        impl->stats.hits++;
        *out_frame = entry->pixels;
        return 0;
    }

    impl->stats.misses++;
    if (impl->count == impl->capacity) {
        CacheEntry *victim = impl->least_recent;
        while (victim != NULL && victim->references != 0)
            victim = victim->newer;
        if (victim == NULL)
            return -4;
        cache_evict(impl, victim);
    }

    entry = (CacheEntry *)calloc(1, sizeof(*entry));
    if (entry == NULL)
        return -2;
    entry->pixels = (uint8_t *)malloc(source->frame_size);
    if (entry->pixels == NULL) {
        free(entry);
        return -2;
    }

    {
        const uint8_t *inner_frame = NULL;
        int status = frame_source_acquire(impl->inner, frame_index, &inner_frame);
        if (status != 0) {
            free(entry->pixels);
            free(entry);
            return status;
        }
        memcpy(entry->pixels, inner_frame, source->frame_size);
        status = frame_source_release(impl->inner, inner_frame);
        if (status != 0) {
            free(entry->pixels);
            free(entry);
            return status;
        }
    }

    entry->frame_index = frame_index;
    entry->references = 1;
    hash_insert(impl, entry);
    lru_push_front(impl, entry);
    impl->count++;
    impl->stats.entries = impl->count;
    *out_frame = entry->pixels;
    return 0;
}

static int cache_release(FrameSource *source, const uint8_t *frame)
{
    CacheImpl *impl;
    CacheEntry *entry;

    if (source == NULL || frame == NULL)
        return -1;
    impl = (CacheImpl *)source->impl;
    entry = impl->most_recent;
    while (entry != NULL && entry->pixels != frame)
        entry = entry->older;
    if (entry == NULL || entry->references == 0)
        return -1;
    entry->references--;
    return 0;
}

static void cache_destroy(FrameSource *source)
{
    CacheImpl *impl;
    CacheEntry *entry;

    if (source == NULL)
        return;
    impl = (CacheImpl *)source->impl;
    if (impl != NULL) {
        entry = impl->most_recent;
        while (entry != NULL) {
            CacheEntry *next = entry->older;
            free(entry->pixels);
            free(entry);
            entry = next;
        }
        frame_source_destroy(impl->inner);
        free(impl->buckets);
        free(impl);
    }
    free(source);
}

static const FrameSourceOps CACHE_OPS = {
    cache_acquire,
    cache_release,
    cache_destroy
};

FrameSource *cache_source_create(FrameSource *inner, size_t capacity)
{
    FrameSource *source;
    CacheImpl *impl;
    size_t bucket_count;

    if (inner == NULL || capacity == 0 || inner->ops == NULL ||
        inner->ops->acquire == NULL || inner->ops->release == NULL ||
        inner->ops->destroy == NULL || capacity > ((size_t)-1 - 1U) / 2U)
        return NULL;

    bucket_count = capacity * 2U + 1U;
    source = (FrameSource *)calloc(1, sizeof(*source));
    impl = (CacheImpl *)calloc(1, sizeof(*impl));
    if (source == NULL || impl == NULL) {
        free(source);
        free(impl);
        return NULL;
    }
    impl->buckets = (CacheEntry **)calloc(bucket_count, sizeof(*impl->buckets));
    if (impl->buckets == NULL) {
        free(impl);
        free(source);
        return NULL;
    }

    impl->inner = inner;
    impl->bucket_count = bucket_count;
    impl->capacity = capacity;
    impl->stats.capacity = capacity;
    source->impl = impl;
    source->ops = &CACHE_OPS;
    source->width = inner->width;
    source->height = inner->height;
    source->frame_count = inner->frame_count;
    source->frame_size = inner->frame_size;
    return source;
}

int cache_source_get_stats(const FrameSource *source, CacheSourceStats *out_stats)
{
    const CacheImpl *impl;
    if (source == NULL || out_stats == NULL || source->ops != &CACHE_OPS)
        return -1;
    impl = (const CacheImpl *)source->impl;
    *out_stats = impl->stats;
    out_stats->entries = impl->count;
    return 0;
}
