#ifndef JARBRIS_GAME_H
#define JARBRIS_GAME_H

#include "jarbris/bag.h"
#include "jarbris/board.h"
#include "jarbris/input.h"
#include "jarbris/types.h"

/* Orquestrador: máquina de estados, timers, coordena board/piece/srs/bag/scoring.
 * NÃO chama SDL. */

/* Lock delay com move reset "extended placement" (docs/00 §10).
 * Divergência consciente: `lock_resets` NÃO volta quando a peça desce (o
 * "extended placement" oficial devolve o contador ao alcançar uma linha nova). */
typedef struct {
    double lock_timer; /* conta até JB_LOCK_DELAY_SEC enquanto grounded */
    int lock_resets;   /* teto: JB_LOCK_RESET_LIMIT                     */
    bool grounded;     /* a peça está apoiada e não pode descer        */
} LockState;

/* Animação de line clear (E07). Enquanto ativa, STATE_LINE_CLEAR pausa a
 * simulação — só o timer avança. */
typedef struct {
    int rows[4];     /* linhas cheias, de cima para baixo */
    int count;       /* 0 = nenhuma animação em andamento */
    double timer;    /* segundos decorridos                */
    double duration; /* JB_CLEAR_ANIM_SEC, ou mais no Quad */
    TSpinType tspin; /* E12 T12.6: classificado no lock (detect_tspin), lido
                      * de volta em game_line_clear_step — é lá que o score
                      * de verdade é somado (T08.1/A08.3: nível anterior). */
} LineClearAnim;

/* Hold (E09 T09.3). `used` trava até o próximo lock — sem isso o jogador
 * alterna infinitamente entre duas peças (docs/00 §12). */
typedef struct {
    PieceType piece; /* PIECE_NONE se vazio */
    bool used;
} Hold;

/* DAS/ARR (E10 T10.2-T10.4). `das_frames`/`arr_frames` são campos em tempo de
 * execução (não #define) — recebem JB_DAS_FRAMES/JB_ARR_FRAMES por padrão em
 * game_init/game_start, mas existir como campo (não macro) é o que permite
 * tests/test_input.c testar ARR=0 (T10.7/A10.7) sem precisar de settings.ini
 * nem de menu (que são E11 — ver especificacoes-jarbris/E10-plano-tecnico.md,
 * "Decisão de escopo"). `direction` é a direção "vencedora" atual (-1/0/+1)
 * segundo a regra de last-key-wins (T10.4). */
typedef struct {
    int direction;
    int das_counter;
    int arr_counter;
    bool das_charged;
    int das_frames;
    int arr_frames;
} ShiftState;

/* Telas do menu principal (E11 T11.7). MENU_MAIN é a tela padrão ao entrar
 * em STATE_MENU; Controles e Recordes são acessadas a partir dela e voltam
 * com Esc/P (ACT_PAUSE). */
typedef enum { MENU_MAIN, MENU_CONTROLS, MENU_RECORDS } MenuScreen;

/* Itens navegáveis de MENU_MAIN, nesta ordem exata (docs/00 §11).
 * MENU_ITEM_PLAY = 0 de propósito: um confirm_pressed isolado logo após
 * game_init (sem navegação nenhuma) já começa o jogo — mesmo comportamento
 * que os testes da E02 sempre assumiram, preservado sem precisar tocá-los. */
typedef enum {
    MENU_ITEM_PLAY,
    MENU_ITEM_LEVEL,
    MENU_ITEM_CONTROLS,
    MENU_ITEM_RECORDS,
    MENU_ITEM_QUIT,
    MENU_ITEM_COUNT
} MenuItem;

/* Remapeamento pendente (E11 T11.6). game.c só REGISTRA a intenção — quem
 * aplica de fato (`input_set_keymap`) e persiste (`storage_save_settings`)
 * é o main.c, mesmo padrão já usado pro score salvo em STATE_GAME_OVER:
 * game.c/jarbris_core não pode linkar SDL nem storage.c. */
typedef struct {
    bool pending;
    Action action;
    int scancode;
} PendingRemap;

/* Eventos de animação (E12 T12.2) — game.c só ACUMULA (nunca zera sozinho;
 * `||=` implícito em cada `= true`, nunca `= false`), porque múltiplos
 * ticks de `game_update` podem rodar entre dois `render_frame` (frame de
 * render mais lento que os 60 Hz da simulação, ou um hitch pontual) e
 * nenhum evento pode se perder no meio do caminho — mesmo raciocínio do
 * fix de `input_end_tick` na E11, só que na direção oposta (lá era "várias
 * chamadas de poll por tick", aqui é "vários ticks por frame de render").
 * Quem limpa é main.c, UMA vez por `render_frame` de verdade consumido —
 * nunca dentro do laço de ticks. */
typedef struct {
    bool moved;   /* T12.7 SFX: movimento lateral bem-sucedido (1 por captura/passo do ARR) */
    bool rotated; /* T12.7 SFX: rotação bem-sucedida (CW/CCW/180)                            */

    bool piece_locked;      /* flash + squash (80ms)                  */
    bool hard_drop;         /* rastro + shake leve (120ms)             */
    bool quad;              /* flash forte + shake + partículas (450ms) */
    bool level_up;          /* pulso na borda + texto subindo (600ms)  */
    bool hold_used;         /* slot pisca (150ms)                     */
    bool piece_spawned;     /* fade-in (60ms) — só spawn normal, não o
                             * swap-in do hold (que já tem a própria
                             * animação de hold_used) */
    bool game_over_entered; /* pilha vira cinza de baixo pra cima (800ms) */

    /* T12.5: número flutuante de score ("+800"), só ao limpar linha(s). */
    bool score_popup;
    int score_popup_amount;
    int score_popup_row;         /* linha do grid onde ancorar (1ª linha limpa) */
    TSpinType score_popup_tspin; /* TSPIN_NONE = popup normal; senão prefixa
                                  * "T-SPIN"/"T-SPIN MINI" (T12.6) */

    /* Retrato da peça no instante de `piece_locked`/`hard_drop` — depois que
     * a peça trava, `has_active` vira false e `g->active` não serve mais pra
     * saber tipo/posição de quem acabou de travar. Só isso (não o
     * ActivePiece inteiro por referência) porque render.c precisa da forma
     * exata pra desenhar o flash/rastro na célula certa. */
    ActivePiece locked_piece;
} FxEvents;

typedef struct {
    GameState state;
    Board board;

    Bag bag;
    ActivePiece active;
    bool has_active;
    Hold hold;
    ShiftState shift;
    uint64_t seed; /* semente da bag; reusada ao reiniciar */

    double gravity_accum; /* acumulador de gravidade, em segundos */
    LockState lock;
    LineClearAnim clear;
    int soft_drop_cells; /* minos descidos com soft drop nesta peça (E08 T08.2) */

    /* E12 T12.6 (opcional): T-spin + Back-to-Back. */
    bool last_action_was_rotation; /* T-spin exige que a ÚLTIMA ação antes de
                                    * travar tenha sido rotação — cai/move
                                    * lateral depois de girar invalida */
    int b2b_streak; /* clears "difíceis" (quad ou T-spin) consecutivos; 0 = corrente quebrada/nunca
                       começou */

    /* Debug de rotação (E06 T06.4/T06.5). */
    int last_kick_index; /* 0..4 do último kick bem-sucedido; -1 = falhou/nenhum */
    Rotation last_rot_from;
    Rotation last_rot_to;

    uint64_t tick;  /* passos fixos executados desde o início */
    double elapsed; /* segundos simulados                     */

    int score;
    int level;
    int lines_total;

    double boot_timer; /* E12 T12.8: segundos restantes de STATE_BOOT */

    /* E11: máquina de estados completa. */
    int start_level;        /* 1..JB_LEVEL_MAX, escolhido no menu (T11.8)  */
    double countdown_timer; /* segundos restantes de STATE_COUNTDOWN       */
    TopOutReason topout_reason;
    double play_elapsed; /* segundos jogados nesta partida (para a tela de game over) */

    /* E11 T11.7: menu navegável. */
    MenuScreen menu_screen;
    int menu_selection;      /* índice em MENU_MAIN (MenuItem)          */
    int menu_controls_index; /* índice em MENU_CONTROLS (Action)        */
    bool remap_waiting_key;  /* MENU_CONTROLS: captando a próxima tecla */
    PendingRemap pending_remap;
    bool menu_quit_requested; /* MENU_ITEM_QUIT confirmado — main.c decide sair */

    FxEvents fx; /* E12 T12.2 — acumulado por game.c, limpo 1x por render_frame no main.c */
} Game;

void game_init(Game *g, uint64_t seed);

/* Um passo fixo da simulação. `in` pode ser NULL (testes de timing puro). */
void game_update(Game *g, const InputState *in, double dt);

/* Nasce a próxima peça da bag em ROT_0, na coluna/linha de spawn (config.h).
 * Retorna false se já nasce colidindo (block out, E11 T11.3) — nesse caso
 * `has_active` fica false e o estado vira STATE_GAME_OVER com
 * `topout_reason = TOPOUT_BLOCK_OUT`. */
bool game_spawn_piece(Game *g);

#endif /* JARBRIS_GAME_H */
