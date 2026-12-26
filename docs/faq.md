# FAQ

## Is this legal?

The repository contains original code, documentation and open-source components. It includes no game file, no extracted
asset and no code generated from the game. The only image of the game is a screenshot that shows the port running.

You need your own copy. Everything specific to the game is produced on your PC, as in other recompilation projects.

## Is this an emulator?

No. An emulator runs the console's code as it is. Here, the code is translated once and compiled into a PC program.

## How well does it run?

Measured in December 2026 on Windows 11 with a Ryzen 5 7600X and a Radeon RX 7900 XT, in the Sanctuary area. The game itself
held 60 steps per second in every run.

| Frame rate setting | Rendering | Average frames shown per second |
|---|---|---|
| 120, 144, 165, 180 or 240 fps | 1280x720 | setting reached |
| Unlimited | 1280x720 | 463 |
| 60 or 120 fps | 2560x1440 | setting reached |

Each setting was run once, for about a minute. These are averages: short drops can happen.

If your PC does worse, a [bug report](https://github.com/Omeynu/wakfu-recomp/issues/new/choose) with your log helps.

## Does a higher frame rate speed up the game?

**No. Above 60 fps, the game no longer speeds up: it always runs at its normal speed.**

The original game counts frames, so simply unlocking it would make everything faster: gravity, animations, menus. Here the
game keeps its 60 steps per second, and the port draws extra frames in between, with the camera, objects and characters
moved part of the way.

The same scripted sequence, timed from start to finish at each setting:

| Frame rate setting | Duration |
|---|---|
| 60 fps | 97.62 s |
| 120 fps | 97.64 s |
| 240 fps | 97.62 s |

The default is 60 fps, as on the console. Change it in the launcher: **Settings > Display > Frame rate**. The interface
and some particle effects stay at 60 fps. If your PC cannot keep up, the extra frames pause so that the game stays at full speed.

## Why do I need title update 2?

The project targets the updated game. Your files are checked before recompiling, so another version is refused.

## Why does the first setup take so long?

The game's code is translated and compiled on your PC, because the generated code comes from the game and cannot be
distributed. This happens once, unless an update changes the generated code.

## Where are the logs?

- Windows: `%APPDATA%\WakfuRecomp\journal.log`
- Linux: `~/.local/share/wakfu-recomp/userdata/journal.log`

Attach this file when you [report a bug](https://github.com/Omeynu/wakfu-recomp/issues/new/choose).
