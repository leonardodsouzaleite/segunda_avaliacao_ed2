#include "bplus_source.h"
#include "cache_source.h"

#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_CACHE_CAPACITY 3U
#define FNV_OFFSET UINT64_C(14695981039346656037)
#define FNV_PRIME UINT64_C(1099511628211)

static int parse_positive_size(const char *text, size_t *out_value)
{
    const unsigned char *cursor;
    char *end = NULL;
    uintmax_t value;

    if (text == NULL || text[0] == '\0' || out_value == NULL)
        return 0;
    for (cursor = (const unsigned char *)text; *cursor != '\0'; ++cursor) {
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9')
            return 0;
    }

    errno = 0;
    value = strtoumax(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || value == 0 ||
        value > (uintmax_t)SIZE_MAX)
        return 0;
    *out_value = (size_t)value;
    return 1;
}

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
        (void)fclose(file);
        return NULL;
    }
    if (fread(buffer, 1U, expected_size, file) != expected_size ||
        fgetc(file) != EOF) {
        free(buffer);
        (void)fclose(file);
        return NULL;
    }
    (void)fclose(file);
    return buffer;
}

int main(int argc, char **argv)
{
    const char *data_path;
    const char *root_path;
    const char *original_path;
    const char *extracted_path;
    size_t width;
    size_t height;
    size_t frame_count;
    size_t frame_size = 0;
    size_t total_size;
    size_t cache_capacity;
    size_t cache_start;
    uint8_t *original;
    uint8_t *extracted;
    FrameSource *source;
    FrameSource *bplus;
    CacheSourceStats cache_stats;
    uint64_t original_hash;
    uint64_t extracted_hash;
    uint64_t source_hash = FNV_OFFSET;
    size_t index;
    size_t expected_evictions;

    if (argc != 8) {
        fprintf(stderr,
                "Uso: %s <arvore.dat> <raiz.dat> <original.yuv> "
                "<extraido.yuv> <largura> <altura> <frames>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    data_path = argv[1];
    root_path = argv[2];
    original_path = argv[3];
    extracted_path = argv[4];
    if (!parse_positive_size(argv[5], &width) ||
        !parse_positive_size(argv[6], &height) ||
        !parse_positive_size(argv[7], &frame_count) ||
        frame_source_yuv420p_size(width, height, &frame_size) != 0 ||
        frame_count > SIZE_MAX / frame_size) {
        fprintf(stderr, "Erro: dimensoes, frames ou tamanho total invalidos.\n");
        return EXIT_FAILURE;
    }
    total_size = frame_size * frame_count;

    original = read_file(original_path, total_size);
    extracted = read_file(extracted_path, total_size);
    assert(original != NULL && extracted != NULL);
    assert(memcmp(original, extracted, total_size) == 0);
    original_hash = fnv1a_update(FNV_OFFSET, original, total_size);
    extracted_hash = fnv1a_update(FNV_OFFSET, extracted, total_size);
    assert(original_hash == extracted_hash);

    bplus = bplus_source_create(data_path, root_path, width, height, frame_count);
    assert(bplus != NULL);
    cache_capacity = frame_count < TEST_CACHE_CAPACITY
                         ? frame_count
                         : TEST_CACHE_CAPACITY;
    source = cache_source_create(bplus, cache_capacity);
    assert(source != NULL);
    assert(source->frame_count == frame_count);
    assert(source->frame_size == frame_size);

    for (index = 0; index < frame_count; ++index) {
        const uint8_t *frame = NULL;
        assert(frame_source_acquire(source, index, &frame) == 0);
        assert(memcmp(frame, original + index * frame_size, frame_size) == 0);
        source_hash = fnv1a_update(source_hash, frame, frame_size);
        assert(frame_source_release(source, frame) == 0);
    }
    assert(source_hash == original_hash);

    /* Rele os ultimos frames, que permanecem no cache de capacidade limitada. */
    cache_start = frame_count - cache_capacity;
    for (index = cache_start; index < frame_count; ++index) {
        const uint8_t *frame = NULL;
        assert(frame_source_acquire(source, index, &frame) == 0);
        assert(memcmp(frame, original + index * frame_size, frame_size) == 0);
        assert(frame_source_release(source, frame) == 0);
    }

    assert(cache_source_get_stats(source, &cache_stats) == 0);
    expected_evictions = frame_count > cache_capacity
                             ? frame_count - cache_capacity
                             : 0U;
    assert(cache_stats.hits == cache_capacity);
    assert(cache_stats.misses == frame_count);
    assert(cache_stats.evictions == expected_evictions);
    assert(cache_stats.entries == cache_capacity);
    assert(cache_stats.capacity == cache_capacity);
    frame_source_destroy(source);

    printf("PASS: original, extracao A2, leitura A1 e cache sao identicos.\n");
    printf("Cache B+: %zu hits | %zu misses | %zu evictions | capacidade %zu\n",
           cache_stats.hits, cache_stats.misses, cache_stats.evictions,
           cache_stats.capacity);
    printf("FNV-1a 64-bit: %016" PRIx64 "\n", original_hash);
    printf("Frames: %zu | Resolucao: %zux%zu | Bytes totais: %zu\n",
           frame_count, width, height, total_size);

    free(original);
    free(extracted);
    return EXIT_SUCCESS;
}
