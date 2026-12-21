# Iris Emulator

Qt 6 Widgets desktop emulator for Atari 2600, Atari Lynx, Atari Jaguar, and Jaguar CD (experimental).

<p align="center">
  <img src="src/resources/iris_logo.svg" width="220" alt="Iris Emulator Logo"/>
</p>

<p align="center">
  <b>Multi-system Atari emulator</b><br>
  C++17 / Qt 6 Widgets / SDL2<br>
  Developed by <b>Gorigamia</b> &amp; <b>Aleister93MarkV</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Windows%20x64-lightgrey?style=flat-square"/>
  <img src="https://img.shields.io/badge/license-GPL--3.0-green?style=flat-square"/>
  <img src="https://img.shields.io/badge/Qt-6-41CD52?style=flat-square"/>
</p>

## Current status

This repository is under active development. The current desktop build is the Qt 6 Widgets frontend (`irisemulator`).

- **Atari 2600**: playable core work in progress (6507/TIA/RIOT, common banked mappers including F8/F6/F4/E0/SC/3F/3E/FA/FE).
- **Atari Lynx**: powered by Gearlynx integration; HLE boot supported, optional `lynxboot.img` BIOS for commercial titles.
- **Atari Jaguar**: powered by a Virtual Jaguar RX-based core integration; cartridge boot/playback work in progress.
- **Jaguar CD** uses the same Jaguar processor and video implementation as cartridges, with native CUE/BIN boot and partial CD BIOS services.

ROMs, BIOS files, and copyrighted game assets are **not included**.

## Game compatibility

> Percentages are **estimates** based on implemented core/mappers/features in this repo's current code. They are not a full ROM-by-ROM compatibility test. "Playable" here means expected to boot and be playable in common cases; some titles may have graphics/audio/timing issues.

| System | Reference library entries | Smoke-tested passes (partial) | Core / mapper support (code) | Estimated playable | Estimated not playable / untested |
|---|---:|---:|---|---:|---:|
| Atari 2600 | 1948 (`src/resources/2600.list`) | 15 | 6507 + TIA + RIOT; mappers: 2K/4K (no mapper), F8/F8SC, F6/F6SC, F4/F4SC, E0, E7, FE, 3F, 3E, FA; banked fallback by ROM size | ~70% | ~30% (unsupported/rare mappers, timing-sensitive titles, untested) |
| Atari Lynx | 434 (`src/resources/Lynx.list`) | 119 | Gearlynx core integrated; LNX/LX/LYX/O, HLE boot, optional `lynxboot.img` for commercial titles | ~60% | ~40% (untested library, BIOS-dependent/edge-case titles) |
| Atari Jaguar | 207 (`src/resources/Jaguar.list`) | 0 logged | Virtual Jaguar RX-based core integration; cartridge formats `.jag/.j64/.abs/.cof/.rom/.bin` | ~15% | ~85% (active bring-up; many titles untested/broken) |
| Jaguar CD | n/a | synthetic boot and sector read | Native CUE/BIN loader | Unknown | Commercial discs unverified |

Notes:
- Smoke-tested passes come from a user-provided partial log (2026-12-16) using `tests/cores.cpp`'s probe: exit code 0, `visible=1`, `changes>0`. That confirms boot, a non-black frame and at least one changed frame — **not** full playability. Some passes have very low `changes` (1-6) and may only show a title/static screen.
- The full ROMset was not available, so library-wide percentages cannot be computed from that log; the percentages above remain code-based estimates.
- Atari 2600 unsupported/rare mapper schemes (e.g. DPC/DPC+, CV, AR, UA, and other niche formats not listed above) are expected to fail or behave incorrectly.
- Jaguar/Jaguar CD compatibility is early; the TODO tracks bring-up work (e.g. Rayman bring-up/blue-screen fixes) but there is no passing compatibility sweep.
- Lynx/Jaguar/2600 save states: Lynx only (F5/F9).

## Features (current build)

- Qt desktop UI with game library (list and cover views).
- Drag-and-drop ROM loading and command-line ROM argument.
- Cover art: local image selection (right-click cover) and optional online matching from libretro-thumbnails (opt-in in View menu).
- Per-system tabs: Jaguar, Lynx, Atari 2600, Jaguar CD.
- Pause/resume, reset, stop, fullscreen, screenshot capture.
- Diagnostics window and frame stepping (Ctrl+D).
- Preferences for folders, video, audio output/device, Lynx BIOS, TV region, and input mappings.
- Independent keyboard and gamepad mappings.
- Lynx save/load state (F5 save, F9 load). Jaguar and Atari 2600 state serialization is not implemented yet.
- SDL2 audio/input.

## Supported formats

| System | Extensions |
|---|---|
| Atari 2600 | `.a26`, `.bin`, `.rom` |
| Atari Lynx | `.lnx`, `.lyx`, `.o` (and `.bin`/`.rom` when Lynx header/content is detected) |
| Atari Jaguar | `.jag`, `.j64`, `.abs`, `.cof`, `.rom`, `.bin` |
| Jaguar CD | `.cue` with raw 2352-byte BIN tracks |

## Default controls

| Action | Keyboard | Gamepad |
|---|---|---|
| Directions | Arrow keys | D-pad / Left stick |
| 2600 Fire / A | Z / Space (2600 fire) | A / South |
| B | X | B / East |
| C (Jaguar) | C | X / West |
| L / Option 1 | A | LB |
| R / Option 2 | S | RB |
| Pause / Start | Enter | Start |
| Option / Select (console-specific) | Backspace / Tab | Back |
| Jaguar keypad | 0-9, `-`, `=` | D-pad/buttons as mapped |
| Open ROM | Ctrl+O | - |
| Preferences | Ctrl+, | - |
| Stop | F6 | - |
| Pause/Resume | F7 | - |
| Reload | F8 | - |
| Lynx Save State | F5 | - |
| Lynx Load State | F9 | - |
| Fullscreen | F11 | - |
| Screenshot | F12 | - |
| Diagnostics | Ctrl+D | - |

All bindings can be remapped in Settings.

## Running (Windows)

1. Build from source (instructions below) or use a local release package.
2. Place required runtime DLLs next to `irisemulator.exe` (Qt/SDL2), or run from a deployed folder.
3. Run `irisemulator.exe`.
4. Add ROM folders in Settings and open a game.

Notes:
- Atari Lynx BIOS: place `lynxboot.img` in `BIOS/lynxboot/lynxboot.img` or select it in Settings.
- ROMs and BIOS files are not provided by this project.

## Build from source (Windows x64)

Requirements:
- Visual Studio 2022 (C++ Desktop + Windows SDK)
- CMake 3.18+
- Qt 6.5+ (Widgets, Network, OpenGLWidgets) for MSVC x64
- SDL2 development package (MSVC)

The project expects SDL2 at `build/deps/SDL2-2.30.9/cmake` by default and looks for Qt under `build/deps/Qt/6.8.3/msvc2022_64` (or your `CMAKE_PREFIX_PATH`). Gearlynx is fetched automatically by CMake when missing; for offline builds pass `-DGEARLYNX_ROOT=path/to/Gearlynx`.

```powershell
cmake -S . -B build/desktop -G "Visual Studio 17 2022" -A x64 -DSDL2_DIR="$PWD/build/deps/SDL2-2.30.9/cmake"
cmake --build build/desktop --config Release
ctest --test-dir build/desktop -C Release --output-on-failure
cmake --install build/desktop --config Release --prefix "$PWD/out/IrisQt"
./out/IrisQt/irisemulator.exe
```

### Display and game checks

OpenGL is the default presentation path for [RTSS monitoring](docs/RivaTuner.md). Select software video in settings and restart, or set `IRIS_SOFTWARE_VIDEO=1` before launching.

Recent checks with automatic blitter selection reached combat in Fight for Life, the second puzzle in Flip Out! and ball launch on the Ruiner table in Ruiner Pinball. These are short gameplay checks. The Tower table and longer sessions still need verification.

### Jaguar boot and discs

In Settings → Consoles, choose an integrated Jaguar BIOS (M or K), a 128 KiB boot ROM, or direct startup. The BIOS runs before a clean cartridge reset at the entry address, with a 35-second timeout. RAM programs and headerless dumps launch directly. CPU and GPU scaling is optional and can affect games that rely on instruction timing.

The native CD reader supports raw 2352-byte BIN tracks next to a CUE sheet. It implements a subset of the [CD BIOS service table](https://asterick.github.io/jag-docs/cdrom/bios-api.html). The reader clocks 32-bit pairs at 44.1 or 88.2 kHz. It offers direct stereo playback, a Jerry SSI path for custom DSP code, and high-level buffer transfers. These have only been tested with synthetic data. Full drive control, compressed images and commercial compatibility are unfinished.

## Tests

The test executable is `iris_tests`:

```powershell
# from build output directory
./iris_tests.exe clock
./iris_tests.exe riot
./iris_tests.exe jaguar
```

Local ROM probes (manual, requires your own legally obtained files):

```powershell
$env:SDL_AUDIODRIVER = "dummy"
./iris_tests.exe lynx "path/to/game.lnx" 180
./iris_tests.exe 2600 "path/to/game.a26" 180
./iris_tests.exe j64-timed "path/to/game.jag" 1200
```

## Project layout

- `src/core/` - emulator cores (2600, Lynx integration, Jaguar integration)
- `src/ui/` - Qt desktop UI
- `src/input/` - SDL input handling
- `third_party/` - third-party core/source dependencies
- `data/` - app data (e.g. ROM folder list)
- `tests/` - automated/manual test harnesses

## Credits

- **Gorigamia** - lead development
- **Aleister93MarkV** - co-development / testing

### Third-party components

- [Gearlynx](https://github.com/drhelius/Gearlynx) by Ignacio Sanchez (drhelius) - Lynx core (GPL-3.0)
- Virtual Jaguar / Virtual Jaguar RX code used by the Jaguar integration (GPL-3.0; see upstream licenses)
- Qt 6 Widgets - UI
- SDL2 - audio/input
- The SHA-1 and title index in src/resources/game_catalog.tsv comes from [No-Intro metadata](https://github.com/libretro/libretro-database/tree/master/metadat/no-intro) for Jaguar, Lynx and Atari 2600.
- libretro-thumbnails metadata/filenames used for optional cover matching

## License

Iris Emulator is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE).

ROMs and BIOS files are not distributed with this repository.
