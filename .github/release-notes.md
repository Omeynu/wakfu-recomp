## What's new in v1.0.3

- **Exit Game** in the main menu now closes the game. It used to show an unlock screen that did nothing.
- **Screenshots (F12) take several times less space**, with the same quality.
- **RecompLauncher:** controller rumble is now a strength, as in the game's own launcher.

The first start after this update recompiles the game.

### Since v1.0.0

- **RecompLauncher cloud saves:** a save is no longer "too big for the cloud". Only your saves, achievements and settings are sent, not
  screenshots, logs and backups. Cloud saves made before still restore.

- **Long sessions no longer run out of memory.** Memory that the game gave back was never reused, on the PC or on the graphics card:
  after enough areas or reloads, the game stopped.
- **RecompLauncher on Windows:** Easy Setup no longer comes back after the game was set up.
- **RecompLauncher:** Play now opens the game's own launcher first. One setting starts the game right away instead.
- **The launcher always comes back** when the game fails to start. It could stay hidden.
- **Save backups** are only made when a save changed, so older ones are kept longer.
- **Sleep:** the game no longer speeds up when the PC wakes up.
- **Sharp picture when Windows scaling is above 100 %**, and the mouse pointer is hidden over the game.
- **Clear message** when the graphics driver stops responding, instead of a frozen picture.
- Windows user names in any alphabet are supported, and player names follow the game's language.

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
