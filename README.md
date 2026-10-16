# exlaunch
A framework for injecting C/C++ code into Nintendo Switch applications/applet/sysmodules.

> [!NOTE]
> This project is a work in progress. If you have issues, reach out to `shad0w0.` on Discord.

# Credit
- Atmosphère: A great reference and guide.
- oss-rtld: Included for (pending) interop with rtld in applications (License [here](https://github.com/shadowninja108/exlaunch/blob/main/source/lib/reloc/rtld/LICENSE.txt)).

## Shaders
The plugin doesn't contain its GPU shaders: it loads them at startup from one archive,
`sd:/atmosphere/contents/0100E95004038000/xc2fsr/shaders.pak` (compiled NVN shaders), made by
`tools/pack_shaders.py <shaders dir> shaders.pak`. The archive has no names: an index sorted by the FNV-1a 32 hash of each
file's name (with offset, size and CRC32), read once and searched by binary search. The source has no shader names
either: `source/program/shaders_manifest.hpp` and `fg_shaders_manifest.hpp` list every shader the build expects by
those hashes, with its size and CRC32. If a shader is missing or doesn't match, the plugin leaves FSR off and the game
keeps its own TMAA (frame generation's: frame generation stays off); the settings menu says so. Use the archive from the
release that matches the build.

## Release and debug builds
`make` builds the release module (`deploy/subsdk9`): no log, no diagnostics, no Debug menu page. Everything debug lives
in `source/debug/` and is only compiled with `make DEBUG=1` (`deploy_debug/subsdk9`, objects in `build_debug/`), which
defines `XC2FSR_DEBUG` (`source/program/debug.hpp`):
- `source/debug/*.cpp`: the debug modules (log.txt writer, draw census, GPU trace, shader dump, frame probe).
- `source/debug/*.inc`: debug parts of a program file that need its internal state, included by it under
  `#ifdef XC2FSR_DEBUG` (e.g. `fsr_debug_hooks.inc` in `fsr.cpp`, `menu_debug.inc` in `menu.cpp`).
- `XLOG(...)` stays in the program files; in the release build it compiles to nothing (arguments not evaluated, strings
  not in the binary). `XDBG(...)` marks single debug statements in place.
- Debug settings in `fsr::Config` are `static constexpr` defaults in the release build, so code testing them folds away.
- The release build also leaves out exlaunch's own logging and assert texts (asserts and the exception handler still
  abort, silently: `exl::diag::AbortSilent`), the debug shaders (`mvdebug`, `fsrprobe`, AMD's frame interpolation debug
  view) and build paths (`-ffile-prefix-map`). It links no libstdc++ and no newlib printf / assert; `mkpkg.sh` fails if
  that or log text comes back.
- `config_debug.ini`: the debug build's extra config.ini keys (`log`, probes, `fg_debug`, ...); the release config.ini
  has none. `dev/CONFIG_DEBUG.md` explains them.

## Settings
`config.ini` holds the default settings; `CONFIG.md` explains every one of them.

## Boot settings
`output_1080p` and `frame_generation` in config.ini are read once at the game's start (nnMain, before the game creates
anything): 1080p patches the game's display sizes, and the memory FSR (60 MB) and frame generation (~56 MB) need is taken
from the game's heap then, only for what is enabled.
The compiled shaders contain code derived from the AMD FidelityFX SDK (MIT license): see THIRD_PARTY_NOTICES.txt.

## Game code check
At start (`game::DetectMode`) the plugin compares the code at every game offset it hooks, patches or calls with the clean
XC2 3.0.1 code (`source/program/build_check.hpp`, made by `tools/gen_build_check.py <main.img>`). All equal: everything
runs. FPSLocker's XC2 patch found and the title label's code equal: only the title label, red. Otherwise: nothing.
