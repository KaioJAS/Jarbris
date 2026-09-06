#include "jarbris/storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "jarbris/config.h"

/* Nomes estáveis de Action pro arquivo de settings — independentes da
 * enumeração numérica (que pode ganhar valores novos sem quebrar arquivos
 * antigos, já que a leitura casa por nome, não por índice). Precisa
 * acompanhar `Action` em input.h manualmente; não há como gerar isso em
 * tempo de compilação sem X-macros, e o projeto não usa esse padrão em
 * nenhum outro lugar. */
static const char *const kActionNames[ACT_COUNT] = {
    [ACT_LEFT] = "LEFT",           [ACT_RIGHT] = "RIGHT",   [ACT_SOFT_DROP] = "SOFT_DROP",
    [ACT_HARD_DROP] = "HARD_DROP", [ACT_ROT_CW] = "ROT_CW", [ACT_ROT_CCW] = "ROT_CCW",
    [ACT_ROT_180] = "ROT_180",     [ACT_HOLD] = "HOLD",     [ACT_PAUSE] = "PAUSE",
    [ACT_RESTART] = "RESTART",
};

/* Cria cada segmento de `path` que ainda não existe (equivalente a
 * `mkdir -p`). POSIX puro — sem dependência de SDL. */
static bool ensure_dir_recursive(const char *path) {
    char tmp[400];
    size_t len = strlen(path);
    if (len == 0 || len >= sizeof(tmp))
        return false;
    memcpy(tmp, path, len + 1);
    if (tmp[len - 1] == '/')
        tmp[len - 1] = '\0';

    for (char *p = tmp + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755); /* ignora erro aqui — EEXIST é o caso comum */
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
        return false;

    struct stat st;
    return stat(tmp, &st) == 0 && S_ISDIR(st.st_mode);
}

/* `$XDG_DATA_HOME/jarbris` ou `~/.local/share/jarbris` (docs/00 §11), criado
 * se ainda não existir. false só se nem XDG_DATA_HOME nem HOME estiverem
 * setados, ou se a criação do diretório falhar (permissão, etc.). */
static bool data_dir(char *out, size_t out_size) {
    const char *xdg = getenv("XDG_DATA_HOME");
    if (xdg && *xdg) {
        snprintf(out, out_size, "%s/jarbris", xdg);
    } else {
        const char *home = getenv("HOME");
        if (!home || !*home)
            return false;
        snprintf(out, out_size, "%s/.local/share/jarbris", home);
    }
    return ensure_dir_recursive(out);
}

/* Troca '|' e '\n' por '_' — o formato de scores.dat usa '|' como
 * separador; sem isso um nome de jogador malicioso/estranho corromperia a
 * linha do próximo load. */
static void sanitize_field(char *s) {
    for (; *s; ++s)
        if (*s == '|' || *s == '\n')
            *s = '_';
}

bool storage_load_scores(HighScore out[], int max, int *count) {
    if (!out || !count)
        return false;
    *count = 0;

    char dir[400];
    if (!data_dir(dir, sizeof(dir)))
        return true; /* sem HOME/XDG: trata como "sem recordes ainda" */

    char path[512];
    snprintf(path, sizeof(path), "%s/scores.dat", dir);

    FILE *f = fopen(path, "r");
    if (!f)
        return true; /* T7: arquivo ausente => count 0, sem erro */

    char line[256];
    while (*count < max && fgets(line, sizeof(line), f)) {
        char *nl = strchr(line, '\n');
        if (nl)
            *nl = '\0';

        char *save = NULL;
        char *tok_name = strtok_r(line, "|", &save);
        char *tok_score = strtok_r(NULL, "|", &save);
        char *tok_level = strtok_r(NULL, "|", &save);
        char *tok_lines = strtok_r(NULL, "|", &save);
        char *tok_date = strtok_r(NULL, "|", &save);
        if (!tok_name || !tok_score || !tok_level || !tok_lines || !tok_date)
            continue; /* T8: linha malformada — pula, não crasha */

        HighScore hs = {0};
        snprintf(hs.name, sizeof(hs.name), "%s", tok_name);
        hs.score = atoi(tok_score);
        hs.level = atoi(tok_level);
        hs.lines = atoi(tok_lines);
        snprintf(hs.date, sizeof(hs.date), "%s", tok_date);
        out[(*count)++] = hs;
    }
    fclose(f);
    return true;
}

static int cmp_score_desc(const void *a, const void *b) {
    const HighScore *ha = a, *hb = b;
    return hb->score - ha->score;
}

bool storage_save_score(const HighScore *s) {
    if (!s)
        return false;

    HighScore scores[JB_MAX_SCORES + 1];
    int count = 0;
    storage_load_scores(scores, JB_MAX_SCORES, &count);

    scores[count] = *s;
    sanitize_field(scores[count].name);
    sanitize_field(scores[count].date);
    count++;

    qsort(scores, (size_t)count, sizeof(HighScore), cmp_score_desc);
    if (count > JB_MAX_SCORES) /* T9: top 10 mantém ordem, descarta o 11º */
        count = JB_MAX_SCORES;

    char dir[400];
    if (!data_dir(dir, sizeof(dir)))
        return false;
    char path[512];
    snprintf(path, sizeof(path), "%s/scores.dat", dir);

    FILE *f = fopen(path, "w");
    if (!f)
        return false;
    for (int i = 0; i < count; ++i)
        fprintf(f, "%s|%d|%d|%d|%s\n", scores[i].name, scores[i].score, scores[i].level,
                scores[i].lines, scores[i].date);
    fclose(f);
    return true;
}

bool storage_load_settings(Settings *out) {
    if (!out)
        return false;
    *out = (Settings){0};
    out->das_frames = JB_DAS_FRAMES;
    out->arr_frames = JB_ARR_FRAMES;
    out->sfx_volume = JB_DEFAULT_SFX_VOLUME;
    out->music_volume = JB_DEFAULT_MUSIC_VOLUME;
    /* keymap fica zerado (SDL_SCANCODE_UNKNOWN em todo slot) até uma linha
     * do arquivo preencher uma ação — quem lê (input.c) trata "todo slot
     * zero" como "sem override, usa o mapa padrão embutido". storage.c de
     * propósito não conhece os scancodes padrão — isso é conhecimento de
     * input.c, não de persistência. */

    char dir[400];
    if (!data_dir(dir, sizeof(dir)))
        return true;
    char path[512];
    snprintf(path, sizeof(path), "%s/settings.ini", dir);

    FILE *f = fopen(path, "r");
    if (!f)
        return true; /* ausente: fica nos defaults */

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char *nl = strchr(line, '\n');
        if (nl)
            *nl = '\0';
        char *eq = strchr(line, '=');
        if (!eq)
            continue; /* linha sem "=": ignora (T8) */
        *eq = '\0';
        const char *key = line;
        const char *value = eq + 1;

        if (strcmp(key, "das_frames") == 0) {
            out->das_frames = atoi(value);
        } else if (strcmp(key, "arr_frames") == 0) {
            out->arr_frames = atoi(value);
        } else if (strcmp(key, "sfx_volume") == 0) {
            out->sfx_volume = atoi(value);
        } else if (strcmp(key, "music_volume") == 0) {
            out->music_volume = atoi(value);
        } else if (strncmp(key, "key.", 4) == 0) {
            const char *action_name = key + 4;
            for (int a = 0; a < ACT_COUNT; ++a) {
                if (strcmp(action_name, kActionNames[a]) == 0) {
                    int s0 = 0, s1 = 0, s2 = 0;
                    sscanf(value, "%d,%d,%d", &s0, &s1, &s2);
                    out->keymap[a][0] = s0;
                    out->keymap[a][1] = s1;
                    out->keymap[a][2] = s2;
                    break;
                }
            }
        }
        /* chave desconhecida (versão futura, lixo): ignora e segue (T8). */
    }
    fclose(f);

    /* A10.7-style clamp: um valor corrompido não pode travar DAS/ARR num
     * estado inválido (das_frames=0, por exemplo). */
    if (out->das_frames < JB_DAS_FRAMES_MIN || out->das_frames > JB_DAS_FRAMES_MAX)
        out->das_frames = JB_DAS_FRAMES;
    if (out->arr_frames < JB_ARR_FRAMES_MIN || out->arr_frames > JB_ARR_FRAMES_MAX)
        out->arr_frames = JB_ARR_FRAMES;
    if (out->sfx_volume < 0 || out->sfx_volume > JB_VOLUME_MAX)
        out->sfx_volume = JB_DEFAULT_SFX_VOLUME;
    if (out->music_volume < 0 || out->music_volume > JB_VOLUME_MAX)
        out->music_volume = JB_DEFAULT_MUSIC_VOLUME;

    return true;
}

bool storage_save_settings(const Settings *s) {
    if (!s)
        return false;

    char dir[400];
    if (!data_dir(dir, sizeof(dir)))
        return false;
    char path[512];
    snprintf(path, sizeof(path), "%s/settings.ini", dir);

    FILE *f = fopen(path, "w");
    if (!f)
        return false;

    fprintf(f, "das_frames=%d\n", s->das_frames);
    fprintf(f, "arr_frames=%d\n", s->arr_frames);
    fprintf(f, "sfx_volume=%d\n", s->sfx_volume);
    fprintf(f, "music_volume=%d\n", s->music_volume);
    for (int a = 0; a < ACT_COUNT; ++a)
        fprintf(f, "key.%s=%d,%d,%d\n", kActionNames[a], s->keymap[a][0], s->keymap[a][1],
                s->keymap[a][2]);

    fclose(f);
    return true;
}
