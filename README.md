<p align="center">
  <img alt="wakfu-recomp: Islands of Wakfu running natively on PC" src=".github/assets/hero.png" />
</p>

<h1 align="center">wakfu-recomp</h1>

<p align="center">A native PC port of <i>Islands of Wakfu</i>, the 2011 Xbox 360 game, made by static recompilation.</p>

<p align="center">
  <a href="https://ko-fi.com/omeynu"><img alt="Support me on Ko-fi" src="https://ko-fi.com/img/githubbutton_sm.svg" /></a>
  <br />
  <sub>I make this port in my free time, for the love of the series. If it brings back good memories, a small tip means a lot. Thank you!</sub>
</p>

<p align="center">
  <a href="https://github.com/Omeynu/wakfu-recomp/releases/latest"><b>Download</b></a>
  <span> · </span>
  <a href="docs/install.md">Install guide</a>
  <span> · </span>
  <a href="docs/features.md">Features and performance</a>
  <span> · </span>
  <a href="docs/faq.md">FAQ</a>
  <span> · </span>
  <a href="CHANGELOG.md">Release notes</a>
  <span> · </span>
  <a href="BUILDING.md">Build from source</a>
</p>

<p align="center">
  <a href="https://github.com/Omeynu/wakfu-recomp/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/Omeynu/wakfu-recomp" /></a>
  <a href="https://github.com/Omeynu/wakfu-recomp/actions/workflows/release.yml"><img alt="Release build status" src="https://github.com/Omeynu/wakfu-recomp/actions/workflows/release.yml/badge.svg" /></a>
  <a href="COPYING"><img alt="License: GPL v3" src="https://img.shields.io/badge/license-GPL--3.0-blue" /></a>
  <a href="https://recompstore.com/dev/omeynu"><img alt="Verified developer on RecompStore" src="https://img.shields.io/badge/RecompStore-verified%20developer-1f9d8b" /></a>
</p>

*Islands of Wakfu* never left the Xbox 360. I have loved the Wakfu series since I was young, and I wanted to play this
game on my PC without an emulator. This project translates the game's own code into a real Windows and Linux program.

> [!IMPORTANT]
> No game file is included. You need your own legally acquired copy of the game and its title update 2. The recompiled
> code is generated on your PC and never distributed.

## Install

1. Download the file for your system from the [latest release](https://github.com/Omeynu/wakfu-recomp/releases/latest).
2. Open it, then drop your game package and title update 2 on the window.
3. Click **Recompile**, wait, then click **Play**.

Recompiling takes from a few minutes to an hour, only once. You need Windows 10 or 11 (64-bit) or Linux x86_64, and a
graphics card with Vulkan 1.3. The [install guide](docs/install.md) covers the requirements, Linux and RecompLauncher.

## What you get

- **Native graphics.** The game's Direct3D calls are drawn with Vulkan, up to 2880p, with sharp text, MSAA and optional
  AMD FSR 1 upscaling.
- **Smooth above 60 fps, at normal speed.** Pick 120, 144, 165, 240 fps or more, match your screen, or remove the limit. The
  camera, characters and their animations get smoother. **The game never runs faster:** see
  [how it works](docs/faq.md#does-a-higher-frame-rate-speed-up-the-game).
- **Local co-op** for two players, with controllers or a keyboard that you can remap.
- **Six languages** for the game and its launcher: English, French, German, Spanish, Italian and Japanese.
- **A launcher that works with a controller**, with the settings that matter and presets for the rest.
- **A mod menu in game**, off by default: cheats, level select, effects and [your own mods](docs/mods.md).
- **One file to run.** The Windows installer includes everything it needs.

The game runs from the intro videos to the first area, with saves. Performance depends on the PC: see
[measured results](docs/features.md#performance).

## How it works

[XenonRecomp](https://github.com/hedge-dev/XenonRecomp) translates the game's PowerPC code to C++, which is compiled on
your PC. A runtime written for this project replaces the console: graphics, sound, controllers, saves and system calls.

## Contributing

Tests on other PCs help the most, and so do clear bug reports. Start with the
[contributing guide](.github/CONTRIBUTING.md). To compile the project, see [BUILDING.md](BUILDING.md).

## Support the project

The port is free and will stay free. If you enjoy playing it, you can [leave a tip on Ko-fi](https://ko-fi.com/omeynu): it
helps me spend more time on performance and fixes. Tips never buy access to the game, its files or a build.

No budget? A star on this repository or a test on your PC helps too.

## Credits and license

This port was made by [Omeynu](https://github.com/Omeynu) in collaboration with an AI assistant (Claude), used as a
development partner for the code and documentation.

It builds on [XenonRecomp](https://github.com/hedge-dev/XenonRecomp),
[XenosRecomp](https://github.com/hedge-dev/XenosRecomp), [Xenia](https://github.com/xenia-project/xenia) and
[UnleashedRecomp](https://github.com/hedge-dev/UnleashedRecomp). Other components are listed in the
[third-party licenses](packaging/windows/LICENCES-TIERS.txt).

The code is released under the [GPL v3](COPYING), except `runtime/third_party/`, which keeps its own licenses.

<sub>This project is not affiliated with, endorsed or sponsored by Ankama or Microsoft. <i>Islands of Wakfu</i> and
<i>Wakfu</i> are trademarks of their respective owners. The image above is a screenshot of the game, © Ankama.</sub>
