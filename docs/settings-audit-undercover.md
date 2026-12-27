# Settings audit

One line per row of the settings menu (`engine/x360/host/rows.cpp`, `games/undercover/game.cpp`). A row is `proven` when its effect was seen in
this game: a picture, a log line, a measurement. `shared`: seen in another port with the same code or in the kit's tests, not in this game.
`open`: not tried.

| Page | Row | How proven | Status |
|---|---|---|---|
| Graphics | Display mode, VSync | | shared |
| Graphics | Aspect Ratio | 21:9 and 16:10, films, menus, garage, chase, city, pursuit: more of the world at the sides, text and gauges keep their shape, fades and backgrounds still fill the picture. 32:9 in the city only; the GPS map at 21:9 ends before the right edge, as the game has no more of it. Screen in a window only. The game has no split screen | proven |
| Graphics | Resolution Scale | 3x: the game draws 3840x2160; 60 pictures a second in the first chase and in the open city on an M1 Pro. 5x: the city is right, 32 pictures a second | proven |
| Graphics | Anti-Aliasing | 4x at 3x: thin edges lose their steps and dirt at the foot of walls its fine grid. Speed at 3x: below | proven |
| Graphics | Anisotropic Filtering | the same standing car at 3x: at 16x the grain of the road is sharp to the hill, at Original smeared | proven |
| Graphics | Sharpening | 100% over the standing car at 1x: outlines crisper, no bright rims; kept after a restart | proven |
| Graphics | Detail Distance | the same standing car at 3x: only far lamp posts, palms and buildings change (0.17 of 255 over the picture, noise 0.09); a small gain. No faults in play at 300% | proven |
| Graphics | Motion Blur | Off: roadsides stay sharp at 150 mph | proven |
| Graphics | Bloom | changed in the menu over a standing picture: 0% makes it darker by 26 of 255 and the clouds clear, 200% lighter by 22; noise 0.6 | proven |
| Graphics | Vignette | the game's own strength is 0 most of the time and 0.22 in some moments of driving; Off makes it 0. The difference in such a moment not looked at | partly |
| Graphics | Depth of Field | Off: play and menus are right; a scene that uses it not compared | partly |
| Graphics | Picture Look, Brightness, Contrast, Gamma, Saturation, Warmth | changed in the menu over a standing picture: each changes it by 6 to 40 of 255, noise 0.1 to 0.9; back to Original brings the picture back | proven |
| Graphics | Frame Rate | the same scripted drive at 30 and at 60: the car is at the same place in every step of the first 30 s; 60 pictures a second measured at 3x | proven |
| Graphics | Show FPS | On: the pictures a second and the slowest in ms stand in the top left corner | proven |
| Graphics | FPS Corner, FPS Size | | shared |
| Tweaks | Skip Cutscenes | the same career start watched and skipped: boot film, both story films after the first escape, the opening scene and an arrest end with A; car, speed, mission events, gauges and police are the same afterwards, the scene's sound ends with it (docs/PORTING-undercover.md) | proven |
| Sound | Master Volume | 0%: the sound that leaves the game is silent (copy of a whole run), 100%: peak -1.7 dB | proven |
| Sound | Mute | On: the sound that leaves the game is silent; Off: back within a second at the same volume; kept after a restart | proven |
| Sound | Mute in Background | | shared |
| Controls | Vibration, Stick Dead Zone, Trigger Dead Zone, Keyboard as Controller | Vibration (On): felt with a PS4 controller over Bluetooth. Trigger Dead Zone: changed in the menu, kept after a restart | shared |

## Resolution Scale

The game's own picture is 1280x720. 1x is the default. The sun's three shadow maps are drawn at most twice larger (2048x2048 each): at 3x their
copies alone took a quarter of the time of a picture. Speed at 3x and 60, the first chase, M1 Pro, nothing else running: 40 to 54 pictures a
second before that, 60 after (12.5 ms of graphics work a picture). The opening film scene holds 57 to 58, because the game draws it three times.
The open city, driven by the game's own driver: 60 (14.0 ms), the longest picture 83 ms; 5x: 32 (32 ms).
Anti-Aliasing at 3x, 45 seconds of city each: Original 59.8 (12.5 ms), 2x 59.9 (14.2 ms); 50 and 66 of 100 pictures stood for exactly 16.7 ms, the
rest 4 ms more or less. 4x, 105 seconds with Screen, 16x, Detail Distance 300% and the effects off: 57.0 (17.3 ms, slowest second 50).

## Gamma

Original is the game's own gamma. The game lightens its dark tones with a table of its own; the console's Direct3D then turns the result into
the curve of an HDTV, which makes them a little darker than on a computer. The port does the same, and the result fits a recorded video of
the original game in a film and in the opening scene, so the default stays (whether the video was taken from a console is not known). Who wants to see more in the shade raises the row Gamma.

## Rows left out

| Row | Why |
|---|---|
| HDR | the scene and the last picture hold 8 bits a color: there is no more range to show |
| Frame Rate above 60 | the world steps 60 times a second; more pictures would show the same step twice |
| Ambient Occlusion | glass and smoke are in the scene before it could be added: things behind them would get dark |
| Shadows, Reflections, Particles | no single value found that only makes them better |
