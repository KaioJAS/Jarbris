# Handoff — Jarbris

Estado em: fim da E12 + assets de áudio reais (síntese) + E13 em andamento
(build Release configurado, `.deb` funcionando — ver "E13" abaixo). Tag mais
recente ainda é **`v0.1.0`** (fim da E08) — nada depois disso foi taguado
ainda, por escolha do usuário; a tag final da E13 é `v1.0.0`, mas a etapa
não está completa (falta CI, README público, cross-compile). Ramo `main`,
working tree limpo. Para quem pegar o projeto a partir daqui — sessão nova,
outra pessoa, ou eu mesmo mais tarde.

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
make test                  # ctest, 13/13 alvos
make docker                # shell dentro do container (tudo pré-instalado lá)
```

`./build/jarbris` abre num **boot screen** (~1.6s, nome "JARBRIS" com
fade-in) e cai no **menu principal** (PLAY/START LEVEL/CONTROLS/RECORDS/
QUIT, navega com ↑↓, Enter seleciona). **Enter** em PLAY começa (countdown
de 3), **←/→** movem (com DAS/ARR de verdade), **X/Z** giram (com wall kick
de verdade, incluindo detecção de T-spin/mini via 3-corner method), **A**
roda 180° (extensão fora da Guideline), **Espaço** faz hard drop, **C/Shift**
dá hold, **↓** segura pra soft drop, **Esc/P** pausa (esconde o campo) ou
volta ao menu (do game over), **R** reinicia (do game over), **F3** liga o
overlay de debug. Peças caem, empilham, completam linha (com flash/partículas/
popup de score), sobem de nível, pontuam (com bônus de T-spin e streak de
Back-to-Back ×1.5), mostram ghost e next queue, tremem a tela em hard
drop/quad/level-up. Efeitos sonoros e música tocam via SDL2_mixer — os 8 SFX
(`assets/sfx/*.wav`) e a trilha (`assets/music/theme.wav`) são sintetizados
por código (`tools/gen_audio.py`, pós-E12 — ver "Decisões deliberadas");
se algum arquivo for apagado, o `audio_play_*` correspondente vira no-op
silencioso, nunca crasha. Game over detecta block out e lock out, mostra
estatísticas e salva score em
`~/.local/share/jarbris/scores.dat` (nome fixo "PLAYER" — tela de entrada de
nome por caractere não foi construída, ver "Próximo"). Settings (DAS/ARR +
remapeamento de teclas, feito na tela CONTROLS) persistem em `settings.ini`
na mesma pasta — **`sfx_volume`/`music_volume` também persistem aí, mas só
são aplicados 1x no boot; não existe UI nem tecla pra ajustá-los em jogo**
(ver "Pontas soltas" abaixo, correção de uma afirmação errada que estava
aqui antes).

## O que já foi entregue (E00–E12)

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
| `7795c3d` | **E11 parte 1** (sem tag): máquina de estados completa — `STATE_COUNTDOWN`/`STATE_PAUSED`/`STATE_GAME_OVER` deixam de ser becos sem saída. Countdown de 3s, pausa esconde o campo, `TopOutReason` (block out + lock out, novo), nível inicial (`start_level`) sem mudar `scoring.c` |
| `caedca6` | **E11 parte 2** (sem tag): `storage.c` sai do stub — `scores.dat`/`settings.ini` em `$XDG_DATA_HOME/jarbris` ou `~/.local/share/jarbris`, texto simples, tolerante a arquivo ausente/corrompido. Biblioteca `jarbris_storage` própria (sem SDL) pra testar em `ctest` puro |
| `4ce0ef2` | **E11 parte 3** (sem tag): menu navegável de verdade (PLAY/START LEVEL/CONTROLS/RECORDS/QUIT), remapeamento funcional na tela CONTROLS, tela RECORDS lendo `scores.dat`. + fix de arquitetura em `input.c` (ver armadilhas abaixo) |
| `de1c8a4` | **E12 parte 1** (sem tag): motor de animação SDL-free — `tween.c`/`shake.c`/`particles.c` (novos, em `jarbris_core`), pool fixo de 256 partículas (zero malloc), `FxEvents` acumulado em `game.c` (`Game.fx`, nunca zerado sozinho) |
| `88e3a88` | **E12 parte 2** (sem tag): catálogo de animações ligado no `render.c` — lock flash, hard drop trail, level-up pulse, hold flash, spawn fade, game-over fade, floaters de score, `update_fx` consumindo `Game.fx` 1x por `render_frame` |
| `1525c0d` | **E12 parte 3** (sem tag): integração SDL2_mixer (`audio.c`/`audio.h` novos) — `audio_init/play_sfx/play_music/set_*_volume`, resolução de caminho em 3 tentativas, no-op silencioso sem asset (nenhum `.wav`/`.ogg` real incluído, decisão do usuário — só a plumbing) |
| `63dfbfc` | **E12 parte 4** (sem tag, opcional/T12.6): detecção de T-spin (3-corner method, incl. TST kick) + Back-to-Back — streak ×1.5 em clears consecutivos de quad/T-spin |
| `2a6f5a1` | **E12 parte 5** (sem tag, T12.8): `STATE_BOOT` novo (primeiro valor do enum `GameState`), `draw_boot_screen` com fade-in de 0.3s, ~1.6s antes do menu |

Cada entrega passou, no momento do commit, por: `-Wall -Wextra -Wpedantic
-Werror` limpo (Debug — é o que `make build` usa; Release não é testado por
padrão, mas o warning conhecido de lá já foi corrigido), `ctest` 13/13 alvos,
`clang-format` limpo, `grep -rn SDL src/core/` vazio, build no
container, e **build a partir de `git clone` limpo** (pegou bug real uma vez
— ver abaixo). Reproduza isso pra qualquer etapa nova. Plano técnico de
implementação (arquivo-por-arquivo, com assinaturas) de cada etapa a partir
da E09 fica em `especificacoes-jarbris/EXX-plano-tecnico.md`, complementar à
spec de produto `EXX-*.md` (E11 e E12 não ganharam um desses — foram
planejadas e implementadas direto na thread principal, sem subagente
`planner`, por pedido do usuário de manter o ritmo visível).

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
- **BUG REAL descoberto na E11 (corrigido): `input_poll()` zerava
  `pressed[]`/`released[]` a cada chamada, mas o render loop (que chama
  `input_poll`) e o passo fixo de 60 Hz (`game_update`) rodam em taxas
  diferentes.** Sempre que o render roda mais rápido que os ticks —
  headless sem vsync (é o caso de qualquer teste com Xvfb), ou um monitor
  144 Hz+ mesmo COM vsync — vários `input_poll()` acontecem entre dois
  ticks, e um toque rápido podia ser sobrescrito antes do jogo consumir.
  Fix: `input_poll` agora ACUMULA (OR) as bordas; `input_end_tick` (nova
  função em `input.h`/`input.c`) limpa isso só depois que um `game_update()`
  de verdade rodou — `main.c` chama `input_end_tick(&input)` logo após cada
  `game_update` dentro do `while (accumulator >= JB_FIXED_DT)`. Isso é
  arquitetural, não específico do menu — hard drop/hold/pausa/restart
  (qualquer ação de `pressed[]`) tinham o mesmo risco, só que o menu expôs
  primeiro porque a navegação depende de toques isolados sem repetição.
- **Testes headless com `xdotool key` (toque único, ~12 ms) continuam
  não-confiáveis** mesmo depois do fix acima — o fix resolve "o toque foi
  capturado por um poll mas perdido antes do tick consumir", não "nenhum
  poll nunca amostrou o toque porque ele durou menos que um frame". Use
  `xdotool keydown` + `sleep` + `keyup` (≥100 ms) pra testes headless
  confiáveis. Teclado físico não tem esse problema (toque humano dura
  dezenas de ms).
- **`FxEvents` (E12) precisou de uma 3ª granularidade de acumulação,
  diferente das duas já existentes.** `InputState.pressed[]/released[]`
  acumula por *poll* e é consumido 1x por *tick* (`input_end_tick`, ver
  acima). `Game.fx` acumula por *tick* e é consumido 1x por *render_frame*
  (main.c zera `game.fx` logo depois de `render_frame()` retornar) — é o
  inverso do caso do input, porque agora o render pode ser mais lento que
  os ticks. Mas SFX (T12.7) não podia usar nenhuma das duas: um evento real
  do jogo (ex.: line clear) tem que disparar o som exatamente 1x, nem por
  poll nem por frame de render — por *tick de jogo*. Solução: `main.c`
  guarda `FxEvents fx_before = game.fx` antes de cada `game_update()` e
  compara depois, tick a tick, pra decidir quais `audio_play_sfx()` chamar
  — um terceiro padrão de diff, não de acumula-e-zera.
- **Adicionar `STATE_BOOT` como primeiro valor do enum `GameState`
  quebrou ~20 asserts em `test_game.c`** que assumiam `game_init()` cair
  direto em `STATE_MENU`. Corrigido com um helper novo `init_past_boot()`
  aplicado só nos ~7 pontos que dependiam da transição natural boot→menu
  (testes que já faziam override direto de `g.state = STATE_PLAYING` não
  foram afetados). Se nascer outro `GameState` no início da máquina de
  estados, o mesmo padrão de quebra é esperado — procurar por
  `game_init(&g` sem `init_past_boot` em volta.
- **`SDL_INIT_AUDIO` foi adicionado em `main.c` (E12 parte 3) e verificado
  explicitamente contra CI/headless sem dispositivo de áudio nenhum**
  (ALSA falha) — `Mix_OpenAudio` falha graciosamente, `audio_init()`
  retorna `false`, loga uma vez, e o jogo continua rodando normalmente
  (`exit:0`). Testado dentro do container, que não tem device de áudio.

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
  **Resolvido na E11 parte 3** — remapeamento e persistência de DAS/ARR
  funcionam de verdade agora, via a tela CONTROLS do menu.
- **`game.c`/`jarbris_core` NUNCA chama `storage_*` nem `input_set_keymap`
  diretamente** — mesmo `storage.c` sendo SDL-free (poderia, em tese,
  linkar sem violar a regra de "zero SDL"), isso quebraria o isolamento de
  `jarbris_core` como lib standalone testável sem plataforma nenhuma.
  Padrão usado: `game.c` só REGISTRA a intenção num campo do `Game`
  (`Game.pending_remap` pro remapeamento; a transição pra
  `STATE_GAME_OVER` pro score) — quem aplica de verdade (`input_set_keymap`,
  `storage_save_score`, `storage_save_settings`) é sempre o `main.c`. Não
  repetir a tentação de "só chamar direto, é mais simples" numa etapa
  futura.
- **Navegação do menu (E11) reaproveita `Action` já existentes** —
  `ACT_ROT_CW` (Up/X) e `ACT_SOFT_DROP` (Down) viram "menu up/down",
  `ACT_LEFT`/`ACT_RIGHT` ajustam o nível inicial — em vez de criar
  `ACT_UP`/`ACT_DOWN` só pro menu. Zero conflito real: essas Actions não
  fazem nada fora de `STATE_PLAYING`. X também move a seleção pra cima
  (é scancode extra de `ACT_ROT_CW`) — reconhecido, não é bug.
- **Remapeamento (tela CONTROLS) só troca o slot 0** de até 3 scancodes por
  Action — não dá pra ter 2 teclas customizadas pela UI (os defaults com 2-3
  teclas, tipo `ACT_ROT_CCW` = Z/Ctrl, continuam valendo nos slots 1-2 até
  alguém rebindar de novo). Simplificação deliberada pra não construir uma
  UI de "escolha qual slot" nesta etapa.
- **Nome do score é sempre "PLAYER"** — não existe tela de entrada de nome
  por caractere. `storage_save_score` já funciona de ponta a ponta (testado
  com o jogo real, não só em unit test), só falta a UI de digitar o nome.
- **Áudio (E12 T12.7): a integração SDL2_mixer nasceu sem assets reais**
  (escolha explícita do usuário na época — "Só a integração SDL2_mixer,
  Recomendado" — porque eu não gero nem baixo áudio de verdade). **Pós-E12,
  resolvido de outro jeito**: o usuário reportou "não ouvi nenhum som" e,
  em vez de assets baixados de algum banco, escrevi `tools/gen_audio.py` —
  síntese procedural (onda quadrada/triangular/senoidal com envelope, mesma
  categoria que Bfxr/sfxr) que gera os 8 `.wav` de SFX e a trilha
  `theme.wav` direto em código Python, sem depender de internet nem de
  licenciar nada de terceiro. Rodar `python3 tools/gen_audio.py` de novo
  regenera tudo (idempotente, sobrescreve). `audio.c`/`audio.h` continuam
  com a API completa (`init/shutdown/play_sfx/play_music/stop_music/
  set_*_volume`) e o no-op silencioso se um arquivo for apagado — só a
  premissa "sem asset nenhum" que mudou.
- **Valores de bônus de T-spin (`JB_SCORE_TSPIN=400`, `JB_SCORE_TSPIN_MINI=
  100`, em `config.h`) são interpretação própria, não da spec.**
  `docs/00-contexto-investigativo.md §7` só dá a tabela single/double/
  triple/quad e o multiplicador B2B ×1.5 — não especifica pontuação de
  T-spin. Documentado com comentário proeminente no `config.h` de propósito
  (instrução global: nunca inventar comportamento escondido). Mini vale
  1/4 do pleno, mesma proporção usada entre single e quad.
- **T12.6 (T-spin/B2B) era opcional na spec e foi implementado mesmo
  assim** — escolha do usuário ("Fazer as duas") quando perguntado se
  fazia só o obrigatório (T12.8, boot screen) ou os dois.

## Pontas soltas conhecidas (auditoria pós-E12, áudio+animação)

Passei o catálogo inteiro de `FxEvents`/`update_fx`/`audio.c` a limpo depois
da E12 pra achar o que ficou plugado só "pela metade". Achado: a plumbing
(`game.c` seta o flag → `render.c`/`audio.c` consome) está 100% completa —
nenhum campo de `FxEvents` fica órfão, todo `draw_*`/`tween_start` é chamado.
O que falta é **UI pro jogador controlar coisas que só existem hoje como
campo de dado**:

- **Volume de SFX/música (A12.8) não é ajustável em jogo.**
  `Settings.sfx_volume`/`music_volume` persistem certinho em `settings.ini`
  e são aplicados 1x no boot (`audio_set_sfx_volume`/`audio_set_music_volume`
  em `main.c`), mas não existe tecla, item de menu nem UI nenhuma pra mudar
  isso rodando — só editando o `.ini` na mão. A11.8 tecnicamente "passa" (os
  volumes SÃO independentes um do outro), mas o critério provavelmente
  pretendia dizer "ajustável pelo jogador". **Uma versão anterior deste
  HANDOFF.md dizia errado** que isso era "feito na tela CONTROLS" — não é,
  CONTROLS só tem remapeamento de tecla. Corrigido acima.
- **Screen shake (A12.3) não é desativável pelo jogador**, pela mesma razão:
  `Renderer.shake_enabled` existe, o código já respeita ele direito (o shake
  continua decaindo em segundo plano, só o deslocamento visual é ignorado —
  ver comentário em `render.c` perto de `shake_enabled`), mas está hardcoded
  `true` na inicialização e nada no jogo consegue virar `false`.
- **`audio_stop_music()` existe em `audio.h`/`audio.c` mas nunca é chamada
  em lugar nenhum.** A trilha (`assets/music/theme.wav`, real desde pós-E12)
  toca 1x no boot em loop infinito e nunca para nem troca — mesma música em
  MENU/PLAYING/PAUSED/GAME_OVER. Agora que dá pra ouvir de verdade, ainda
  não foi decidido se isso é intencional (jogo curto, uma trilha só já basta)
  ou se faltou tocar/pausar por estado — permanece sem decisão tomada.
- **T-spin (T12.6) não tem SFX próprio, mesmo com assets reais agora.**
  `SfxId` não tem `SFX_TSPIN` — um T-spin travando (com ou sem linha) sempre
  soa como `SFX_LOCK`/`SFX_LINE_CLEAR`/`SFX_QUAD` genérico, apesar de ganhar
  popup de score e cor diferenciados no visual. Pra dar um som distinto,
  precisa de um `SfxId` novo (ex.: `SFX_TSPIN`), gerar o `.wav` correspondente
  em `tools/gen_audio.py`, e um branch em `main.c` (hoje o branch de SFX olha
  só `game.fx.quad`/`game.clear.count`, não `game.clear.tspin`/o branch de
  T-spin sem linha em `lock_active_piece`).

Nenhuma dessas quatro é um bug de funcionamento — o jogo não trava, não
quebra teste, não diverge de nenhum termo de aceite *escrito*. São decisões
de escopo que nunca foram tomadas explicitamente (ao contrário das outras
decisões desta seção, que foram). Se algum dia importar, a forma mais barata
de resolver as duas primeiras juntas é 1-2 itens novos na tela CONTROLS
(ex.: "SFX volume ◄►", "Music volume ◄►", "Screen shake ON/OFF") reusando
`ACT_LEFT`/`ACT_RIGHT` do jeito que a seleção de nível inicial já faz.

## Estrutura

```
src/core/       C puro, ZERO include de SDL (verificado toda etapa) —
                agora inclui tween.c/shake.c/particles.c (E12, SDL-free)
src/platform/   SDL: render.c (campo+HUD+menu+overlay+fonte 5x7 p/ debug+
                catálogo de animação+boot screen), input.c,
                storage.c (SDL-free — lib própria jarbris_storage),
                anim.c (stub — a lógica de animação real ficou em
                src/core/tween.c+shake.c+particles.c, não aqui), audio.c
include/jarbris/  headers espelhando os módulos
tests/          13 alvos ctest (13/13), um por módulo —
                tests/CMakeLists.txt precisa ganhar uma entrada nova sempre
                que nascer um test_*.c (test_storage é um caso especial: liga
                em jarbris_storage, não jarbris_core — ver CMakeLists.txt raiz)
assets/fonts/   DejaVu Sans/Bold (Bitstream Vera License) + LICENSE-DEJAVU.txt
assets/sfx/     8 SFX .wav sintetizados (tools/gen_audio.py, pós-E12)
assets/music/   theme.wav sintetizado (idem)
tools/lsan.supp supressões de leak do SDL/X11/Mesa (falso-positivo conhecido)
tools/gen_audio.py  regenera todo assets/sfx+music por síntese (idempotente)
tools/build_deb.sh  monta o .deb (E13 T13.3) — lê a versão do CMakeLists.txt
```

## E13 em andamento (build, empacotamento, distribuição)

Tag final é `v1.0.0`, mas a etapa **não está completa** — feito até agora:

| Item | Status |
|---|---|
| T13.1 — build Release | ✅ `-O2`, sem sanitizer, stripped (`-s` no link). `CMAKE_C_FLAGS_RELEASE` setado explícito (o default do CMake é `-O3`, a spec pede `-O2`) |
| T13.1 (achado no processo) | ✅ fix de um `-Wformat-truncation` novo em `draw_menu_records` (render.c) — só aparece em Release/-O2+, mesma categoria do `kick_buf` da E10 |
| Versão única (não era T13.x, mas bloqueava T13.3) | ✅ `project(jarbris VERSION 0.13.0 LANGUAGES C)` no CMakeLists.txt + `JB_VERSION` compilado em `main.c` — `--version` estava hardcoded "E10 DAS/ARR..." (bug antigo, corrigido). **0.13.0 é placeholder** (convenção "0.<nº da etapa>"), não uma decisão formal de versionamento — troca por `v1.0.0` de verdade no fim da E13 |
| T13.3 — pacote portátil / `.deb` | ✅ **`.deb`** via `tools/build_deb.sh` (o usuário pediu isso em vez do tarball com `lib/`+`jarbris.sh` da spec original — mesmo objetivo, formato diferente). Testado com `apt install ./jarbris_0.13.0_amd64.deb` numa Ubuntu 24.04 limpa (resolve `Depends` sozinho) e rodando de `/tmp` (fora de qualquer path do pacote) |
| T13.7 — asset relativo ao executável | ✅ `open_font_robust`/`resolve_asset_path` ganharam uma 4ª tentativa (`/usr/share/jarbris/<rel>`) — as 3 antigas (CWD/exe-relativas) não cobrem o layout FHS de um pacote instalado (`/usr/bin` + `/usr/share` são pastas irmãs). Testado de verdade em container, instalando o `.deb` e rodando fora de qualquer diretório relacionado |
| T13.2 — Dockerfile multi-stage (runtime enxuto) | ❌ não feito — o `Dockerfile` atual é só de desenvolvimento (`ubuntu:24.04` + `-dev` de tudo), não o multi-stage builder+runtime da spec |
| T13.4 — AppImage | ❌ não feito (opcional na spec) — exigiria baixar `linuxdeploy` da internet |
| T13.5 — cross-compile Windows | ❌ explicitamente adiado pelo usuário ("por agora não vamos fazer isso") |
| macOS (fora da spec original, perguntado pelo usuário) | ❌ inviável cross-compile daqui — precisa do SDK da Apple, que não pode ser extraído fora de um Mac por licença; caminho real é CI com runner `macos-latest` |
| T13.6 — CI GitHub Actions | ❌ não feito — sem `git remote` configurado neste repo, não dá pra verificar rodando de verdade, só autorar o YAML |
| T13.8 — README público | ❌ ainda descreve só até E10, não fala de E12/E13 |
| T13.9 — LICENSE/CREDITS | ✅ já existiam desde antes da E13 |
| T13.10 — checklist Steam | ❌ não aplicável agora (exige revisão jurídica e conta Steamworks) |

Pendências reais (documentadas acima em "Decisões deliberadas", não são
bugs, mas são trabalho real se algum dia importar): tela de entrada de nome
por caractere pro score (hoje sempre "PLAYER"), remapeamento de mais de 1
slot por Action pela UI, arquivos de asset de áudio reais (SFX .wav, música
.ogg — a plumbing do SDL2_mixer já está pronta e testada, só falta o
conteúdo). Nenhuma etapa numerada foi reservada pra essas três — entram
onde fizer sentido quando/se importar.

## Pendente do lado do usuário

- **Playtest manual até o nível 10** (100 linhas) — verifiquei o pipeline
  completo (`lock → clear → score com nível anterior → level-up`) com testes
  determinísticos e uma simulação de bot que chegou ao nível 2 real, mas
  chegar ao nível 10 por bot exigiria uma IA de Tetris de verdade. É jogo
  humano mesmo, ~5–10 min. Ainda pendente — não refeito desde a E08.
- **Playtest manual de ghost/hold/hard drop/DAS-ARR/rotação 180°/menu/game
  over/pausa** — validado por teste unitário + verificação headless
  (Xvfb/xdotool) com screenshot em cada etapa, mas nenhum humano jogou uma
  partida completa ainda pós-E09/E10/E11. Vale sentir o "feel" do DAS/ARR
  (167 ms / 33 ms) e da navegação do menu num teclado de verdade.
- Nenhuma pergunta em aberto no momento — segui o roteiro da SDD nas decisões
  de escopo; qualquer desvio está documentado acima ou nos commits.
