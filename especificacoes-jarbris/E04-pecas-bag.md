# Etapa 04 — Peças, spawn e 7-bag

**Objetivo:** as sete peças definidas nos quatro estados de rotação, nascendo na
posição correta, sorteadas por 7-bag.

**Depende de:** E03.
**Referência obrigatória:** `00-contexto-investigativo.md` §4 e §5.
**Duração estimada:** 4–5 h.
**Entregável:** peça aparece no topo, desenhada, trocando ao apertar uma tecla.

---

## Tarefas

### T04.1 — Tabela de formas

> **Já implementada na E03.** `JB_SHAPES[PIECE_COUNT][4]` (4×4 para todas) e
> `piece_cells()` vivem em `src/core/piece.c` desde a E03, porque
> `board_collides` depende delas. Aqui a E04 apenas **valida** a tabela contra as
> regras de spawn (T04.2), usa-a na rotação básica (T04.3) e no spawn (T04.5).
> Se precisar mexer nos bitmasks, o teste de sanidade "4 minos por (tipo, rot)"
> está em `tests/test_board.c`.

Bounding box 4×4 para o I, 3×3 para T/S/Z/J/L, 2×2 para o O.
Recomendação: **usar 4×4 para todas** e aceitar o desperdício — simplifica
drasticamente o código de rotação e kick.

⚠️ As tabelas SRS pressupõem caixa 3×3 para T/S/Z/J/L, com a rotação em torno de
uma célula-centro específica. Ao colocar essas peças numa 4×4, defina as bitmasks
dos 4 estados de modo que o giro dentro da 4×4 **reproduza exatamente** o giro da
3×3 — caso contrário os kicks saem deslocados de uma célula e o SRS "quase"
funciona. Confira os 4 estados de cada peça contra uma referência visual antes de
seguir para a E06.

```c
/* shapes[type][rot] = bitmask de 16 bits, linha 0 = topo */
extern const uint16_t JB_SHAPES[PIECE_COUNT][4];

int piece_cells(PieceType t, Rotation r, int out_row[4], int out_col[4]);
```

Cada bit `n` mapeia para `row = n / 4`, `col = n % 4`.

### T04.2 — Validar as formas contra as regras de spawn

Do documento de contexto §4:

- todas nascem horizontais
- I e O centralizadas
- T, S, Z, J, L arredondadas para a esquerda
- J, L, T com o lado plano primeiro
- I, S, Z na orientação horizontal superior
- J, L, S, T, Z em posição flutuante dentro da bounding box (não encostam na
  base da caixa) — **isso é intencional, não é bug**

### T04.3 — Rotação básica (sem kicks ainda)

`(rot + 1) % 4` para horário, `(rot + 3) % 4` para anti-horário. Se a nova
posição colide, a rotação simplesmente falha nesta etapa. Os kicks entram em E06.

### T04.4 — 7-bag

```c
typedef struct {
    PieceType bag[14];   /* [0..6] saco atual, [7..13] próximo saco já embaralhado */
    int       index;     /* 0..6 no saco atual; ao chegar a 7, desloca
                            [7..13] -> [0..6] e gera um novo próximo saco       */
    uint64_t  rng_state;
} Bag;

void      bag_init(Bag *b, uint64_t seed);
PieceType bag_next(Bag *b);
void      bag_peek(const Bag *b, PieceType out[], int count);
```

O `bag[14]` mantém o próximo saco sempre pré-gerado, de modo que `bag_peek(5)`
consiga olhar 5 peças à frente mesmo com `index` no fim do saco atual (A04.9).

Fisher-Yates. RNG próprio (xorshift64 ou PCG) e **não** `rand()`, para que a
seed produza a mesma sequência em qualquer plataforma — isso é o que torna
replays e testes reprodutíveis possíveis.

`bag_peek` precisa olhar além do fim do saco atual: pré-gerar o próximo saco.

### T04.5 — Spawn

```c
bool game_spawn_piece(Game *g);
```

Posiciona a peça na coluna correta, `rot = ROT_0`, na base do buffer.
Retorna `false` se já nasce colidindo — isso é **block out**, tratado em E11.

---

## Termos de aceite

| # | Critério |
|---|---|
| A04.1 | As 7 peças renderizam corretamente nos 4 estados |
| A04.2 | Cada peça tem exatamente 4 células em todo estado |
| A04.3 | Spawn respeita as 5 regras do contexto §4 |
| A04.4 | O piece é idêntico nos 4 estados |
| A04.5 | Em 7 chamadas de `bag_next`, saem as 7 peças sem repetição |
| A04.6 | Em 700 chamadas, cada peça sai exatamente 100 vezes |
| A04.7 | Nunca 3 peças iguais consecutivas |
| A04.8 | Mesma seed → mesma sequência, sempre |
| A04.9 | `bag_peek(5)` funciona mesmo com o saco quase vazio |

---

## Testes

`tests/test_bag.c`:

```c
/* T1  7 chamadas devolvem permutação exata das 7 peças     */
/* T2  700 chamadas: histograma uniforme, 100 cada          */
/* T3  duas Bags com a mesma seed → sequências idênticas    */
/* T4  duas Bags com seeds diferentes → sequências distintas */
/* T5  nunca 3 iguais seguidas em 10.000 peças              */
/* T6  bag_peek(5) no índice 5 atravessa para o próximo saco */
```

`tests/test_piece.c`:

```c
/* T7  piece_cells retorna 4 células para todo (tipo, rot)  */
/* T8  O piece: as 4 rotações produzem o mesmo conjunto     */
/* T9  I piece rot 0: 4 células na mesma linha              */
/* T10 rotação 4× volta ao estado inicial                   */
```

---

## Checklist

- [ ] `JB_SHAPES[7][4]` como bitmask 4×4
- [ ] `piece_cells()` decodificando a bitmask
- [ ] As 7 peças conferidas visualmente nos 4 estados
- [ ] Regras de spawn do contexto §4 respeitadas
- [ ] Posição flutuante de J/L/S/T/Z preservada
- [ ] Rotação básica horário/anti-horário
- [ ] RNG próprio determinístico (não `rand()`)
- [ ] `bag_init` / `bag_next` / `bag_peek`
- [ ] Pré-geração do próximo saco para o peek
- [ ] `game_spawn_piece` com retorno de falha
- [ ] 10 testes unitários passando
- [ ] Tag `etapa-04`
