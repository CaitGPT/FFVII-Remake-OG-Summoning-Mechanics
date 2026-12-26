# OG Summoning Mechanics for REMAKE INTERGRADE: guide

## Install

Close the game first. The game folder is the one that contains `End` (Epic: `FFVIIRemakeIntergrade`).

1. **UE4SS 4.0.0.** From https://github.com/UE4SS-RE/RE-UE4SS/releases/tag/v4.0.0 download `UE4SS_v4.0.0.zip` and
   `zCustomGameConfigs.zip`. Unzip the first into `End\Binaries\Win64`, so `dwmapi.dll` and the `ue4ss` folder are beside `ff7remake_.exe`.
2. **Its settings for Remake.** From the second zip, copy everything in the folder `Final Fantasy 7 Remake` into that `ue4ss` folder and
   replace the file it asks about.
3. In `ue4ss\UE4SS-settings.ini`, change `HookLoadMap = 1` to `HookLoadMap = 0`. Other Remake mods report a crash on leaving the game without it.
   To start without the black console window, set `ConsoleEnabled = 0` too.
4. **The mod.** Unzip `OGSummoningMechanicsRemake-v1.1.0.zip` into the game folder. You should now have
   `End\Binaries\Win64\ue4ss\Mods\OGSummoningMechanics\enabled.txt`. `mods.txt` needs no change.

If you already use UE4SS 4.0.0 with its Remake settings, only step 4 is new.

**With Vortex** (1.14 or later): do steps 1 to 3 by hand, then install the mod's zip in Vortex instead of step 4. If you change a setting in the
game, Vortex can report that `OGSummoningMechanics.ini` was changed outside Vortex: keep the changed file.

**It works when** Ctrl+Shift+S opens the mod's settings in the field.
If it doesn't, look for the last line of `ue4ss\Mods\OGSummoningMechanics\Scripts\OGSummoningMechanics.log`: `ready` or the reason it is off.

**Update:** unzip the new version over the old one. This puts the default settings back, so note yours first.

**Uninstall:** delete `ue4ss\Mods\OGSummoningMechanics`, or remove the mod in Vortex. Summon materia in weapon and armor slots stay there until you take them out.

## In battle

- **Summon** as usual. The list shows each summon's MP cost and greys out one you can't pay for. The summon performs its ultimate as it arrives, fights
  for its full time, then leaves.
- The ultimate usually starts 2 to 6 seconds after the summon arrives. While something else has the screen, such as a limit break, the summon fights
  and takes orders until its turn comes.
- **Dismiss Summon** is at the end of the Summon Abilities.
- If the party member who called the summon is knocked out, the summon leaves.

| MP | Summons | 1997 costs |
| --- | --- | --- |
| 10 | Chocobo & Moogle, Fat Chocobo, Carbuncle, Cactuar, Chocobo Chick | 14 |
| 16 | Shiva | 32 |
| 16 | Ifrit | 34 |
| 18 | Ramuh | 40 |
| 25 | Leviathan | 78 |
| 29 | Bahamut | 100 |

## Summon materia in any slot

In Materia & Equipment, summon materia are listed for weapon and armor slots too. The summon slot takes one more. A materia is in one place at a time: putting
it in another slot takes it out of the first. The game's Swap Materia works between weapon and armor slots, not with the summon slot. Every summon a party member carries is in their Summon list, if it fits the place of the fight.

## Settings

**Ctrl+Shift+S** opens and closes them. Left and right change a setting; choose one for a list of its values. Or edit `OGSummoningMechanics.ini` in the mod's
folder: changes take effect within two seconds. `MenuKey` there sets another key.

With reLink for Remake installed (optional), the same settings are also in the game's Options, under Mods. Both change the same file.

| In the game | In the file | Default | |
| --- | --- | --- | --- |
| Ultimate on Arrival | `Enabled` | `1` | `0`: the ultimate comes at the end, as in the unmodded game |
| After the Ultimate | `AfterUltimate` | `Stay` | `Leave`: the summon leaves after its ultimate, as in 1997 |
| Summon Materia in Any Slot | `SummonsInAnySlot` | `1` | `0`: the summon slot only |
| Summons Cost MP | `MPCost` | `On` | `1997 costs` or `Off` |
| Dismiss Summon Command | `DismissCommand` | `1` | |
| Summon Freely | `SummonFreely` | `0` | `1`: summon at any time in a battle, again and again. While a summon is out, the Summon Abilities also list the party member's own summons: choose one to swap. The next four settings then have no effect |
| Several Summons per Battle | `SeveralSummons` | `0` | `1`: the summon gauge starts again when a summon is gone |
| Gauge Starts by Itself | `NoStagger` | `0` | `1`: the gauge starts with the battle, not at a stagger or heavy damage |
| Summon Gauge | `SummonGauge` | `Normal` | `Faster` or `At once` |
| Summon Gauge Speed | `FasterMultiplier` | `3` | for `Faster`: 1 to 100 |
| Summon Attack Pace | `AttackPace` | `Normal` | how long a summon waits between its own attacks: `Fast` half, `Fastest` a tenth |
| Damage Past 9,999 | `BreakDamageLimit` | `0` | `1`: a summon's hits can do up to 99,999 |

For the 1997 game's way of summoning, turn on Summon Freely and set After the Ultimate to Leave.

## Known limits

- Tested in the Epic Games version. The mod also finds all of its code in every Steam version, 1.001 to 1.007, but hasn't been run there. What it can't find in another version, it turns off.
- In a fight, a controller's or keyboard's menu button closes the settings and opens the game's own pause menu.
- Dismiss Summon and the settings are in English and Japanese; other languages show English.

For a bug report, set `Trace=1` in `OGSummoningMechanics.ini`, do it again, and send `OGSummoningMechanics.log` with your store (Steam or Epic).
