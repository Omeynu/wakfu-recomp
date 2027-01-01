# Changelog

Main changes of each version. The full notes and the downloads are on the
[releases page](https://github.com/Omeynu/wakfu-recomp/releases). Versions follow [SemVer](https://semver.org/).

## [1.0.4] - 2027-01-01

- New mod menu in game: cheats, level select, effects and your own mods. Off by default, see [the guide](docs/mods.md).
- The launcher lists the 12 achievements and prepares a bug report to attach, without your user name.
- The game pauses when player 1's controller is unplugged.
- Much less CPU use: the game no longer keeps a whole core busy while it waits for the graphics card.
- A full disk or a power cut while saving no longer destroys the previous save.
- V-Sync with a frame rate above the screen's no longer adds about half a second of input lag.
- Playing after an update without recompiling no longer fails to start.
- Shortcuts follow the program when its name or folder changes. Recompiling retries graphics that failed before.
- Sound starts when an audio device is plugged in during the game.
- Linux: only one launcher can be open at a time.

## [1.0.3] - 2026-12-28

- Exit Game in the main menu closes the game.
- Screenshots (F12) take several times less space, with the same quality.
- RecompLauncher: controller rumble is a strength instead of on or off.

## [1.0.2] - 2026-12-27

- RecompLauncher cloud saves: only saves, achievements and settings are sent, so a save is no longer too big for the cloud.

## [1.0.1] - 2026-12-26

- Long sessions no longer run out of memory: memory that the game gives back is now reused.
- RecompLauncher: Play opens the game's own launcher first, and Easy Setup no longer comes back on Windows.
- The launcher always comes back when the game fails to start.
- Save backups are only made when a save changed.
- The game no longer speeds up when the PC wakes up.
- Sharp picture when Windows scaling is above 100 %, and no mouse pointer over the game.
- Clear message when the graphics driver stops responding.
- Windows user names in any alphabet, and player names that follow the game's language.

## [1.0.0] - 2026-12-26

- More than 60 fps at normal speed: 75 to 360 fps, the screen's own rate, or no limit.
- Clean text: a recompilation bug left holes in the letters. Above 720p, text is redrawn at full resolution.
- 1080p and 2880p rendering.
- New launcher, usable with a controller, in the game's six languages.
- RecompLauncher: achievements and current activity.
- F3 shows performance, Alt+Enter switches to full screen.
- Removed: FXAA, the Xbox colour curve, the frame rate cap and the frame rate in the title bar.

## [0.1.6] - 2026-11-25

- Controller remapping, PlayStation button icons, performance overlay and achievement notifications.
- Colour-blind filters and transparency anti-aliasing.
- SDL3 for the game and the launcher.

## [0.1.5] - 2026-11-25

- RecompLauncher: the game is set up once, and your copy of the game is not needed afterwards.
- Big Picture: borderless window, without changing the saved window size.
- Linux: settings chosen in RecompLauncher before the first setup are used.

## [0.1.4] - 2026-11-24

- Local co-op works: a second player can join.
- Internal resolution setting (720p, 1440p, 2160p), graphics presets, MSAA, anisotropic filtering and shadow settings.
- About 30 % less CPU time per frame for the renderer in busy areas.
- Save backups that can be restored from the launcher. An invalid `config.toml` is kept, never reset.

## [0.1.3] - 2026-11-23

- Windows: smooth 60 fps in busy areas.
- Grougal is drawn in full.
- No console window while playing; the log is `journal.log`.
- Portable mode removed: its saves and settings are copied to the normal data folder.

## [0.1.2] - 2026-11-23

- See the [changes since 0.1.1](https://github.com/Omeynu/wakfu-recomp/compare/v0.1.1...v0.1.2).

## [0.1.0] - 2026-11-23

- First public version.

[1.0.4]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v1.0.4
[1.0.3]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v1.0.3
[1.0.2]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v1.0.2
[1.0.1]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v1.0.1
[1.0.0]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v1.0.0
[0.1.6]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v0.1.6
[0.1.5]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v0.1.5
[0.1.4]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v0.1.4
[0.1.3]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v0.1.3
[0.1.2]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v0.1.2
[0.1.0]: https://github.com/Omeynu/wakfu-recomp/releases/tag/v0.1.0
