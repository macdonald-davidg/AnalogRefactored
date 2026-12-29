# Blank Board, the plugin

The pedal's effects on a computer: any number up to 64, in any order, also side by side. VST3 and CLAP for 64-bit Windows, built on Linux.

## Building

In `out/plugin/dep` (or the folder `PLUGIN_DEP`):

| Folder | What | License |
|---|---|---|
| `wabt` | [WABT](https://github.com/WebAssembly/wabt) 1.0.42, the release for Linux | Apache 2.0 |
| `clap` | [CLAP](https://github.com/free-audio/clap) | MIT |
| `vst3_c_api` | [VST3 C API](https://github.com/steinbergmedia/vst3_c_api) | see there |
| `wv` | the package Microsoft.Web.WebView2 1.0.4443.33, unpacked | see there |

Then `pip install ziglang` and `python -m build plugin`.

## How it works

Each effect goes from C to WebAssembly and back to C. So each use has its own memory, and one that would leave it is stopped and passed by, not the program around it. Inside it runs at 44.1 kHz in blocks of 64, like the pedal; other rates are converted.

| File | |
|---|---|
| `build.py`, `glue.c` | effects to WebAssembly and back; one effect for the board |
| `board.c` | the chain, edits while it plays, rates, automation, the board as text |
| `plug.c` | messages between the page and the board |
| `clap.c`, `vst3.c`, `window.c` | the two formats and the window |
| `ui/`, `page.py` | the page; catalog, knobs and look come from `editor/` |
| `test_board.c`, `test_host.c`, `pipe.c`, `burst.c` | tests |

It adds 64 samples of delay at 44.1 kHz and 118 at 48 kHz, and tells the host so. The project keeps the whole board, loaded captures and impulse responses included.

Three drives play in their full builds here, the pedal has lighter ones. Not in it yet: Mac, AU, AAX, scenes.
