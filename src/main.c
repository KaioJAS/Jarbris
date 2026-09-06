/* Jarbris — ponto de entrada.
 *
 * E02: loop de passo fixo a 60 Hz (docs/01-arquitetura.md §7), desacoplado do
 * framerate de render, com máquina de estados esqueleto e overlay de debug (F3).
 *
 * Flags:
 *   --version           imprime a versão e sai
 *   --novsync           desliga SDL_RENDERER_PRESENTVSYNC (teste de framerate)
 *   --debug-ticks SEG   roda SEG segundos, imprime "ticks=N" e sai (headless-ok)
 *   --dump-frame ARQ    desenha 1 frame (campo + padrão de demo), salva ARQ.bmp e sai
 *   --classic           tabela de pontuação clássica (Game Boy/NES): 40/100/300/1200 x (nível+1)
 *
 * Debug (com o overlay F3 ligado): teclas 1..7 pintam uma célula visível
 * aleatória com a peça correspondente (E03 T03.5).
 */

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "jarbris/audio.h"
#include "jarbris/board.h"
#include "jarbris/config.h"
#include "jarbris/game.h"
#include "jarbris/input.h"
#include "jarbris/render.h"
#include "jarbris/scoring.h"
#include "jarbris/storage.h"

int main(int argc, char **argv) {
    bool vsync = true;
    double debug_ticks_secs = -1.0;
    const char *dump_frame_path = NULL;
    bool classic = false;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--version") == 0) {
            puts("jarbris 0.0.0 (E10 DAS/ARR + rotacao 180)");
            return 0;
        } else if (strcmp(argv[i], "--novsync") == 0) {
            vsync = false;
        } else if (strcmp(argv[i], "--debug-ticks") == 0 && i + 1 < argc) {
            debug_ticks_secs = atof(argv[++i]);
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 1 < argc) {
            dump_frame_path = argv[++i];
        } else if (strcmp(argv[i], "--classic") == 0) {
            classic = true;
        } else {
            fprintf(stderr, "jarbris: argumento desconhecido '%s'\n", argv[i]);
            return 2;
        }
    }
    scoring_set_classic(classic);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) !=
        0) { /* AUDIO: SDL2_mixer precisa (E12 T12.7) */
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }

    Renderer *renderer = render_init(vsync);
    if (!renderer) {
        SDL_Quit();
        return 1;
    }

    InputState input;
    input_init(&input);

    /* E11 T11.6: aplica settings persistidos ANTES do 1º frame — remapeamento
     * (se houver) e DAS/ARR. Arquivo ausente/corrompido cai nos defaults
     * (storage_load_settings nunca falha por isso, ver storage.c). */
    Settings settings;
    storage_load_settings(&settings);
    input_set_keymap(settings.keymap);

    /* E12 T12.7: abre o dispositivo de áudio e aplica os volumes salvos.
     * Sem asset de verdade ainda (decisão do usuário — ver HANDOFF.md): cada
     * SFX/a trilha ausente vira no-op silencioso dentro de audio.c, nunca
     * falha aqui. audio_init só retorna false se o PRÓPRIO dispositivo de
     * áudio não abrir (sem placa de som, por exemplo) — nesse caso o jogo
     * segue mudo, sem travar. */
    audio_init(); /* false só sem dispositivo de áudio nenhum — segue mudo, não trava */
    audio_set_sfx_volume(settings.sfx_volume);
    audio_set_music_volume(settings.music_volume);
    audio_play_music();

    Game game;
    game_init(&game, (uint64_t)SDL_GetPerformanceCounter());
    game.shift.das_frames = settings.das_frames;
    game.shift.arr_frames = settings.arr_frames;

    if (dump_frame_path) {
        /* Entra em PLAYING (nasce uma peça) e monta um padrão de demonstração:
         * linha de baixo com as 7 cores; um bloco no buffer que NÃO deve
         * aparecer; um bloco na 1ª linha visível. Semente fixa p/ reprodutível. */
        game_init(&game, 0x5EED);
        InputState confirm = {0};
        confirm.confirm_pressed = true;
        game_update(&game, &confirm, JB_FIXED_DT);
        for (int c = 0; c < JB_COLS; ++c)
            board_set(&game.board, JB_TOTAL_ROWS - 1, c, (PieceType)(c % PIECE_COUNT));
        board_set(&game.board, 2, 0, PIECE_I);              /* buffer: invisível */
        board_set(&game.board, JB_BUFFER_ROWS, 4, PIECE_T); /* topo visível      */
        render_frame(renderer, &game, 0.5);
        bool ok = render_dump_bmp(renderer, dump_frame_path);
        audio_shutdown();
        render_shutdown(renderer);
        SDL_Quit();
        return ok ? 0 : 1;
    }

    /* Passo fixo com acumulador (docs/01-arquitetura.md §7). */
    double accumulator = 0.0;
    Uint64 prev = SDL_GetPerformanceCounter();
    const double perf_freq = (double)SDL_GetPerformanceFrequency();
    const double deadline = debug_ticks_secs;
    double wall = 0.0;

    uint64_t frames = 0;
    bool debug_overlay = false;
    uint32_t debug_rng = 0x1234567u;
    bool running = true;
    GameState prev_state = game.state;
    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        double frame_time = (double)(now - prev) / perf_freq;
        prev = now;

        if (frame_time > 0.25) /* anti espiral da morte */
            frame_time = 0.25;
        accumulator += frame_time;
        wall += frame_time;
        frames++;

        input_poll(&input);
        if (input.quit || game.menu_quit_requested) /* Esc/janela ou "QUIT" no menu (T11.7) */
            running = false;
        if (input.toggle_debug_pressed) {
            debug_overlay = !debug_overlay;
            render_set_debug(renderer, debug_overlay);
        }
        if (debug_overlay && input.debug_fill >= 0)
            board_debug_fill(&game.board, (PieceType)input.debug_fill, &debug_rng);

        while (accumulator >= JB_FIXED_DT) {
            FxEvents fx_before =
                game.fx; /* pra detectar borda POR TICK, não por frame — ver abaixo */
            game_update(&game, &input, JB_FIXED_DT);
            accumulator -= JB_FIXED_DT;

            /* E12 T12.7: SFX — comparação tick-a-tick, não frame-a-frame
             * como o resto de `fx` (que main.c só zera 1x por render_frame,
             * ver mais abaixo). Cada evento de jogo deve soar exatamente 1
             * vez; se comparasse contra o estado já zerado do frame anterior
             * em vez do tick anterior, um hitch raro que rodasse 2+ ticks no
             * mesmo frame poderia repetir ou perder um som. Lock/line
             * clear/quad são mutuamente exclusivos — só o mais "forte" dos
             * três toca, na ordem quad > line clear > lock plano. */
            if (game.fx.piece_locked && !fx_before.piece_locked) {
                if (game.fx.quad)
                    audio_play_sfx(SFX_QUAD);
                else if (game.clear.count > 0)
                    audio_play_sfx(SFX_LINE_CLEAR);
                else
                    audio_play_sfx(SFX_LOCK);
            }
            if (game.fx.moved && !fx_before.moved)
                audio_play_sfx(SFX_MOVE);
            if (game.fx.rotated && !fx_before.rotated)
                audio_play_sfx(SFX_ROTATE);
            if (game.fx.hold_used && !fx_before.hold_used)
                audio_play_sfx(SFX_HOLD);
            if (game.fx.level_up && !fx_before.level_up)
                audio_play_sfx(SFX_LEVEL_UP);
            if (game.fx.game_over_entered && !fx_before.game_over_entered)
                audio_play_sfx(SFX_GAME_OVER);

            /* Consumiu — limpa as bordas de 1 tick (pressed/released/etc).
             * held[] fica intacto (é estado contínuo). Sem isso, um toque
             * rápido podia ser "recontado" no próximo tick, ou (o problema
             * oposto, mais sério) input_poll de um frame de render mais
             * rápido que os 60Hz da simulação sobrescrevia um toque ainda
             * não consumido antes de chegar aqui — ver comentário em
             * input_poll/input_end_tick (input.c). */
            input_end_tick(&input);

            /* E11 T11.4/A11.7: salva o score assim que entra em GAME_OVER
             * (borda de subida no state, não a cada tick parado nele — senão
             * duplicaria a entrada no top 10 a cada frame). Nome fixo
             * "PLAYER" por enquanto — uma tela de entrada de nome por
             * caractere é um pedaço de UI à parte, fora do escopo desta
             * etapa; mesmo assim já valida A11.7 de ponta a ponta. */
            if (game.state == STATE_GAME_OVER && prev_state != STATE_GAME_OVER) {
                HighScore hs = {0};
                snprintf(hs.name, sizeof(hs.name), "PLAYER");
                hs.score = game.score;
                hs.level = game.level;
                hs.lines = game.lines_total;
                time_t now = time(NULL);
                struct tm tm_now;
                localtime_r(&now, &tm_now);
                strftime(hs.date, sizeof(hs.date), "%Y-%m-%d", &tm_now);
                storage_save_score(&hs);
            }

            /* E11 T11.6: remapeamento concluído na tela de Controles.
             * game.c só registrou a intenção (g.pending_remap) — aqui é
             * onde ela vira efeito de verdade: aplica no mapa de teclas em
             * uso (input_set_keymap) e persiste (storage_save_settings),
             * lendo o keymap JÁ atualizado de volta pra não perder nenhum
             * outro remapeamento feito antes nesta mesma sessão. */
            if (game.pending_remap.pending) {
                int keymap[ACT_COUNT][JB_KEYMAP_SLOTS];
                input_get_keymap(keymap);
                keymap[game.pending_remap.action][0] = game.pending_remap.scancode;
                input_set_keymap(keymap);

                settings.das_frames = game.shift.das_frames;
                settings.arr_frames = game.shift.arr_frames;
                for (int a = 0; a < ACT_COUNT; ++a)
                    for (int k = 0; k < JB_KEYMAP_SLOTS; ++k)
                        settings.keymap[a][k] = keymap[a][k];
                storage_save_settings(&settings);

                game.pending_remap.pending = false;
            }

            prev_state = game.state;
        }

        render_frame(renderer, &game, accumulator / JB_FIXED_DT);

        /* E12 T12.2: limpa os eventos de animação consumidos NESTE frame de
         * render — sempre depois de render_frame, nunca dentro do laço de
         * ticks acima (game.c só acumula; ver comentário de FxEvents em
         * game.h). Se limpasse por tick, um frame que renderiza depois de
         * vários ticks só veria o último; se nunca limpasse, o mesmo evento
         * reapareceria em todo frame seguinte até o próximo. */
        game.fx = (FxEvents){0};

        if (deadline > 0.0 && wall >= deadline) {
            printf("ticks=%llu frames=%llu wall=%.2f\n", (unsigned long long)game.tick,
                   (unsigned long long)frames, wall);
            running = false;
        }
    }

    audio_shutdown();
    render_shutdown(renderer);
    SDL_Quit();
    return 0;
}
