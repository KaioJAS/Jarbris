#ifndef JARBRIS_AUDIO_H
#define JARBRIS_AUDIO_H

#include <stdbool.h>

/* Camada de plataforma (SDL2_mixer, E12 T12.7). Fora de src/core/ por design
 * (docs/01 §1) — main.c é quem chama isso, nunca game.c/jarbris_core.
 *
 * Sem asset de áudio de verdade ainda (ver especificacoes-jarbris/
 * E12-plano-tecnico.md / HANDOFF.md — decisão do usuário: só a integração,
 * os arquivos entram depois). `audio_init` tenta carregar cada som de
 * `assets/sfx/<nome>.wav` e a trilha de `assets/music/theme.ogg`; se um
 * arquivo não existir, audio_play_* correspondente vira no-op silencioso —
 * nunca falha, nunca crasha por asset ausente, mesmo padrão de
 * `open_font_robust` em render.c pro HUD. */

typedef enum {
    SFX_MOVE,
    SFX_ROTATE,
    SFX_LOCK,
    SFX_LINE_CLEAR,
    SFX_QUAD,
    SFX_HOLD,
    SFX_LEVEL_UP,
    SFX_GAME_OVER,
    SFX_COUNT
} SfxId;

/* Abre o dispositivo de áudio e tenta carregar todo SFX + a trilha. Retorna
 * false só se `Mix_OpenAudio` falhar (sem dispositivo de áudio no sistema,
 * por exemplo) — SFX/música individualmente ausentes NÃO fazem isso
 * retornar false, só ficam mudos. Chamar 1x, depois de SDL_Init. */
bool audio_init(void);

void audio_shutdown(void);

/* Toca `id` no canal livre mais próximo (SDL2_mixer gerencia isso sozinho).
 * No-op se o SFX não carregou (arquivo ausente) ou se `audio_init` falhou. */
void audio_play_sfx(SfxId id);

/* Trilha em loop infinito. No-op se o arquivo de música não carregou. */
void audio_play_music(void);
void audio_stop_music(void);

/* 0..128 (MIX_MAX_VOLUME nativo do SDL2_mixer) — T12.7/A12.8: volumes
 * independentes de música e SFX. Valores fora da faixa são clampados. */
void audio_set_sfx_volume(int volume);
void audio_set_music_volume(int volume);

#endif /* JARBRIS_AUDIO_H */
