# Etapa 11 — Máquina de estados, game over e persistência

**Objetivo:** o jogo vira um produto: menu, pausa, countdown, game over, e dados
que sobrevivem ao fechamento.

**Depende de:** E10.
**Referência:** contexto §11.
**Duração estimada:** 4–5 h.

---

## Tarefas

### T11.1 — Máquina de estados completa

```
MENU ──Enter──> COUNTDOWN ──3,2,1──> PLAYING
                                        │
                    ┌───────────────────┼──────────────────┐
                    │                   │                  │
                LINE_CLEAR           PAUSED            GAME_OVER
                    │                   │                  │
                    └──> PLAYING <──────┘         ┌────────┴────────┐
                                              MENU            COUNTDOWN
                                                              (retry)
```

Cada estado tem `enter` / `update` / `exit`. Resistir à tentação de espalhar
`if (paused)` pelo código — a máquina de estados é a única fonte de verdade.

### T11.2 — Countdown

Contagem de 3 antes de começar e ao retomar da pausa. Impede que o jogador
perca a peça por não estar com a mão no teclado. Durante o countdown, input de
movimento é ignorado mas a tela do jogo já é visível.

### T11.3 — Detecção de game over

As três condições do contexto §11:

1. **Block out** — peça nasce sobrepondo bloco existente
2. **Lock out** — peça trava inteiramente acima da área visível
3. Bloco empurrado acima da zona de buffer

```c
typedef enum { TOPOUT_NONE, TOPOUT_BLOCK_OUT, TOPOUT_LOCK_OUT } TopOutReason;
```

Guardar o motivo e exibi-lo na tela de game over — ajuda o jogador a entender e
ajuda você a depurar.

### T11.4 — Tela de game over

- Score final, nível alcançado, linhas, tempo de partida
- Indicador de novo recorde, se for o caso
- Opções: reiniciar (R), voltar ao menu (Esc)
- A pilha final continua visível ao fundo, escurecida

### T11.5 — Pausa

Esc ou P. Congela a simulação inteira (nenhum timer avança) e **esconde o
campo** — senão o jogador usa a pausa para planejar sem pressão.

### T11.6 — Persistência

`src/platform/storage.c`:

```c
bool storage_load_scores(HighScore out[], int max, int *count);
bool storage_save_score(const HighScore *s);
bool storage_load_settings(Settings *out);
bool storage_save_settings(const Settings *s);
```

- Local: `$XDG_DATA_HOME/jarbris/` ou `~/.local/share/jarbris/`
- Formato: texto simples, uma entrada por linha. Legível, versionável,
  depurável. Binário não vale a economia neste projeto.
- Top 10 pontuações com nome, score, nível, linhas e data
- **Arquivo corrompido ou ausente nunca pode crashar o jogo** — falha silenciosa
  para os defaults

### T11.7 — Menu principal

Jogar, Nível inicial (1–15), Controles, Recordes, Sair.
Navegação por teclado, com destaque visual claro do item selecionado.

### T11.8 — Nível inicial

Conforme contexto §8: começar num nível mais alto **não** reduz as linhas
necessárias para o próximo. Começando no 5, precisa de 50 linhas para chegar ao
6.

---

## Termos de aceite

| # | Critério |
|---|---|
| A11.1 | As 6 transições do diagrama funcionam |
| A11.2 | Countdown de 3 antes de jogar e ao retomar |
| A11.3 | Block out detectado e reportado corretamente |
| A11.4 | Lock out detectado e reportado corretamente |
| A11.5 | Tela de game over com todas as estatísticas |
| A11.6 | Pausa congela tudo e esconde o campo |
| A11.7 | Recordes persistem após fechar e reabrir |
| A11.8 | Arquivo de score corrompido não crasha, cai nos defaults |
| A11.9 | Settings persistem, incluindo remapeamento |
| A11.10 | Começar no nível 5 exige 50 linhas para chegar ao 6 |
| A11.11 | Nenhum timer avança durante a pausa |

---

## Testes

```c
/* T1  transições válidas permitidas, inválidas rejeitadas       */
/* T2  block out: spawn sobre bloco → TOPOUT_BLOCK_OUT           */
/* T3  lock out: lock inteiro acima do visível → TOPOUT_LOCK_OUT */
/* T4  pausa: 100 ticks não alteram gravity_accum nem lock_timer */
/* T5  nível inicial 5 → precisa de 50 linhas para o nível 6     */
/* T6  save/load de score: round-trip idêntico                   */
/* T7  arquivo inexistente → count 0, sem crash                  */
/* T8  arquivo com lixo → defaults, sem crash                    */
/* T9  top 10 mantém ordem e descarta o 11º                      */
/* T10 settings round-trip preservando remapeamento              */
```

**Teste manual de corrupção:**

```bash
echo "lixo aleatorio !!!" > ~/.local/share/jarbris/scores.dat
./build/jarbris            # deve abrir normalmente
```

---

## Checklist

- [ ] 6 estados com enter/update/exit
- [ ] Diagrama de transições implementado
- [ ] Countdown de 3, input bloqueado durante ele
- [ ] `TopOutReason` com block out e lock out
- [ ] Tela de game over completa
- [ ] Pausa congela e esconde o campo
- [ ] `storage.c` com scores e settings
- [ ] Caminho XDG correto
- [ ] Formato texto legível
- [ ] Top 10 ordenado
- [ ] Tolerância a arquivo ausente/corrompido
- [ ] Menu principal navegável
- [ ] Seleção de nível inicial com regra de linhas correta
- [ ] 10 testes unitários passando
- [ ] Teste manual de corrupção de arquivo
- [ ] Tag `v0.2.0`
