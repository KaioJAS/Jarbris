#ifndef JARBRIS_STORAGE_H
#define JARBRIS_STORAGE_H

#include <stdbool.h>

#include "jarbris/config.h"
#include "jarbris/input.h"

/* Camada de plataforma (E11 T11.6) — mas SEM SDL: só `fopen`/`stat`/`getenv`
 * de libc, então testável por `ctest` puro (test_storage.c), do mesmo jeito
 * que os módulos de src/core/. Formato: texto simples, uma entrada por
 * linha (legível/versionável/depurável — docs/00 §11). Local:
 * `$XDG_DATA_HOME/jarbris/` ou `~/.local/share/jarbris/` se a env var não
 * estiver setada. Arquivo ausente ou corrompido NUNCA crasha — cai nos
 * defaults (A11.8). */

#define JB_SCORE_NAME_LEN 24
#define JB_SCORE_DATE_LEN 11 /* "AAAA-MM-DD" + '\0' */
#define JB_MAX_SCORES 10

typedef struct {
    char name[JB_SCORE_NAME_LEN];
    int score;
    int level;
    int lines;
    char date[JB_SCORE_DATE_LEN];
} HighScore;

/* `keymap[a][k]` guarda o mesmo valor que um `SDL_Scancode` teria, como
 * `int` puro — storage.h não pode depender de SDL. 0 (SDL_SCANCODE_UNKNOWN)
 * marca slot vazio, mesma convenção de `kKeymap` em input.c. */
typedef struct {
    int das_frames;
    int arr_frames;
    int keymap[ACT_COUNT][JB_KEYMAP_SLOTS];
    int sfx_volume;   /* 0..JB_VOLUME_MAX (E12 T12.7/A12.8) */
    int music_volume; /* 0..JB_VOLUME_MAX                    */
} Settings;

/* Preenche `out` com até `max` recordes (ordem decrescente de score) e
 * `*count` com quantos foram lidos. Arquivo ausente ou ilegível: `*count` =
 * 0, retorna true mesmo assim (não é um erro do ponto de vista do jogo —
 * A11.7/T7). Só retorna false se `out`/`count` forem NULL. */
bool storage_load_scores(HighScore out[], int max, int *count);

/* Insere `s` entre os recordes existentes, reordena por score decrescente e
 * mantém só os JB_MAX_SCORES melhores (T11.6 "top 10"). Retorna false só se
 * não conseguir escrever o arquivo (disco cheio, permissão, etc.) — nesse
 * caso o recorde simplesmente não persiste, o jogo continua. */
bool storage_save_score(const HighScore *s);

/* Preenche `out` com os settings salvos, ou com o mapa de teclas padrão e
 * DAS/ARR padrão (JB_DAS_FRAMES/JB_ARR_FRAMES) se o arquivo não existir ou
 * estiver corrompido (A11.8, mesmo contrato de storage_load_scores).
 * Sempre retorna true. */
bool storage_load_settings(Settings *out);

/* Persiste `s`. Retorna false só em falha de escrita. */
bool storage_save_settings(const Settings *s);

#endif /* JARBRIS_STORAGE_H */
