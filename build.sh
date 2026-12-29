#!/usr/bin/env bash
set -euo pipefail

RAYLIB_WEB_DIR="${RAYLIB_WEB_DIR:-/tmp/raylib/src}"

mkdir -p dist
cp -f web/styles.css dist/styles.css
if [ -f assets/textures/jf17_card.jpg ]; then
    cp -f assets/textures/jf17_card.jpg dist/jf17_card.jpg
fi

emcc \
    src/main.c \
    src/game.c \
    src/time_of_day.c \
    src/terrain.c \
    src/clouds.c \
    src/renderer.c \
    src/audio_gen.c \
    src/storage.c \
    -o dist/index.html \
    -O3 \
    -Wall \
    -I"${RAYLIB_WEB_DIR}" \
    "${RAYLIB_WEB_DIR}/libraylib.a" \
