# Mod menu

Off by default. Turn it on in the launcher: **Settings > Sound and controller > Mod menu**. In game, press **F1**, or **LB + RB + START**
on the controller. Up and down to choose, A to confirm, B to go back. The game keeps running behind the menu.

| Page | What it does |
|---|---|
| Cheats | endless Wakfu, every skill (kept in your save), +500 honey (up to 9999) |
| Travel | go to level 1 to 15: the current level ends, the score screen appears, and Next Level leads to the level you chose |
| Fun | low gravity, the game's own picture filters, an enemy |
| My mods | turn a mod on, run its scripts |

Actions only work while you play a level. Before the first cheat or mod, your saves are copied; the launcher can restore them
(**Saves**). Achievements are then off until you restart the game. A mod left on turns them off at every start.

## Make a mod

One folder per mod, in `%APPDATA%\WakfuRecomp\mods` on Windows or `~/.local/share/wakfu-recomp/userdata/mods` on Linux:

```
mods/my-mod/Media/...        replaces the game file with the same path (textures, sounds, texts, level scripts)
mods/my-mod/scripts/*.lua    one menu action per file, named after the file
```

A replaced file is used the next time the game reads it, usually at the next level. If two mods replace the same file, the first
in alphabetical order wins.

Scripts are Lua 5.1, with the commands of the game's own scripts (see `Media/Scripts` in your copy): `Player.GetActorByIndex(0)` is
player 1 and `System.WaitTime(s)` waits. A `Main` function is called if there is one. Example, `scripts/heal.lua`:

```lua
function Main()
    local player = Player.GetActorByIndex(0)
    player:SetWakfu(player:GetWakfuMax())
end
```

To spawn a character, load its model first: `System.PrecacheActor(id)`, `System.LoadResources()`, `System.WaitTime(1)`, then
`Gameplay.SpawnActor(id, x, y, z, direction, name, group)`.

Only install mods you trust: a script can change the game in progress, and so your save. Never share game files in a mod, even
modified ones.
