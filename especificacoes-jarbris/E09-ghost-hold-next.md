# Etapa 09 — Ghost, hold, next queue e hard drop

**Objetivo:** as quatro features sem as quais um clone moderno parece incompleto.

**Depende de:** E08.
**Referência:** contexto §12.
**Duração estimada:** 3–4 h.

---

## Tarefas

### T09.1 — Ghost piece

```c
ActivePiece board_ghost_position(const Board *b, const ActivePiece *p);
```

Copia a peça e desce enquanto não colidir. Recalcular a cada frame em que a peça
se mover ou rotacionar (é barato — no máximo 24 iterações).

Render: mesma forma, contorno da cor da peça e preenchimento a ~20% de alfa.
O ghost nunca é desenhado sobre a peça ativa — se coincidirem, desenhe só a peça.

### T09.2 — Hard drop

Barra de espaço: teleporta a peça para a posição do ghost e **trava
imediatamente**, sem lock delay. Soma `+2` por célula percorrida.

Cuidado: hard drop ignora o lock delay por definição. Não reaproveite o caminho
do lock normal.

### T09.3 — Hold

```c
typedef struct {
    PieceType piece;      /* PIECE_NONE se vazio    */
    bool      used;       /* trava até o próximo lock */
} Hold;
```

Regra (contexto §12): guarda uma peça; **depois de usar, só libera de novo
quando a peça atual travar**. Sem isso o jogador alterna infinitamente entre
duas peças e o jogo perde sentido.

Comportamento:
- Hold vazio → guarda a atual, puxa a próxima da fila
- Hold ocupado → troca a atual pela guardada
- A peça que sai do hold **nasce no estado de spawn**, `ROT_0`, posição de spawn
- `used = true` até o próximo lock

### T09.4 — Next queue

Renderizar `JB_NEXT_QUEUE_SIZE` peças usando `bag_peek`. A primeira maior que as
demais. Mini-preview com célula reduzida (~60% de `JB_CELL_PX`).

### T09.5 — Centralizar previews

Cada peça precisa ser centralizada dentro do seu quadro de preview levando em
conta a bounding box real, não a 4×4 completa. Sem isso o I e o O ficam
visivelmente descentralizados e o HUD parece amador.

---

## Termos de aceite

| # | Critério |
|---|---|
| A09.1 | Ghost mostra exatamente onde a peça vai parar |
| A09.2 | Ghost acompanha movimento e rotação em tempo real |
| A09.3 | Ghost não é desenhado por cima da peça ativa |
| A09.4 | Hard drop trava instantaneamente, sem lock delay |
| A09.5 | Hard drop de 10 células soma exatamente 20 pontos |
| A09.6 | Hold vazio guarda e puxa a próxima |
| A09.7 | Hold ocupado troca as peças |
| A09.8 | Hold só pode ser usado uma vez por peça |
| A09.9 | Hold libera após o lock |
| A09.10 | Peça vinda do hold sempre nasce em ROT_0 |
| A09.11 | Next queue mostra 5 peças e atualiza corretamente |
| A09.12 | Peças centralizadas nos previews |

---

## Testes

`tests/test_game.c`:

```c
/* T1  ghost em campo vazio para na última linha            */
/* T2  ghost com pilha para exatamente em cima dela         */
/* T3  ghost preserva tipo e rotação da peça                */
/* T4  hard drop = ghost position e trava                   */
/* T5  hard drop soma 2 × distância                         */
/* T6  hold vazio: guarda A, ativa vira B (próxima da fila) */
/* T7  hold com A: ativa B → hold vira B, ativa vira A      */
/* T8  segundo hold na mesma peça é ignorado                */
/* T9  após lock, hold volta a estar disponível             */
/* T10 peça do hold nasce em ROT_0 na posição de spawn      */
/* T11 bag_peek(5) alimenta a queue sem repetir peça errada */
```

---

## Checklist

- [ ] `board_ghost_position` implementada
- [ ] Ghost com alfa e contorno, recalculado ao mover/rotar
- [ ] Ghost oculto quando coincide com a peça ativa
- [ ] Hard drop com lock imediato
- [ ] Hard drop pontuando +2/célula
- [ ] Struct `Hold` com flag `used`
- [ ] Hold trava até o próximo lock
- [ ] Peça do hold nasce em ROT_0
- [ ] Next queue com 5 peças
- [ ] Previews centralizados pela bounding box real
- [ ] 11 testes unitários passando
- [ ] Tag `etapa-09`
