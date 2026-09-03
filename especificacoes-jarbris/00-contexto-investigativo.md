# 00 — Contexto Investigativo

> Documento de referência. Não contém tarefas. Serve como fonte de verdade para
> qualquer agente ou pessoa que for implementar o Jarbris.
> Todas as decisões de mecânica devem ser justificadas contra este documento.

---

## 1. Por que este projeto existe

Jarbris é um clone de jogo de blocos caindo, escrito em C com SDL2, feito como
primeiro projeto de game dev. O objetivo não é inovar em gameplay: é aprender
game loop, timing determinístico, colisão, renderização e empacotamento de um
executável distribuível.

O jogo original que serve de referência (Tetris, 1984) foi escrito em **Pascal**
por Alexey Pajitnov num computador Electronica 60, na Academia de Ciências da
URSS. Fazer a releitura em C é coerente com a era e com a natureza do problema:
grid pequeno, lógica fechada, zero dependência de engine.

---

## 2. Aviso legal — leia antes de escrever qualquer linha

A Tetris Holding detém marca registrada sobre:

- o nome **Tetris** e variações confundíveis
- o **logo** (design de Roger Dean)
- os **Tetriminos** como marca
- o **trade dress** (a aparência geral característica dos jogos licenciados)
- a **música tema** (variação de *Korobeiniki* usada nos jogos oficiais — há
  marca sonora registrada)

A Guideline oficial exige que jogos licenciados exibam um aviso de copyright na
abertura. **O Jarbris não é licenciado e não deve exibir esse aviso**, porque
isso implicaria licenciamento.

**Regras não-negociáveis do projeto:**

| Proibido | Permitido |
|---|---|
| A palavra "Tetris" em qualquer lugar visível ao usuário | "Jarbris", "blocos", "peças" |
| Chamar as peças de "Tetrimino" | "peça", "bloco", "tetraminó" (termo matemático genérico) |
| Usar *Korobeiniki* ou arranjo dela | Trilha original própria ou música em domínio público não associada |
| Copiar o logo, fonte ou layout visual dos jogos oficiais | Identidade visual própria |
| Chamar o clear de 4 linhas de "Tetris" | "Jarbris", "Quadra", "Quad" |

**As regras de jogo não são protegidas por copyright.** Rotação, wall kicks,
7-bag, tabela de pontuação, curva de velocidade e progressão de nível podem ser
replicados à vontade — são sistemas e ideias, não expressão.

A **apresentação**, porém, é mais delicada do que "só o nome e a arte". Em
*Tetris Holding v. Xio Interactive* (2012, D.N.J.) a corte listou como expressão
protegida, entre outros: a proporção do campo visível (20×10), o *ghost piece*,
o display da próxima peça, os blocos mudando de cor ao travar e o campo enchendo
no game over. A Xio copiou justamente o que julgava "livre" e perdeu, porque o
conjunto ficou visualmente indistinguível do original quando posto lado a lado.

Conclusão prática para o Jarbris: implemente as mecânicas sem medo, mas a
**identidade visual inteira** — paleta, tipografia, layout, efeitos e o próprio
ghost — tem de parecer sua. É o que a Etapa 12 formaliza. Para projeto pessoal e
portfólio o risco é mínimo; se o objetivo final for Steam, revisão jurídica
antes de publicar.

---

## 3. Playfield

- **10 colunas × 20 linhas visíveis**
- Zona de spawn acima da área visível (buffer). A Guideline usa buffer de 20
  linhas — dimensionado para o multiplayer sobreviver a 20 linhas de lixo de uma
  só vez. O Jarbris é single-player, então 4 linhas de buffer bastam. Ficar
  ciente: esse número teria de crescer se um modo versus entrar no futuro.
- Coordenadas internas do projeto: `grid[linha][coluna]`, linha 0 = topo do
  buffer, linha cresce para baixo. Isto é **diferente** da convenção da tabela
  SRS (ver seção 6) — a conversão é obrigatória e é a fonte nº1 de bugs.

---

## 4. As sete peças

| Peça | Cor (Guideline) | Hex sugerido | Forma |
|---|---|---|---|
| I | ciano | `#00F0F0` | 4 em linha |
| O | amarelo | `#F0F000` | quadrado 2×2 |
| T | roxo | `#A000F0` | 3 em linha + 1 no centro |
| S | verde | `#00F000` | zigue-zague à direita |
| Z | vermelho | `#F00000` | zigue-zague à esquerda |
| J | azul | `#0000F0` | L espelhado |
| L | laranja | `#F0A000` | L |

As cores acima são as da Guideline. Para reduzir semelhança de trade dress,
o Jarbris pode usar uma paleta própria mantendo as sete peças distinguíveis.
Decisão fica na Etapa 12.

### Regras de spawn (SRS)

- Todas as peças nascem **horizontalmente**, acima do campo visível.
- **I** e **O** nascem centralizadas.
- As peças de 3 células de largura (T, S, Z, J, L) nascem **arredondadas para a
  esquerda**.
- **J, L e T** nascem com o lado plano primeiro.
- **I, S e Z** nascem na orientação horizontal superior.
- J, L, S, T e Z nascem em posição "flutuante" dentro da bounding box — não
  encostam na base da própria caixa. É por isso que precisam de floor kicks.

### Estados de spawn canônicos (SRS)

Referência para a tabela de formas da E04 — `#` = célula ocupada, linha 0 = topo
da bounding box. Estes são os estados universalmente aceitos do SRS; confira as
bitmasks contra este quadro.

```
I (4×4)      O (2×2)   T (3×3)   S (3×3)   Z (3×3)   J (3×3)   L (3×3)
. . . .      # #       . # .     . # #     # # .     # . .     . . #
# # # #      # #       # # #     # # .     . # #     # # #     # # #
. . . .                . . .     . . .     . . .     . . .     . . .
. . . .
```

Rotação horária (`0→R`) — só para conferência dos casos que mais confundem:

```
I: coluna 2 preenchida (linhas 0-3)      T: linhas 0-2 da coluna 1, + (1,2)
S: (0,1)(1,1)(1,2)(2,2)                   Z: (0,2)(1,1)(1,2)(2,1)
```

### Colunas de spawn (campo de 10 colunas, `col` 0 = esquerda)

- Bounding box das peças de 3 células: borda esquerda em `col = 3` → ocupam
  colunas **3–5**.
- **I**: bounding box 4×4 com borda esquerda em `col = 3` → ocupa colunas
  **3–6** no estado de spawn.
- **O**: ocupa colunas **4–5**.

### Centros de rotação

- Para **I** e **O**, o centro aparente de rotação fica na intersecção das linhas
  do grid.
- Para **J, L, S, T, Z**, o centro coincide com o centro de uma das quatro
  células da peça.

Implicação prática: usar bounding box 4×4 para o I e 3×3 para as demais, com o
O tratado como caso especial que nunca rotaciona.

---

## 5. Randomizer — 7-bag

As sete peças são embaralhadas num "saco" e distribuídas uma a uma. Quando o
saco esvazia, embaralha-se outro. Garantias:

- Nunca mais de 12 peças de distância entre duas ocorrências da mesma peça.
- Nunca 3 peças iguais seguidas.
- Elimina a sensação de injustiça do random puro.

Algoritmo: Fisher-Yates sobre um array de 7 elementos.

---

## 6. Rotação — Super Rotation System (SRS)

Quando a rotação básica é obstruída (parede, chão ou pilha), o jogo tenta
"chutar" a peça para uma posição alternativa próxima. **Cinco posições são
testadas em sequência**, incluindo a rotação básica como teste 1. Se nenhuma
estiver livre, a rotação falha inteiramente.

- **J, L, S, T, Z** compartilham a mesma tabela.
- **I** tem tabela própria.
- **O** não faz kick (a rotação não muda a bounding box).

### Convenção de estados

| Símbolo | Significado |
|---|---|
| `0` | estado de spawn |
| `R` | uma rotação horária a partir do spawn |
| `2` | duas rotações (180°) |
| `L` | uma rotação anti-horária a partir do spawn |

### Convenção de eixos das tabelas

`(x, y)` onde **x positivo = direita** e **y positivo = CIMA**.

> ⚠️ Se o seu grid usa linha crescendo para baixo (recomendado), você deve
> aplicar `linha += -y`. Errar isso faz os kicks funcionarem espelhados
> verticalmente e é extremamente difícil de diagnosticar depois.

### Exemplo de conversão de eixo (referência para o teste de regressão da E06)

Cenário puramente aritmético, sem board — serve para travar o sinal da conversão
antes de qualquer teste de colisão:

- Peça J em `rot = 0`, bounding box em `col = 4`, `row = 10`.
- Rotação horária: transição **0→R**.
- Suponha que os testes 1 a 4 colidam e o **teste 5 `(-1, -2)`** seja o primeiro
  livre.
- Conversão (arquitetura §4): `new_col = 4 + (-1) = 3`; `new_row = 10 - (-2) = 12`.
- Resultado: a peça vai **1 coluna à esquerda e 2 linhas para BAIXO** no grid
  interno — `row` cresce de 10 para 12.

Por que para baixo? `y = -2` na tabela significa "2 para baixo" (y positivo é
cima), e `row - (-2) = row + 2` empurra a peça na direção em que `row` cresce, ou
seja, para baixo na tela. Se você obteve `row = 8`, inverteu o sinal.

### Tabela de wall kicks — J, L, S, T, Z

| Rotação | Teste 1 | Teste 2 | Teste 3 | Teste 4 | Teste 5 |
|---|---|---|---|---|---|
| 0→R | (0, 0) | (-1, 0) | (-1, +1) | (0, -2) | (-1, -2) |
| R→0 | (0, 0) | (+1, 0) | (+1, -1) | (0, +2) | (+1, +2) |
| R→2 | (0, 0) | (+1, 0) | (+1, -1) | (0, +2) | (+1, +2) |
| 2→R | (0, 0) | (-1, 0) | (-1, +1) | (0, -2) | (-1, -2) |
| 2→L | (0, 0) | (+1, 0) | (+1, +1) | (0, -2) | (+1, -2) |
| L→2 | (0, 0) | (-1, 0) | (-1, -1) | (0, +2) | (-1, +2) |
| L→0 | (0, 0) | (-1, 0) | (-1, -1) | (0, +2) | (-1, +2) |
| 0→L | (0, 0) | (+1, 0) | (+1, +1) | (0, -2) | (+1, -2) |

### Tabela de wall kicks — I

| Rotação | Teste 1 | Teste 2 | Teste 3 | Teste 4 | Teste 5 |
|---|---|---|---|---|---|
| 0→R | (0, 0) | (-2, 0) | (+1, 0) | (-2, -1) | (+1, +2) |
| R→0 | (0, 0) | (+2, 0) | (-1, 0) | (+2, +1) | (-1, -2) |
| R→2 | (0, 0) | (-1, 0) | (+2, 0) | (-1, +2) | (+2, -1) |
| 2→R | (0, 0) | (+1, 0) | (-2, 0) | (+1, -2) | (-2, +1) |
| 2→L | (0, 0) | (+2, 0) | (-1, 0) | (+2, +1) | (-1, -2) |
| L→2 | (0, 0) | (-2, 0) | (+1, 0) | (-2, -1) | (+1, +2) |
| L→0 | (0, 0) | (+1, 0) | (-2, 0) | (+1, -2) | (-2, +1) |
| 0→L | (0, 0) | (-1, 0) | (+2, 0) | (-1, +2) | (+2, -1) |

### Nota sobre a implementação interna real da Guideline

A Tetris Company não implementa essas tabelas diretamente. Internamente ela
atribui cinco **offsets** a cada um dos quatro estados de rotação, e o kick é a
diferença entre os offsets do estado de origem e do estado de destino. Isso usa
"true rotation" — um centro de rotação que sempre coincide com uma das quatro
células, o que faz o O piece "balançar" e exige o primeiro offset para corrigir.

**Para o Jarbris: use as tabelas prontas acima.** O sistema de offsets é
equivalente e não vale a complexidade num primeiro projeto.

---

## 7. Pontuação

### Sistema adotado (Guideline moderna)

| Ação | Pontos |
|---|---|
| 1 linha (single) | 100 × nível |
| 2 linhas (double) | 300 × nível |
| 3 linhas (triple) | 500 × nível |
| 4 linhas (quad) | 800 × nível |
| Soft drop | +1 por célula descida |
| Hard drop | +2 por célula descida |

O **nível usado no cálculo é o nível anterior ao clear**, não o resultante.

### Extras (fora do MVP, ver Etapa 12)

- **Back-to-Back:** ×1.5 quando dois clears "difíceis" (quad ou spin) acontecem
  consecutivamente. Single, double e triple comuns quebram a corrente; um spin
  sem linhas não quebra.
- **Combo:** bônus por clears em peças consecutivas.
- **Perfect clear:** bônus somado ao clear normal. Ex.: um perfect clear de
  triple = 1800 (bônus) + 500 (triple) = 2300.

### Alternativa clássica (Game Boy / NES)

Mais simples, boa para debug e para um "modo retrô":

```
40 / 100 / 300 / 1200  ×  (nível + 1)
```

---

## 8. Progressão de nível

Sistema de **meta fixa**: cada nível exige **10 linhas**. Se o jogador começa
num nível mais alto, o número de linhas exigidas é o mesmo que se tivesse
começado no nível 1 — começando no nível 5, precisa limpar 50 linhas para chegar
ao 6.

Na maioria dos jogos o nível trava em **15** (150 linhas), mas pode ir até 30.
Quando o modo Endless está ligado, a gravidade para de aumentar depois do cap.

**Decisão do Jarbris:** sem cap de nível, gravidade estabiliza em 20G após o
nível 20. Lock delay constante.

---

## 9. Curva de velocidade

Fórmula da curva do Tetris Worlds, usada pela maioria dos jogos Guideline.
Retorna o tempo, em segundos, para a peça descer uma linha:

```
tempo = (0.8 - ((nível - 1) × 0.007)) ^ (nível - 1)
```

Em C:

```c
double gravity_delay_seconds(int level) {
    if (level > 20) level = 20;   /* clamp obrigatório — ver abaixo */
    return pow(0.8 - ((level - 1) * 0.007), level - 1);
}
```

> ⚠️ O clamp **não é opcional**. A base `0.8 - (nível-1)·0.007` chega a zero por
> volta do nível 115 e fica negativa depois — `pow(base_negativa, expoente)`
> devolve valor negativo ou `NaN`, e o `while` da E05 vira loop infinito (só
> contido pelo teto de iterações). A frase "gravidade estabiliza em 20G" só é
> verdadeira **se** você clampar; ela não acontece sozinha. Clampar em 20 é
> seguro: do nível 20 em diante o delay já é sub-frame e a decisão do Jarbris é
> manter 20G fixo. O `level` real (sem clamp) continua valendo para score e HUD.

### Tabela de referência (G = células por frame a 60 fps)

| Nível | G | Nível | G |
|---|---|---|---|
| 1 | 0.01667 | 11 | 0.388 |
| 2 | 0.021017 | 12 | 0.59 |
| 3 | 0.026977 | 13 | 0.92 |
| 4 | 0.035256 | 14 | 1.46 |
| 5 | 0.04693 | 15 | 2.36 |
| 6 | 0.06361 | 16 | 3.91 |
| 7 | 0.0879 | 17 | 6.61 |
| 8 | 0.1236 | 18 | 11.43 |
| 9 | 0.1775 | 19 | 20.23 |
| 10 | 0.2598 | 20 | 36.6 |

Nível 1 ≈ 1 segundo por linha. Nível 10 ≈ 65 ms. Nível 15 ≈ 7 ms. A partir do
nível 19 a peça atinge 20G — cai instantaneamente até a pilha, e o único tempo
de reação do jogador é o lock delay.

**Não existe regra oficial para a curva acima do nível 19.** Alguns jogos
mantêm 20G com lock delay fixo; outros reduzem progressivamente o lock delay
entre os níveis 20 e 30. O Jarbris mantém 20G com lock delay fixo.

Use a tabela para validar a fórmula em teste automatizado. Os valores acima são
frame-accurate a 60 fps.

---

## 10. Timings de sensação (game feel)

São esses números que separam um clone travado de um clone gostoso de jogar.
Valores em frames a 60 fps.

| Parâmetro | Valor | Descrição |
|---|---|---|
| **Lock delay** | 0.5 s (30 frames) | Tempo após encostar na pilha antes de travar |
| **Lock reset** | move reset, máx. 15 | Mover ou rotacionar reseta o timer, limitado a 15 vezes |
| **DAS** | 10 frames (~167 ms) | Espera antes do auto-repeat lateral começar |
| **ARR** | 2 frames (~33 ms) | Intervalo entre repetições laterais |
| **Soft drop** | gravidade × `JB_SOFT_DROP_FACTOR` (fator 20), com piso | Multiplica a gravidade atual; nunca mais lento que a queda natural. Há jogos Guideline que usam "1/2 G" fixo (0,5 célula/frame) — o Jarbris usa o multiplicador, e é este modelo que vale em `config.h` e na E05 |
| **ARE (entry delay)** | 0 no MVP (Guideline usa 6 frames) | Delay entre travar e nascer a próxima peça |

### Variantes de lock delay (escolher uma)

- **Infinite placement:** qualquer movimento/rotação reseta. Permissivo demais,
  permite travar o jogo indefinidamente.
- **Extended placement (move reset):** reseta, mas só 15 vezes. **← escolha do
  Jarbris.**
- **Classic (step reset):** só reseta quando a peça desce uma linha. Mais duro.

### ARE do NES (opcional, modo retrô)

Delay de aparição varia com a altura em que a peça travou:
10 frames nas linhas 0-1, 12 nas 2-5, 14 nas 6-9, 16 nas 10-13, 18 nas 14-19;
mais 20 frames quando houve line clear.

---

## 11. Condições de game over

O jogador perde quando:

1. Uma peça nasce sobrepondo pelo menos um bloco já existente (**block out**);
2. Uma peça trava completamente acima da porção visível do campo (**lock out**);
3. Um bloco é empurrado acima da zona de buffer.

---

## 12. Features esperadas de um clone moderno

Sem estas, o jogo parece de 1989 no sentido ruim:

- **Ghost piece** — silhueta mostrando onde a peça vai parar
- **Hold** — guarda uma peça; só pode usar de novo depois que a peça atual travar
- **Next queue** — 3 a 5 peças à frente
- **Hard drop** — descida instantânea, trava imediatamente

---

## 13. Glossário

| Termo | Significado |
|---|---|
| **Mino** | uma célula individual de uma peça |
| **Bag** | conjunto embaralhado de 7 peças |
| **G** | uma célula de queda por frame |
| **20G** | queda instantânea até a pilha |
| **DAS** | Delayed Auto Shift |
| **ARR** | Auto Repeat Rate |
| **ARE** | delay entre travar uma peça e nascer a próxima |
| **Kick** | translação alternativa testada quando a rotação é obstruída |
| **Top out** | perder o jogo |
| **Quad** | limpar 4 linhas de uma vez (nome próprio do Jarbris) |
| **Perfect clear** | limpar o campo inteiro, sem blocos restantes |

---

## 14. Fontes

- TetrisWiki — Super Rotation System: <https://tetris.wiki/Super_Rotation_System>
- TetrisWiki — Marathon (curva de velocidade): <https://tetris.wiki/Marathon>
- TetrisWiki — Tetris Guideline: <https://tetris.wiki/Tetris_Guideline>
- TetrisWiki — Scoring: <https://tetris.wiki/Scoring>
- Hard Drop Wiki — SRS: <https://harddrop.com/wiki/SRS>
- Wikipedia — Tetris (história): <https://en.wikipedia.org/wiki/Tetris>
