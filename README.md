# Hyperlane

An original first-person futuristic racing game for the **Pico Computer 3**, written in MMBasic. You race hover-ships against AI opponents on looping tracks with curves, hills, tunnels, boost pads and trackside scenery, drawn in pseudo-3D in 320x240 with 16 colours.

- **Tracks:** Neon Harbor (night port city), Dust Canyon (desert), Magma Rift (volcano) and Aurora Pass (polar night).
- **Race:** countdown, laps, AI opponents with positions, collisions, boost pads, a results table and a best lap.
- **Options:** track, difficulty (easy / medium / hard), style (colour / retro green mono / black & white), detail (draw distance), music on/off.
- **Input:** keyboard or USB gamepad.
- **Sound:** MOD music and sampled sound effects; the engine pitch follows your speed.

<p align="center">
  <img src="screenshots/hyperlane-desert-1.png" alt="Dust Canyon: the starting grid at GO!, with the opponents' ships ahead and cacti along the road" width="32%">
  <img src="screenshots/hyperlane-desert-2.png" alt="Dust Canyon: racing at 420 km/h through the rock tunnel" width="32%">
  <img src="screenshots/hyperlane-desert-3.png" alt="Dust Canyon: a curve through the desert with cacti, a mesa and mountains behind" width="32%">
</p>
<p align="center"><em>Dust Canyon: the start, the rock tunnel, and the desert run.</em></p>

The game is built on **pico-race-engine**, included as a git submodule in `engine/`. The engine's [README](engine/README.md) documents its architecture, API, tuning variables and the track and shape file formats.

---

## Running it

### What you need

- A Pico Computer 3 with the `PicoMitePC3` MMBasic firmware, a screen on HDMI (or VGA), and an SD card.
- A USB keyboard or a USB gamepad.
- On the PC: `git`, to get the game together with its engine.

### 1. Get the code

The game includes the engine as a git submodule in `engine/`, so clone with `--recurse-submodules`:

```sh
git clone --recurse-submodules <hyperlane-repo-url>
cd pico-hyperlane
```

If you cloned without that flag, `engine/` is empty and the game cannot start. Fill it with:

```sh
git submodule update --init
```

After pulling a newer version of the game, run `git submodule update` too, so the engine matches the version the game expects.

### 2. Copy the game to the SD card

Make a folder on the card, for example `hyperlane`, and copy these into it:

| Copy | What it is |
|---|---|
| `racer.bas` | the program |
| `game.inc`, `hud.inc`, `menu.inc` | the game's modules |
| `shapes.dat` | ships and scenery |
| `tracks/` | the tracks (every `.trk` in it appears in the menu) |
| `music/` | music and sound effects (optional: without it the game is silent) |
| `engine/` | the race engine; the game includes its files, so it is required |

The rest of the repository is only for the PC: `frames/`, `tools/`, `diag/`, `manual.txt` and the `.md` files.

From a Linux or macOS shell, with the card mounted at `/media/SDCARD`, this copies exactly those:

```sh
mkdir -p /media/SDCARD/hyperlane
rsync -av --exclude '.git*' --exclude 'tools/' --exclude '*.md' \
  racer.bas game.inc hud.inc menu.inc shapes.dat tracks music engine \
  /media/SDCARD/hyperlane/
```

The `rsync` command leaves out the engine's own `tools/` and docs, which the device doesn't need.

### 3. Run it

Put the card in the Pico Computer 3 and, at the MMBasic prompt:

```
CHDIR "hyperlane"
CMM2 RUN "racer.bas"
```

- Use `CMM2 RUN`, not `RUN`. `CMM2 RUN` is what reads the `#INCLUDE` lines that pull in the engine and the game's modules.
- Run it from the game folder (`CHDIR` first). The game opens `shapes.dat`, `tracks/` and `music/` relative to the current folder.
- The game needs `OPTION RESOLUTION 640x480`. That is the default; if you changed it, set it back once with `OPTION RESOLUTION 640x480` at the prompt.
- If the frame rate is low, set `OPTION COMPILE ON` once at the prompt, or lower DETAIL in the game's menu.
- `CMM2 RUN` crunches the program as it loads it, so you can't list or edit it on the device. Edit the files on a PC and copy them again.

### If it doesn't start

| Message or symptom | Cause and fix |
|---|---|
| Errors about missing `engine/….inc` files, or unknown SUBs | `engine/` wasn't copied, or is empty on the PC: run `git submodule update --init` and copy it again |
| The program stops at the first `#INCLUDE` | It was started with `RUN`; use `CMM2 RUN "racer.bas"` |
| `set OPTION RESOLUTION 640x480 first` or `MODE 2 is not 320x240` | Set `OPTION RESOLUTION 640x480` at the prompt and run again |
| `no tracks found in tracks`, or a file-not-found error for `shapes.dat` | Not run from the game folder: `CHDIR "hyperlane"` first, and check `tracks/` and `shapes.dat` were copied |
| `shapes.dat line …: unknown directive SHIPS` | The engine is older than the game: run `git submodule update` and copy `engine/` again |
| A track file name and line number with a message | A mistake in that track or shape file; the message says what is wrong |
| No sound | `music/` wasn't copied, or MUSIC is OFF in the menu. With music off, only the effects play. |
| Low frame rate | `OPTION COMPILE ON`, and DETAIL LOW in the menu |

### Controls

| Action | Keyboard | Gamepad |
|---|---|---|
| Steer | Left / Right | D-pad, left stick |
| Accelerate | Up, Space, X | A (cross), R2 |
| Brake | Down, Z | B (circle), L2 |
| Pause | Esc, P | Start |
| Menus | Arrows, Enter, Esc | D-pad, A, B |

In the menu, Up/Down picks a line and Left/Right changes its value.

### Device tests

These come with the engine:

- **`engine/bench.bas`** (from the card's `hyperlane/engine` folder, plain `RUN "bench.bas"`): checks the firmware features the engine relies on and times the hot drawing commands. Run it first on new firmware.
- **`engine/diag.bas`** (from the card's `hyperlane` folder, `CMM2 RUN "engine/diag.bas"`): reports which drawing paths work, shows the sprite atlas, and times both renderers on the first track.

---

## Repository layout

```
racer.bas           entry point: engine set-up, the menu → race → results loop, one race
game.inc            the game's own globals (options, menu, HUD state)
hud.inc             speed, time, position and lap display on the hardware layer
menu.inc            title/options menu, difficulty presets, pause screen, results table
shapes.dat          vector shapes: ships and all trackside scenery
tracks/*.trk        the four tracks
music/              racer.mod (music) and sfx.mod (sound effects only)
engine/             pico-race-engine (git submodule)
tools/make_mod.py   generates the music and sound-effect MODs
frames/             reference frames used while designing the feel of the game
manual.txt          the PicoMite / MMBasic manual as plain text
CLAUDE.md           notes for working on the code

The game files (the first eight entries) are what goes on the SD card.
```

### How the game uses the engine

`racer.bas` includes every engine file, then the game's own files. Its `Main` does the following:

1. Calls `EngineInit "shapes.dat"`.
2. Names the music files (`musicFile$`, `sfxFile$`).
3. Lists the tracks with `ScanTracks "tracks"`.
4. Applies the menu's settings: `SetDetail` sets the draw distance `dd%`, and `SetDifficulty` sets the opponents' `ai*` variables.

A race is a loop of `ReadInput`, `EngineStep dt!` and `HudUpdate`, until the player finishes or quits.

Everything Hyperlane-specific lives in the game:
- the menu and its options;
- the HUD;
- the difficulty presets;
- the opponents' names (VEGA, ORION…);
- the data files.

---

## Game data

The file formats are documented in the engine README. Hyperlane's data:

- **`tracks/*.trk`:** any `.trk` file in this folder appears in the track menu. `harbor.trk` also carries a commented copy of the format.
- **`shapes.dat`:** the ships (`ship_c`, `ship_l`, `ship_r`, named as the ships by its `SHIPS` line), the boost pad (`boostpad`, kind `BOOST`, placed with `OBJ, boostpad, x`), and the scenery available to tracks:

  | Kind | Shapes |
  |---|---|
  | Road furniture | `pylon`, `barrier`, `lamp`, `sign`, `gantry` |
  | City / harbour | `building`, `tower`, `crane`, `containers` |
  | Desert | `rock`, `mesa`, `cactus` |
  | Volcano | `spire`, `vent`, `columns` |
  | Arctic | `pine`, `crystal`, `station` |

- **`music/`:** `racer.mod` (music) and `sfx.mod` (the same samples with a silent song, used when music is off). Both are synthesised by `tools/make_mod.py`. Samples 1–4 are the music's (kick, snare, bass, lead); 5–9 are the engine's fixed effect samples (engine, crash, boost, beep, go).

---

## PC tools

These need Python 3 and Pillow. There is no emulator, so these are the only checks you can run off the device.

```sh
python3 engine/tools/check.py racer.bas engine/diag.bas
#   static checks of the game and engine source, and loads shapes.dat and every track

python3 engine/tools/preview.py tracks/magma.trk 120 out.png [--cars] [--mono|--bw] [--vga] [--poly]
#   renders the view at segment 120 as the device would

python3 engine/tools/preview.py tracks/aurora.trk 0 sheet.png --sheet 12 --cars --scale 1
#   12 views round the lap

python3 tools/make_mod.py
#   regenerates the music and sound-effect MODs
```

---

## Tuning

- **Difficulty presets:** `SetDifficulty` in `menu.inc`.
- **Draw distance per DETAIL level:** `SetDetail` in `menu.inc` (40 / 60 / 80 segments).
- **Physics and camera:** the engine's defaults are listed in its README. Override any of them in `Main` in `racer.bas`, after `EngineInit`.

---

## Working on the engine

`engine/` is a checkout of the engine repository. To change the engine while working on the game:

```sh
cd engine
git switch main              # a fresh submodule checkout has a detached HEAD
# edit, test with the game, then:
git commit -am "..."
git push
cd ../..
git add engine         # record the new engine commit in the game
git commit -m "Update the race engine"
```

To pick up engine changes made elsewhere:

```sh
git submodule update --remote engine
```

Then commit the change to `engine` in the game.
