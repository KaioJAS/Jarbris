# Etapa 12 — Animações, feedback visual e áudio

**Objetivo:** o jogo deixa de parecer protótipo. Esta etapa não adiciona
mecânica; adiciona a sensação de que cada ação importa.

**Depende de:** E11.
**Duração estimada:** 6–8 h.

---

## Tarefas

### T12.1 — Sistema de animação

```c
typedef struct {
    double   elapsed, duration;
    bool     active;
    EaseType ease;
} Tween;

double tween_value(const Tween *t);   /* 0..1 já com easing aplicado */
void   tween_start(Tween *t, double duration, EaseType e);
void   tween_update(Tween *t, double dt);
```

Easings mínimas: `EASE_LINEAR`, `EASE_OUT_QUAD`, `EASE_OUT_CUBIC`,
`EASE_OUT_BACK`, `EASE_OUT_ELASTIC`.

Um sistema genérico agora evita cinco timers ad-hoc espalhados depois.

### T12.2 — Catálogo de animações

| Evento | Animação | Duração |
|---|---|---|
| Peça trava | flash branco rápido + squash vertical | 80 ms |
| Hard drop | rastro vertical + shake leve da tela | 120 ms |
| Line clear (1–3) | flash + encolher a partir do centro | 300 ms |
| **Quad** | flash mais forte + shake + partículas | 450 ms |
| Pilha desce | slide com ease-out para a posição nova | 150 ms |
| Level up | pulso na borda do campo + texto subindo | 600 ms |
| Hold usado | slot pisca e a peça "entra" nele | 150 ms |
| Peça nasce | fade-in rápido | 60 ms |
| Game over | pilha vira cinza de baixo para cima | 800 ms |

### T12.3 — Screen shake

```c
void shake_add(Shake *s, double intensity, double duration);
```

Deslocamento em `render_frame`, decaindo com o tempo. **Sempre desativável nos
settings** — é gatilho de desconforto para parte dos jogadores.

Intensidades: hard drop 2 px, quad 6 px, level up 3 px.

### T12.4 — Partículas

Pool fixo (alocação estática, sem `malloc` no game loop) de ~256 partículas.
Emitidas no line clear, com a cor dos blocos removidos. Gravidade leve, fade-out.

### T12.5 — Números flutuantes

Ao pontuar, texto sobe e desaparece perto da linha limpa: `+800`, `+1200`.
Feedback imediato e legível.

### T12.6 — Detecção de spin (opcional)

Contexto §7: com `last_kick_index` da E06 já registrado, dá para detectar T-spin
pelo método dos 3 cantos (a última ação da peça tem de ter sido rotação; 3 dos 4
cantos diagonais do centro do T ocupados). Regra "3-corner no-kick" da Guideline
pós-2006: se a rotação final usou wall kick, é *T-spin mini* — **exceto** quando
o kick foi o teste 5 (`last_kick_index == 4`) das transições `0→R`/`2→L` (o kick
"TST"), que promove automaticamente a T-spin pleno. Se implementar, adicione
Back-to-Back (×1.5) junto — os dois só fazem sentido em conjunto.

### T12.7 — Áudio

Antes: adicionar `find_package(SDL2_mixer REQUIRED)` ao `CMakeLists.txt`, linkar
`SDL2_mixer::SDL2_mixer` no alvo `jarbris` e garantir `libsdl2-mixer-dev` no
`Dockerfile` (e `libsdl2-mixer-2.0-0` no estágio runtime da E13).

SDL2_mixer. SFX necessários: mover, rotacionar, lock, line clear, quad, hold,
level up, game over.

**Regras de licença** (contexto §2):
- Nunca usar *Korobeiniki* nem arranjo dela
- Trilha original própria ou música em domínio público sem associação ao gênero
- SFX: gerados (Bfxr, sfxr) ou de banco CC0 (freesound com filtro CC0)
- Registrar toda origem e licença em `assets/CREDITS.md`

Volumes separados para música e SFX nos settings.

### T12.8 — Identidade visual

Definir de vez a paleta própria, a fonte e o layout do Jarbris — distintos dos
jogos oficiais (contexto §2). Boot screen com o nome Jarbris.

---

## Termos de aceite

| # | Critério |
|---|---|
| A12.1 | Todas as 9 animações do catálogo implementadas |
| A12.2 | Nenhuma animação bloqueia o input (exceto o clear, por design) |
| A12.3 | Shake desativável e desligado corretamente |
| A12.4 | Pool de partículas nunca aloca em runtime |
| A12.5 | 60 fps estáveis com 4 linhas limpas e partículas ativas |
| A12.6 | Números flutuantes legíveis e não sobrepostos |
| A12.7 | Todo SFX toca no evento certo, sem atraso perceptível |
| A12.8 | Volumes independentes de música e SFX |
| A12.9 | `assets/CREDITS.md` com licença de cada asset |
| A12.10 | Nenhum asset viola as regras legais do contexto §2 |

---

## Testes

```c
/* T1  tween_value retorna 0.0 no início e 1.0 no fim         */
/* T2  cada easing é monotônica de 0 a 1                      */
/* T3  tween inativo não avança                               */
/* T4  shake decai a 0 e não deixa offset residual            */
/* T5  emitir 300 partículas com pool de 256 não estoura      */
/* T6  animações são independentes de framerate (dt variável) */
```

**Teste de performance:**

```bash
./build/jarbris --stress    # quad + partículas + shake simultâneos
# medir com o overlay F3: FPS não pode cair abaixo de 58
```

**Teste de licença:** revisar `assets/CREDITS.md` item por item contra as regras
do contexto §2 antes de fechar a etapa.

---

## Checklist

- [ ] Sistema `Tween` com 5 easings
- [ ] 9 animações do catálogo
- [ ] Screen shake com decaimento
- [ ] Toggle de shake nos settings
- [ ] Pool estático de partículas
- [ ] Números flutuantes de score
- [ ] Detecção de spin + B2B (opcional)
- [ ] `find_package(SDL2_mixer)` no CMake, alvo linkado, Dockerfile atualizado
- [ ] SDL2_mixer integrado
- [ ] 8 SFX mapeados
- [ ] Trilha original ou CC0 — nunca Korobeiniki
- [ ] `assets/CREDITS.md` completo
- [ ] Volumes separados
- [ ] Paleta, fonte e boot screen próprios
- [ ] 6 testes unitários passando
- [ ] Teste de stress a 60 fps
- [ ] Revisão legal dos assets
- [ ] Tag `v0.3.0`
