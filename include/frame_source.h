#ifndef FRAME_SOURCE_H
#define FRAME_SOURCE_H

/*
 * Contrato comum para fontes de frames YUV420p.
 *
 * A fonte pode ser um mock, uma arvore B+ ou um decorator de cache. O player
 * conhece somente esta interface; detalhes de armazenamento ficam em impl.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FRAME_SOURCE_UNKNOWN_COUNT SIZE_MAX

typedef struct FrameSource FrameSource;

typedef struct {
    /*
     * Em sucesso, escreve em *out_frame um frame completo e somente leitura.
     * O ponteiro fica emprestado ate a chamada correspondente a release.
     * Retorna 0 em sucesso e valor negativo em erro.
     */
    int (*acquire)(FrameSource *source,
                   size_t frame_index,
                   const uint8_t **out_frame);

    /*
     * Devolve o frame emprestado por acquire. Cada acquire bem-sucedido deve
     * ter exatamente um release correspondente.
     */
    int (*release)(FrameSource *source, const uint8_t *frame);

    /*
     * Libera impl e o proprio objeto FrameSource. Deve aceitar os recursos
     * parciais criados durante uma inicializacao que falhou.
     */
    void (*destroy)(FrameSource *source);
} FrameSourceOps;

struct FrameSource {
    void *impl;                 /* Estado privado da implementacao concreta. */
    const FrameSourceOps *ops;  /* Operacoes implementadas pela fonte. */
    size_t width;               /* Largura do frame, em pixels. */
    size_t height;              /* Altura do frame, em pixels. */
    size_t frame_count;         /* SIZE_MAX quando a quantidade e desconhecida. */
    size_t frame_size;          /* Bytes por frame YUV420p completo. */
};

/*
 * Calcula width * height * 3 / 2 para YUV420p planar.
 * Dimensoes precisam ser positivas e pares; retorna 0 ou valor negativo.
 */
static inline int frame_source_yuv420p_size(size_t width,
                                             size_t height,
                                             size_t *out_size)
{
    size_t y_size;

    if (out_size == NULL)
        return -1;

    *out_size = 0;

    if (width == 0 || height == 0 ||
        (width % 2) != 0 || (height % 2) != 0)
        return -1;

    if (width > SIZE_MAX / height)
        return -1;

    y_size = width * height;
    if (y_size > SIZE_MAX - (y_size / 2))
        return -1;

    *out_size = y_size + (y_size / 2);
    return 0;
}

/*
 * Adquire o frame de indice zero-based. Em caso de erro, *out_frame fica NULL.
 * Se frame_count for FRAME_SOURCE_UNKNOWN_COUNT, o limite e validado pela
 * propria implementacao.
 */
static inline int frame_source_acquire(FrameSource *source,
                                       size_t frame_index,
                                       const uint8_t **out_frame)
{
    int status;

    if (out_frame == NULL)
        return -1;

    *out_frame = NULL;

    if (source == NULL || source->ops == NULL ||
        source->ops->acquire == NULL)
        return -1;

    if (source->frame_count != FRAME_SOURCE_UNKNOWN_COUNT &&
        frame_index >= source->frame_count)
        return -1;

    status = source->ops->acquire(source, frame_index, out_frame);
    if (status != 0) {
        *out_frame = NULL;
        return status < 0 ? status : -1;
    }

    if (*out_frame == NULL)
        return -1;

    return 0;
}

/* Devolve ao dono o ponteiro recebido em frame_source_acquire. */
static inline int frame_source_release(FrameSource *source,
                                       const uint8_t *frame)
{
    if (source == NULL || frame == NULL || source->ops == NULL ||
        source->ops->release == NULL)
        return -1;

    return source->ops->release(source, frame);
}

/*
 * Destroi a fonte. O callback destroy e responsavel por liberar impl e source.
 * Passar NULL e permitido.
 */
static inline void frame_source_destroy(FrameSource *source)
{
    if (source == NULL)
        return;

    if (source->ops != NULL && source->ops->destroy != NULL)
        source->ops->destroy(source);
}

#ifdef __cplusplus
}
#endif

#endif /* FRAME_SOURCE_H */
