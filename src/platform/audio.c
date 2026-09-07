#include "jarbris/audio.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>

#define JB_ASSET_PATH_MAX 512

static Mix_Chunk *sfx_chunks[SFX_COUNT];
static Mix_Music *music = NULL;
static bool audio_ok = false;

static const char *const kSfxFiles[SFX_COUNT] = {
    [SFX_MOVE] = "assets/sfx/move.wav",         [SFX_ROTATE] = "assets/sfx/rotate.wav",
    [SFX_LOCK] = "assets/sfx/lock.wav",         [SFX_LINE_CLEAR] = "assets/sfx/line_clear.wav",
    [SFX_QUAD] = "assets/sfx/quad.wav",         [SFX_HOLD] = "assets/sfx/hold.wav",
    [SFX_LEVEL_UP] = "assets/sfx/level_up.wav", [SFX_GAME_OVER] = "assets/sfx/game_over.wav",
};
/* .wav, não .ogg: gerado por tools/gen_audio.py (síntese, sem amostra de
 * terceiros) — não há codificador Ogg Vorbis disponível neste ambiente pra
 * produzir um .ogg de verdade. Mix_LoadMUS lê WAV como música sem problema. */
#define JB_MUSIC_PATH "assets/music/theme.wav"

/* Mesmo esquema de open_font_robust (render.c): CWD -> exe/../assets ->
 * exe/assets -> /usr/share/jarbris/<rel_path> (E13 T13.3/T13.7, pacote
 * .deb). Duplicado aqui de propósito — render.c e audio.c são módulos
 * independentes, e não vale criar um 3º módulo utilitário só pra 20 linhas
 * de resolução de caminho. Retorna NULL (sem escrever nada útil em `out`)
 * se não achar em nenhuma das 4. */
static char *resolve_asset_path(const char *rel_path, char *out, size_t out_size) {
    FILE *f = fopen(rel_path, "rb");
    if (f) {
        fclose(f);
        snprintf(out, out_size, "%s", rel_path);
        return out;
    }

    char *base = SDL_GetBasePath();
    if (base) {
        snprintf(out, out_size, "%s../%s", base, rel_path);
        f = fopen(out, "rb");
        if (f) {
            fclose(f);
            SDL_free(base);
            return out;
        }

        snprintf(out, out_size, "%s%s", base, rel_path);
        f = fopen(out, "rb");
        SDL_free(base);
        if (f) {
            fclose(f);
            return out;
        }
    }

    snprintf(out, out_size, "/usr/share/jarbris/%s", rel_path);
    f = fopen(out, "rb");
    if (f) {
        fclose(f);
        return out;
    }
    return NULL;
}

bool audio_init(void) {
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) != 0) {
        SDL_Log("Mix_OpenAudio: %s — áudio desligado nesta sessão", Mix_GetError());
        return false;
    }
    audio_ok = true;

    /* Nenhum arquivo de asset de verdade ainda (decisão do usuário — ver
     * HANDOFF.md/especificacoes-jarbris/E12-plano-tecnico.md): cada SFX/a
     * música que não existir só fica muda, sem crashar nem impedir o resto
     * do jogo. `SDL_Log` avisa 1x no boot, não a cada tentativa de tocar. */
    char path[JB_ASSET_PATH_MAX];
    for (int i = 0; i < SFX_COUNT; ++i) {
        char *resolved = resolve_asset_path(kSfxFiles[i], path, sizeof(path));
        sfx_chunks[i] = resolved ? Mix_LoadWAV(resolved) : NULL;
        if (!sfx_chunks[i])
            SDL_Log("audio: SFX '%s' não encontrado — toca em silêncio", kSfxFiles[i]);
    }

    char music_path[JB_ASSET_PATH_MAX];
    char *resolved_music = resolve_asset_path(JB_MUSIC_PATH, music_path, sizeof(music_path));
    music = resolved_music ? Mix_LoadMUS(resolved_music) : NULL;
    if (!music)
        SDL_Log("audio: trilha '%s' não encontrada — sem música nesta sessão", JB_MUSIC_PATH);

    return true;
}

void audio_shutdown(void) {
    for (int i = 0; i < SFX_COUNT; ++i) {
        if (sfx_chunks[i]) {
            Mix_FreeChunk(sfx_chunks[i]);
            sfx_chunks[i] = NULL;
        }
    }
    if (music) {
        Mix_FreeMusic(music);
        music = NULL;
    }
    if (audio_ok) {
        Mix_CloseAudio();
        audio_ok = false;
    }
}

void audio_play_sfx(SfxId id) {
    if (!audio_ok || id < 0 || id >= SFX_COUNT || !sfx_chunks[id])
        return;
    Mix_PlayChannel(-1, sfx_chunks[id], 0);
}

void audio_play_music(void) {
    if (!audio_ok || !music)
        return;
    Mix_PlayMusic(music, -1); /* loop infinito */
}

void audio_stop_music(void) {
    if (!audio_ok)
        return;
    Mix_HaltMusic();
}

static int clamp_volume(int v) {
    if (v < 0)
        return 0;
    if (v > MIX_MAX_VOLUME)
        return MIX_MAX_VOLUME;
    return v;
}

void audio_set_sfx_volume(int volume) {
    volume = clamp_volume(volume);
    for (int i = 0; i < SFX_COUNT; ++i)
        if (sfx_chunks[i])
            Mix_VolumeChunk(sfx_chunks[i], volume);
}

void audio_set_music_volume(int volume) {
    Mix_VolumeMusic(clamp_volume(volume));
}
