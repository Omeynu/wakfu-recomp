## What's new in v1.0.0

- **More than 60 fps, at normal speed.** 75 to 360 fps, your screen's own rate, or no limit. Camera, characters and their animations
  are smoother, and **the game no longer runs faster above 60 fps**.
- **Clean text.** A recompilation bug left holes in the game's letters. It is fixed, and above 720p the text is redrawn at full
  resolution.
- **1080p and 2880p rendering**, besides 720p, 1440p and 2160p.
- **New launcher**, in the style of the game, usable with a controller and translated into the game's six languages. Only the
  settings that matter are left; the others are still in `config.toml`.
- **RecompLauncher:** the game now reports its achievements and what you are playing. This part is new and was only tested with a
  simulated launcher: please report any problem.
- **In game:** F3 shows performance, Alt+Enter switches to full screen, and messages use the game's own font.
- Sharpening no longer damages white text. FXAA, the Xbox colour curve, the frame rate cap and the frame rate in the title bar are gone.

The game's code has changed: the first start after this update recompiles the game.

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
