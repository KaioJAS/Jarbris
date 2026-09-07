#!/usr/bin/env bash
# Empacota o Jarbris num .deb instalável (E13 T13.3).
#
# Layout FHS padrão: binário em /usr/bin/jarbris, assets em
# /usr/share/jarbris/assets/ — bate com a 4ª tentativa de resolução de
# caminho em open_font_robust (render.c) e resolve_asset_path (audio.c).
# Depende das libs SDL2 via apt (Depends no control), não bundla .so —
# isso é o pacote portátil (T13.3 na outra forma, tarball com lib/), não
# este.
#
# Uso: tools/build_deb.sh [saida.deb]
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION=$(grep -oP 'project\(jarbris VERSION \K[0-9.]+' CMakeLists.txt)
ARCH=$(dpkg --print-architecture 2>/dev/null || echo amd64)
OUT="${1:-jarbris_${VERSION}_${ARCH}.deb}"
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT

echo "==> Build Release"
cmake -B build-release -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build-release -j >/dev/null

echo "==> Montando staging em $STAGE"
mkdir -p "$STAGE/DEBIAN"
mkdir -p "$STAGE/usr/bin"
mkdir -p "$STAGE/usr/share/jarbris"
mkdir -p "$STAGE/usr/share/doc/jarbris"
mkdir -p "$STAGE/usr/share/applications"

cp build-release/jarbris "$STAGE/usr/bin/jarbris"
cp -r assets "$STAGE/usr/share/jarbris/assets"
cp LICENSE "$STAGE/usr/share/doc/jarbris/copyright"
cp assets/CREDITS.md "$STAGE/usr/share/doc/jarbris/CREDITS.md"

cat >"$STAGE/usr/share/applications/jarbris.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Jarbris
Comment=Clone de blocos caindo, independente, sem relacao com a Tetris Holding
Exec=/usr/bin/jarbris
Terminal=false
Categories=Game;ArcadeGame;
EOF

INSTALLED_SIZE=$(du -sk "$STAGE/usr" | cut -f1)

cat >"$STAGE/DEBIAN/control" <<EOF
Package: jarbris
Version: $VERSION
Section: games
Priority: optional
Architecture: $ARCH
Installed-Size: $INSTALLED_SIZE
Depends: libsdl2-2.0-0, libsdl2-ttf-2.0-0, libsdl2-mixer-2.0-0
Maintainer: KaioJAS <kaiojas1@gmail.com>
Description: Clone de blocos caindo em C11 + SDL2
 Jarbris e um jogo de blocos caindo, projeto independente sem relacao com
 a Tetris Holding (nome, arte, som e trade dress proprios).
 Desenvolvido por spec-driven development.
EOF

echo "==> dpkg-deb --build"
dpkg-deb --root-owner-group --build "$STAGE" "$OUT" >/dev/null

echo "==> Pronto: $OUT"
dpkg-deb --info "$OUT"
dpkg-deb --contents "$OUT"
