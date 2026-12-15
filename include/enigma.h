#ifndef ENIGMA_H
#define ENIGMA_H

/*
 * Gerencia duas pistas visuais sobre frames especificos e a validacao da senha.
 * A composicao gera outro buffer: o frame original nunca e modificado.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ENIGMA_CLUE_COUNT 2

typedef struct Enigma Enigma;

/*
 * Descricao de uma imagem de pista em YUV420p planar.
 * pixels deve apontar para width * height * 3 / 2 bytes.
 * x, y, width e height devem ser pares para manter o alinhamento 4:2:0.
 */
typedef struct {
    size_t frame_index;       /* Frame zero-based onde a pista aparece. */
    size_t x;
    size_t y;
    size_t width;
    size_t height;
    const uint8_t *pixels;    /* Dados emprestados durante enigma_create. */
    size_t data_size;
} EnigmaClue;

/*
 * Cria o enigma para video YUV420p. As duas imagens e a senha sao copiadas
 * internamente; o chamador continua dono dos dados enviados e pode libera-los
 * depois que a funcao retornar com sucesso.
 *
 * frame_count deve ser positivo. Cada pista precisa caber no video, ter
 * dimensoes pares, frame_index valido e data_size exato para seu YUV420p.
 */
int enigma_create(Enigma **out_enigma,
                  size_t frame_width,
                  size_t frame_height,
                  size_t frame_count,
                  const EnigmaClue clues[ENIGMA_CLUE_COUNT],
                  const char *password);

/*
 * Copia src para dst e sobrepoe, de forma opaca, as pistas cujo frame_index
 * corresponde ao frame solicitado. src e dst devem ser buffers distintos e
 * nao sobrepostos; buffer_size deve comportar um frame completo.
 */
int enigma_apply(const Enigma *enigma,
                 size_t frame_index,
                 const uint8_t *src,
                 uint8_t *dst,
                 size_t buffer_size);

/*
 * Compara a tentativa com a senha (sensivel a maiusculas/minusculas).
 * Retorna 0 se a comparacao foi realizada e escreve 1 em *out_matches quando
 * correta, ou 0 quando incorreta. Retorna valor negativo em erro.
 */
int enigma_validate_password(const Enigma *enigma,
                             const char *attempt,
                             int *out_matches);

/* Libera imagens e senha copiadas internamente. Aceita NULL. */
void enigma_destroy(Enigma *enigma);

#ifdef __cplusplus
}
#endif

#endif /* ENIGMA_H */
