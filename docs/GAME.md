# What we found in Remake's code (2026-12-22, offline, Epic build, SHA-256 64137C36...)

Read from the executable, except where it says seen in the game. Addresses are for this build; the mod finds everything by pattern.

## Same as Rebirth
- `AEndBattleAISummonBaseController`, the same behaviours (2 battle loop, 6 leaving, 7 do nothing), the same order in the class's function table: RequestReturn (+0xB50), RemoveNow (+0xB58), appear finished (+0xB60).
- An ultimate clears a byte on every party member (+0xA20 here) that allows orders; the end of the cut-scene, or RemoveNow, sets it.

## Different
- One function (0x88EEA0) counts down and runs the states. It is called only once the summon has arrived. Fighting is state 0 (7 in Rebirth); there is no on-field state 8 and no "previous state" field.
- State +0x24A0, time +0x24B0, full time +0x24B4, why the ultimate is held +0x24D8.
- When the summoner is knocked out, the game's death code sets the summon's time to 0.
- Ten summons: Ifrit, Chocobo & Moogle, Shiva, Fat Chocobo, Leviathan, Bahamut, Carbuncle, Cactuar, Chocobo Chick, Ramuh.
- The summon manager is one global object (0x57E06C8): mode +0x2B0, gauge state +0x2C0, points, points needed, points a second and count from +0x2C4, time left to call a summon +0x328, the summon that is out +0x330. See `native/src/manager.hpp`.
- The gauge starts at a stagger, a hit on a staggered enemy, heavy damage to a party member, or a member's death. It needs 200 points at 10 a second; a summon can then be called for 600 seconds.
- No reLink for Remake, so settings are a file.

## Checked against an object dump of the running game (2026-12-22)
The class's last reflected field, WarpPointMoveOnlyBattles, starts at +0x22E0, so the state and time at +0x24A0 are native fields past it, as in
Rebirth. It has functions WarpToCachedLocation, SetDrawPause, RequestWarpTo and OnAppearNotify, which may help if a cut-scene leaves
a summon hidden or in the air. UE4SS 4.0.0 runs on the Epic build, and package.loadlib works there.

## Seen in the game (2026-12-23, Epic build, Combat Simulator)
- After the ultimate's cut-scene the game hides the summon for the rest of the fight, by calls to SetActorHiddenInGame (from +0x1635C54). The mod leaves out those calls for the summon it has brought back.
- The cut-scene also leaves a height correction in the character's animation: Ifrit stood on the ground and was drawn 4.9 m up. The game's script function `ResetEndCutSceneCorrectionHeight` clears it (Character +0x810 holds the animator, the reset is +0x7978F0). The mod calls it for 4 seconds.
- The summon's AI stops with the cut-scene; RestartLogic on its brain component starts it again.
- The game holds the arrival ultimate for reasons 9 (something has the screen to itself, at every arrival), 1 (its own attack), 17 and 3. Holds lasted 2 to 25 seconds. While the time is at 0 the bar is empty and orders are refused, so the mod sets it to 0 only for the game's look at it.
- A new round of a course has the gauge full again with Summon Freely.
- Some rounds allow no summons (a mask by round, checked in the gauge's trigger): in Top Secrets' first round the gauge never starts, Summon Freely or not, and not after a stagger either.
- Every mesh has a fade, 0 to 1 (+0x8FC, set by the virtual at +0x8A8). Fat Chocobo's ultimate leaves it at 0: the actor isn't hidden, moves and hits, but isn't drawn. The mod sets it back to 1.
- SetHPPercent(1) does not beat Shiva: she has to get through her phases.

## Seen in the game (2026-12-24, 1.0.0)
- Carbuncle, Cactuar and Chocobo Chick do their ultimate on the field. The manager then stays in mode 6, and its bar machine in state 4, which hides the summon bar every frame. State 3 is "shown"; the game leaves it by itself when the summon goes. Those summons end the ultimate with RemoveNow.
- The Moogle is an actor of its own (SU0006), attached to the chocobo's mesh at the socket `Attach_Chara02`, with no AI of its own. The ultimate detaches and hides it. The mod attaches it again at the same place, and leaves out the calls that hide it. The attach function and the fields for it are read from the script functions K2_AttachToComponent, GetAttachParentActor, GetNumChildrenComponents and GetAttachSocketName. Other things are attached to a summon too, such as effects; only a character has a capsule for a body.
- The game lists what a materia in a weapon or armor slot gives under Abilities, summons included. The mod takes them out there; they are in the Summon list.
- The game does not swap a materia with the summon slot, in either direction.

## UE4SS
The co-op mod selfAndrewKB/FF7RemakeLocalCo-op (AGPL: facts only, no code taken) runs on UE4SS 4.0.0 with `HookLoadMap = 0`; with it on, every exit crashes. Our DLL is loaded from Lua, so it does not depend on UE4SS's C++ interface.
