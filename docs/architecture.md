# Architecture

How the port works. Building it: [Development](development.md). Facts about one game: [game notes](games/undercover.md).

## In short

The game's program was written for the Xbox 360's PowerPC processor. The installer translates it once into C++ and compiles it on the
player's Mac. The console layer in `engine/x360/` answers what the program asks of an Xbox 360: files, threads, time, graphics, sound,
controllers. Graphics commands are read as the console's graphics chip would read them and drawn with Metal. The game's shaders are translated from the
player's disc and compiled before the menu. If one is missing then, it is compiled when the game first uses it, and the log says so. Hand-written code for this game (`games/undercover/`) changes only what
a Mac needs or a setting offers. The world's steps stay those of the original.

## From your disc to the app

Once, when the player installs:

```mermaid
flowchart LR
    ISO["disc image<br/>(Xbox 360, USA)"] -->|"check, copy"| GAME["the disc's files"]
    GAME -->|"default.xex"| RC["XenonRecomp<br/>(built on this Mac)"]
    RC --> SRC["the program as C++"]
    SRC --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["from the installer: console layer,<br/>settings menu, SDL3, sound decoder"] --> CLANG
    CLANG --> APP["the app"]
    GAME -->|"title picture"| APP
    GAME -->|"shaders, states"| PIPES["graphics cache"]
    APP --> PIPES
```

## While you play

```mermaid
flowchart TB
    INPUT["controller, keyboard<br/>(main thread, SDL3)"] --> MENU["settings menu"]
    INPUT --> CODE["the game's program and hooks<br/>(the game's own threads)"]
    CODE --> SYS["kernel: files, threads, time"]
    CODE -->|"command buffer"| GPU["command processor<br/>(one thread)"]
    GPU --> METAL["Metal"]
    CODE -->|"XMA, sound frames"| SND["sound decoder, mixer output"]
    METAL -->|"finished picture"| WIN["window's picture<br/>(a thread of its own)"]
    MENU --> WIN
    WIN --> SCREEN["screen"]
```

Each thread of the game is a thread of the Mac. The game builds its pictures on a second thread of its own. The window shows the
newest finished picture. With VSync on it aims at even times, so that small differences in drawing time do not show.

## Parts

| Part | Where | What it does |
|---|---|---|
| Translator | `tools/recomp/`: `analyse.py`, `xenonrecomp/` | finds the program's functions and jump tables; writes C++ |
| Processor | `engine/x360/cpu/` | memory, registers and vector instructions of the translated code |
| System | `engine/x360/kernel/` | files, threads, time, saves, profile |
| Graphics | `engine/x360/gpu/` | reads the commands, translates shaders and textures, draws with Metal |
| Sound | `engine/x360/audio/`, `third_party/ffmpeg/` | decodes XMA, plays the result |
| Window | `engine/x360/host/` | window, controllers, shared settings, player folder |
| This game | `games/undercover/` | clock, picture shape, effects, films and scenes, its list of shaders |
| Settings menu | `overlay/`, `games/undercover/game.cpp` | draws the menu; the table of settings |
| Installer | `installer/`, `mac/` | the installer app; disc copy, build, icon, app |

The files listed in `kit.lock` are the porting kit's and are the same in every port.

## Different from the console

- 60 pictures a second is a setting. Each picture then moves the world by one step of 1/60 s instead of two.
- Resolution, picture shape, detail distance, effects and colors can be changed. The defaults are the console's.
- Shadows of buildings that the game loses after a visit to the garage stay.
- At a resolution above 1x the three large shadow maps are drawn at most twice larger.
- Films and scenes can be skipped the first time, if the player chooses so.
- There is no Xbox network. Online play was not tried.
