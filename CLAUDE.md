# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

An original first-person futuristic racing game ("Hyperlane") written in MMBasic for the **Pico Computer 3**. `frames/` holds 69 reference frames (1 per second, 640x480) from an MSX1 racer gameplay video; they are a reference for feel and mechanics only — tracks, vehicles, art and music here are original.

The game is built on **pico-race-engine**, a separate repository included as a git submodule at `engine/` so other games can use it. **Read `engine/CLAUDE.md`** for the engine's architecture (renderers, buffers, colour reduction, simulation), the target platform, and the MMBasic conventions — they apply to the game code too. `engine/README.md` documents the engine API, tuning variables and the data formats.

Scope of v1: full race (AI opponents, positions, collisions, countdown, laps, results), keyboard + USB gamepad, sound effects + music, 16-colour look with switchable styles (colour, retro green-phosphor mono, black & white), easy/medium/hard difficulty, four tracks.

## Engine vs game

- **Engine** (`engine/`, its own repo): everything generic — rendering, track/shape loading, palette, input, physics, AI, race rules, audio playback, `core.inc` entry points, `diag.bas`, `bench.bas`, and the PC tools (`check.py`, `preview.py`, `engine.py`).
- **Game** (this repo): `racer.bas` (start-up, menu → race → results loop, `PlayRace%`), `game.inc` (game globals), `hud.inc` (HUD on layer L), `menu.inc` (menu, options, `SetDetail`, `SetDifficulty` presets, pause, results with the opponents' names), the data (`shapes.dat`, `tracks/*.trk`, `music/*.mod`), and `tools/make_mod.py`.
- The engine never calls game code. Game-specific behaviour goes in the game; engine changes must stay generic (another game must be able to use them). Tuning is done by overriding the engine's tuning variables after `EngineInit` (see `EngineDefaults` in `engine/core.inc`), not by editing engine constants.
- Game globals must not reuse any engine name (MMBasic names are case-insensitive and ignore the type suffix); `check.py` reports clashes.

### Changing the engine

Edit inside `engine/` (switch it to `main` first: a submodule checkout has a detached HEAD), commit there, then `git add engine` and commit in the game to record the new engine commit. The submodule URL is the public `https://github.com/leonicolas/pico-race-engine.git` (anyone can clone it); push engine commits there before committing the submodule bump in the game, or other clones can't fetch them.

## Running

The full user instructions (clone with submodules, what to copy, an `rsync` command, troubleshooting) are in `README.md` → "Running it"; keep them in step when files are added or renamed. In short: the repo root is the game folder; copy `racer.bas`, `game.inc`, `hud.inc`, `menu.inc`, `shapes.dat`, `tracks/`, `music/` and `engine/` into a folder on the SD card (e.g. `hyperlane`), then at the MMBasic prompt:

```
CHDIR "hyperlane"
CMM2 RUN "racer.bas"
```

`CMM2 RUN` is required: it expands the `#INCLUDE` lines (plain `RUN` does not), resolving them relative to `racer.bas` (so `engine/x.inc` works); includes cannot nest. It crunches the source, so a running program cannot be edited/listed on the device — edit on the PC. `OPTION COMPILE ON` (set once at the prompt) is the first thing to try if the frame rate is low.

Device tests: `CMM2 RUN "engine/diag.bas"` from the game folder (draw mode, fast mode, timings on the first track); `RUN "bench.bas"` from `engine/` (firmware assumptions and primitive timings).

## Commands

```sh
python3 engine/tools/check.py racer.bas engine/diag.bas   # source checks + shapes.dat and every track
python3 engine/tools/preview.py tracks/harbor.trk 120 out.png [--px -0.5] [--bank 1] [--cars] [--mono|--bw] [--vga] [--dd 80] [--poly]
python3 engine/tools/preview.py tracks/canyon.trk 0 sheet.png --sheet 12 --cars --scale 1   # 12 views round the lap
python3 tools/make_mod.py         # regenerate music/racer.mod and sfx.mod (all audio is synthesised in the script)
```

There is no emulator, so `check.py` and `preview.py` are the only verification possible on the PC; physics/AI/race logic has no PC port, and anything involving firmware behaviour must be confirmed on the device. The preview uses the engine's default tuning, not the game's overrides.

## MMBasic guidelines

Game code follows the engine's rules: see "MMBasic conventions", "Prefer firmware built-ins to BASIC loops" and "Firmware strictness" in `engine/CLAUDE.md`. In short:

- Variables in SUBs/FUNCTIONs are LOCAL; no name may reuse an engine or built-in name (MMBasic ignores case and the type suffix), and nothing is declared twice.
- Use firmware built-ins over BASIC loops: `INC`, `MIN`/`MAX`, `SORT`, `TRIM$`, whole-array `MATH`, `MEMORY COPY`/`SET`.
- `CONST` takes its type from its value: float constants need a float value (`200.0`).
- Cut strings to their `LENGTH` with `LEFT$` before assigning them.
- Run `check.py` after every change; it enforces most of this. Things it cannot see must be confirmed on the device.

## Data

Track and shape formats: `engine/README.md` (a commented copy is at the top of `tracks/harbor.trk` and `shapes.dat`). Any `.trk` in `tracks/` appears in the menu. MOD sample numbers are fixed: 1 kick, 2 snare, 3 bass, 4 lead (the music's), 5 engine (looped), 6 crash, 7 boost, 8 beep, 9 go (the engine's effects).

## Using the manual

`manual.txt` is the PicoMite manual as plain text (about 17,400 lines). It is too large to read whole, so grep it and then read only the lines around each match:

```sh
grep -n "FRAMEBUFFER" manual.txt
```

The alphabetical command reference starts near line 14198 ("Commands"), and the function reference near line 16612 ("Functions"). Key sections: FRAMEBUFFER (incl. WARPH/AFFINE/MERGE) ~8670, MODE (HDMI) ~10390, MAP ~9760, POLYGON ~11441, PLAY MODFILE/MODSAMPLE ~11172, DEVICE(GAMEPAD) ~13157, KEYDOWN ~13434, special key codes ~15591. Check a command there before using it — MMBasic differs from other BASIC dialects, and companion PDFs (sprites, 3D engine, Game Development Guide) are not in this repo.
