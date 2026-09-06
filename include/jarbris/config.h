#ifndef JARBRIS_CONFIG_H
#define JARBRIS_CONFIG_H

/* Constantes de tuning. Todo número mágico do jogo mora aqui — nenhuma outra
 * unidade de compilação pode ter literal de tuning (docs/01-arquitetura.md §5). */

#define JB_COLS 10
#define JB_VISIBLE_ROWS 20
#define JB_BUFFER_ROWS 4
#define JB_TOTAL_ROWS (JB_VISIBLE_ROWS + JB_BUFFER_ROWS)

#define JB_TARGET_FPS 60
#define JB_FIXED_DT (1.0 / JB_TARGET_FPS)

#define JB_LOCK_DELAY_SEC 0.5
#define JB_LOCK_RESET_LIMIT 15
#define JB_DAS_FRAMES 10
#define JB_ARR_FRAMES 2
#define JB_DAS_FRAMES_MIN 1 /* faixa ajustável nos settings (E10 T10.7 / E11 T11.6) */
#define JB_DAS_FRAMES_MAX 20
#define JB_ARR_FRAMES_MIN 0 /* 0 = deslize instantâneo até a parede (A10.7) */
#define JB_ARR_FRAMES_MAX 10
#define JB_SOFT_DROP_FACTOR 20.0 /* soft drop = gravidade * fator; piso = gravidade natural */

#define JB_LINES_PER_LEVEL 10
#define JB_NEXT_QUEUE_SIZE 5
#define JB_KEYMAP_SLOTS 3 /* scancodes por Action — kKeymap (input.c) e Settings (storage.h) */

#define JB_COUNTDOWN_SEC 3.0 /* 3-2-1 antes de jogar/retomar (E11 T11.2) */
#define JB_BOOT_SEC 1.6      /* splash "JARBRIS" ao abrir, antes do menu (E12 T12.8) */
#define JB_LEVEL_MIN 1
#define JB_LEVEL_MAX 15 /* faixa de nível inicial selecionável (E11 T11.8) */

/* Spawn: canto superior-esquerdo da bounding box 4x4, em coordenadas do grid.
 * col 3 => peças de 3 células caem nas colunas 3-5, o I em 3-6, o O em 4-5
 * (docs/00 §4). row põe a base ocupada da peça (linha 1 da caixa) na primeira
 * linha visível; o topo fica na última linha do buffer. */
#define JB_SPAWN_COL 3
#define JB_SPAWN_ROW (JB_BUFFER_ROWS - 1)

#define JB_SCORE_SINGLE 100
#define JB_SCORE_DOUBLE 300
#define JB_SCORE_TRIPLE 500
#define JB_SCORE_QUAD 800
#define JB_SCORE_SOFT_DROP 1
#define JB_SCORE_HARD_DROP 2

/* T-spin + Back-to-Back (E12 T12.6, opcional). docs/00 §7 só especifica a
 * tabela single/double/triple/quad e o multiplicador B2B (×1.5 pra "quad ou
 * spin" consecutivos) — não dá um valor de bônus pro T-spin em si (com ou
 * sem linha). Os dois abaixo são interpretação própria, documentada aqui de
 * propósito pra não parecer um número inventado escondido: escalam com
 * nível como o resto da tabela, mini vale 1/4 do pleno (mesma proporção
 * usada entre single e quad). */
#define JB_SCORE_TSPIN 400
#define JB_SCORE_TSPIN_MINI 100
#define JB_B2B_MULTIPLIER 1.5

#define JB_CELL_PX 32
#define JB_HUD_PX 200         /* largura do painel lateral de HUD, em pixels */
#define JB_GHOST_ALPHA 51     /* ~20% de 255 — preenchimento do ghost (E09 T09.1) */
#define JB_PREVIEW_CELL_PX 19 /* ~60% de JB_CELL_PX — minis de next[1..4]/hold (E09 T09.4) */
#define JB_CLEAR_ANIM_SEC 0.3
#define JB_CLEAR_ANIM_QUAD_MULT 1.3 /* Quad dura um pouco mais (docs/00 §12/E07 T07.4) */

/* Animação (E12 T12.1-T12.5). */
#define JB_PARTICLE_POOL 256      /* T12.4: pool fixo, zero malloc no game loop */
#define JB_PARTICLE_GRAVITY 500.0 /* px/s², "gravidade leve" (T12.4) */
#define JB_SHAKE_HARD_DROP_PX 2.0
#define JB_SHAKE_QUAD_PX 6.0
#define JB_SHAKE_LEVEL_UP_PX 3.0

/* Áudio (E12 T12.7). Faixa 0..128 — o mesmo MIX_MAX_VOLUME nativo do
 * SDL2_mixer, mas config.h/storage.h não podem depender de SDL, daí o
 * número literal em vez de MIX_MAX_VOLUME. */
#define JB_VOLUME_MAX 128
#define JB_DEFAULT_SFX_VOLUME 96
#define JB_DEFAULT_MUSIC_VOLUME 80

/* Cores estruturais. A paleta das 7 peças vive em render_piece_color (E03). */
#define JB_WINDOW_BG_R 18
#define JB_WINDOW_BG_G 18
#define JB_WINDOW_BG_B 24

#define JB_FIELD_BG_R 10
#define JB_FIELD_BG_G 11
#define JB_FIELD_BG_B 16

#define JB_GRID_R 42
#define JB_GRID_G 44
#define JB_GRID_B 54
#define JB_GRID_A 60

/* Dimensões da janela, derivadas do acima (E01 T01.6). */
#define JB_WINDOW_W (JB_COLS * JB_CELL_PX + JB_HUD_PX)
#define JB_WINDOW_H (JB_VISIBLE_ROWS * JB_CELL_PX)

#endif /* JARBRIS_CONFIG_H */
