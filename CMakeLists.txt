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

# Ubuntu 24.04 (libsdl2-dev) traz o config CMake e o alvo SDL2::SDL2.
# Se num ambiente antigo o alvo não aparecer: find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED) # HUD (E08)
# SDL2_mixer entra na E12 (áudio):
#   find_package(SDL2_mixer REQUIRED) -> target_link_libraries(jarbris ... SDL2_mixer::SDL2_mixer)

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
)
target_link_libraries(jarbris PRIVATE jarbris_core jarbris_storage SDL2::SDL2 SDL2_ttf::SDL2_ttf)

enable_testing()
add_subdirectory(tests)
