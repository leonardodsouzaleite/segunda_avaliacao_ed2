#ifndef PLAYBACK_H
#define PLAYBACK_H

/*
 * Maquina de estados do playback, sem dependencia de SDL ou de uma fonte
 * concreta. A camada de interface mede o tempo decorrido e chama pb_update.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PB_DEFAULT_FPS 30U

typedef struct {
    /*
     * Os campos ficam visiveis para permitir alocacao em pilha, mas devem ser
     * tratados como privados: altere o estado somente pelas funcoes pb_*.
     */
    size_t frame_count;
    size_t current_frame;
    uint32_t fps;
    uint64_t elapsed_units; /* Acumula milissegundos * fps; 1000 unidades/frame. */
    bool playing;
    bool reverse;
} PlaybackController;

/* Inicializa no frame 0, em reproducao, com fps informado. frame_count > 0. */
int pb_init(PlaybackController *controller,
            size_t frame_count,
            uint32_t fps);

/* Controles de reproducao. */
int pb_play(PlaybackController *controller);
int pb_pause(PlaybackController *controller);
int pb_toggle(PlaybackController *controller);
int pb_set_reverse(PlaybackController *controller, bool reverse);
int pb_set_fps(PlaybackController *controller, uint32_t fps);

/*
 * Navegacao: seek usa indice zero-based e exige indice < frame_count.
 * step aceita deslocamento positivo ou negativo e faz wrap nos limites.
 */
int pb_seek(PlaybackController *controller, size_t frame_index);
int pb_step(PlaybackController *controller, int64_t frame_delta);

/*
 * Atualiza a maquina com o tempo decorrido desde a ultima atualizacao.
 * Avanca ou retrocede conforme playing/reverse, preserva a fracao de frame
 * entre chamadas e faz wrap do ultimo para o primeiro frame (e vice-versa).
 */
int pb_update(PlaybackController *controller, uint32_t elapsed_ms);

/* Leitura do indice atual sem permitir alteracao acidental do estado. */
int pb_get_frame_index(const PlaybackController *controller,
                       size_t *out_frame_index);

#ifdef __cplusplus
}
#endif

#endif /* PLAYBACK_H */
