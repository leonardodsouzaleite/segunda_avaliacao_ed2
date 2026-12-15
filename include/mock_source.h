#ifndef MOCK_SOURCE_H
#define MOCK_SOURCE_H

#include "frame_source.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Cria uma fonte deterministica de frames YUV420p para testes sem video real.
 * A fonte devolvida passa a ser propriedade do chamador.
 *
 * Cada acquire bem-sucedido retorna um buffer proprio, valido ate o release
 * correspondente. Liberar um frame nao invalida outros frames ainda emprestados.
 */
FrameSource *mock_source_create(size_t width, size_t height, size_t frame_count);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_SOURCE_H */
