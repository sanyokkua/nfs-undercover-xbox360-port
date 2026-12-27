# Game notes: Need for Speed Undercover (Xbox 360)

Facts about this game for developers and AI agents. How each was found: [port notes](../PORTING-undercover.md).

## The game

| | |
|---|---|
| Developer, publisher | EA Black Box, Electronic Arts ([reference](https://en.wikipedia.org/wiki/Need_for_Speed:_Undercover)) |
| Year | 2008 |
| Engine | EA Black Box (porting kit: `docs/engines/nfs-blackbox.md`) |
| Original picture and speed | 1280x720 at 4x MSAA in three tiles; 30 pictures a second, two world steps of 1/60 s in each |
| Files on the disc | 75 files, 5.0 GB: `default.xex`, `Movies/` (VP6), `NFS/` (archives listed in `NFS/ZDIR.BIN`) |

## Supported discs

| Version | Works | Program | SHA-256 of the program |
|---|---|---|---|
| USA (English, French, Spanish), title id `45410876` | yes | `default.xex`, 6,909,952 bytes | `97ac0c072253d46458dc6d57c6609922adbd3b9658216940282c361ad575e221` |
| any other | no | | |

How the installer recognises the disc: it reads `default.xex` from the image or folder, and compares the title id and the SHA-256 with
`games/undercover/game.json`.

## What is special in this game

- **Clock:** the world runs whole steps of 1/60 s. Three places turn the measured time into steps and round differently, so the port tells all
  three the same number (`frame_steps.h`). 60 pictures a second means one step in each; more would show the same step twice.
- **Drawing thread:** the game hands its pictures over on a thread of its own. A measurement per picture must follow the world's frames, not
  the hand-over (`X360_MOTION_LOG=1` does).
- **Graphics made ahead:** the disc names all shaders, vertex layouts and states. `shaders.cpp` reads them, and 9,198 pipelines are built from
  the player's disc.
- **Gamma:** the game lightens dark tones with its own table and Direct3D bends the result for an HDTV. The port does the same.
- **Films and scenes:** films are VP6 files; scenes with cars are drawn by the game on a timeline. `cutscenes.cpp` can end both.
- **Quick race** only sets options (laps, opponents, traffic). There is no split screen.

## Traps

| What happens | Why | What to do |
|---|---|---|
| Only the first 256 rows of the picture show | a tiled scene begins with a clear whose scissor is left open | never take that clear for the tile's size |
| Uneven movement at a steady 60 | time told in one or two of the three places | change time only through `frame_steps.h` |
| Buildings lose their shadow after the garage | the "joined" mark stays when shadow pieces are made again | the hook at 0x82754590 clears it |
| Voices go on after a scene was skipped | the scene's sound is a stream of its own | stop it (0x82292610) |
| A skipped scene upsets the physics | one long step | run its clock on in steps of 10 ms |
| The save files of two equal runs differ | they are encrypted | compare the state in the game |

## Addresses and hooks

Valid only for the program above. How we know: read in the code, seen in a run, or concluded.

| What | Address | How we know |
|---|---|---|
| Frame; its time in r3, ms in 16.16 | 0x82617660 | seen in a run |
| Quantiser: ticks of 1/3600 s, seconds | 0x8262F438; 0x831EB71C, 0x832652F8 | seen in a run |
| World, seconds in f1; its rest; one step | 0x8279DFF0; 0x831EBE50; 0x8279DEC0 | seen in a run |
| Frames of 1/15 s while this byte is set | 0x831EB7B1 | seen in a run |
| Film player: "is the film over"; the player | 0x82869184; pointer at 0x831EC270 | seen in a run |
| Clock of a scene; stop its sound | 0x827AD9D8; 0x82292610 | seen in a run |
| Views' shape; rear-view mirror; films | 0x823C5D60; 0x82741E58; 0x8275F080 | seen in a run |
| Menus and gauges: start, list, poly, matrix | 0x8275C7E8, 0x827699A8, 0x8273CF78, 0x8273C8A0 | seen in a run |
| Size a view shows things in (detail distance) | 0x823C57D0 | seen in a run |
| Bloom and vignette; motion blur; depth of field | 0x828CDE38, 0x828CDE50; 0x8274D358; 0x82748848 | seen in a run |
| Shadow pieces joined, removed | 0x82754590, 0x82754998 | seen in a run |
| The game's gamma table; where it is set | 0x830EC788; 0x82756328 | read in the code |
| Drive a car by script: AI, steer, gas, brake | 0x825B1B18, 0x825B26F8, 0x825B2760, 0x825B27C8 | seen in a run |

## Fixes

| Problem | Cause | Fix | Log |
|---|---|---|---|
| Uneven steps | three roundings that do not match | one number of steps for all | [Time](../PORTING-undercover.md#time) |
| 40 to 54 pictures a second at 3x | copies of three large shadow maps | drawn at most twice larger | [Speed](../PORTING-undercover.md#speed) |
| Missing shadows after the garage | an old mark | cleared before each joining | [Shadows](../PORTING-undercover.md#shadows-of-buildings) |
| Stops during the first chase | 71 pipelines made while playing | shaders compared without unused words; now 1, before the first picture of the first start | [Pictures](../PORTING-undercover.md#pictures) |
| Unseen films and scenes cannot be skipped | the game allows it only for films in the save's list | a setting | [Films and scenes](../PORTING-undercover.md#films-and-scenes) |
