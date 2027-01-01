## What's new in v1.0.4

- **Mod menu in game:** cheats, level select, effects and your own mods, with F1 or LB + RB + START. It is off by default: turn it on in
  the launcher. Achievements are off while a cheat or a mod is used, and your saves are backed up first.
  [How to use it and make mods](https://github.com/Omeynu/wakfu-recomp/blob/main/docs/mods.md)
- **Much less CPU use.** The game kept a whole core busy while it waited for the graphics card. On the test PC (Linux, Radeon RX 6700, one
  run each), total use went from 149 % to 88 % of one core, still at 60 fps.
- **Launcher:** list of the 12 achievements, and a button that prepares a bug report. Nothing is sent, and your user name is hidden.
- **Controller unplugged:** the game pauses.
- **Safer saves:** a full disk or a power cut while saving no longer destroys the previous save.
- **V-Sync:** no more input lag of about half a second when the chosen frame rate is above the screen's.
- **After an update**, Play works even if you have not recompiled yet, and shortcuts follow the new program.
- Sound starts when an audio device is plugged in during the game. Linux: only one launcher at a time.

The first start after this update asks you to recompile the game. Known limit: tested on Linux and under Wine, not yet on many real
Windows PCs; please [report](https://github.com/Omeynu/wakfu-recomp/issues/new/choose) what you see.

**No game files are included.** You need your own copy of Islands of Wakfu (XBLA, title `584109AA`) and its title update 2.

## Download

| Your system | File |
|---|---|
| **Windows 10/11 x64** | `WakfuRecomp-<version>-windows-x64.exe` — download and double-click |
| **Linux x86_64** | `WakfuRecomp-<version>-linux-x86_64` — download, `chmod +x` it, run it |
| RecompLauncher | uses the `wakfu-recomp-…` archives automatically: nothing to download by hand |

The first start asks for the game package and the title update 2 package, then recompiles the game on your PC
(a few minutes to an hour, ~3 GB of disk). Later starts are immediate. Settings and saves are kept across updates.

Windows SmartScreen or an antivirus may warn because the executable is not signed.
Linux: on Arch-based distributions the launcher can install the missing packages; elsewhere it lists them.

The port is free and will stay free. If you enjoy it, you can [leave a tip on Ko-fi](https://ko-fi.com/omeynu). Thank you!
