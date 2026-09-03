# Etapa 10 — Input: DAS, ARR e remapeamento

**Objetivo:** controle responsivo de nível competitivo. É o que separa um clone
que parece "duro" de um que parece profissional.

**Depende de:** E09.
**Referência obrigatória:** contexto §10.
**Duração estimada:** 3–4 h.

---

## Tarefas

### T10.1 — Camada de input abstrata

`input.c` traduz eventos SDL numa struct pura, sem que `game.c` conheça
`SDL_Scancode`:

```c
typedef enum {
    ACT_LEFT, ACT_RIGHT, ACT_SOFT_DROP, ACT_HARD_DROP,
    ACT_ROT_CW, ACT_ROT_CCW, ACT_ROT_180, ACT_HOLD,
    ACT_PAUSE, ACT_RESTART, ACT_COUNT
} Action;

typedef struct {
    bool held[ACT_COUNT];       /* pressionada agora            */
    bool pressed[ACT_COUNT];    /* borda de subida neste tick   */
    bool released[ACT_COUNT];   /* borda de descida neste tick  */
} InputState;
```

`pressed` e `released` são consumidos por tick e limpos no início do próximo.

### T10.2 — DAS e ARR

Contexto §10: DAS = 10 frames (~167 ms), ARR = 2 frames (~33 ms).

```c
typedef struct {
    int  direction;       /* -1, 0, +1        */
    int  das_counter;
    int  arr_counter;
    bool das_charged;
} ShiftState;
```

Lógica por tick:

1. Toque inicial → move 1 célula imediatamente, `das_counter = 0`
2. Enquanto segura → `das_counter++`; ao atingir `JB_DAS_FRAMES`,
   `das_charged = true`
3. Carregado → move a cada `JB_ARR_FRAMES` ticks
4. Soltar → zera tudo

### T10.3 — Troca de direção com DAS carregado

Se o jogador está segurando → e aperta ←, a direção inverte e o DAS
**recarrega do zero**. Não herdar a carga: manter é o comportamento de alguns
jogos, mas confunde a maioria dos jogadores.

### T10.4 — Ambas as direções pressionadas

Convenção: a **última tecla pressionada** vence. Soltar a mais recente devolve o
controle à que continua pressionada, com DAS recarregado.

### T10.5 — Rotação de 180° (extensão)

Tecla dedicada (A, por exemplo). Não faz parte da Guideline — implementar como
duas rotações com testes de kick próprios, e documentar no README como extensão
do Jarbris.

### T10.6 — Remapeamento

Menu de controles gravando em `settings.ini` (via `storage.c`, E11). Mapa
padrão:

| Ação | Tecla |
|---|---|
| Mover | ← → |
| Soft drop | ↓ |
| Hard drop | Espaço |
| Rotação horária | ↑ ou X |
| Rotação anti-horária | Z ou Ctrl |
| Rotação 180° | A |
| Hold | C ou Shift |
| Pausa | Esc ou P |
| Reiniciar | R |

### T10.7 — DAS/ARR ajustáveis

Expor nos settings, com faixa de 1–20 frames para DAS e 0–10 para ARR
(ARR = 0 significa deslocamento instantâneo até a parede). Jogadores sérios
esperam poder ajustar.

---

## Termos de aceite

| # | Critério |
|---|---|
| A10.1 | Toque rápido move exatamente 1 célula |
| A10.2 | Segurar move 1 célula, espera ~167 ms, depois repete a cada ~33 ms |
| A10.3 | Soltar interrompe o auto-repeat no mesmo tick |
| A10.4 | Inverter direção recarrega o DAS do zero |
| A10.5 | Com ambas pressionadas, a mais recente vence |
| A10.6 | Nenhuma entrada é perdida a 60 fps |
| A10.7 | ARR = 0 desloca até a parede num tick |
| A10.8 | Remapeamento persiste após reiniciar o jogo |
| A10.9 | `game.c` não referencia nenhum símbolo SDL |

---

## Testes

`tests/test_input.c` (com `InputState` sintético, sem SDL):

```c
/* T1  1 tick pressionado → 1 movimento                         */
/* T2  9 ticks segurando → ainda 1 movimento (DAS não carregou) */
/* T3  10 ticks → DAS carrega                                   */
/* T4  12 ticks → 2 movimentos (1 inicial + 1 do ARR)           */
/* T5  soltar zera das_counter e das_charged                    */
/* T6  inverter direção recarrega DAS                           */
/* T7  ambas pressionadas: a última vence                       */
/* T8  ARR = 0 move até colidir num único tick                  */
/* T9  pressed[] é limpo no tick seguinte                       */
```

**Teste manual:** com DAS carregado, atravessar o campo inteiro de parede a
parede. Deve ser fluido e previsível, sem engasgo nem overshoot.

---

## Checklist

- [ ] `Action` enum e `InputState` sem tipos SDL
- [ ] `held` / `pressed` / `released` com bordas corretas
- [ ] `ShiftState` com DAS e ARR
- [ ] Movimento inicial imediato ao toque
- [ ] DAS de 10 frames, ARR de 2 frames
- [ ] Inversão de direção recarrega DAS
- [ ] Última tecla vence quando ambas pressionadas
- [ ] Rotação 180° documentada como extensão
- [ ] Menu de remapeamento
- [ ] DAS/ARR ajustáveis nos settings
- [ ] 9 testes unitários passando
- [ ] Teste manual de travessia do campo
- [ ] Tag `etapa-10`
