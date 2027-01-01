# Features and performance

## Frame rate above 60, at normal speed

Pick 75, 100, 120, 144, 165, 180, 240 or 360 fps, match your screen, or remove the limit.

**A higher frame rate never makes the game run faster.** The original game counts frames, so simply unlocking it would speed up
gravity, animations and menus. The port keeps the game's 60 steps per second and draws extra frames in between:

- the camera, the scenery and the objects move part of the way in each extra frame;
- characters too: the original changes their pose 30 times per second, the port redraws it for every frame shown;
- if your PC cannot hold 60 steps per second, the extra frames pause so that the game stays at full speed.

The same scripted sequence lasts 97.62 s at 60 fps, 97.64 s at 120 fps and 97.62 s at 240 fps.

The interface and some particle effects stay at 60 fps. An animation shows up to 17 ms later than at 60 fps; movement does not.

## Performance

Measured in December 2026 on Windows 11 with a Ryzen 5 7600X and a Radeon RX 7900 XT, in the Sanctuary area. The game held its 60
steps per second in every run.

| Setting | Rendering | Frames drawn per second | GPU time per game step (16.7 ms available) |
|---|---|---|---|
| 240 fps | 1280x720 | 240 | 5.0 ms |
| Unlimited | 3840x2160 | 185 | 9.3 ms |

Averages of one run of about 30 seconds per setting, with 8x MSAA. Windows was compositing the window, so slightly fewer frames
reached the screen: 237 and 175 per second.

## Picture

- **Rendering up to 5120x2880**, from the original 1280x720: 1080p, 1440p, 2160p and 2880p.
- **Sharp text.** Above 720p, the game's letters are redrawn from its own font at the rendering resolution.
- **MSAA** up to 8x, anisotropic filtering, finer shadows. Presets fill them in for you.
- **AMD FSR 1** upscaling and an adjustable sharpness.
- **Colour-blind filters** for protanopia, deuteranopia and tritanopia.

## Launcher

- Checks your files, recompiles the game, then starts it. Everything can be done with a controller.
- **Six languages**, like the game: English, French, German, Spanish, Italian and Japanese.
- Remap the keyboard and the controller, for one or two players.
- Xbox or PlayStation button icons.

## In game

| Key | Action |
|---|---|
| F3 | show frame rate, GPU and CPU time |
| F1, or LB + RB + START | [mod menu](mods.md), if you turned it on |
| F12 | save a screenshot |
| Alt+Enter | switch between window and full screen |
| Back + Start, held 3 seconds | quit with a controller |

Achievements are recognised and shown when you unlock them. When [RecompLauncher](https://recomplauncher.com) starts the game, they
are also sent to it, along with what you are playing.

The [options page](options.md) lists every setting, including the advanced ones kept out of the launcher (in French).
