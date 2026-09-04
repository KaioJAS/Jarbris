# Jarbris

Clone de jogo de blocos caindo, em **C11 + SDL2**, desenvolvido por spec-driven
development como primeiro projeto de game dev.

> Jarbris é um projeto independente, sem qualquer relação com a Tetris Holding.
> Não usa o nome, o logo, a arte, o trade dress nem a música dos jogos oficiais.
> Detalhes em [`especificacoes-jarbris/00-contexto-investigativo.md`](especificacoes-jarbris/00-contexto-investigativo.md) §2.

## Estado

Em construção. Etapas concluídas: **E00–E10** (ambiente até input com
DAS/ARR). Mapa completo das etapas em
[`especificacoes-jarbris/README.md`](especificacoes-jarbris/README.md).

## Controles

| Ação | Tecla |
|---|---|
| Mover | ← → (com DAS/ARR) |
| Soft drop | ↓ |
| Hard drop | Espaço |
| Rotação horária | ↑ ou X |
| Rotação anti-horária | Z ou Ctrl |
| **Rotação 180°** | **A** — extensão do Jarbris, fora da Guideline oficial (ver [`especificacoes-jarbris/00-contexto-investigativo.md`](especificacoes-jarbris/00-contexto-investigativo.md) §12 e [`especificacoes-jarbris/E10-input-das-arr.md`](especificacoes-jarbris/E10-input-das-arr.md) T10.5) |
| Hold | C ou Shift |
| Pausa (volta ao menu) | Esc |

## Build (nativo)

Pré-requisitos (Ubuntu 24.04):

```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config clang-format \
                    libsdl2-dev libsdl2-ttf-dev libsdl2-mixer-dev
```

Depois:

```bash
make build      # cmake -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j
make run        # ./build/jarbris
make test       # cd build && ctest --output-on-failure
make fmt        # clang-format -i em src/ include/ tests/
```

## Build (Docker)

```bash
xhost +local:docker                     # libera o X11 para o container
docker compose build
docker compose run --rm jarbris bash -c "make build && make test"
docker compose run --rm jarbris ./build/jarbris   # precisa do X11 acima
```

## Sanitizers

O build Debug liga AddressSanitizer + UBSan. `SDL_Init` e os drivers X11/Mesa
geram falsos positivos de leak na saída; rode com as supressões:

```bash
LSAN_OPTIONS=suppressions=tools/lsan.supp ./build/jarbris
```

## Licença

Código sob [MIT](LICENSE). Assets, quando existirem, sob suas próprias licenças
(ver `assets/CREDITS.md`).
