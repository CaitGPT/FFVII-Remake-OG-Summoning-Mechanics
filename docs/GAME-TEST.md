# Tests in the game

Version 1.0.0 was tested on 2026-12-24 in the running game, Epic Games version, through our harness, which plays with real key presses. A test passed only
when the screen showed the result; the mod's log and the game's own numbers were compared with it. The fights were in the Shinra Combat Simulator, on
Hard, with the party's HP held up by the harness.

| What | Result |
| --- | --- |
| Ultimate on arrival, then the full time in the fight, then the summon leaves with no second ultimate | Ifrit, Shiva, Bahamut, Chocobo & Moogle, Fat Chocobo (60 seconds); Carbuncle, Cactuar, Chocobo Chick (30 seconds). Leviathan passed the day before, in a test version |
| The summon is visible, on the ground, and its gauge bar runs down | Pass. Fat Chocobo was not drawn after its ultimate in most runs of the build before; with the fix it is, in the one run made with it. The Moogle rides the chocobo again after Stampede, its seat measured before and after |
| Summon materia in weapon and armor slots, from Materia & Equipment and from Set for All | Pass, eight on Cloud at once |
| Swapping materia between weapon, armor and another party member | Pass. The game does not swap with the summon slot; choosing from the list does it |
| A materia leaves its old slot when it goes into another | Pass, also from another party member's summon slot |
| MP costs: shown, paid once | Pass, both sets of costs |
| Too little MP: grey, the cost in red, can't be chosen | Pass |
| Summon Abilities ordered after the ultimate | Bahamut |
| Dismiss Summon | Cactuar, Bahamut, Ifrit |
| Summon Freely, and swapping the summon that is out | Shiva to Chocobo & Moogle, Ifrit to Fat Chocobo |
| Several summons, a gauge that starts by itself and fills faster | Pass |
| After the Ultimate: Leave | Cactuar (ultimate on the field), Shiva (cut-scene) |
| Ultimate on Arrival off | Chocobo Chick did it at the end, as in the unmodded game |
| Damage past 9,999 | A Megaflare of 12,616 on the screen, taken off the enemy's HP. The enemy's stagger bonus was set to 300% for it |
| The default settings: one summon a fight, after the gauge has started | Pass |
| The settings window, opened, stepped through and closed | Pass |
| A save with summon materia in weapon and armor slots, loaded without the mod | It loads, and the materia are where they were. The unmodded game then lists those summons among the character's Abilities too |
| Beside our Combat Shortcuts 1.0.0 and Materia Loadouts 1.0.0 | All three start; a summon works |
| Without our harness | The mod starts and its settings open |

## 1.1.0, the settings page (2026-12-26)

Beside reLink for Remake and five of our other Remake mods:

| What | Result |
| --- | --- |
| Each of the 12 settings changed on the page | Written to the settings file |
| The mod takes the change while the game runs | Pass, in about 0.4 seconds, for the values its log lists |
| The page and the mod's own window show the same values, changed in either one | Pass |
| The mod's own window without reLink | Pass. Its key or the menu button closes it; Esc does not |

## 1.1.0, fights with settings changed on the page (2026-12-28)

The released files of 1.1.0 and of reLink for Remake 1.2.0, on the Epic Games version. Settings were changed in Options > Mods between fights in the
Shinra Combat Simulator; the page can't be opened during a fight there. The party's HP and ATB were held up by the harness.

| What | Result |
| --- | --- |
| A 1.0.0 settings file with four values changed, kept when 1.1.0 is installed | The page shows the four values, and the fight uses them |
| Summons Cost MP: 1997 costs | Ifrit: 34 MP in the list, 122 to 88 MP |
| Summons Cost MP: Off | No cost in the list; Shiva takes no MP |
| Summons Cost MP: On | Shiva: 16 MP in the list, 122 to 106 MP |
| After the Ultimate: Leave | Ifrit and Shiva leave right after their ultimates |
| After the Ultimate: Stay | Shiva fights on after Diamond Dust |
| Summon Freely, with a swap | The summon bar is full from the start of the fight. Shiva is swapped for Ifrit, who does Hellfire and fights on; both costs are paid |
| Ultimate on Arrival off | Shiva fights first, does Diamond Dust when her time is up, and leaves |
| Dismiss Summon Command off, Summon Freely off | Summon Abilities lists only the summon's own two |
| Gauge Starts by Itself, with Summon Gauge: At once | A summon can be called at the start of the fight |
| Reset All | Asks first, then every setting is back to its default |
| A fight after Reset All | No summon bar at the start. Once the gauge had filled (the harness started it), Shiva cost 16 MP, did her ultimate on arrival and fought on until the round ended |

## Not tested

- 1.1.0: Several Summons per Battle, Summon Gauge: Faster with its speed, Summon Attack Pace and Damage Past 9,999 in a fight after a change on the page.
- The Steam version in the game. The mod finds all of its code in all seven Steam versions, 1.001 to 1.007 (checked without running them).
- Ramuh: not in the save we used.
- INTERmission, story battles, and battles outside the Combat Simulator.
- Orders to the other summons after their ultimate.
- A summoner who is knocked out while the summon is out.
- More frequent summon attacks, measured. The log shows the shorter wait.
- Other mods that change summons.
