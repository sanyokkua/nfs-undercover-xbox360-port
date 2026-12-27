# Troubleshooting

## Installing

| Problem | What to do |
|---|---|
| macOS says the installer cannot be opened | Allow it once: see [macOS blocks the installer](#macos-blocks-the-installer) |
| macOS says the file is damaged | Delete it and download it again from [Releases](https://github.com/sanyokkua/nfs-undercover-xbox360-port/releases/latest) |
| Command Line Tools are missing | Open Terminal, type `xcode-select --install`, wait until it finishes, press **Try again** in the installer |
| The installer refuses your disc image | It must be a supported version: see "Supported discs" in the [game notes](games/undercover.md#supported-discs). European discs do not work |
| Not enough disk space | Free the amount the installer asks for. Part of it is needed only while installing |
| The installation stops with an error | Try once more. If it stops again, report it with the installer's log (below) |

### macOS blocks the installer

The installer is not checked by Apple, so macOS blocks it the first time. Do this only with a file from this project's
[Releases](https://github.com/sanyokkua/nfs-undercover-xbox360-port/releases/latest) page. The pictures are an example: your installer has another name.

1. Open the installer once and close the message with **Done**.
2. Open **System Settings > Privacy & Security** and scroll down to **Security**. Click **Open Anyway** next to the installer's name.

   <img src="screenshots/macos/1-privacy-and-security.webp" width="480" alt="The Security section of Privacy & Security, with Open Anyway next to the blocked installer">

3. macOS asks once more. Click **Open Anyway**.

   <img src="screenshots/macos/2-open-anyway.webp" width="260" alt="macOS asks whether to open the installer, with the buttons Open Anyway and Done">

4. Confirm with Touch ID or your Mac password. The installer opens, and macOS does not ask for this copy again.

   <img src="screenshots/macos/3-touch-id-or-password.webp" width="260" alt="macOS asks for Touch ID or an administrator's password">

You do not need to change **Allow applications from**.

## Playing

| Problem | What to do |
|---|---|
| The game runs slowly | Lower **Anti-Aliasing**, then **Resolution Scale** in the settings menu. Both need a restart |
| "Preparing the graphics for this Mac" stands on the screen | Wait. After an update of macOS the game prepares its graphics (shaders) again, once: 1 to 3 minutes on a busy M1 Pro. After an installation the first start is quick, because the installer has done it |
| The installer stands at "Preparing the graphics" | Wait: it took 20 seconds to 3 minutes on an M1 Pro, on a very busy one 8 |
| The controller does nothing | Check it in the settings menu: **Controls > Test controller and keys** |
| The settings menu does not open with F1 | On a MacBook press **fn+F1**, or use **Cmd+,** |
| A film cannot be skipped | The game lets you skip only films you have seen. Choose **Tweaks > Skip Cutscenes > With a Button** |
| Dark places are too dark | Raise **Graphics > Gamma**, for example to 120% |
| The colors are too strong | They are the game's own. Lower **Bloom** or **Saturation** |
| A setting made things worse | **Other > All settings > Reset to default** |

## Known issues

| What you see | When | What to do |
|---|---|---|
| The game goes on behind the settings menu | always | Pause the game first |
| A fine grid of dots on soft edges, such as dirt at the foot of walls | Resolution Scale above 1x | Choose Anti-Aliasing 4x |
| Movement is not quite even though 60 pictures are drawn | Frame Rate 60 on a 120 Hz screen: some pictures come 4 ms early or late, from one in twenty to half of them, at times more. It can change with each start, pause or loading screen | Nothing |
| Fewer than 60 pictures a second | 3x with Anti-Aliasing 4x on an M1 Pro | Choose Anti-Aliasing 2x |
| Slightly fewer than 60 pictures a second | the opening scene of the career at 3x | Nothing: the game draws this scene three times. Driving is not affected |
| The picture stands still for about a second | you skip a scene with cars | Nothing: the scene runs at once to one second before its end |
| The GPS map ends before the right edge | Aspect Ratio 21:9 and wider | Nothing: the game's map is not larger |

**Not tested:** missions after the first ones, online play, and Macs other than an M1 Pro. Also two controllers at once,
unplugging a controller in play, and the nitrous effect on a car that has it. The sound was not compared with an Xbox 360.

## Logs and reports

1. Write down what you did, what you expected and what happened.
2. Open the logs: settings menu, **Other > Logs**. The log of the last run is `undercover.log`; older ones end in `.1` to
   `.5`. The installer writes a file named
   `install-` with the date and time.
3. Open an [issue](https://github.com/sanyokkua/nfs-undercover-xbox360-port/issues) with the game, the port's version, your Mac, the macOS version, a
   screenshot and the log.

Read the log before you attach it: it can contain folder names of your Mac. Never attach game files.
