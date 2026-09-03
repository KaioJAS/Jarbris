# Etapa 06 — Rotação SRS e wall kicks

**Objetivo:** implementar o Super Rotation System completo com as duas tabelas
de kick. Esta é a etapa mais delicada do projeto inteiro.

**Depende de:** E05.
**Referência obrigatória:** `00-contexto-investigativo.md` §6 — as tabelas estão
lá completas e são a fonte de verdade.
**Duração estimada:** 5–7 h.
**Entregável:** rotação funcionando encostada em paredes, no chão e em poços.

---

## ⚠️ Armadilha número um

As tabelas SRS usam **y positivo para CIMA**. O board usa **linha crescendo para
BAIXO**. A conversão é:

```c
new_col = p->col + kick_x;
new_row = p->row - kick_y;    /* SINAL NEGATIVO */
```

Se você errar isso, o jogo *quase* funciona: rotações simples passam, e só os
kicks de canto falham de um jeito que parece aleatório. Escreva o teste T6 antes
de escrever o código.

---

## Tarefas

### T06.1 — Tabelas de kick

```c
typedef struct { int8_t x, y; } Kick;

/* índice: [from_rot][to_rot][test 0..4] */
extern const Kick JB_KICKS_JLSTZ[4][4][5];
extern const Kick JB_KICKS_I[4][4][5];
```

Transcrever **literalmente** as duas tabelas do contexto §6. As 8 transições
válidas por peça são: 0→R, R→0, R→2, 2→R, 2→L, L→2, L→0, 0→L. As transições de
180° (0→2, R→L) não existem na Guideline — se você implementar rotação de 180°,
defina uma tabela própria e documente que é extensão do Jarbris.

### T06.2 — `srs_try_rotate`

```c
bool srs_try_rotate(const Board *b, ActivePiece *p, RotationDir dir);
```

Algoritmo:

1. `to = (p->rot + (dir == ROTATE_CW ? 1 : 3)) % 4`
2. Se `p->type == PIECE_O`, aplicar a rotação sem testar kick e retornar `true`
3. Escolher a tabela: `PIECE_I` → `JB_KICKS_I`, senão `JB_KICKS_JLSTZ`
4. Para cada um dos 5 testes, em ordem:
   - construir uma peça candidata com `rot = to` e o offset convertido
   - se `!board_collides(b, &cand)`, aplicar em `*p` e retornar `true`
5. Nenhum teste passou → retornar `false`, peça intocada

**Esta é a única função no projeto autorizada a aplicar um kick.**

### T06.3 — Integração com lock delay

Rotação bem-sucedida com a peça grounded conta como move reset (E05.3).
Rotação que falha não consome reset.

### T06.4 — Registrar qual teste passou

Guardar `g->last_kick_index` (0–4). Necessário para detecção de spin em E12 e
extremamente útil no overlay de debug.

### T06.5 — Overlay de debug de rotação

Com F3 ativo, mostrar: estado de rotação atual, última transição tentada, índice
do kick que passou (ou "falhou"). Sem isso você vai depurar SRS no escuro.

---

## Termos de aceite

| # | Critério |
|---|---|
| A06.1 | Cinco testes avaliados em ordem; falha total deixa a peça intacta |
| A06.2 | O piece nunca faz kick e nunca muda de forma |
| A06.3 | I piece usa a tabela própria |
| A06.4 | Rotar contra a parede esquerda empurra a peça para a direita |
| A06.5 | Rotar contra a parede direita empurra para a esquerda |
| A06.6 | Floor kick funciona: peça deitada no chão consegue ficar em pé |
| A06.7 | I piece sai de um poço de 1 coluna girando |
| A06.8 | T-spin clássico (T girando numa cavidade em forma de T) é possível |
| A06.9 | 4 rotações consecutivas em espaço livre voltam ao estado original |
| A06.10 | Rotação falha não consome move reset |

---

## Testes

`tests/test_srs.c`:

```c
/* T1  tabelas: todas as 8 transições têm 5 entradas e teste 0 = (0,0) */
/* T2  O piece: srs_try_rotate sempre true, células inalteradas         */
/* T3  campo vazio: rotação usa sempre o teste 0                        */
/* T4  parede esquerda, I vertical em col 0 → rot 0->R kicka p/ direita */
/* T5  parede direita, J encostado → rota com kick (-1,0)               */
/* T6  CONVERSÃO DE EIXO: reproduzir o exemplo do contexto §6 — transição
       0→R, testes 1 a 4 colidem, teste 5 (-1,-2) resolve. Verificar
       new_col = col-1 e new_row = row+2, ou seja a peça DESCE 2 linhas no
       grid (row cresce para baixo). Se deu row-2, o sinal está invertido. */
/* T7  poço de largura 1: I entra girando                               */
/* T8  cavidade T: T-spin possível, last_kick_index == 4                */
/* T9  totalmente cercada: rotação falha, peça idêntica antes/depois    */
/* T10 4× CW volta ao estado inicial; 4× CCW também                     */
/* T11 CW seguido de CCW volta ao estado inicial                        */
```

**Teste de regressão obrigatório:** dois testes.

1. **Conversão de eixo (aritmético).** Codifique o exemplo de conversão do
   contexto §6 — transição `0→R`, testes 1 a 4 colidem, teste 5 `(-1,-2)`
   resolve — e confira `new_col`/`new_row` contra os valores de lá. Isola o sinal
   da conversão sem depender de colisão.
2. **Tabela + colisão (board real).** Monte um cenário onde uma rotação `0→L` só
   passa no teste 5 `(+1,-2)` da tabela JLSTZ e verifique a posição final da
   peça. Exerce a transcrição da tabela e a conversão de uma vez só.

---

## Checklist

- [ ] `JB_KICKS_JLSTZ[4][4][5]` transcrita e conferida célula a célula
- [ ] `JB_KICKS_I[4][4][5]` transcrita e conferida célula a célula
- [ ] Conversão de eixo y encapsulada em `srs_try_rotate` e em nenhum outro lugar
- [ ] O piece tratado como caso especial
- [ ] Os 5 testes avaliados em ordem, com early return
- [ ] Falha total deixa a peça inalterada
- [ ] `last_kick_index` registrado
- [ ] Rotação bem-sucedida conta move reset
- [ ] Overlay de debug de rotação
- [ ] 11 testes unitários passando
- [ ] Teste de regressão: conversão de eixo (§6) + cenário de board com kick `(+1,-2)`
- [ ] Playtest: rotação nunca parece "presa" ou injusta
- [ ] Tag `etapa-06`
