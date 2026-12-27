<p align="center"><img src="docs/screenshots/undercover/logo.webp" alt="Need for Speed Undercover title screen" width="640"></p>

# Need for Speed Undercover for Mac

*Need for Speed Undercover* (Xbox 360, 2008) as a native app for Apple Silicon Macs.

**[Download](https://github.com/sanyokkua/nfs-undercover-xbox360-port/releases/latest)** · [Install](#install) · [Controls and settings](#controls-and-settings) · [Player guide](docs/player-guide.md) · [Problems?](docs/troubleshooting.md)

More games ported to the Mac are on this site: **[Mac Game Ports](https://sanyokkua.github.io/porting-kit/)**

> [!IMPORTANT]
> This is an unofficial fan project, made in free time. No game files are included: you need your own copy of the game.

| | |
|---|---|
| Game | Need for Speed Undercover |
| Developer, publisher | EA Black Box, Electronic Arts |
| Year, genre | 2008, racing |
| Ported from | Xbox 360, USA disc |
| Runs on | Macs with Apple Silicon (M1 or newer), macOS 15 or newer |
| Status | **Playable**, version 0.1.0. Not yet played from start to finish |

## About

You are a police officer under cover among the street racers of Tri-City. You race through an open city, escape the police, and buy and tune cars. The story is told in films with real actors.

This port turns the original Xbox 360 program into a Mac program. It is not an emulator. An installer on your Mac builds the game from your own disc image. Levels, music and movies come from your disc. The game plays as on the Xbox 360.

What is added:

- a sharper picture, up to five times the original resolution;
- 30 or 60 pictures a second, at the same game speed;
- other picture shapes, for MacBook and wide screens;
- films and scenes that you can skip;
- effects and colors that you can change;
- a settings menu over the game;
- any controller that macOS supports, or the keyboard.

The project is worked on when there is free time, so answers and fixes can take a while.

## Screenshots

| | |
|---|---|
| ![The main menu](docs/screenshots/undercover/03-menu-main.webp) | ![A race in a tunnel, sparks fly from the car, a police car drives next to it](docs/screenshots/undercover/01-gameplay-chase.webp) |
| Main menu | A race with the police in the tunnel |
| ![A blue car on a wide road with palm trees and towers](docs/screenshots/undercover/02-gameplay-city.webp) | ![The settings menu open over the game](docs/screenshots/undercover/04-settings-graphics.webp) |
| The open city | Settings menu |

**The macOS security warning.** It comes once, when you open the installer ([what to do](docs/troubleshooting.md#macos-blocks-the-installer)). The picture is an example: your installer has another name.

<img src="docs/screenshots/macos/2-open-anyway.webp" width="260" alt="macOS asks whether to open the installer, with the buttons Open Anyway and Done">

**Resolution Scale**, a part of the same picture:

| 1x (original) | 2x | 4x |
|---|---|---|
| ![The scene at 1x](docs/screenshots/undercover/compare-scale-1x.webp) | ![The scene at 2x](docs/screenshots/undercover/compare-scale-2x.webp) | ![The scene at 4x](docs/screenshots/undercover/compare-scale-4x.webp) |

**Aspect Ratio**, the same place:

| 16:9 (original) | 16:10 (MacBook screen) | 21:9 |
|---|---|---|
| ![The scene in 16:9](docs/screenshots/undercover/compare-picture-16x9.webp) | ![The scene in 16:10](docs/screenshots/undercover/compare-picture-16x10.webp) | ![The scene in 21:9](docs/screenshots/undercover/compare-picture-21x9.webp) |

## Install

**You need:**

- a Mac with Apple Silicon and macOS 15 or newer;
- your own disc image (`.iso` or `.xiso`) of the **USA** Xbox 360 version. Other versions do not work;
- 7 GB of free disk space;
- Apple's free Command Line Tools. The installer tells you if they are missing and how to get them.

**Steps:**

1. Download [`Need-for-Speed-Undercover.dmg`](https://github.com/sanyokkua/nfs-undercover-xbox360-port/releases/latest/download/Need-for-Speed-Undercover.dmg), always the newest version, and open it. What is new and the checksum: [Releases](https://github.com/sanyokkua/nfs-undercover-xbox360-port/releases/latest).
2. Open the installer in the window that appears. macOS blocks it the first time, because the app is not checked by Apple. Close the message, open **System Settings > Privacy & Security**, scroll down and click **Open Anyway** ([steps with pictures](docs/troubleshooting.md#macos-blocks-the-installer)).
3. Drop your disc image on the window. The installer shows which game it found. Click **Continue**.
4. Check the folders, click **Install** and wait. It took 7 to 8 minutes on an M1 Pro; a busy Mac takes longer, up to 28.
5. Play. **Need for Speed Undercover** is in your Applications folder.

**First start:** the installer has already prepared the graphics (shaders), so the game opens at once. After an update of macOS it prepares them again before its menu: 1 to 3 minutes on a busy M1 Pro.

To update, download the new installer, open it and choose **Rebuild**. To remove the game, open the installer and choose **Remove**. Your saves are kept unless you choose to delete them. More: [Player guide](docs/player-guide.md#update-and-remove).

## Controls and settings

| Action | Controller (Xbox / PlayStation) | Keyboard |
|---|---|---|
| Accelerate | Right trigger (R2) | W |
| Brake, reverse | Left trigger (L2) | S |
| Steer | Left stick | A, D |
| Handbrake, accept | A (Cross) | Space |
| Nitrous, back | B (Circle) | Escape |
| Speedbreaker (slow motion) | X (Square) | Left Shift |
| GPS map | D-pad up | Up |
| The game's menu | Start (Options) | P |
| **Open the settings menu** | **Back + Start** (Share + Options) | **F1** or **Cmd+,** |

On a MacBook, press **fn+F1**.

The settings menu opens over the game, and most changes work at once. Each setting has a short explanation.

| Section | What you can change |
|---|---|
| Graphics | window, picture shape, resolution, smoother edges, effects, colors, 30 or 60 pictures a second |
| Sound | volume, silence in the background |
| Controls | keys, vibration, dead zone of the sticks, a test of your controller |
| Tweaks | skip films and scenes |
| Other | open the folders with game files, saves and logs; reset all settings |

All settings, saves and folders are described in the [Player guide](docs/player-guide.md).

## Known issues

- Only the USA disc works. The installer refuses others with a message.
- The settings menu does not pause the game. Pause the game first.
- Only the first missions of the career were played. Later ones and online play are not tested.
- On an M1 Pro, 3x holds 60 pictures a second in the city, with Anti-Aliasing 4x not always.
- At 60 on a 120 Hz screen some pictures come 4 ms early or late: one in twenty to more than half.
- After an update of macOS the first start takes minutes: graphics are prepared again.
- The strong gold and teal colors are the game's own. **Bloom** and **Saturation** change them.

Full list and solutions: [Troubleshooting](docs/troubleshooting.md).

## Build the installer yourself

You need the items from [Install](#install) and [Homebrew](https://brew.sh).

```sh
git clone https://github.com/sanyokkua/nfs-undercover-xbox360-port.git
cd nfs-undercover-xbox360-port
brew install cmake ninja
/usr/bin/python3 -IB mac/copy_disc.py --game undercover <your disc image> game/undercover
tools/build.sh undercover
tools/make_dmg.sh <your disc image> build/release/undercover
```

The last command writes the installer (`.dmg`) into `build/dmg/`. Each step, tests and debugging: [Development](docs/development.md).

## What is in this repository

| Folder | What is inside |
|---|---|
| `games/undercover/` | code and settings made for this game |
| `engine/` | the replacement for the Xbox 360: system, graphics, sound, controllers |
| `overlay/` | the settings menu |
| `installer/`, `mac/` | the installer and the steps it runs on your Mac |
| `tools/`, `tests/` | build tools and checks |
| `docs/` | documentation |

| Document | For |
|---|---|
| [Player guide](docs/player-guide.md) | all controls and settings, saves, folders, update, remove |
| [Troubleshooting](docs/troubleshooting.md) | known issues, solutions, how to report a problem |
| [Architecture](docs/architecture.md) | how the port works |
| [Development](docs/development.md) | build, run, test, release |
| [Game notes](docs/games/undercover.md) | supported disc and checksums, facts about the game, fixes |
| [All documents](docs/README.md) | the full list |
| [Changelog](CHANGELOG.md) | what changed in each version |

This port is made with the [porting kit](https://github.com/sanyokkua/porting-kit), shared by all ports in this series.

## Credits

| Project | Author | Used for | License |
|---|---|---|---|
| [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) | hedge-dev and contributors | translating the Xbox 360 program | MIT (its disassembler GPL-2.0-or-later) |
| [Xenia](https://github.com/xenia-canary/xenia-canary) | Ben Vanik and contributors | reading the Xbox 360 program | BSD-3-Clause |
| [simde](https://github.com/simd-everywhere/simde) | simde contributors | vector instructions of the translated program | MIT |
| [FFmpeg](https://ffmpeg.org) | FFmpeg team | decoding the game's sound | LGPL-2.1-or-later |
| [SDL3](https://github.com/libsdl-org/SDL) | SDL team | window, sound, controllers | Zlib |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | drawing the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | font of the settings menu | Apache-2.0 |

Full list with license texts: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

The project is under the [MIT license](LICENSE). The translator, a build tool of its own, holds one GPL part and one LGPL part. The app's sound decoder, FFmpeg, is under the LGPL. Details: [NOTICE](NOTICE). The license covers this project's code only, not the game.

## Legal notice

This project is not affiliated with or endorsed by Electronic Arts or Microsoft. *Need for Speed* and *Undercover* are trademarks of Electronic Arts Inc. *Xbox 360* is a trademark of Microsoft. All other trademarks belong to their owners.

This repository and its downloads contain no game code and no game files. You need your own legally obtained copy of the game. Please do not ask for game files.
