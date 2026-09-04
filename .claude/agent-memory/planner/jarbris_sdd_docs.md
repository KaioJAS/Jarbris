---
name: jarbris-sdd-docs
description: Where Jarbris keeps its spec-driven-development source of truth — read before planning any etapa (E-number)
metadata:
  type: reference
---

Before planning any etapa in `/home/kaiojas/projetos/jarbris`, read in full:

- `especificacoes-jarbris/00-contexto-investigativo.md` — mechanics/timing
  source of truth (playfield, 7-bag, SRS, scoring formulas, gravity curve,
  game-feel timings, game-over conditions, "features esperadas de um clone
  moderno" in §12).
- `especificacoes-jarbris/01-arquitetura.md` — folder structure, module
  responsibilities table, coordinate-system convention (row+ = down, SRS
  tables use y+ = up — conversion must happen only inside `srs_try_rotate`),
  naming convention (`modulo_verbo_substantivo`), "definição de pronto"
  checklist.
- `HANDOFF.md` at repo root — known pitfalls already hit (don't rediscover)
  and deliberate non-bug decisions (e.g. `lock_resets` never resets on line
  descent, `srs_try_rotate`'s optional 4th `out_kick_index` param, HUD font
  path resolution). Also has the etapa roadmap table (E09 through E13) with a
  one-line description of what's still missing.
- The etapa's own `especificacoes-jarbris/EXX-*.md` — tasks, acceptance
  criteria, and often the literal list of unit tests expected, already fully
  spec'd. Cross-reference against real code, don't reinvent from scratch.

Each etapa's spec file tends to reference exact struct/function names as
proposed signatures (e.g. `board_ghost_position`) — always verify these
against the real headers/`.c` files before writing a plan; the spec text can
be aspirational, the code is ground truth.
