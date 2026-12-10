# Mana Life

A two-player life counter for the [UNA Watch](https://unawatch.com), for card games played with
five colours of mana. Each player gets one half of the screen, in their colour, and works it with
the two buttons on their side of the watch.

| Button | Does |
|---|---|
| Top left / bottom left | Left player +1 / −1 |
| Top right / bottom right | Right player +1 / −1 |
| Held | Keeps going in fives: 5, 10, 15… |
| Top left and bottom right together | Opens the menu (and closes it) |

## Choosing colours

The app opens on the colour picker, and so does a new game. Each player steps through white,
blue, black, red and green with their own two buttons (top goes back, bottom goes on), both at
once. Top left and bottom right together start the game. A game left unfinished comes back on
its own colours, and starting it carries on where it was.

## The screen

- **Totals:** large, in the player's colour, under the player's pip: a sun (white), a drop
  (blue), a skull (black), a flame (red) or a tree (green).
- **The change being keyed in:** a run of presses on one side is one change. Its sum shows under
  the total (`-3`, `+6`) until that player's buttons have been left alone for 2.5 seconds.
- **The log:** then the change goes into that player's log, under their total: their three
  newest changes, each with the total it left, the newest brightest.
- Both players can press at the same time; every press counts.

## The menu

Top left and bottom right together. Top left and bottom left move, top right chooses, bottom right
goes back.

- **New game:** both players back to the starting total, the logs cleared, and on to the
  colour picker.
- **Start at 20 / 30 / 40:** the starting total for the next new game.
- **Left / Right:** the player's colour: white, blue, black, red or green.
- **Exit:** leave the app.

The game is saved as it goes. Leaving the app, or the watch suspending it, loses nothing: it
comes back as it was.

## How it is built

```text
una-mtg-counter/
├── Software/
│   ├── Libs/                   the service, and the game logic the GUI and tests share
│   │   ├── Header/Game.hpp     totals, the change being keyed in, the log (header-only)
│   │   ├── GameStore.*         saves the game to game.bin
│   │   └── Service.*           hands the GUI the saved game; writes each new state
│   └── Apps/
│       ├── ManaLife-CMake/     builds the .uapp
│       └── TouchGFX-GUI/       the screen: ManaLifeGUI.touchgfx (Designer) and gui/
├── Tests/                      unit tests (Game_test.cpp) and simulator scripts (sim/)
├── Tools/                      art, and Docker scripts for the build, tests and simulator
├── Resources/                  store icons
└── Output/                     where the .uapp lands
```

The GUI holds the game while the app runs. Each committed change, each setting and each suspend
is sent to the service, which writes it to `game.bin` (by way of `game.new`, so a cut-short write
leaves the last good save).

The project sits beside a clone of the [UNA SDK](https://github.com/UNAWatch/una-sdk) named
`una-sdk`:

```text
Github/
├── una-sdk/
└── una-mtg-counter/
```

### On this machine (Docker)

With Docker Desktop running, from Git Bash:

```bash
Tools/build-uapp.sh [version]          # → Output/Mana_Life_<version>.uapp
Tools/run-tests.sh                     # unit tests (gcc:13)
Tools/run-sim.sh Tests/sim/play.txt    # simulator, headless → sim-out/play/*.png
python Tools/contact_sheet.py sim-out/play sheet.png
```

- `build-uapp.sh` builds the `una-uapp-build` image from `Tools/docker/Dockerfile.uapp` the
  first time.
- `run-sim.sh` needs the `una-app-sim` image (gcc, SDL2, Ruby and Nokogiri for TouchGFX's asset
  tools). Each run starts from an empty file system unless a third argument names one to share:
  `save-1.txt` then `save-2.txt` with the same folder checks that a game survives a restart.

### With the toolchain installed

With `UNA_SDK` set and `arm-none-eabi-gcc` on `PATH`:

```bash
cmake -G Ninja -S Software/Apps/ManaLife-CMake -B build
cmake --build build
```

### Designer and the Windows simulator

Open `Software/Apps/TouchGFX-GUI/ManaLifeGUI.touchgfx` in TouchGFX Designer 4.26.1 and press
Run Simulator. Keys: `1`/`2` left top/bottom, `3`/`4` right top/bottom, `z` both menu buttons
(which also starts the game from the colour picker).

After changing the layout or `texts.xml`, regenerate (F4 in Designer, or
`C:\TouchGFX\4.26.1\designer\tgfx.exe generate -p ManaLifeGUI.touchgfx`). Never edit
`generated/`. To build the simulator outside Designer, put Designer's Ruby and MinGW on `PATH`
(`env\MinGW\msys\1.0\Ruby30-x64\bin`, `env\MinGW\msys\1.0\bin`, `env\MinGW\bin`) and run
`make -f simulator/gcc/Makefile` in `TouchGFX-GUI`. A new source file goes in both
`simulator/gcc/Makefile` and `simulator/msvs/Application.vcxproj`.

### Art

`python Tools/make_art.py` draws the five pips (40 px for the game, 80 px for the picker), the
picker's arrows and the store icons, hard-edged in the panel's
64 colours; `--mock FILE.png` also draws a picture of the screen. The colours are repeated in
`gui/common/ManaPalette.hpp`: change both together, then regenerate.

## Notes for the watch

- **Keys:** TouchGFX takes one key code a frame, at 10 frames a second, and every press is three
  codes. `FrontendApplication` takes every waiting code each frame, so fast tapping keeps up.
- **Presses, not clicks:** the kernel holds clicks back whenever two buttons are down at once,
  so the game counts the press code, which always comes. The menu chord takes back the two
  presses that made it.
- **Still to check on a watch:** the screen going dark mid-game, and whether the first press
  after it wakes counts.

## Licences

Poppins is under the SIL Open Font License. The pips and icons are original drawings. This is a
fan-made app, not affiliated with or endorsed by any game publisher.
