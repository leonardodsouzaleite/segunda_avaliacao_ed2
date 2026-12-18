#include "bplus_source.h"
#include "cache_source.h"

#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_WIDTH 64U
#define TEST_HEIGHT 48U
#define TEST_FRAMES 3U
#define FNV_OFFSET UINT64_C(14695981039346656037)
#define FNV_PRIME UINT64_C(1099511628211)

static uint64_t fnv1a_update(uint64_t hash, const uint8_t *bytes, size_t length)
{
    size_t i;
    for (i = 0; i < length; ++i) {
        hash ^= bytes[i];
        hash *= FNV_PRIME;
    }
    return hash;
}

static uint8_t *read_file(const char *path, size_t expected_size)
{
    FILE *file = fopen(path, "rb");
    uint8_t *buffer;
    if (file == NULL)
        return NULL;
    buffer = (uint8_t *)malloc(expected_size);
    if (buffer == NULL) {
        fclose(file);
        return NULL;
    }
    if (fread(buffer, 1U, expected_size, file) != expected_size ||
        fgetc(file) != EOF) {
        free(buffer);
        fclose(file);
        return NULL;
    }
    fclose(file);
    return buffer;
}

int main(int argc, char **argv)
{
    const char *data_path;
    const char *root_path;
    const char *original_path;
    const char *extracted_path;
    const size_t frame_size = TEST_WIDTH * TEST_HEIGHT * 3U / 2U;
    const size_t total_size = frame_size * TEST_FRAMES;
    uint8_t *original;
    uint8_t *extracted;
    FrameSource *source;
    FrameSource *bplus;
    CacheSourceStats cache_stats;
    uint64_t original_hash;
    uint64_t extracted_hash;
    uint64_t source_hash = FNV_OFFSET;
    size_t index;

    if (argc != 5) {
        fprintf(stderr, "Uso: %s <arvore.dat> <raiz.dat> <original.yuv> <extraido.yuv>\n", argv[0]);
        return EXIT_FAILURE;
    }
    data_path = argv[1];
    root_path = argv[2];
    original_path = argv[3];
    extracted_path = argv[4];

    original = read_file(original_path, total_size);
    extracted = read_file(extracted_path, total_size);
    assert(original != NULL && extracted != NULL);
    assert(memcmp(original, extracted, total_size) == 0);
    original_hash = fnv1a_update(FNV_OFFSET, original, total_size);
    extracted_hash = fnv1a_update(FNV_OFFSET, extracted, total_size);
    assert(original_hash == extracted_hash);

    bplus = bplus_source_create(data_path, root_path, TEST_WIDTH, TEST_HEIGHT, TEST_FRAMES);
    assert(bplus != NULL);
    source = cache_source_create(bplus, TEST_FRAMES);
    assert(source != NULL);
    assert(source->frame_count == TEST_FRAMES);
    assert(source->frame_size == frame_size);
    for (index = 0; index < TEST_FRAMES; ++index) {
        const uint8_t *frame = NULL;
        assert(frame_source_acquire(source, index, &frame) == 0);
        assert(memcmp(frame, original + index * frame_size, frame_size) == 0);
        source_hash = fnv1a_update(source_hash, frame, frame_size);
        assert(frame_source_release(source, frame) == 0);
    }
    assert(source_hash == original_hash);

    /* A segunda leitura dos mesmos frames deve ser atendida pelo cache. */
    for (index = 0; index < TEST_FRAMES; ++index) {
        const uint8_t *frame = NULL;
        assert(frame_source_acquire(source, index, &frame) == 0);
        assert(memcmp(frame, original + index * frame_size, frame_size) == 0);
        assert(frame_source_release(source, frame) == 0);
    }
    assert(cache_source_get_stats(source, &cache_stats) == 0);
    assert(cache_stats.hits == TEST_FRAMES);
    assert(cache_stats.misses == TEST_FRAMES);
    assert(cache_stats.evictions == 0);
    assert(cache_stats.entries == TEST_FRAMES);
    assert(cache_stats.capacity == TEST_FRAMES);
    frame_source_destroy(source);

    printf("PASS: original, extracao A2, leitura A1 e cache sao identicos.\n");
    printf("Cache B+: %zu hits | %zu misses | %zu evictions\n",
           cache_stats.hits, cache_stats.misses, cache_stats.evictions);
    printf("FNV-1a 64-bit: %016" PRIx64 "\n", original_hash);
    printf("Frames: %u | Resolucao: %ux%u | Bytes totais: %zu\n",
           TEST_FRAMES, TEST_WIDTH, TEST_HEIGHT, total_size);
    free(original);
    free(extracted);
    return EXIT_SUCCESS;
}
