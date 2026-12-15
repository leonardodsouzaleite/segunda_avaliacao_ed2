#ifndef FILTERS_H
#define FILTERS_H

/*
 * Filtros puros para frames YUV420p planar (Y, U e V em sequencia).
 * A entrada e somente leitura; toda saida e escrita em buffer separado para
 * nao modificar frames que possam estar emprestados de uma fonte/cache.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FILT_SEPIA_U_SHIFT 20
#define FILT_SEPIA_V_SHIFT 35

/* Calcula o tamanho de um frame YUV420p; dimensoes devem ser positivas e pares. */
int filt_frame_size(size_t width, size_t height, size_t *out_size);

/*
 * Todas as funcoes abaixo exigem src e dst validos, nao sobrepostos, e
 * buffer_size >= width * height * 3 / 2. Retornam 0 em sucesso e < 0 em erro.
 *
 * grayscale: preserva Y e neutraliza a crominancia (U = V = 128).
 * negative: inverte somente a luminancia (Y' = 255 - Y); copia U e V.
 * contrast: aplica em Y: clamp((Y - 128) * factor + 128); copia U e V.
 *           factor deve ser maior que zero; 1.0 preserva a luminancia.
 * sepia: preserva Y e aquece a crominancia subtraindo 20 de U e somando 35
 *        a V, com saturacao em [0, 255].
 *
 * Nenhuma funcao altera src. O chamador e responsavel por alocar e reutilizar
 * dst; o modulo nao assume ownership dos buffers.
 */
int filt_grayscale_yuv420p(const uint8_t *src,
                           uint8_t *dst,
                           size_t buffer_size,
                           size_t width,
                           size_t height);

int filt_negative_yuv420p(const uint8_t *src,
                          uint8_t *dst,
                          size_t buffer_size,
                          size_t width,
                          size_t height);

int filt_contrast_yuv420p(const uint8_t *src,
                          uint8_t *dst,
                          size_t buffer_size,
                          size_t width,
                          size_t height,
                          float factor);

int filt_sepia_yuv420p(const uint8_t *src,
                       uint8_t *dst,
                       size_t buffer_size,
                       size_t width,
                       size_t height);

#ifdef __cplusplus
}
#endif

#endif /* FILTERS_H */
