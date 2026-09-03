# Etapa 05 — Gravidade, colisão e lock delay

**Objetivo:** a peça cai sozinha, encosta, espera meio segundo e trava.
É aqui que o Jarbris vira jogo.

**Depende de:** E04.
**Referência obrigatória:** contexto §9 e §10.
**Duração estimada:** 4–6 h.
**Entregável:** peças caindo, empilhando e travando com feel correto.

---

## Tarefas

### T05.1 — Gravidade acumulada

```c
g->gravity_accum += dt;
double delay = gravity_delay_seconds(g->level);
while (g->gravity_accum >= delay) {
    g->gravity_accum -= delay;
    try_step_down(g);
}
```

O `while` (não `if`) é obrigatório: em níveis altos o delay fica menor que o dt
fixo e a peça precisa descer várias linhas por tick.

> Portabilidade de replay: `pow()` não é bit-idêntico entre implementações de
> libm, então dois PCs podem divergir num único tick de gravidade e um replay
> compartilhado deixa de bater. Se replay portável virar requisito, troque
> `gravity_delay_seconds` por um lookup na tabela G do contexto §9
> (pré-computada) em vez de `pow()` em runtime. Para jogo local não muda nada —
> `pow()` é estável na mesma máquina.

### T05.2 — Teto de 20G

Quando `delay < JB_FIXED_DT`, a peça desce até colidir dentro do mesmo tick.
Limitar a `JB_TOTAL_ROWS` iterações para nunca travar o loop.

`gravity_delay_seconds` já clampa o nível em 20 internamente (contexto §9), então
`delay` nunca é ≤ 0. O teto de iterações aqui é a segunda linha de defesa, não a
única — não conte com ele para "estabilizar" a gravidade.

### T05.3 — Lock delay com move reset

```c
typedef struct {
    double lock_timer;      /* conta até JB_LOCK_DELAY_SEC   */
    int    lock_resets;     /* teto: JB_LOCK_RESET_LIMIT      */
    bool   grounded;
} LockState;
```

Regras (contexto §10):

- Peça encosta → `grounded = true`, `lock_timer` começa a correr
- Mover ou rotacionar com sucesso → `lock_timer = 0`, `lock_resets++`,
  **desde que** `lock_resets < 15`
- Peça consegue descer de novo → `grounded = false`, timer zera,
  **`lock_resets` NÃO zera** (evita stalling infinito)
- `lock_timer >= 0.5` → trava

> Divergência consciente da Guideline: o "Extended Placement" oficial devolve o
> contador de resets quando a peça alcança uma linha mais baixa do que qualquer
> uma que já ocupou. O Jarbris é mais duro — o contador nunca volta. Em 20G não
> faz diferença (a peça já nasce no fundo); em níveis baixos, deixa o stall
> lateral mais curto. Se o playtest de 5 min achar isso punitivo demais, o
> comportamento oficial é a alternativa: guardar `lowest_row` e zerar
> `lock_resets` quando `row > lowest_row`.

### T05.4 — Travar peça

```c
void board_lock_piece(Board *b, const ActivePiece *p);
```

Escreve as 4 células no board com o `PieceType` da peça. Depois: spawnar a
próxima, resetar `LockState`, liberar o hold (E09).

### T05.5 — Soft drop

Segurar ↓ multiplica a gravidade por `JB_SOFT_DROP_FACTOR`, com teto: soft drop
nunca pode ser mais lento que a gravidade natural. Soltar ↓ restaura.
Pontuação de soft drop entra em E08.

### T05.6 — Movimento lateral

← e → movem uma célula se não colidir. Auto-repeat (DAS/ARR) só na E10 —
por enquanto, um passo por tecla pressionada.

---

## Termos de aceite

| # | Critério |
|---|---|
| A05.1 | Nível 1: peça desce 1 linha a cada ~1 s |
| A05.2 | Nível 10: ~15 linhas/s, visualmente rápido mas controlável |
| A05.3 | Nível 20: queda instantânea, só o lock delay dá tempo de reagir |
| A05.4 | Peça parada no chão trava após exatamente 0.5 s |
| A05.5 | Mover a peça no chão reseta o timer — até 15 vezes |
| A05.6 | Na 16ª tentativa a peça trava mesmo sendo movida |
| A05.7 | Peça que sai do chão e volta não recupera resets |
| A05.8 | Soft drop acelera e soltar volta ao normal |
| A05.9 | Peça travada mantém a cor no board |

---

## Testes

`tests/test_gravity.c`:

```c
/* T1  gravity_delay_seconds(1)  ≈ 1.0        (tol 0.01)   */
/* T2  gravity_delay_seconds(10) ≈ 0.0642     (tol 0.001)  */
/* T3  gravity_delay_seconds(20) < JB_FIXED_DT             */
/* T4  a função é monotonicamente decrescente do nível 1 ao 20 */
/* T5  validar contra a tabela G do contexto §9, níveis 1–20  */
/* T5b CLAMP: gravity_delay_seconds(200) > 0 e == gravity_delay_seconds(20) */
```

`tests/test_lock.c`:

```c
/* T6  peça grounded trava após 30 ticks de 1/60 s          */
/* T7  mover no tick 29 adianta o lock em mais 30 ticks     */
/* T8  15 resets funcionam; o 16º é ignorado                */
/* T9  descer uma linha zera o timer mas não os resets      */
/* T10 board_lock_piece grava as 4 células com o tipo certo */
```

**Teste manual de feel:** jogue 5 minutos no nível 1. Se travar a peça parece
"apressado" ou "arrastado", revise o lock delay antes de seguir. Este é o
parâmetro mais importante do jogo inteiro.

---

## Checklist

- [ ] Acumulador de gravidade com `while`
- [ ] `gravity_delay_seconds` conferida contra a tabela do contexto
- [ ] `gravity_delay_seconds` clampa o nível em 20 (nunca retorna ≤ 0)
- [ ] Teto de iterações no 20G
- [ ] `LockState` com timer, contador de resets e flag grounded
- [ ] Move reset limitado a 15
- [ ] Resets não zeram ao sair do chão
- [ ] `board_lock_piece` preservando cor
- [ ] Spawn da próxima peça após o lock
- [ ] Soft drop com teto
- [ ] Movimento lateral com checagem de colisão
- [ ] 10 testes unitários passando
- [ ] Playtest de 5 min validando o feel
- [ ] Tag `etapa-05`
