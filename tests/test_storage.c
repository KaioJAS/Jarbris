/* test_storage — E11 T11.6: scores.dat e settings.ini, round-trip e
 * tolerância a arquivo ausente/corrompido. Redireciona pra um diretório
 * temporário via XDG_DATA_HOME (setado antes de qualquer chamada) — nunca
 * toca no `~/.local/share/jarbris` de verdade de quem roda `ctest`. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jarbris/config.h"
#include "jarbris/storage.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

int main(void) {
    char tmpl[] = "/tmp/jarbris_test_storage_XXXXXX";
    char *dir = mkdtemp(tmpl);
    if (!dir) {
        puts("FAIL: mkdtemp falhou, não deu pra isolar o teste do ~/.local/share real");
        return 1;
    }
    setenv("XDG_DATA_HOME", dir, 1);

    /* T7 — arquivo inexistente => count 0, sem crash */
    {
        HighScore scores[JB_MAX_SCORES];
        int count = -1;
        bool ok = storage_load_scores(scores, JB_MAX_SCORES, &count);
        CHECK(ok, "T7 load sem arquivo retorna true");
        CHECK(count == 0, "T7 load sem arquivo: count 0");
    }

    /* T6 — save/load de score: round-trip idêntico */
    {
        HighScore s = {0};
        snprintf(s.name, sizeof(s.name), "KAIO");
        s.score = 12345;
        s.level = 7;
        s.lines = 42;
        snprintf(s.date, sizeof(s.date), "2026-09-05");
        CHECK(storage_save_score(&s), "T6 save retorna true");

        HighScore loaded[JB_MAX_SCORES];
        int count = 0;
        CHECK(storage_load_scores(loaded, JB_MAX_SCORES, &count), "T6 load retorna true");
        CHECK(count == 1, "T6 count 1 após 1 save");
        CHECK(strcmp(loaded[0].name, "KAIO") == 0, "T6 nome idêntico");
        CHECK(loaded[0].score == 12345, "T6 score idêntico");
        CHECK(loaded[0].level == 7, "T6 level idêntico");
        CHECK(loaded[0].lines == 42, "T6 lines idêntico");
        CHECK(strcmp(loaded[0].date, "2026-09-05") == 0, "T6 date idêntico");
    }

    /* T9 — top 10 mantém ordem e descarta o 11º. Continua do estado acima
     * (1 score já salvo, 12345) e soma mais 10, totalizando 11. */
    {
        for (int i = 0; i < 10; ++i) {
            HighScore s = {0};
            snprintf(s.name, sizeof(s.name), "P%d", i);
            s.score = 1000 + i; /* todos < 12345, crescentes entre si */
            s.level = 1;
            s.lines = 0;
            snprintf(s.date, sizeof(s.date), "2026-01-01");
            storage_save_score(&s);
        }
        HighScore loaded[JB_MAX_SCORES];
        int count = 0;
        storage_load_scores(loaded, JB_MAX_SCORES, &count);
        CHECK(count == JB_MAX_SCORES, "T9 top 10 mantido, 11º descartado");
        CHECK(loaded[0].score == 12345, "T9 maior score fica em primeiro");
        bool descending = true;
        for (int i = 1; i < count; ++i)
            if (loaded[i].score > loaded[i - 1].score)
                descending = false;
        CHECK(descending, "T9 ordem decrescente por score preservada");
    }

    /* T8 — arquivo de scores com lixo => defaults (count 0), sem crash */
    {
        char path[512];
        snprintf(path, sizeof(path), "%s/jarbris/scores.dat", dir);
        FILE *f = fopen(path, "w");
        CHECK(f != NULL, "T8 consegue abrir scores.dat pra sujar");
        if (f) {
            fputs("isso nao eh um score valido de jeito nenhum!!!\n", f);
            fputs("nem|isso|tem|campos\n", f); /* só 4 campos, precisa de 5 */
            fclose(f);
        }
        HighScore loaded[JB_MAX_SCORES];
        int count = -1;
        bool ok = storage_load_scores(loaded, JB_MAX_SCORES, &count);
        CHECK(ok, "T8 load com lixo não retorna erro");
        CHECK(count == 0, "T8 linhas malformadas são todas puladas");
    }

    /* T10 — settings round-trip preservando remapeamento */
    {
        Settings s = {0};
        s.das_frames = 6;
        s.arr_frames = 0;
        s.keymap[ACT_LEFT][0] = 80;
        s.keymap[ACT_HOLD][0] = 6;
        s.keymap[ACT_HOLD][1] = 225;
        s.sfx_volume = 64;
        s.music_volume = 40;
        CHECK(storage_save_settings(&s), "T10 save settings retorna true");

        Settings loaded = {0};
        CHECK(storage_load_settings(&loaded), "T10 load settings retorna true");
        CHECK(loaded.das_frames == 6, "T10 das_frames idêntico");
        CHECK(loaded.arr_frames == 0, "T10 arr_frames idêntico (0 = instantâneo, A10.7)");
        CHECK(loaded.keymap[ACT_LEFT][0] == 80, "T10 remapeamento de ACT_LEFT idêntico");
        CHECK(loaded.keymap[ACT_HOLD][0] == 6 && loaded.keymap[ACT_HOLD][1] == 225,
              "T10 remapeamento de ACT_HOLD (2 scancodes) idêntico");
        CHECK(loaded.sfx_volume == 64 && loaded.music_volume == 40,
              "E12 T12.7/A12.8: volumes de SFX/música idênticos após round-trip");
    }

    /* Settings corrompidos: valores fora da faixa caem no default — mesmo
     * espírito de A11.8, aplicado aos settings além dos scores. */
    {
        char path[512];
        snprintf(path, sizeof(path), "%s/jarbris/settings.ini", dir);
        FILE *f = fopen(path, "w");
        CHECK(f != NULL, "consegue abrir settings.ini pra sujar");
        if (f) {
            fputs("das_frames=9999\n", f);
            fputs("linha sem sinal de igual\n", f);
            fputs("arr_frames=-5\n", f);
            fputs("sfx_volume=99999\n", f);
            fputs("music_volume=-3\n", f);
            fclose(f);
        }
        Settings loaded = {0};
        bool ok = storage_load_settings(&loaded);
        CHECK(ok, "load settings corrompido não retorna erro");
        CHECK(loaded.das_frames == JB_DAS_FRAMES, "das_frames fora da faixa cai no default");
        CHECK(loaded.arr_frames == JB_ARR_FRAMES, "arr_frames fora da faixa cai no default");
        CHECK(loaded.sfx_volume == JB_DEFAULT_SFX_VOLUME,
              "E12 T12.7: sfx_volume fora da faixa cai no default");
        CHECK(loaded.music_volume == JB_DEFAULT_MUSIC_VOLUME,
              "E12 T12.7: music_volume fora da faixa cai no default");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
