#ifndef BPLUS_SOURCE_H
#define BPLUS_SOURCE_H

#include "frame_source.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Abre uma arvore B+ ja existente e a adapta ao contrato FrameSource.
 * As chaves sao blocos sequenciais de 1024 bytes, em ordem de frame.
 * Nao cria arquivos ausentes. A fonte assume a propriedade dos recursos
 * internos e os libera em frame_source_destroy().
 */
FrameSource *bplus_source_create(const char *data_path, const char *root_path,
                                 size_t width, size_t height, size_t frame_count);

#ifdef __cplusplus
}
#endif

#endif /* BPLUS_SOURCE_H */
