# Etapa 03 — Board e renderização do grid

**Objetivo:** estrutura do campo, colisão e desenho do grid com blocos.

**Depende de:** E02.
**Duração estimada:** 3–4 h.
**Entregável:** campo 10×20 desenhado, com blocos de teste posicionáveis.

---

## Tarefas

### T03.1 — Estrutura do board

```c
typedef struct {
    PieceType cells[JB_TOTAL_ROWS][JB_COLS];   /* PIECE_NONE = vazio */
} Board;

void      board_clear(Board *b);
bool      board_in_bounds(int row, int col);
bool      board_cell_free(const Board *b, int row, int col);
PieceType board_get(const Board *b, int row, int col);
void      board_set(Board *b, int row, int col, PieceType t);
```

`cells` guarda o `PieceType` e não um `bool`, para que o bloco travado mantenha
a cor original.

### T03.2 — Colisão

```c
bool board_collides(const Board *b, const ActivePiece *p);
```

Retorna `true` se qualquer célula da peça está fora dos limites laterais/inferior
ou sobre uma célula ocupada. Células **acima** do topo do buffer não colidem —
peças nascem lá.

### T03.3 — Renderização do campo

- Fundo do campo com cor distinta da janela
- Grid sutil (linhas de 1 px, baixa opacidade) — ajuda a leitura
- Bloco: retângulo `JB_CELL_PX` com 1 px de margem e uma borda mais clara
- Só as `JB_VISIBLE_ROWS` de baixo são desenhadas; o buffer fica oculto

### T03.4 — Paleta

`render_piece_color(PieceType)` retornando `SDL_Color`. Paleta própria do
Jarbris (ver nota legal em `00-contexto-investigativo.md` §2), mantendo as sete
peças claramente distinguíveis, inclusive para daltônicos — teste com um
simulador de deuteranopia.

### T03.5 — Modo debug de preenchimento

Com o overlay ativo, teclas 1–7 pintam uma célula aleatória com a peça
correspondente. Serve para validar cores e alinhamento antes de existir peça.

---

## Termos de aceite

| # | Critério |
|---|---|
| A03.1 | Campo desenhado com exatamente 10 colunas × 20 linhas visíveis |
| A03.2 | Nenhum bloco do buffer aparece na tela |
| A03.3 | As 7 cores são visualmente distintas |
| A03.4 | `board_collides` acusa paredes, chão e blocos ocupados |
| A03.5 | Célula acima do topo do buffer **não** conta como colisão |
| A03.6 | `board_clear` zera todas as `JB_TOTAL_ROWS × JB_COLS` células |

---

## Testes

`tests/test_board.c`:

```c
/* T1  board_clear deixa todas as células em PIECE_NONE            */
/* T2  board_in_bounds: (0,0) e (23,9) válidos; (-1,0) e (0,10) não */
/* T3  colisão lateral esquerda: peça em col = -1 colide            */
/* T4  colisão lateral direita:  peça saindo em col = 10 colide     */
/* T5  colisão com chão: peça na última linha + 1 colide            */
/* T6  colisão com bloco travado                                    */
/* T7  peça inteiramente no buffer NÃO colide                       */
/* T8  board_set/board_get preservam o PieceType                    */
```

Teste visual: com o modo debug, preencher a linha 19 inteira e confirmar
alinhamento perfeito com a borda inferior.

---

## Checklist

- [ ] `Board` com `cells[JB_TOTAL_ROWS][JB_COLS]` de `PieceType`
- [ ] `board_clear`, `board_in_bounds`, `board_cell_free`, `board_get/set`
- [ ] `board_collides` com as 4 condições
- [ ] Buffer acima do topo não colide
- [ ] Campo renderizado, só linhas visíveis
- [ ] Linhas de grid sutis
- [ ] Paleta própria, 7 cores distintas
- [ ] Paleta validada contra daltonismo
- [ ] Modo debug de preenchimento (teclas 1–7)
- [ ] 8 testes unitários de board passando
- [ ] Tag `etapa-03`
