# Web installer

The page that builds the port from the player's disc image, in the browser. Nothing is uploaded.

1. Reads the `.iso` and checks `default.xex`.
2. Translates the game's program to C++: the code generator (`sdk/src/codegen`, as WebAssembly), then the Python steps of
   `tools/post_codegen.py` in Pyodide.
3. Converts the game's shaders: the containers in `default.xex` and `pac/_startup.pac`, to HLSL, SPIR-V, GLSL and the Switch's
   format.
4. Compiles the game's files with Clang and links them with LLD. The port's own code comes compiled (GCC, with its speed
   profile). It has no code or data of the game.
5. Saves the `.nro` with the game's files to the SD card or as a zip.

It's based on [nfsmw-nx-installer](https://github.com/StevensND/nfsmw-nx-installer) by StevensND and renut_nx_ultimate_installer by
ChanseyIsTheBest. The page and the compiling in the browser are from [PathofRadiance-NX](https://github.com/seaman-271/PathofRadiance-NX).

## Folders

| | |
|---|---|
| `site/` | The page. Its compiled parts (`kit/`, `wasm/`, `vendor/`) are only in the `gh-pages` branch |
| `codegen/`, `shaders/` | The code generator and the shader tools for WebAssembly: `build.sh` in each, inside `docker.io/emscripten/emsdk:4.0.15` |
| `tools/` | The build kit: `gcov_to_sample.py`, `make_parts.py`, then `build_kit.py` |
| `tools/kit/` | What the kit has for the Python steps: the list of their files, and results that don't change (`precomputed/`) |
| `test/` | `build_node.mjs` runs the whole build in Node, `serve.py` serves the page on your PC |

Clang and LLD as WebAssembly are the ones of PathofRadiance-NX (its `web/tools/build_llvm.sh`).

## Publishing

GitHub Pages serves the `gh-pages` branch: the contents of `site/` with the compiled parts.
