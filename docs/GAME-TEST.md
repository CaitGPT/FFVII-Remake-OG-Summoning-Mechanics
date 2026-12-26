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

## 1.1.0, the settings page (2026-12-26, not released)

Beside reLink for Remake and five of our other Remake mods:

| What | Result |
| --- | --- |
| Each of the 12 settings changed on the page | Written to the settings file |
| The mod takes the change while the game runs | Pass, in about 0.4 seconds, for the values its log lists |
| The page and the mod's own window show the same values, changed in either one | Pass |
| The mod's own window without reLink | Pass. Its key or the menu button closes it; Esc does not |

## Not tested

- 1.1.0: a fight with settings changed in reLink, and a 1.0 settings file kept through the update (the second was tested without the game).

- The Steam version in the game. The mod finds all of its code in all seven Steam versions, 1.001 to 1.007 (checked without running them).
- Ramuh: not in the save we used.
- INTERmission, story battles, and battles outside the Combat Simulator.
- Orders to the other summons after their ultimate.
- A summoner who is knocked out while the summon is out.
- More frequent summon attacks, measured. The log shows the shorter wait.
- Other mods that change summons.
