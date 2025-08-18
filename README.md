# Gomoku (C++ → WebAssembly)

This is a minimal setup to run your **C++ Gomoku logic in the browser** using **Emscripten**. The board UI is plain HTML/JS; the core logic stays in C++ and is called via exported functions.

## Files
- `gomoku.cpp` — your C++ logic (evaluation/win check) + a tiny C API (exports).
- `index.html` — a minimal UI that calls the WASM functions.
- `style.css` — dark theme styles.
- `build.sh` — example Emscripten build command.

## Build (Emscripten)
Make sure you have Emscripten installed and activated (emsdk). Then:

```bash
# macOS / Linux / WSL
bash build.sh
```

`gomoku.js` and `gomoku.wasm` will be generated.

If you prefer to run the command directly:

```bash
emcc gomoku.cpp -O3 \
  -s WASM=1 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=createGomokuModule \
  -s EXPORTED_FUNCTIONS=\"['_gv_reset','_gv_get_cell','_gv_recompute_heat','_gv_get_heat','_gv_player_move','_gv_ai_move']\" \
  -s EXPORTED_RUNTIME_METHODS=\"['ccall','cwrap']\" \
  -o gomoku.js
```

## Run (static server)
Serve the folder with any static server (module/wasm must be loaded via HTTP):

```bash
# Python
python -m http.server 5174

# or Node
npx http-server -p 5174
```

Then open: http://localhost:5174

Click a cell to place **o**. The AI (**x**) will respond using the same evaluation logic as your C++.
Use the “AI評価ヒートマップ” button to show scores on empty cells.
