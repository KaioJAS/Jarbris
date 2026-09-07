cmake_minimum_required(VERSION 3.16)
# E13: fonte única de versão — usada em --version (main.c, via
# target_compile_definitions abaixo) e no pacote .deb (tools/build_deb.sh lê
# esta mesma linha). Ainda sem tag própria: v0.1.0 é só o fim da E08: nenhuma
# etapa depois (E09-E13) foi taguada ainda, por escolha do usuário. Bump pra
# 1.0.0 fica reservado pro fim de verdade da E13 (CI, README, cross-compile).
project(jarbris VERSION 0.13.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  add_compile_options(-g -fsanitize=address,undefined)
  add_link_options(-fsanitize=address,undefined)
endif()

# E13 T13.1/A13.1: Release pede -O2 (não o -O3 que é o default do CMake pra
# GNU) e símbolos removidos — "-s" no link é equivalente a rodar `strip`
# depois, sem precisar de um passo extra no Makefile/CI.
set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG")
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  add_link_options(-s)
endif()

# Ubuntu 24.04 (libsdl2-dev) traz o config CMake e o alvo SDL2::SDL2.
# Se num ambiente antigo o alvo não aparecer: find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED) # HUD (E08)
find_package(SDL2_mixer REQUIRED) # áudio (E12 T12.7)

# Lógica pura, sem SDL — usada pelo jogo e pelos testes.
add_library(jarbris_core STATIC
  src/core/board.c
  src/core/piece.c
  src/core/srs.c
  src/core/bag.c
  src/core/scoring.c
  src/core/game.c
  src/core/tween.c
  src/core/particles.c
  src/core/shake.c
)
target_include_directories(jarbris_core PUBLIC include)
target_link_libraries(jarbris_core PUBLIC m)

# storage.c não usa SDL (só libc: fopen/stat/getenv) — biblioteca própria
# pra poder linkar em test_storage sem arrastar SDL pros testes (E11 T11.6).
add_library(jarbris_storage STATIC src/platform/storage.c)
target_include_directories(jarbris_storage PUBLIC include)

add_executable(jarbris
  src/main.c
  src/platform/render.c
  src/platform/input.c
  src/platform/anim.c
  src/platform/audio.c
)
target_link_libraries(jarbris PRIVATE jarbris_core jarbris_storage SDL2::SDL2 SDL2_ttf::SDL2_ttf
                               SDL2_mixer::SDL2_mixer)
target_compile_definitions(jarbris PRIVATE JB_VERSION="${PROJECT_VERSION}")

enable_testing()
add_subdirectory(tests)
