# Need for Speed Undercover (Xbox 360): port notes

The cause, the fix and the evidence of what was special in this port. The layer that runs the game is the porting kit's (`kit.lock`); its own notes are in the kit.

## Disc and program

- USA, English, French and Spanish. Title id `45410876`. `default.xex` 6,909,952 bytes, SHA-256
  `97ac0c072253d46458dc6d57c6609922adbd3b9658216940282c361ad575e221`, image at 0x82000000, entry 0x82D5D960.
- 75 files, 5.0 GB. Archives and name hash as in Most Wanted (`NFS/ZDIR.BIN`).

## Translation

119,419 functions, 920 jump tables, no unknown instruction, no message. Two tables needed a better search for their bound in the kit's
`analyse.py`: 0x8291FE44 (18 targets) and 0x82B140BC (15); each had one target before.

## Time

The world runs steps of exactly 1/60 s and the console shows 30 pictures a second, two steps each. Three places turn the measured time into
steps, with roundings that do not match, so a steady input gives uneven steps. `hooks.cpp` tells all three the same whole number of steps.

| What | Where |
|---|---|
| Frame, r3 = ms in 16.16 | 0x82617660 |
| Quantiser, called from 0x826176A0: ticks of 1/3600 s at 0x831EB71C, seconds at 0x832652F8 | 0x8262F438 |
| World, f1 = seconds, rest at 0x831EBE50 | 0x8279DFF0 |
| Every frame counts as 1/15 s while this byte is set (such frames keep the game's own time) | 0x831EB7B1 |
| Mixer's budget; Direct3D's hang check | 0x829AA130; 0x8291BAC8 |

`frame_steps.h`: at most 4 steps a frame, as the game itself; after a stall one frame of 4 and the rest is dropped, as in the game's own
code (before: five frames at double speed). Test: `games/undercover/tests/frame_steps_test.cpp`. A run through the first chase asked for two
steps in 7,078 of its frames, for three or four in 71.

Same driving at 60: `X360_TEST_DRIVE=1` steers by the world's time, `X360_CAR_LOG=1` writes the car's place before every step
(0x8279DEC0). A run at 30 and one at 60 give the same numbers, to 0.1 mm, for the first 30 s (1,322 steps found in both logs). After that they
part, and so do two runs at 30 (at 31 s): traffic does not repeat.

**Every picture moves the world by one step.** 3x at 60 in the city: 6,463 pictures, 99.4% with one step, one with none, 0.6% with two (after a
late picture). The clock's rest cannot build up: it is cleared before and after the steps of each frame. The game hands its pictures over on a
drawing thread, so `X360_MOTION_LOG=1` takes each frame's steps in order.

## Films and scenes
Tweaks > Skip Cutscenes > With a Button (`games/undercover/cutscenes.cpp`).
- **Films:** the player asks once a picture whether the film is over (0x82869184). A makes the answer yes, and the game goes on as after the last
  picture. The game's own way ends only films listed as seen in the save, and never the film after an escape.
- **Scenes with cars** have no way out of their own. Their clock (0x827AD9D8) runs on to one second before the end, in the game's steps of 10 ms,
  within one picture: everything on the timeline happens in its order, and the physics do not see a long time go by. Then the scene's sound stream is
  stopped (0x82292610), or voices and music would go on for the rest of the minute.
- **Watched against skipped, opening scene:** the same speed to four digits, place within 0.31 m (two watched runs: 0.59 m), the same mission events
  in the same order. Points and fines that the car collects by touching things during the scene are fewer: 8 and 9 against 14 to 42.

## Pictures

- 1280x720 at 4x MSAA in three tiles of 256 rows. Such a scene begins with a clear whose scissor is left open; it was taken for the first
  tile's size, and only the first 256 rows showed. Fixed in the kit.
- The disc names all it draws with: 92 effects with 477 passes, the vertex layouts and 604 shaders in three plain libraries of archive 0, and
  the values of the blend states in the attribute database beside them (record 9775379A; class 881A67EF; numbers of factors go through the
  program's table at 0x830EC610). `shaders.cpp` reads them all, so nothing recorded is needed. 9,198 pipelines are made [ahead](#graphics-made-ahead).
- Shaders that do the same differ in 8 bytes no instruction uses, and the game keeps one copy: two effects then share a shader. The kit
  leaves such words out of the comparison; with them 71 pipelines were made during the first chase, without them none.
- The game sets two states the files do not name: a car that fades is blended, and the second target of near smoke keeps the last blending.
- Alpha to mask (fences, leaves) is drawn by the kit: 16 steps over 2x2 pixels with 4 samples.

| Setting | Where |
|---|---|
| Aspect Ratio: views 1, 2, 5, 6, 39 | 0x823C5D60 (x and y scale before they are stored) |
| Aspect Ratio: menus and gauges (the renderer's list 10: start 0x8275C7E8, list 0x827699A8, poly 0x8273CF78, matrix 0x8273C8A0); mirror | 0x82741E58 |
| Aspect Ratio: films, a rectangle over the whole screen | 0x8275F080, its corners 0x82761310 |
| Signs above cars need nothing: 0x828D17C0 gives pixels from the widened view, and they are drawn without the menus' matrix | |
| Detail Distance: the size a view shows things in | 0x823C57D0 |
| Bloom, Vignette: strengths of the last pass | 0x828CDE38, 0x828CDE50 |
| Motion Blur: the pass that smears | 0x8274D358 |
| Depth of Field: asked for each view | 0x82748848 |
| Shadow pieces of a map section: joined / removed; "joined" is 0x04000000 in an instance's flags (+12 of 96 bytes) | 0x82754590, 0x82754998 |

## Shadows of buildings

When a map section is loaded, the game joins its buildings into large pieces for the shadow maps (list at 0x831EBDAC, drawn by 0x82754C30) and
marks each joined building, which then casts no shadow of its own (0x82847948). After a visit to the garage it joins them again, before all
models are back: section 2045 joined 10 of 43. The left-out ones kept the old mark, so nothing drew their shadow (180 pieces before, 106 after;
the tower at the W. Residential sign). The port clears the marks before each joining; the left-out ones then cast their own shadow. Same visit
with and without: the shadow is back. Whether a console loses them too is not known.

## Speed

First chase at 3x and 60, an M1 Pro with nothing else running: 40 to 54 pictures a second, 18 to 25 ms of graphics work. Copies of the sun's
three shadow maps (1040 wide in the game's memory) took about 6 ms of it, so they are drawn at most twice larger (`gpu_options.shadow_pitch`).
After that: 60, 12.5 ms. The opening film scene holds 57 to 58, because the game draws it three times for each picture.

## Played

By scripts and the game's own driver (`X360_AUTOPILOT=1`): three runs of ten minutes from the start or from a save, with the first chase, films,
free roam, police races, an escape, a sprint and a circuit to their results. No crash. By hand on a MacBook Pro with M1 Pro and macOS 27.3.1:
ten minutes at 3x without Anti-Aliasing, 59 to 60 pictures a second in each minute after the first, nothing compiled. Evenly spaced: 49 % in the
second minute, 91 to 99 % in each later one. Missions after the first ones and online play were not tried. The menus offer no split screen.

## Graphics made ahead

The installer runs the new app with `--prepare`: 9,198 pipelines from the player's disc. Seven installations on an M1 Pro took 20, 21, 25, 54, 64,
184 and 476 s for it, the longest on a busy Mac. A start then only opens them (0.07 to 0.25 s). After an update of macOS or the graphics driver, or with
another program, the game makes them again before its menu and shows a bar. With nothing cached by Metal (`X360_GPU_COLD`), as after such an update: 44 and 149 s on
a busy M1 Pro.

The first start after a fresh install compiles one more (`8d8df8932aa5e2ac + 50a4eb6f27a95839`): 264 ms, at 0.9 s, before the first picture. Its shader is
found nowhere on the disc or in the program's image, so the game probably makes it itself (not proven). The game keeps it in the player's list of
pipelines (`gpu_pipelines.bin`), and Rebuild prepares it.
