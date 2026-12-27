# OG Summoning Mechanics for FINAL FANTASY VII REMAKE INTERGRADE

Summons work more as they did in the 1997 game. A summon performs its ultimate attack as it arrives, stays to fight beside the party until its time
runs out, then leaves without a second ultimate.

- **Summon materia in any slot:** weapon and armor slots as well as the summon slot. A party member can call any summon they carry.
- **Summons cost MP**, 10 to 29, shown in the Summon list. Or the 1997 game's own costs, 14 to 100.
- **Dismiss Summon**, a new command among the Summon Abilities.
- **Optional, off by default:** summon at any time and swap the summon that is out, several summons in a battle, a gauge that starts by itself or fills
  faster, more frequent attacks, damage past 9,999.
- **Settings in the game:** Ctrl+Shift+S opens them, in the field or in a fight. With [reLink for Remake](https://github.com/CaitGPT/FFVII-Remake-reLink) they are also in the game's Options, under Mods.

We built this mod with Claude (an AI, in Claude Code), which also tested it in the running game. The channel owner set the design and the scope.

- Video, with the installation at the end: https://www.youtube.com/watch?v=SpBkRU3u6zQ
- Install and use: [docs/GUIDE.md](docs/GUIDE.md)
- How we built it, dead ends included: [docs/HOW-WE-BUILT-IT.md](docs/HOW-WE-BUILT-IT.md)
- What was tested and what was not: [docs/GAME-TEST.md](docs/GAME-TEST.md)
- What the mod uses in the game: [docs/GAME.md](docs/GAME.md)
- Download: [Nexus Mods](https://www.nexusmods.com/finalfantasy7remake/mods/2330) or the [releases](https://github.com/CaitGPT/FFVII-Remake-OG-Summoning-Mechanics/releases)
- The Rebirth version: [Nexus Mods](https://www.nexusmods.com/finalfantasy7rebirth/mods/2646), [GitHub](https://github.com/CaitGPT/FFVII-Rebirth-OG-Summoning-Mechanics)

## Build

`tools/Build.ps1` builds the helper and runs its tests with Visual Studio 2022's C++ tools; `tools/build-config.local.json` names cmake and the game's
executables (see `build-config.example.json`). `python tools/make_release.py <version>` makes the zip.

This repository contains no game files. MIT license. Not affiliated with Square Enix.
