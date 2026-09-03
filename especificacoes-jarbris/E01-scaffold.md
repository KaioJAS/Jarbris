# Etapa 01 — Scaffold do projeto

**Objetivo:** repositório com estrutura definitiva, CMake funcionando, janela do
Jarbris abrindo pelo binário oficial.

**Depende de:** E00.
**Duração estimada:** 2–3 h.
**Entregável:** `./build/jarbris` abre uma janela com o tamanho correto do campo.

---

## Tarefas

### T01.1 — Estrutura de pastas

Criar exatamente a árvore definida em `docs/01-arquitetura.md` §2.
Pastas vazias recebem `.gitkeep`.

### T01.2 — Git

```bash
git init
git branch -M main
```

`.gitignore`:

```
build/
build-release/
.cache/
compile_commands.json
*.o
*.so
/jarbris
scores.dat
```

> `/jarbris` (com a barra) e não `jarbris`: um padrão sem barra casa **qualquer**
> arquivo ou pasta com esse nome em qualquer nível — inclusive o diretório
> `include/jarbris/`, que sumiria do versionamento. A barra ancora na raiz.

### T01.3 — `config.h` e `types.h`

Copiar integralmente de `docs/01-arquitetura.md` §3 e §5.

### T01.4 — CMakeLists.txt

No Ubuntu 24.04 o pacote `libsdl2-dev` traz o config CMake da SDL2 e o alvo
importado `SDL2::SDL2`; `find_package(SDL2 REQUIRED)` funciona direto. Se num
ambiente mais antigo o alvo não aparecer, force o modo config:
`find_package(SDL2 REQUIRED CONFIG)`.

```cmake
cmake_minimum_required(VERSION 3.16)
project(jarbris C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  add_compile_options(-g -fsanitize=address,undefined)
  add_link_options(-fsanitize=address,undefined)
endif()

find_package(SDL2 REQUIRED)
# SDL2_ttf entra na E08 (HUD) e SDL2_mixer na E12 (áudio). Quando chegar a hora,
# adicione aqui `find_package(SDL2_ttf REQUIRED)` / `find_package(SDL2_mixer REQUIRED)`
# e linke `SDL2_ttf::SDL2_ttf` / `SDL2_mixer::SDL2_mixer` no alvo `jarbris`.

# lógica pura, sem SDL — usada pelo jogo e pelos testes
add_library(jarbris_core STATIC
  src/core/board.c
  src/core/piece.c
  src/core/srs.c
  src/core/bag.c
  src/core/scoring.c
  src/core/game.c
)
target_include_directories(jarbris_core PUBLIC include)
target_link_libraries(jarbris_core PUBLIC m)

add_executable(jarbris
  src/main.c
  src/platform/render.c
  src/platform/input.c
  src/platform/anim.c
  src/platform/storage.c
)
target_link_libraries(jarbris PRIVATE jarbris_core SDL2::SDL2)

enable_testing()
add_subdirectory(tests)
```

`tests/CMakeLists.txt`:

```cmake
# Todos os alvos de teste do projeto. Começam como stubs na E01 (ver T01.5) e são
# preenchidos na etapa correspondente. Ao criar um novo test_*.c numa etapa
# futura, acrescente o nome nesta lista — senão ele nunca compila nem roda.
foreach(t board piece srs bag scoring gravity lock input game)
  add_executable(test_${t} test_${t}.c)
  target_link_libraries(test_${t} PRIVATE jarbris_core)
  add_test(NAME ${t} COMMAND test_${t})
endforeach()
```

### T01.5 — Stubs

Criar todos os `.c` e `.h` com include guard e ao menos uma função stub, para
que o projeto **linke desde o primeiro dia**. Um projeto que não compila é um
projeto onde ninguém sabe o que quebrou.

Isso inclui os 9 arquivos de `tests/` listados no `tests/CMakeLists.txt`: cada um
começa como um `main()` que retorna 0. As etapas seguintes preenchem os testes
reais de cada módulo.

### T01.6 — `main.c` com janela dimensionada

Largura da janela = `JB_COLS * JB_CELL_PX` + painel lateral (HUD).
Altura = `JB_VISIBLE_ROWS * JB_CELL_PX`.

### T01.7 — Makefile de atalhos

```makefile
.PHONY: build run test clean docker fmt

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j

run: build
	./build/jarbris

test: build
	cd build && ctest --output-on-failure

fmt:
	find src include tests -name '*.c' -o -name '*.h' | xargs clang-format -i

docker:
	docker compose run --rm jarbris bash

clean:
	rm -rf build
```

### T01.8 — `.clang-format`

```yaml
BasedOnStyle: LLVM
IndentWidth: 4
ColumnLimit: 100
PointerAlignment: Right
AllowShortFunctionsOnASingleLine: None
```

---

## Termos de aceite

| # | Critério |
|---|---|
| A01.1 | `make build` conclui sem warnings |
| A01.2 | `make run` abre janela de 320×640 + painel HUD |
| A01.3 | ESC e o botão X fecham a janela, código de saída 0 |
| A01.4 | `make test` roda e todos os testes stub passam |
| A01.5 | `grep -r SDL src/core/` não retorna nada |
| A01.6 | Build funciona igual dentro do container |
| A01.7 | Nenhum literal de tuning fora de `config.h` |

---

## Testes

```bash
make clean && make build          # T1: build limpo
make run                          # T2: janela abre, ESC fecha
make test                         # T3: ctest verde
grep -rn "SDL" src/core/ ; test $? -eq 1 && echo "OK: core limpo"   # T4
docker compose run --rm jarbris bash -c "make build"                # T5
```

---

## Checklist

- [ ] Árvore de pastas conforme arquitetura
- [ ] `git init`, `.gitignore`, primeiro commit
- [ ] `config.h` e `types.h` preenchidos
- [ ] `CMakeLists.txt` raiz + `tests/CMakeLists.txt`
- [ ] Todos os `.c`/`.h` stub criados e linkando
- [ ] `main.c` abre janela com dimensões calculadas de `config.h`
- [ ] ESC e evento SDL_QUIT encerram limpo
- [ ] `Makefile` com build/run/test/fmt/docker/clean
- [ ] `.clang-format` aplicado em tudo
- [ ] Build validado dentro do container
- [ ] Tag `etapa-01`
