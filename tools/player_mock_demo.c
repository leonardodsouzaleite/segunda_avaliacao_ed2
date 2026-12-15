#include "mock_source.h"
#include "playback.h"

#include <stdio.h>

/* A interface SDL e separada da montagem das dependencias do player. */
int player_app_run(FrameSource *source, PlaybackController *playback);

int main(void)
{
    const size_t width = 640;
    const size_t height = 360;
    const size_t frame_count = 180;
    FrameSource *source = mock_source_create(width, height, frame_count);
    PlaybackController playback;
    int result;

    if (source == NULL) {
        fprintf(stderr, "Nao foi possivel criar a fonte de frames sinteticos.\n");
        return 1;
    }

    if (pb_init(&playback, frame_count, PB_DEFAULT_FPS) != 0) {
        fprintf(stderr, "Nao foi possivel inicializar o playback.\n");
        frame_source_destroy(source);
        return 1;
    }

    puts("Player sintetico iniciado. Feche a janela para sair.");
    result = player_app_run(source, &playback);
    frame_source_destroy(source);
    return result == 0 ? 0 : 1;
}
