# FAQ

## Is this legal?

The repository contains original code, documentation and open-source components. It includes no game file, no extracted
asset and no code generated from the game. The only image of the game is a screenshot that shows the port running.

You need your own copy. Everything specific to the game is produced on your PC, as in other recompilation projects.

## Is this an emulator?

No. An emulator runs the console's code as it is. Here, the code is translated once and compiled into a PC program.

## How well does it run?

The target is 60 frames per second. These results were measured in the first area at 1280x720, in
November 2026:

| PC | Median frame rate |
|---|---|
| Radeon RX 6700 XT, Linux | 60 |
| Ryzen 7 5700U laptop with Vega 8 graphics, Linux | 60, with some drops |
| Radeon RX 7900 XT, Windows | 45 to 59, with drops still being worked on |

If your PC does worse, a [bug report](https://github.com/Omeynu/wakfu-recomp/issues/new/choose) with your log helps.

## Why do I need title update 2?

The project targets the updated game. Your files are checked before recompiling, so another version is refused.

## Why does the first setup take so long?

The game's code is translated and compiled on your PC, because the generated code comes from the game and cannot be
distributed. This happens once, unless an update changes the generated code.

## Where are the logs?

- Windows: `%APPDATA%\WakfuRecomp\journal.log`
- Linux: `~/.local/share/wakfu-recomp/userdata/journal.log`

Attach this file when you [report a bug](https://github.com/Omeynu/wakfu-recomp/issues/new/choose).
