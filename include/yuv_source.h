#ifndef YUV_SOURCE_H
#define YUV_SOURCE_H

#include "frame_source.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Abre um arquivo YUV420p bruto como uma fonte de frames.
 * O tamanho do arquivo deve corresponder exatamente a frame_count frames
 * com as dimensoes informadas.
 */
FrameSource *yuv_source_create(const char *path, size_t width,
                               size_t height, size_t frame_count);

#ifdef __cplusplus
}
#endif

#endif /* YUV_SOURCE_H */
