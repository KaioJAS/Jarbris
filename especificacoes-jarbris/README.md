# Jarbris — SDD

Clone de jogo de blocos caindo, escrito em **C11 + SDL2**, desenvolvido por
spec-driven development. Primeiro projeto de game dev.

Este repositório de documentos é a especificação. Cada etapa é autocontida e
pode ser entregue a um agente numa sessão isolada.

> **Localização dos arquivos:** nesta entrega os documentos estão achatados em
> `especificacoes-jarbris/` (`00-contexto-investigativo.md`, `01-arquitetura.md`,
> `E01-scaffold.md`, …). Onde o texto abaixo diz `docs/00-...`, `docs/01-...` ou
> `docs/etapas/EXX-...`, leia o arquivo correspondente nesta pasta — os caminhos
> `docs/` descrevem onde eles ficam depois de copiados para o repositório do
> jogo na E01.

---

## Como usar esta SDD

1. Leia `docs/00-contexto-investigativo.md` **inteiro** uma vez. É a fonte de
   verdade de todas as mecânicas e das restrições legais.
2. Leia `docs/01-arquitetura.md`. Define estrutura, tipos e convenções.
3. Execute as etapas **em ordem**. Cada uma depende da anterior.
4. Para cada etapa: abra `docs/etapas/EXX-*.md`, execute as tarefas, valide os
   termos de aceite, rode os testes, feche a checklist, commite e tagueie.
5. Não avance com uma etapa parcialmente concluída. A dívida técnica em game
   dev se paga com juros na etapa de polimento.

### Prompt sugerido para agente

```
Contexto: leia docs/00-contexto-investigativo.md e docs/01-arquitetura.md.
Tarefa: implemente a Etapa NN conforme docs/etapas/ENN-*.md.
Regras: não altere arquivos fora do escopo da etapa; não inclua SDL em
src/core/; nenhum número mágico fora de config.h; escreva os testes listados
antes de dar a etapa por concluída.
Ao terminar, liste cada termo de aceite e como você o verificou.
```

---

## Stack

| Camada | Escolha |
|---|---|
| Linguagem | C11 |
| Gráficos / input | SDL2 |
| Texto | SDL2_ttf |
| Áudio | SDL2_mixer |
| Build | CMake ≥ 3.16 |
| Ambiente | Docker + X11 forwarding |
| SO alvo | Linux (primário), Windows via MinGW |

---

## Aviso legal — resumo

O nome "Tetris", o logo, os "Tetriminos", o trade dress e a música
*Korobeiniki* são marcas da Tetris Holding. **As mecânicas de jogo não são
protegidas.** O Jarbris replica mecânicas livremente e não usa nenhuma marca.

Detalhes completos e a tabela de proibido/permitido estão em
`docs/00-contexto-investigativo.md` §2. **Leia antes de escrever a primeira
linha de código.**

---

## Mapa das etapas

| # | Etapa | Entregável | Estimativa |
|---|---|---|---|
| 00 | Ambiente e Docker | janela SDL abrindo, local e em container | 1–2 h |
| 01 | Scaffold | `make run` abre a janela do Jarbris | 2–3 h |
| 02 | Game loop | 60 ticks/s determinísticos | 3–4 h |
| 03 | Board e render | campo 10×20 desenhado | 3–4 h |
| 04 | Peças e 7-bag | as 7 peças nascendo corretamente | 4–5 h |
| 05 | Gravidade e lock | **peças caem e empilham** | 4–6 h |
| 06 | SRS e wall kicks | rotação correta em qualquer canto | 5–7 h |
| 07 | Line clear | linhas somem com animação | 3–4 h |
| 08 | Score e níveis | **`v0.1.0` — jogo completo** | 3–4 h |
| 09 | Ghost, hold, next | features de clone moderno | 3–4 h |
| 10 | DAS e ARR | controle responsivo | 3–4 h |
| 11 | Estados e save | **`v0.2.0` — menu, pausa, recordes** | 4–5 h |
| 12 | Animações e áudio | **`v0.3.0` — game feel** | 6–8 h |
| 13 | Build e distribuição | **`v1.0.0` — executável distribuível** | 4–6 h |

**Total estimado:** 48–66 h. Trabalhando 8 h/semana, cerca de 7 a 9 semanas.

---

## Checklist geral

### Fundação

- [ ] **E00** — Ambiente
  - [ ] Toolchain C + CMake instalada
  - [ ] SDL2, SDL2_ttf, SDL2_mixer instalados
  - [ ] Docker Engine instalado, funcionando sem sudo
  - [ ] Hello SDL abre janela no host
  - [ ] Hello SDL abre janela dentro do container (X11 forwarding)
- [ ] **E01** — Scaffold
  - [ ] Estrutura de pastas conforme arquitetura
  - [ ] Git inicializado, `.gitignore`, `.clang-format`
  - [ ] `config.h` e `types.h` preenchidos
  - [ ] CMake + `Makefile` de atalhos
  - [ ] Janela do Jarbris abre pelo binário oficial
  - [ ] `src/core/` sem nenhum include de SDL
- [ ] **E02** — Game loop
  - [ ] Passo fixo a 60 Hz, com acumulador
  - [ ] Independente de framerate (validado com `--novsync`)
  - [ ] Máquina de estados esqueleto
  - [ ] Overlay de debug no F3
- [ ] **E03** — Board
  - [ ] Grid 10×20 + buffer, com `PieceType` por célula
  - [ ] Colisão com paredes, chão e blocos
  - [ ] Campo renderizado, paleta de 7 cores distintas

### Mecânica

- [ ] **E04** — Peças
  - [ ] 7 peças × 4 rotações definidas
  - [ ] Regras de spawn da Guideline respeitadas
  - [ ] 7-bag com RNG determinístico próprio
- [ ] **E05** — Gravidade
  - [ ] Curva de velocidade conferida contra a tabela do contexto
  - [ ] Lock delay de 0.5 s com move reset limitado a 15
  - [ ] Soft drop
  - [ ] Playtest de feel aprovado
- [ ] **E06** — SRS
  - [ ] Duas tabelas de kick transcritas e conferidas
  - [ ] Conversão de eixo y encapsulada em uma única função
  - [ ] Floor kick, wall kick e saída de poço funcionando
  - [ ] Teste de regressão do exemplo do contexto §6
- [ ] **E07** — Line clear
  - [ ] Detecção e compactação corretas
  - [ ] Estado dedicado de animação
  - [ ] Quad com feedback distinto
- [ ] **E08** — Score
  - [ ] Tabela 100/300/500/800 × nível
  - [ ] Nível **anterior** usado no cálculo
  - [ ] Progressão de 10 linhas por nível
  - [ ] HUD completo
  - [ ] 🏷️ **`v0.1.0`**

### Jogabilidade

- [ ] **E09** — Features modernas
  - [ ] Ghost piece
  - [ ] Hard drop
  - [ ] Hold com trava até o próximo lock
  - [ ] Next queue de 5
- [ ] **E10** — Input
  - [ ] Camada de input abstrata, sem SDL no core
  - [ ] DAS 10 frames, ARR 2 frames
  - [ ] Inversão de direção recarrega DAS
  - [ ] Remapeamento persistente
- [ ] **E11** — Estados
  - [ ] Menu, countdown, pausa, game over
  - [ ] Block out e lock out detectados
  - [ ] Persistência de recordes e settings
  - [ ] Tolerância a arquivo corrompido
  - [ ] 🏷️ **`v0.2.0`**

### Polimento e entrega

- [ ] **E12** — Game feel
  - [ ] Sistema de tween com easings
  - [ ] 9 animações do catálogo
  - [ ] Screen shake (desativável)
  - [ ] Partículas com pool estático
  - [ ] Áudio com assets de licença verificada
  - [ ] Identidade visual própria
  - [ ] 🏷️ **`v0.3.0`**
- [ ] **E13** — Distribuição
  - [ ] Build Release
  - [ ] Dockerfile multi-stage
  - [ ] Pacote portátil testado em distro limpa
  - [ ] Cross-compile Windows
  - [ ] CI com build, testes e release automático
  - [ ] README público, LICENSE, CREDITS
  - [ ] `grep -ri tetris` retorna vazio
  - [ ] 🏷️ **`v1.0.0`**

### Transversal — verificar a cada etapa

- [ ] Compila com `-Wall -Wextra` sem warnings
- [ ] Todos os testes passam (`make test`)
- [ ] `src/core/` continua livre de SDL
- [ ] Nenhum número mágico novo fora de `config.h`
- [ ] `clang-format` aplicado
- [ ] Roda dentro do container
- [ ] Commit convencional + tag da etapa

---

## Riscos conhecidos

| Risco | Mitigação |
|---|---|
| Conversão de eixo y do SRS errada | Teste T6 da E06 escrito **antes** do código |
| Gravidade dependente de framerate | Passo fixo desde a E02, não depois |
| Lock delay com feel ruim | Playtest obrigatório ao fim da E05 |
| Bug de índice ao remover múltiplas linhas | Algoritmo de dois ponteiros na E07 |
| Assets com licença problemática | `CREDITS.md` mantido desde o primeiro asset |
| Uso acidental de marca registrada | `grep -ri tetris` no CI |
| Escopo crescendo (multiplayer, modos) | Nada entra antes da `v1.0.0` |

---

## Índice de arquivos

```
docs/
├── 00-contexto-investigativo.md    pesquisa: mecânicas, tabelas, legal
├── 01-arquitetura.md               estrutura, tipos, convenções
└── etapas/
    ├── E00-ambiente.md
    ├── E01-scaffold.md
    ├── E02-game-loop.md
    ├── E03-board-render.md
    ├── E04-pecas-bag.md
    ├── E05-gravidade-lock.md
    ├── E06-srs-kicks.md
    ├── E07-line-clear.md
    ├── E08-score-niveis.md
    ├── E09-ghost-hold-next.md
    ├── E10-input-das-arr.md
    ├── E11-estados-persistencia.md
    ├── E12-animacoes-audio.md
    └── E13-build-distribuicao.md
```
