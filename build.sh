#!/usr/bin/env bash
set -e
emcc gomoku.cpp -O3 \
  -s WASM=1 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=createGomokuModule \
  -s EXPORTED_FUNCTIONS="['_gv_reset','_gv_get_cell','_gv_recompute_heat','_gv_get_heat','_gv_player_move','_gv_ai_move']" \
  -s EXPORTED_RUNTIME_METHODS="['ccall','cwrap']" \
  -o gomoku.js
echo "Build complete: gomoku.js + gomoku.wasm"
