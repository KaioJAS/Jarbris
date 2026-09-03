# Etapa 07 — Line clear e animação

**Objetivo:** detectar linhas completas, animar a remoção e compactar a pilha.

**Depende de:** E06.
**Duração estimada:** 3–4 h.
**Entregável:** linhas somem com animação e a pilha desce corretamente.

---

## Tarefas

### T07.1 — Detecção

```c
int board_find_full_lines(const Board *b, int out_rows[4]);
```

Retorna a quantidade (0–4) e preenche `out_rows` **de cima para baixo**.
Só é chamada logo após um lock — não a cada frame.

### T07.2 — Remoção e compactação

```c
void board_clear_lines(Board *b, const int rows[], int count);
```

Estratégia segura: percorrer de baixo para cima com dois ponteiros
(escrita/leitura), copiando as linhas mantidas. Evita o bug clássico de
"remover a linha 18 depois da 15 e usar índice desatualizado".

Linhas no topo do buffer viram vazias.

### T07.3 — Estado `STATE_LINE_CLEAR`

O jogo **pausa a simulação** durante a animação:

1. Peça trava → detecta linhas
2. Se `count > 0`: entra em `STATE_LINE_CLEAR`, marca as linhas, inicia timer
3. Durante `JB_CLEAR_ANIM_SEC`: só a animação roda; input de movimento ignorado
4. Timer acaba → `board_clear_lines`, volta a `STATE_PLAYING`, spawna a próxima

Se `count == 0`, spawna direto sem passar pelo estado intermediário.

### T07.4 — Animação de clear

MVP: as células da linha piscam em branco e encolhem horizontalmente a partir do
centro, controlado por `t` de 0 a 1.

```c
double t = anim->elapsed / JB_CLEAR_ANIM_SEC;   /* 0..1 */
double eased = 1.0 - (1.0 - t) * (1.0 - t);     /* ease-out quad */
```

Quad (4 linhas) recebe tratamento visual distinto — mais brilho, duração
ligeiramente maior. É a recompensa máxima do jogo e precisa parecer especial.

### T07.5 — Queda da pilha

Depois da remoção, a pilha aparece já na posição final (corte seco). Animar essa
descida é opcional e fica para E12.

---

## Termos de aceite

| # | Critério |
|---|---|
| A07.1 | Linha completa é detectada no mesmo tick do lock |
| A07.2 | 4 linhas simultâneas são detectadas corretamente |
| A07.3 | Linhas não-adjacentes (ex.: 15 e 18) somem corretamente |
| A07.4 | Blocos acima descem exatamente o número de linhas removidas |
| A07.5 | Blocos abaixo das linhas removidas não se movem |
| A07.6 | Animação dura `JB_CLEAR_ANIM_SEC` e não trava o loop |
| A07.7 | Input de movimento é ignorado durante a animação |
| A07.8 | Quad tem feedback visual distinto |
| A07.9 | Limpar o campo inteiro deixa o board 100% vazio |

---

## Testes

`tests/test_board.c` (parte 2):

```c
/* T1  linha cheia detectada, retorna count 1               */
/* T2  linha com 1 buraco NÃO é detectada                   */
/* T3  4 linhas cheias → count 4, rows em ordem crescente   */
/* T4  remover 1 linha: bloco na linha acima desce 1        */
/* T5  remover 4 linhas: bloco acima desce 4                */
/* T6  linhas não-adjacentes (15 e 18): compactação correta */
/* T7  bloco abaixo da linha removida fica no lugar         */
/* T8  topo do buffer fica vazio após a compactação         */
/* T9  perfect clear: board totalmente vazio                */
/* T10 count == 0 não modifica o board                      */
```

**Teste visual:** construir manualmente (modo debug) uma pilha com 4 linhas
cheias e um bloco solto no topo. Confirmar que o bloco desce exatamente 4 linhas.

---

## Checklist

- [ ] `board_find_full_lines` retornando count e índices ordenados
- [ ] `board_clear_lines` com dois ponteiros, sem bug de índice
- [ ] `STATE_LINE_CLEAR` na máquina de estados
- [ ] Simulação pausada durante a animação
- [ ] Input de movimento ignorado no estado de clear
- [ ] Animação com easing, controlada por `t` normalizado
- [ ] Quad com feedback visual distinto
- [ ] Spawn da próxima peça só após a animação
- [ ] Caminho sem clear não passa pelo estado intermediário
- [ ] 10 testes unitários passando
- [ ] Tag `etapa-07`
