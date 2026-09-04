---
name: jarbris-e09-plan-notes
description: Cross-cutting decisions from the E09 (ghost/hold/next/hard drop) technical plan, relevant when E10 is planned next
metadata:
  type: project
---

2026-09-04: produced a file-by-file technical plan for E09 (ghost piece, hard
drop, hold, next queue), saved alongside the product spec at
`especificacoes-jarbris/E09-plano-tecnico.md` (exact function signatures,
struct changes, render.c sketches, and the 11 `tests/test_game.c` test
bodies). The product spec is `especificacoes-jarbris/E09-ghost-hold-next.md`
— the plano-tecnico file complements it, doesn't replace it.

Key cross-cutting fact for [[jarbris-sdd-docs]]: the E09 plan adds two fields
to the *current* `InputState` (`hard_drop_pressed`, `hold_pressed`), but
`especificacoes-jarbris/E10-input-das-arr.md` (T10.1) already specs a full
replacement of `InputState` with an `Action` enum + `held`/`pressed`/
`released` arrays. This is intentional, expected churn — not a sign the E09
plan did something wrong. When E10 gets planned, `game.c`'s hold/hard-drop
branches (which read `in->hold_pressed`/`in->hard_drop_pressed` directly)
will need to be re-pointed at `in->pressed[ACT_HOLD]`/`in->pressed[ACT_HARD_DROP]`.

Other decisions worth knowing before re-deriving them:
- `board_ghost_position` lives in `board.c`/`board.h` (board-level pure
  function), but per the product spec's explicit instruction, ALL 11 E09
  tests (including the pure ghost ones) go in `tests/test_game.c`, not
  `test_board.c`.
- Chose Space for hard drop, C/Shift for hold in E09 — these match the
  keymap `E10-input-das-arr.md` already documents as the final default, so
  E10 won't need to change key choices, only the struct shape.
- Preview centering (T09.5) and next-queue "first slot bigger" (T09.4) were
  solved with a single `draw_piece_preview(type, x, y, slot_w, slot_h,
  cell_px)` helper in `render.c` that computes the real min/max bounding box
  from `piece_cells()` — no new `piece.c` API was added (kept it render-only,
  since none of the 11 required tests cover centering, it's visual-only).
