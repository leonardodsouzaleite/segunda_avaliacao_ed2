#include "cache_source.h"
#include "mock_source.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_pinned_entries(void)
{
    FrameSource *mock = mock_source_create(64, 48, 3);
    FrameSource *cache;
    const uint8_t *first = NULL;
    const uint8_t *same = NULL;
    const uint8_t *next = NULL;
    uint8_t expected_first[64U * 48U * 3U / 2U];
    CacheSourceStats stats;

    assert(mock != NULL);
    cache = cache_source_create(mock, 1);
    assert(cache != NULL);

    assert(frame_source_acquire(cache, 0, &first) == 0);
    assert(frame_source_acquire(cache, 0, &same) == 0);
    assert(first == same);
    memcpy(expected_first, first, sizeof(expected_first));
    assert(frame_source_release(cache, first) == 0);

    /* O frame 0 ainda esta emprestado: o cache nao pode despeja-lo. */
    assert(frame_source_acquire(cache, 1, &next) == -4);
    assert(frame_source_release(cache, same) == 0);

    assert(frame_source_acquire(cache, 1, &next) == 0);
    assert(memcmp(next, expected_first, cache->frame_size) != 0);
    assert(frame_source_release(cache, next) == 0);
    assert(cache_source_get_stats(cache, &stats) == 0);
    assert(stats.hits == 1);
    assert(stats.misses == 3);
    assert(stats.evictions == 1);
    assert(stats.entries == 1);
    assert(stats.capacity == 1);
    frame_source_destroy(cache);
}

static void test_lru_order(void)
{
    FrameSource *mock = mock_source_create(64, 48, 3);
    FrameSource *cache;
    const uint8_t *frame0 = NULL;
    const uint8_t *frame1 = NULL;
    const uint8_t *frame2 = NULL;
    const uint8_t *hit0 = NULL;
    CacheSourceStats stats;

    assert(mock != NULL);
    cache = cache_source_create(mock, 2);
    assert(cache != NULL);

    assert(frame_source_acquire(cache, 0, &frame0) == 0);
    assert(frame_source_release(cache, frame0) == 0);
    assert(frame_source_acquire(cache, 1, &frame1) == 0);
    assert(frame_source_release(cache, frame1) == 0);

    /* Reutilizar 0 torna 1 o menos recentemente usado. */
    assert(frame_source_acquire(cache, 0, &hit0) == 0);
    assert(hit0 == frame0);
    assert(frame_source_release(cache, hit0) == 0);

    assert(frame_source_acquire(cache, 2, &frame2) == 0);
    assert(frame_source_release(cache, frame2) == 0);
    assert(cache_source_get_stats(cache, &stats) == 0);
    assert(stats.evictions == 1);
    assert(stats.entries == 2);

    /* 0 continua em cache; 1 foi removido pela politica LRU. */
    assert(frame_source_acquire(cache, 0, &hit0) == 0);
    assert(hit0 == frame0);
    assert(frame_source_release(cache, hit0) == 0);
    assert(frame_source_acquire(cache, 1, &frame1) == 0);
    assert(frame_source_release(cache, frame1) == 0);

    assert(cache_source_get_stats(cache, &stats) == 0);
    assert(stats.hits == 2);
    assert(stats.misses == 4);
    assert(stats.evictions == 2);
    frame_source_destroy(cache);
}

int main(void)
{
    CacheSourceStats stats;
    test_pinned_entries();
    test_lru_order();
    assert(cache_source_get_stats(NULL, &stats) < 0);
    puts("PASS: cache Hash/LRU, hit, miss, ordem LRU, eviction e protecao de frame emprestado.");
    return 0;
}
