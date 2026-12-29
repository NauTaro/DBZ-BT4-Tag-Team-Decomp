#!/bin/sh
# Standalone Linux regression with simulated time and transport.
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
${CC:-cc} -O2 -std=gnu11 -Iinclude -Isrc/gs $(pkg-config --cflags sdl3) \
  tests/zw_idle/idle.c src/gs/zw_sync.c src/gs/zw_transfer.c src/gs/zw_recipe.c \
  third_party/miniz/miniz.c third_party/monocypher/monocypher.c \
  $(pkg-config --libs sdl3) -lm -pthread -o "$tmp/idle"
"$tmp/idle"
