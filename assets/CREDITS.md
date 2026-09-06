# Créditos e licenças de assets

Toda fonte, SFX ou música adicionada ao projeto entra aqui com origem e
licença **no mesmo commit** (regra do contexto §2 / risco conhecido da SDD).

| Arquivo | Tipo | Origem | Licença | Notas |
|---|---|---|---|---|
| `fonts/DejaVuSans.ttf` | fonte | [DejaVu Fonts](https://dejavu-fonts.github.io/) (derivada da Bitstream Vera) | Bitstream Vera License — livre para uso comercial, redistribuição e embutir em software | HUD (E08) |
| `fonts/DejaVuSans-Bold.ttf` | fonte | idem | idem | Score em destaque no HUD |
| `sfx/move.wav`, `rotate.wav`, `lock.wav`, `line_clear.wav`, `quad.wav`, `hold.wav`, `level_up.wav`, `game_over.wav` | SFX | Gerado por [`tools/gen_audio.py`](../tools/gen_audio.py) — síntese procedural (onda quadrada/triangular/senoidal com envelope), zero amostra de terceiros | CC0 (autoria própria do projeto) | E12 T12.7. Regenerável rodando `python3 tools/gen_audio.py` |
| `music/theme.wav` | música | idem — melodia pentatônica original + baixo, gerada pelo mesmo script | CC0 (autoria própria do projeto) | Loop de fundo (E12 T12.7). `.wav`, não `.ogg`: sem codificador Ogg Vorbis disponível no ambiente de build; `Mix_LoadMUS` lê WAV normalmente |

Texto completo da licença DejaVu em [`fonts/LICENSE-DEJAVU.txt`](fonts/LICENSE-DEJAVU.txt).
Resumo: uso, cópia e redistribuição livres; a única restrição é não renomear
uma versão *modificada* da fonte usando "Bitstream" ou "Vera" no nome — não
aplicável aqui, pois os arquivos não foram alterados.

Regras (docs/00 §2 e E12):

- Nunca *Korobeiniki* nem arranjo dela — a trilha gerada usa escala
  pentatônica maior (C-D-E-G-A) e um padrão melódico próprio, sem relação
  com o riff descendente característico dela.
- Música: original própria ou domínio público sem associação ao gênero.
- SFX: gerados (Bfxr / sfxr) ou banco CC0 — `tools/gen_audio.py` é a mesma
  categoria de "gerado" que Bfxr/sfxr, só que como script Python em vez de
  ferramenta com GUI.
