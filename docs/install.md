# Install guide

## Requirements

| | |
|---|---|
| System | Windows 10 or 11 (64-bit), or Linux x86_64. On Arch-based systems, missing packages are installed automatically |
| Graphics card | Vulkan 1.3. Tested on AMD Radeon RX 6700 XT, RX 7900 XT and Vega 8 (integrated) |
| Memory | at least 4 GB of free virtual memory (RAM and page file) |
| Disk | about 3 GB free |
| Game | your *Islands of Wakfu* Xbox Live Arcade package and title update 2 |

## Install by hand

| System | File in the [latest release](https://github.com/Omeynu/wakfu-recomp/releases/latest) | How to start it |
|---|---|---|
| Windows | `WakfuRecomp-<version>-windows-x64.exe` | double-click |
| Linux | `WakfuRecomp-<version>-linux-x86_64` | run `chmod +x` on it, then open it |

1. Drop your game package and title update 2 on the window, or click **Browse**. The app checks each file and tells you why if
   it refuses one.
2. Click **Recompile** and wait.
3. Click **Play**.

Windows SmartScreen or an antivirus may show a warning, because the program has no paid code-signing certificate. To check
your download, compare its SHA-256 with `SHA256SUMS.txt` in the same release.

To quit with a controller, hold **Back + Start** for three seconds. The next time you open the program, it goes straight to
the **Play** screen.

## Install with RecompLauncher

1. Update [RecompLauncher](https://recomplauncher.com), then add **Islands of Wakfu**.
2. Give it your game package and title update 2.
3. Start the setup, which recompiles the game.

Your copy of the game is no longer needed after that. **Play** opens the game's own launcher; press **Play** there to start. To
start the game right away instead, change **When you press Play** in the game's settings, or turn off **Settings > Sound and
controller > Open this launcher first**.

## Where your files are

| System | Settings, saves and logs |
|---|---|
| Windows | `%APPDATA%\WakfuRecomp` |
| Linux | `~/.local/share/wakfu-recomp` |

They are kept when you update. The [options page](options.md) describes every setting (in French).
