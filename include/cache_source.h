#ifndef CACHE_SOURCE_H
#define CACHE_SOURCE_H

#include "frame_source.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    size_t hits;
    size_t misses;
    size_t evictions;
    size_t entries;
    size_t capacity;
} CacheSourceStats;

/*
 * Cria um decorator Hash + LRU sobre inner.
 * Em sucesso, cache assume a propriedade de inner e o destrói ao ser destruído.
 * Em falha, a propriedade de inner continua com o chamador.
 * Todos os frames emprestados devem ser devolvidos antes de destruir o cache.
 */
FrameSource *cache_source_create(FrameSource *inner, size_t capacity);

/* Consulta contadores para testes/diagnostico; source deve ser um cache_source. */
int cache_source_get_stats(const FrameSource *source, CacheSourceStats *out_stats);

#ifdef __cplusplus
}
#endif

#endif /* CACHE_SOURCE_H */
