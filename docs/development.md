# Development

Build, run, test and release. How the parts fit together: [Architecture](architecture.md). Rules: [AGENTS.md](../AGENTS.md).

## What you need

- A Mac with Apple Silicon, macOS 15 or newer, Apple's Command Line Tools and [Homebrew](https://brew.sh).
- Your own disc image of a supported version ([game notes](games/undercover.md#supported-discs)).

## Build and run

From the root of the repository. Disc files go to the ignored folder `game/undercover/`.

```sh
brew install cmake ninja                                     # for SDL3, which the build makes into build/deps
/usr/bin/python3 -IB mac/copy_disc.py --game undercover <disc image> game/undercover
tools/build.sh undercover                                    # translate and build, as the installer does; TRANSLATE=1: translate again
tools/play.sh undercover                                     # play this build, with a player folder of its own
```

`GAME_DIR`, `BUILD_DIR`, `DEPS_DIR` and `PLAYER_DIR` put the disc's files, the build, the libraries and the player folder elsewhere.

## Tests

```sh
tests/host_test.py build/host-test                           # the window, the settings menu and a pad without a game
installer/test.sh
/usr/bin/python3 -IB -m unittest discover -s tests -p 'test_*.py'
```

`host_test.py` opens a window for some seconds and needs `build/deps`, which `tools/build.sh` makes. `games/undercover/tests/frame_steps_test.cpp` checks the world's steps. `tests/cpu_test.sh`, `tests/kernel_test.sh`,
`tests/gpu_test.sh`, `tests/shader_test.sh` and `tests/audio_test.sh` check the console layer, which is the porting kit's.

## Diagnostics

| Variable | What it does |
|---|---|
| `UNDERCOVER_NO_UI=1` | the installer without a window |
| `UNDERCOVER_IMPORT_ISO`, `UNDERCOVER_INSTALL_DIR`, `UNDERCOVER_DATA_DIR` | its disc image, app folder, data folder |
| `UNDERCOVER_ACTION` | `install`, `rebuild` or `remove` |
| `UNDERCOVER_DELETE_SAVES=1` | `remove` also deletes saves and settings |
| `UNDERCOVER_STOP_AFTER=<step>` | stop after an install step (only with `UNDERCOVER_NO_UI=1`) |
| `UNDERCOVER_OVERLAY_SCRIPT="<seconds>:<action>,..."` | drive the settings menu |
| `UNDERCOVER_OVERLAY_SHOT=<prefix>` | where the action `shot` saves its pictures, for example with the script `2:shot` |
| `UNDERCOVER_SCALE=3`, `UNDERCOVER_AA=2`, `UNDERCOVER_FRAME_RATE=60`, ... | a setting that has a key, for this run; the keys are in `engine/x360/host/rows.cpp` and `games/undercover/game.cpp` |
| `X360_LOG_STDERR=1`, `X360_NO_DIALOG=1` | log to the terminal; no message windows |
| `X360_PAD="2-30/3:A,5:START"`, `X360_PAD_FILE=<file>` | scripted controller: seconds, repeat, button; a file is read again when it changes |
| `X360_AUTOPILOT=1` | the game's own driver steers the player's car |
| `X360_TEST_DRIVE=1`, `X360_CAR_LOG=1` | steer by the world's time; log the car's place before every step |
| `X360_FRAME_LOG=1`, `X360_MOTION_LOG=1` | frame times; world steps of every picture shown (`tools/motion_report.py` reads it) |
| `X360_PICTURE_LOG=1` | when each picture was on the screen |
| `X360_SCENE_LOG=1` | films, scenes and mission events |
| `X360_GPU_STATS=60`, `X360_GPU_DUMP=60` | graphics work, or a picture, each 60 frames; pictures go to `X360_DUMP_DIR`, a folder that exists |

With a throwaway `HOME` the installer refuses `/Applications`: set `UNDERCOVER_INSTALL_DIR` too.

## Make the installer

```sh
tools/make_dmg.sh <disc image> build/release/undercover      # into build/dmg/; checks that no game code is inside
```

## Release

1. Change `VERSION`, `installer/installer.json` and `CHANGELOG.md`.
2. `python3 tools/kit_check.py .` and `tools/publish_check.sh`.
3. In the porting kit: `/usr/bin/python3 -IB tools/docs_check.py --release <this repo>`.
4. Make the installer, install from it with a throwaway `HOME` and `UNDERCOVER_INSTALL_DIR`, play.
5. Push, tag and release only after explicit approval.

The full list: the porting kit's [release-and-installer.md](https://github.com/sanyokkua/porting-kit/blob/main/docs/release-and-installer.md).
