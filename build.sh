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
    -o dist/index.js \
    -O3 \
    -Wall \
    -I"${RAYLIB_WEB_DIR}" \
    "${RAYLIB_WEB_DIR}/libraylib.a" \
    -DPLATFORM_WEB \
    -s USE_GLFW=3 \
    -s ASYNCIFY \
    -s TOTAL_MEMORY=67108864 \
    -s ALLOW_MEMORY_GROWTH=1 \
    --preload-file assets/shaders

sed 's|{{{ SCRIPT }}}|<script async type="text/javascript" src="index.js?v=5"></script>|g' web/shell.html > dist/index.html
