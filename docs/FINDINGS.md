# What we found in Remake's code (2026-12-22, offline, Epic build, SHA-256 64137C36...)

Read from the executable only. Nothing here has been seen in the game yet. Addresses are for this build; the mod finds everything by pattern.

## Same as Rebirth
- `AEndBattleAISummonBaseController`, the same behaviours (2 battle loop, 6 leaving, 7 do nothing), the same order in the class's function table: RequestReturn (+0xB50), RemoveNow (+0xB58), appear finished (+0xB60).
- An ultimate clears a byte on every party member (+0xA20 here) that allows orders; the end of the cut-scene, or RemoveNow, sets it.

## Different
- One function (0x88EEA0) counts down and runs the states. It is called only once the summon has arrived. Fighting is state 0 (7 in Rebirth); there is no on-field state 8 and no "previous state" field.
- State +0x24A0, time +0x24B0, full time +0x24B4, why the ultimate is held +0x24D8.
- Nothing in it checks for a knocked-out summoner.
- Ten summons: Ifrit, Chocobo & Moogle, Shiva, Fat Chocobo, Leviathan, Bahamut, Carbuncle, Cactuar, Chocobo Chick, Ramuh.
- The summon manager is one global object (0x57E06C8): mode +0x2C0, gauge maximum +0xA4, points a second +0x2CC, summon shown time +0x328, the summon that is out +0x330.
- No reLink for Remake, so settings are a file.

## Checked against an object dump of the running game (2026-12-22)
The class's last reflected field, WarpPointMoveOnlyBattles, starts at +0x22E0, so the state and time at +0x24A0 are native fields past it, as in
Rebirth. It has functions WarpToCachedLocation, SetDrawPause, RequestWarpTo and OnAppearNotify, which may help if a cut-scene leaves
a summon hidden or in the air. UE4SS 4.0.0 runs on the Epic build, and package.loadlib works there.

## Not looked at yet
MP cost, summon materia in normal slots, Dismiss Summon, Summon Freely and swapping, the HUD bar, `OnDLCSummonUltimateMagicEnd` (the DLC summons' ultimates), the Steam build.

## UE4SS
The co-op mod selfAndrewKB/FF7RemakeLocalCo-op (AGPL: facts only, no code taken) runs on UE4SS 4.0.0 with `HookLoadMap = 0`; with it on, every exit crashes. Our DLL is loaded from Lua, so it does not depend on UE4SS's C++ interface.
