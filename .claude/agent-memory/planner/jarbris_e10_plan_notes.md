---
name: jarbris-e10-plan-notes
description: Cross-cutting decisions from the E10 (DAS/ARR/Action-input) technical plan — the E10/E11 scope split, and why it's structured this way, relevant when E11 is planned next
metadata:
  type: project
---

2026-09-04: produced a file-by-file technical plan for E10 (Action enum,
InputState held/pressed/released, DAS/ARR ShiftState, direction-switch/
last-key-wins, 180° rotation), saved alongside the product spec at
`especificacoes-jarbris/E10-plano-tecnico.md`. The product spec is
`especificacoes-jarbris/E10-input-das-arr.md` — the plano-tecnico file
complements it, doesn't replace it. Same pattern as [[jarbris-e09-plan-notes]].

**The key scope call, worth knowing before E11 is planned:** E10's product
spec (T10.6/T10.7) asks for a key-remapping menu that persists to
`settings.ini` via `storage.c`, and adjustable DAS/ARR "exposed in settings".
`storage.c` was still a literal empty stub (`void storage_stub(void) {}`) and
no real menu exists yet (both are explicitly E11 in HANDOFF.md's roadmap
table). The plan resolves this by splitting:
- Built in E10: the `Action` enum/`InputState` abstraction itself (A10.9's
  real ask), full DAS/ARR mechanics including direction-switch reload and
  last-key-wins hand-off, and — critically — `das_frames`/`arr_frames` as
  **runtime fields** on a new `ShiftState` struct (not `#define`s), defaulting
  from `JB_DAS_FRAMES`/`JB_ARR_FRAMES` in `game_init`/`game_start`. This is
  what makes A10.7 (ARR=0 slide-to-wall) unit-testable via a white-box
  `g.shift.arr_frames = 0` poke in `tests/test_input.c`, without needing any
  UI or persistence.
- Deferred to E11: the actual remap-menu UI, `settings.ini` persistence
  (A10.8 is explicitly NOT met in E10), and real runtime key-remapping (the
  `input.c` scancode table stays fixed to the T10.6 default keymap, just
  organized as a lookup table instead of a switch so E11 can swap it for a
  loaded one cheaply). `ACT_PAUSE` only inherits the old `back_pressed`
  behavior (Esc → STATE_MENU) to avoid breaking an existing E02 test; real
  `STATE_PAUSED` behavior and `ACT_RESTART` wiring are both E11's job — the
  plan explicitly calls `ACT_RESTART` "dead plumbing" for now (captured by
  input.c, unread by game.c, inert).

Other decisions worth knowing before re-deriving them:
- `ShiftState`/`resolve_shift_direction`/`shift_update` all live in
  `game.c` (need `Board`/`try_shift`), even though the required tests go in
  `tests/test_input.c` per the product spec — same "test file name ≠
  implementation module" precedent as E09's `board_ghost_position` (lived in
  `board.c`, tests went in `test_game.c` per spec instruction).
- `resolve_shift_direction` deliberately unifies T10.3 (invert direction)
  and the first half of T10.4 (both held, latest wins) into one code path: a
  fresh `pressed[]` edge on a direction always takes over immediately,
  whether or not the other direction is still held. Second half of T10.4
  (release the dominant key, hand control back to the still-held one) is a
  separate `released[]`-triggered branch, also reloading DAS.
- 180° rotation (T10.5) implemented as two chained `srs_try_rotate(...,
  ROTATE_CW, ...)` calls (arbitrary but documented path choice — CCW+CCW
  would reach the same final `rot` via different kicks), made atomic: if the
  first 90° succeeds but the second fails, the position is reverted so the
  piece never ends up only-90°-rotated. This mirrors E09's hold/hard-drop
  "all-or-nothing within a tick" precedent. No dedicated test is required by
  the spec's 9 tests (all 9 are DAS/ARR only) — plan recommends 1-2 optional
  `test_game.c` tests for this but doesn't mandate them.
- `input.c`'s SDL→Action translation moved from an event-driven
  `SDL_KEYDOWN`/edge-per-key model to polling `SDL_GetKeyboardState` every
  `input_poll` call and diffing against a `static bool prev_held[ACT_COUNT]`
  inside `input.c`, because several actions bind 2-3 scancodes (e.g. Z +
  LCTRL + RCTRL for ACT_ROT_CCW) and last-key-wins needs reliable
  simultaneous-held detection that per-key KEYDOWN/KEYUP events would
  complicate. `quit`/`confirm_pressed`/`toggle_debug_pressed`/`debug_fill`
  stay event-driven and outside the Action model entirely (not gameplay
  actions from the T10.6 keymap table — pre-existing E02/E03 menu/debug
  scaffolding with no Action equivalent).
