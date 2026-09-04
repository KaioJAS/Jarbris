# Handoff — Jarbris

Estado em: **`366dcdd`**, fim da E10 (input abstrato + DAS/ARR + rotação
180°). Tag mais recente ainda é **`v0.1.0`** (fim da E08) — E09 e E10 foram
commitadas sem tag, por escolha do usuário. Ramo `main`, working tree limpo.
Para quem pegar o projeto a partir daqui — sessão nova, outra pessoa, ou eu
mesmo mais tarde.

## O que é

Clone de blocos caindo em **C11 + SDL2**, spec-driven. A especificação
completa (contexto legal/mecânico + arquitetura + 14 etapas) está em
[`especificacoes-jarbris/`](especificacoes-jarbris/) — também acessível via
`docs/` (symlinks, ver `docs/README.md`). **Leia `especificacoes-jarbris/00-contexto-investigativo.md`
e `01-arquitetura.md` antes de tocar em qualquer coisa** — é a fonte de
verdade de mecânica, timing e convenções.

## Rodando agora

```bash
make build && make run     # nativo — precisa cmake, pkg-config, clang-format,
                            # libsdl2-dev, libsdl2-ttf-dev, libsdl2-mixer-dev
make test                  # ctest, 9 alvos (20/20 testes desde a E10)
make docker                # shell dentro do container (tudo pré-instalado lá)
```

`./build/jarbris` abre a janela, **Enter** começa, **←/→** movem (com DAS/ARR
de verdade), **X/Z** giram (com wall kick de verdade), **A** roda 180°
(extensão fora da Guideline), **Espaço** faz hard drop, **C/Shift** dá hold,
**↓** segura pra soft drop, **F3** liga o overlay de debug
(FPS/tick/estado/rotação/lock/etc). Peças caem, empilham, completam linha,
sobem de nível, pontuam, mostram ghost e next queue. Sem menu de verdade, sem
pause de verdade, sem game over visível, sem remapeamento/persistência de
settings ainda — isso é o que falta (ver "Próximo" abaixo).

## O que já foi entregue (E00–E10)

| Tag/commit | Entrega |
|---|---|
| `etapa-01` | Scaffold: CMake, estrutura de pastas, `config.h`/`types.h`, janela abre |
| `etapa-02` | Loop de passo fixo a 60 Hz, máquina de estados esqueleto, overlay F3 |
| `etapa-03` | `Board`, `board_collides`, campo 10×20 desenhado, paleta Okabe-Ito (colorblind-safe) |
| `etapa-04` | 7 peças (`JB_SHAPES`), 7-bag com xorshift64 próprio, spawn, rotação básica |
| `etapa-05` | Gravidade (curva do Tetris Worlds), lock delay 0,5s com move reset (máx 15), soft drop |
| `etapa-06` | SRS completo: as duas tabelas de kick, `srs_try_rotate`, `last_kick_index` |
| `etapa-07` | Line clear: detecção, compactação (dois ponteiros), `STATE_LINE_CLEAR` com animação |
| `etapa-08` / `v0.1.0` | Pontuação (100/300/500/800×nível, nível *anterior*), progressão de nível, HUD com SDL2_ttf |
| `fd4909a` | *(pós-v0.1.0)* fix: HUD ficava sem texto se o binário rodasse fora da raiz do repo |
| `cb8cc50` | **E09** (sem tag): ghost piece, hard drop, hold, next queue com preview centralizado pela bounding box real; + fix da tela de menu ("PRESS ENTER TO START" no lugar da palavra "MENU" crua) |
| `366dcdd` | **E10** (sem tag): `InputState` virou `Action`/`held`/`pressed`/`released` (sem SDL em `game.c`), DAS (10 frames) + ARR (2 frames) de verdade, troca de direção/last-key-wins, rotação 180° atômica |
| *(pós-E10)* | fix: warning de `-Wformat-truncation` em build Release (`kick_buf` no overlay de debug) — só aparecia em `-DCMAKE_BUILD_TYPE=Release`, nunca pego pelo `make build` (sempre Debug) |

Cada entrega passou, no momento do commit, por: `-Wall -Wextra -Wpedantic
-Werror` limpo (Debug — é o que `make build` usa; Release não é testado por
padrão, mas o warning conhecido de lá já foi corrigido), `ctest` (20/20 desde
a E10), `clang-format` limpo, `grep -rn SDL src/core/` vazio, build no
container, e **build a partir de `git clone` limpo** (pegou bug real uma vez
— ver abaixo). Reproduza isso pra qualquer etapa nova. Plano técnico de
implementação (arquivo-por-arquivo, com assinaturas) de cada etapa a partir
da E09 fica em `especificacoes-jarbris/EXX-plano-tecnico.md`, complementar à
spec de produto `EXX-*.md`.

## Armadilhas já pisadas (não redescobrir)

- **`.gitignore` com `jarbris` sem barra** engolia `include/jarbris/` inteiro
  (padrão sem `/` casa em qualquer profundidade). Corrigido pra `/jarbris`,
  ancorado na raiz — já está certo no repo e na spec (`E01-scaffold.md`).
- **Forma do J no estado L** (`JB_SHAPES`) estava `0x444C` (5 minos,
  transbordava a caixa 4×4). Corrigido pra `0x44C0`. `piece_popcount()` existe
  em `piece.c` só pra pegar esse tipo de erro de novo — os 28 estados (7
  peças × 4 rotações) têm teste de popcount==4 em `test_piece.c`.
- **`JB_SHAPES`/`piece_cells` vivem desde a E03**, não a E04 como a spec
  original sugeria — `board_collides` depende deles. Está anotado em
  `E04-pecas-bag.md`.
- **`Bag.bag` é `[14]`**, não `[7]` — precisa do saco atual + o próximo
  pré-gerado pra `bag_peek(5)` atravessar a fronteira sem alocar.
- **`gravity_delay_seconds` clampa nível em `[1,20]` internamente.** Sem isso
  a fórmula fica com base negativa perto do nível 115 e `pow()` devolve valor
  negativo — o `while` da gravidade vira loop. `scoring.c` já faz isso.
- **HUD (SDL2_ttf) resolve o caminho da fonte em 3 tentativas** (CWD →
  `exe/../assets` → `exe/assets`) — ver `open_font_robust` em `render.c`. Sem
  isso, rodar de fora da raiz do repo deixa o HUD mudo (foi o bug corrigido
  em `fd4909a`).
- **`rm -rf` não funciona neste sandbox de execução** (só `rm -r`), e rodar o
  container SEM `--user "$(id -u):$(id -g)"` deixa arquivos donos de root no
  bind mount. Os comandos de container neste handoff já incluem `--user`.
- **Desde a E10, `input.c` lê `held`/`pressed`/`released` por amostragem
  contínua de `SDL_GetKeyboardState`** a cada poll, não mais por evento
  `SDL_KEYDOWN` enfileirado. Um teste headless simulando teclado (ex.:
  `xdotool key`, toque instantâneo de ~12 ms) pode não ser capturado por
  nenhum poll a 60 Hz (~16,7 ms/frame) — use `xdotool keydown` + `sleep` +
  `keyup` pra garantir que a tecla fique "segurada" tempo suficiente. Num
  teclado físico isso não é problema (toque humano dura dezenas de ms).
- **`kick_buf[8]` em `draw_debug_overlay` (`render.c`) dispara
  `-Wformat-truncation` só em build Release (`-O3`)** — `make build` sempre
  usa Debug, então isso nunca apareceu no checklist até alguém rodar
  `-DCMAKE_BUILD_TYPE=Release` manualmente. Corrigido (buffer 16 bytes,
  pós-E10); se algum warning parecido aparecer só em Release, é o mesmo tipo
  de gap — vale rodar Release de vez em quando, não só Debug.

## Decisões deliberadas que não são bugs

- Lock delay: `lock_resets` **nunca** volta ao descer uma linha (diverge do
  "Extended Placement" oficial, que devolve o contador numa linha nova) — é
  escolha documentada em `game.h`, mais dura de propósito.
- Soft drop = gravidade × 20 (`JB_SOFT_DROP_FACTOR`), não "1/2 G" fixo — é o
  modelo que a Guideline usa em alguns jogos (Tetris Zone) e o que já estava
  implementado; o contexto §10 foi ajustado pra bater.
- `srs_try_rotate` ganhou um 4º parâmetro (`int *out_kick_index`, opcional)
  além da assinatura original da spec — necessário pro overlay de debug e a
  futura detecção de T-spin (E12).
- **Hold (E09):** block out ao trocar via hold (peça do hold nasce colidindo)
  não tem tratamento especial — espelha `game_spawn_piece` (trava
  silenciosamente, `has_active = false`). Game over de verdade é E11.
- **Rotação 180° (E10) é atômica e implementada como duas rotações horárias
  em sequência** (`ROT_0→ROT_R→ROT_2`), não uma tabela de kick própria. Se a
  1ª suceder e a 2ª colidir, desfaz a 1ª — a peça fica intocada. Escolha
  deliberada (mesmo precedente tudo-ou-nada de hold/hard drop), não uma
  simplificação a "consertar" depois.
- **E10 ficou deliberadamente incompleta em relação à spec de produto:**
  T10.6 (menu de remapeamento) e a persistência de A10.8/DAS-ARR ajustável
  via UI (T10.7) NÃO foram implementados — dependem de `storage.c` (ainda
  stub vazio) e de um menu de verdade, que são escopo da E11. `das_frames`/
  `arr_frames` existem como campos em `ShiftState` (não `#define`) só pra
  permitir teste unitário de ARR=0, não como feature de produto pronta. Ver
  "Decisão de escopo" em `especificacoes-jarbris/E10-plano-tecnico.md`.

## Estrutura

```
src/core/       C puro, ZERO include de SDL (verificado toda etapa)
src/platform/   SDL: render.c (campo+HUD+overlay+fonte 5x7 embutida p/ debug),
                input.c, storage.c (stub), anim.c (stub), audio.c (stub)
include/jarbris/  headers espelhando os módulos
tests/          9 alvos ctest (20/20 testes desde a E10), um por módulo —
                tests/CMakeLists.txt precisa ganhar uma entrada nova sempre
                que nascer um test_*.c
assets/fonts/   DejaVu Sans/Bold (Bitstream Vera License) + LICENSE-DEJAVU.txt
tools/lsan.supp supressões de leak do SDL/X11/Mesa (falso-positivo conhecido)
```

## Próximo: E11 em diante

| Etapa | Entrega |
|---|---|
| **E11** | Menu de verdade (título, remapeamento de T10.6), pause, countdown, game over (hoje block-out só trava silenciosamente — `game_spawn_piece`/`handle_hold` retornam com `has_active = false` e nada acontece), `storage.c` (scores/settings — inclui a persistência de A10.8/T10.7 que a E10 deixou pra cá) — tag `v0.2.0` |
| E12 | Tweens, screen shake, partículas, áudio (SDL2_mixer), paleta/identidade final — tag `v0.3.0` |
| E13 | Build release, empacotamento, CI, cross-compile Windows — tag `v1.0.0` |

## Pendente do lado do usuário

- **Playtest manual até o nível 10** (100 linhas) — verifiquei o pipeline
  completo (`lock → clear → score com nível anterior → level-up`) com testes
  determinísticos e uma simulação de bot que chegou ao nível 2 real, mas
  chegar ao nível 10 por bot exigiria uma IA de Tetris de verdade. É jogo
  humano mesmo, ~5–10 min. Ainda pendente — não refeito depois da E09/E10.
- **Playtest manual de ghost/hold/hard drop/DAS-ARR/rotação 180°** — validado
  por teste unitário + verificação headless (Xvfb/xdotool) com screenshot,
  mas nenhum humano jogou ainda pós-E09/E10. Vale sentir o "feel" do DAS/ARR
  (167 ms / 33 ms) num teclado de verdade.
- Nenhuma pergunta em aberto no momento — segui o roteiro da SDD nas decisões
  de escopo; qualquer desvio está documentado acima ou nos commits.
