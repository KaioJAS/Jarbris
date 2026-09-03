# Etapa 02 — Game loop e timing determinístico

**Objetivo:** loop de passo fixo a 60 Hz, desacoplado do framerate de
renderização, com máquina de estados esqueleto.

**Depende de:** E01.
**Duração estimada:** 3–4 h.
**Entregável:** contador de ticks na tela que avança exatamente 60/s
independente do FPS.

---

## Tarefas

### T02.1 — Loop de passo fixo

Implementar em `main.c` exatamente o padrão de `docs/01-arquitetura.md` §7:
acumulador, clamp de 0.25 s contra espiral da morte, `game_update` em passo
fixo, `render_frame` uma vez por frame recebendo o alpha de interpolação.

### T02.2 — `game_update`

```c
void game_update(Game *g, const InputState *in, double dt);
```

Nesta etapa apenas incrementa `g->tick` e `g->elapsed += dt`. A lógica real
entra nas próximas etapas.

### T02.3 — Máquina de estados esqueleto

`switch (g->state)` com os seis estados de `types.h`. Nesta etapa só
`STATE_MENU` e `STATE_PLAYING` fazem algo; os outros são `break;`.

Transições nesta etapa: `MENU --Enter--> PLAYING --Esc--> MENU`.

### T02.4 — Overlay de debug

F3 alterna um overlay com: FPS real, ticks acumulados, `accumulator` atual,
estado corrente. Este overlay será útil em todas as etapas seguintes — invista
nele agora.

### T02.5 — VSync opcional

Flag `--novsync` para desativar `SDL_RENDERER_PRESENTVSYNC`. Necessário para o
teste de independência de framerate.

---

## Termos de aceite

| # | Critério |
|---|---|
| A02.1 | Em 10 s de execução, `tick` fica entre 595 e 605 |
| A02.2 | Com `--novsync` (FPS livre, centenas), `tick` continua em ~600 em 10 s |
| A02.3 | Travar a janela por 3 s (arrastando) não gera avalanche de updates |
| A02.4 | F3 mostra/esconde o overlay de debug |
| A02.5 | Enter entra em PLAYING, ESC volta pro MENU |
| A02.6 | Sem vazamento **no código do Jarbris**: sanitizer limpo ao fechar |

> `SDL_Init` e os drivers X11/Mesa "vazam" na saída sob LeakSanitizer — são
> falsos positivos em código de terceiros, não no Jarbris. Crie
> `tools/lsan.supp` com linhas `leak:libX11`, `leak:libGLX`, `leak:libGL`,
> `leak:radeonsi_dri`, `leak:i965_dri`, `leak:swrast` etc. e rode com
> `LSAN_OPTIONS=suppressions=tools/lsan.supp`. A02.6 vale para o que sobra
> depois das supressões. Documente o arquivo no README.

---

## Testes

```bash
# T1 — taxa de tick com vsync
./build/jarbris --debug-ticks 10        # imprime ticks após 10 s

# T2 — taxa de tick sem vsync
./build/jarbris --novsync --debug-ticks 10

# T3 — anti espiral: arraste a janela por 3 s e confira que o tick
#      não pula centenas de unidades de uma vez

# T4 — sanitizer
cmake -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build && ./build/jarbris
```

**Teste unitário** (`tests/test_gravity.c`, parte 1): simular 600 chamadas de
`game_update` com `dt = 1.0/60` e verificar `elapsed ≈ 10.0` com tolerância de
`1e-9`.

---

## Checklist

- [ ] Acumulador de passo fixo implementado
- [ ] Clamp de 0.25 s contra espiral da morte
- [ ] `game_update(g, in, dt)` com assinatura definitiva
- [ ] Alpha de interpolação passado ao render
- [ ] `switch` da máquina de estados com os 6 estados
- [ ] Transições MENU ↔ PLAYING
- [ ] Overlay de debug no F3 (FPS, tick, accumulator, estado)
- [ ] Flag `--novsync`
- [ ] Tick estável a 60/s com e sem vsync
- [ ] `tools/lsan.supp` para os falsos positivos de SDL/X11/Mesa
- [ ] Tag `etapa-02`
