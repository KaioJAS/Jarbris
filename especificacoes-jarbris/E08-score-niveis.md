# Etapa 08 — Pontuação, níveis e HUD

**Objetivo:** sistema de pontos completo, progressão de nível e HUD legível.
**Ao fim desta etapa o Jarbris é um jogo completo e jogável — marque `v0.1.0`.**

**Depende de:** E07.
**Referência obrigatória:** contexto §7 e §8.
**Duração estimada:** 3–4 h.

---

## Tarefas

### T08.1 — Pontuação de clear

```c
int scoring_line_clear(ClearType type, int level);
```

Tabela do contexto §7: 100 / 300 / 500 / 800, multiplicados pelo nível.

**Atenção:** o nível usado é o **anterior** ao clear. Calcule os pontos antes de
atualizar o nível, sempre. Esse é um bug silencioso clássico.

### T08.2 — Pontuação de drop

- Soft drop: `+1` por célula descida enquanto ↓ está pressionado
- Hard drop: `+2` por célula percorrida

Acumular durante a queda, somar no lock. Não depende de nível.

### T08.3 — Progressão de nível

Meta fixa, 10 linhas por nível (contexto §8):

```c
g->lines_total += cleared;
g->level = 1 + (g->lines_total / JB_LINES_PER_LEVEL);
```

Sem cap no `level` mostrado. Mas `gravity_delay_seconds` **tem** de clampar o
nível em 20 internamente (contexto §9) — a curva não estabiliza sozinha; sem o
clamp a fórmula fica negativa em níveis altíssimos. Excesso de linhas **não**
transborda entre níveis quando se usa meta fixa — a divisão inteira já resolve.

### T08.4 — HUD

Antes: adicionar `find_package(SDL2_ttf REQUIRED)` ao `CMakeLists.txt` e linkar
`SDL2_ttf::SDL2_ttf` no alvo `jarbris`. Atualizar o `Dockerfile` se ainda não
tiver `libsdl2-ttf-dev`.

Painel lateral com SDL2_ttf:

- **Score** — fonte grande, com separador de milhar
- **Nível**
- **Linhas**
- **Próximas** — 5 peças (fica pronto de fato em E09)
- **Hold** — slot vazio por enquanto
- **Melhor pontuação** — placeholder até E11

### T08.5 — Contagem animada de score

Quando o score sobe, animar a contagem em vez de pular direto. Rampa de ~0.25 s.
Detalhe pequeno com impacto grande na sensação de recompensa.

### T08.6 — Modo retrô (opcional)

Flag `--classic` usando a tabela do Game Boy: `40 / 100 / 300 / 1200 ×
(nível + 1)`. Bom teste da separação entre regra e apresentação.

---

## Termos de aceite

| # | Critério |
|---|---|
| A08.1 | Single no nível 1 = 100 pontos |
| A08.2 | Quad no nível 5 = 4000 pontos |
| A08.3 | Clear que sobe o nível pontua com o nível **anterior** |
| A08.4 | Soft drop de 10 células = +10 |
| A08.5 | Hard drop de 10 células = +20 |
| A08.6 | 10 linhas → nível 2; 100 linhas → nível 11 |
| A08.7 | A velocidade muda visivelmente ao subir de nível |
| A08.8 | HUD exibe score, nível e linhas, sempre atualizados |
| A08.9 | Score não overflowa em `int` até 2.000.000.000 |

---

## Testes

`tests/test_scoring.c`:

```c
/* T1  scoring_line_clear(SINGLE, 1) == 100    */
/* T2  scoring_line_clear(DOUBLE, 1) == 300    */
/* T3  scoring_line_clear(TRIPLE, 1) == 500    */
/* T4  scoring_line_clear(QUAD,   1) == 800    */
/* T5  scoring_line_clear(QUAD,   5) == 4000   */
/* T6  CLEAR_NONE == 0                         */
/* T7  9 linhas → nível 1; 10 linhas → nível 2 */
/* T8  99 linhas → nível 10; 100 → nível 11    */
/* T9  clear no limite usa o nível anterior    */
/* T10 tabela clássica com --classic confere   */
/* T11 score é int64 ou não overflowa em int   */
```

**Playtest completo:** jogar até o nível 10 sem crash. Anotar o score e conferir
manualmente contra a tabela.

---

## Checklist

- [ ] `scoring_line_clear` com a tabela da Guideline
- [ ] Nível anterior usado no cálculo
- [ ] Pontos de soft drop acumulados e somados no lock
- [ ] Pontos de hard drop
- [ ] Progressão de 10 linhas por nível
- [ ] Sem cap de nível
- [ ] `find_package(SDL2_ttf)` no CMake e alvo linkado
- [ ] HUD com score, nível, linhas, próximas, hold
- [ ] Fonte carregada com SDL2_ttf, licença conferida
- [ ] Contagem animada do score
- [ ] Modo `--classic` (opcional)
- [ ] 11 testes unitários passando
- [ ] Playtest até o nível 10
- [ ] **Tag `v0.1.0` — MVP jogável**
