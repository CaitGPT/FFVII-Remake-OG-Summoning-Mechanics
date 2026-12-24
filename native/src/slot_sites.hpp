// Where Remake's materia code is, found by byte patterns when the game starts.
#pragma once
#include "sites.hpp"

namespace OGSM::Sites
{
    // The start of the menu's setup: another function starts with the same bytes, and the next ones differ between versions of the game.
    constexpr const char* MainStart = "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20 55 41 54 41 55 41 56 41 57 48 8D AC 24 ?? ?? ?? ?? 48 81 EC C0 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ??";
    constexpr Site SlotPatterns[] = {
        {"MainBuild", "49 8D 8D ?? ?? ?? ?? 49 C7 85 ?? ?? ?? ?? FF FF FF FF 66 41 C7 85 ?? ?? ?? ?? 00 01 8B 41 0C 48 89 4C 24 50"},   // found by its lists; ResolveSlots goes back to its start
        {"MainLists", "49 8D 8D ?? ?? ?? ?? 49 C7 85 ?? ?? ?? ?? FF FF FF FF 66 41 C7 85 ?? ?? ?? ?? 00 01 8B 41 0C 48 89 4C 24 50"},
        {"MainSplit", "80 78 11 04 48 8B 7D 00 74 05 48 8B 7C 24 50 48 63 5F 08 8D 43 01 3B 47 0C 89 47 08 7E 08 48 8B CF E8 ?? ?? ?? ??"},
        {"QuickBuild", "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20 55 41 54 41 55 41 56 41 57 48 8D 6C 24 B0 48 81 EC 50 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 40 33 F6"},
        {"QuickLists", "48 8D 8F ?? ?? ?? ?? 8B 41 0C 48 89 4C 24 70 89 71 08"},
        {"QuickSplit", "80 78 11 04 75 21 48 8B 7C 24 70 48 63 5F 08 8D 43 01 89 47 08 3B 47 0C 7E 08 48 8B CF E8 ?? ?? ?? ??"},
        {"SetSocket", "48 8B C4 44 89 40 18 48 89 48 08 41 56"},
        {"SetSummon", "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 0F B6 F9"},
        {"ClearSummon", "48 89 5C 24 08 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 0F B6 F9"},
        {"SummonSlotOf", "48 83 EC 38 48 8B 05 ?? ?? ?? ?? 48 89 5C 24 40 33 DB 48 89 6C 24 48"},
        {"UnsocketAll", "48 89 5C 24 08 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 48 8B D9 48 63 FA"},
        {"Shortcuts", "4C 8B DC 55 49 8D AB ?? ?? ?? ?? 48 81 EC 50 02 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 49 89 5B 10 49 89 73 18 48 8B F1"},
        {"OwnSummon", "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 41 56 48 83 EC 20 0F B6 F9"},
        {"OwnSummonSpec", "80 78 11 04 75 37 4C 8D B0 ?? ?? ?? ?? 33 FF 49 8B 1E"},
        {"CanSummonOwn", "41 0F B6 CF E8 ?? ?? ?? ?? 48 8D 54 24 20 48 8B 08"},
        {"FitMask", "41 85 46 ?? 0F 95 C3 48 8B 8C 24 40 14 00 00"},
        {"GetCommands", "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 C7 41 08 00 00 00 00"},
        {"SummonPage", "0F B6 57 40 48 8D 4F 20 45 33 C9 41 B0 03"},
        {"SummonEntry", "80 78 11 04 0F 85 ?? ?? ?? ?? 48 8D 8D ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 48 C7 85 ?? ?? ?? ?? 01 00 00 00 48 89 85 ?? ?? ?? ?? 4C 8D 25 ?? ?? ?? ?? 0F B6 06 48 8B CB 41 FF 54 C4 F8"},
        {"GrowCommands", "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 83 79 0C 00 48 8B D9 48 63 79 08 B8 04 00 00 00 75 04 3B F8 76 0F 48 8D 04 7F 48 C1 E8 03 48 83 C0 10 48 03 C7 4C 8B 0D ?? ?? ?? ?? 48 8D 0C 40 48 C1 E1 05"},
        {"AbilityLevel", "48 83 EC 28 80 FA 08 72 07 33 C0 48 83 C4 28"},
        {"DrawSummon", "4C 8B DC 49 89 5B 18 49 89 73 20 57 48 83 EC 40 48 8B 81 ?? ?? ?? ??"},
        {"ShownMember", "48 63 97 ?? ?? ?? ?? 48 8B 87 ?? ?? ?? ?? 0F B6 0C 02 E8 ?? ?? ?? ?? 48 8B 13 48 8B F8 48 8B CB"},
        {"DrawSockets", "48 89 74 24 20 57 48 83 EC 40 48 83 B9 ?? ?? ?? ?? 00"},
        {"QuickSummon", "40 55 53 56 57 41 56 48 8B EC 48 83 EC 40 C7 45 E8 0C 00 00 00"},
        {"QuickSockets", "48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 30 44 8B 81 ?? ?? ?? ?? 33 F6 48 8B F9"},
        // Refreshes a party member's stats: reads the data object and, in it, the stats.
        {"Refresh", "40 53 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 0F B6 D9 48 85 C0 75 3A 48 8B 0D ?? ?? ?? ?? 48 85 C9 75 0C E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 8B 01 45 33 C0 BA F0 6D 0B 00 FF 50 10 48 85 C0 74 08 48 8B C8 E8 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 48 8B 88 80 6D 0B 00 0F B6 D3"},
        // Empties one slot: "record = list + index * 0x48".
        {"RemoveOne", "41 83 F8 08 73 50 53 48 83 EC 20 48 8B D9 85 D2 78 22 3B 91 ?? ?? 00 00 7D 1A 48 63 C2 48 8D 14 C0 48 8B 81 ?? ?? 00 00 48 8D 0C D0"},
    };
    enum SlotIndex { SMain, SMainLists, SMainSplit, SQuick, SQuickLists, SQuickSplit, SSetSocket, SSetSummon, SClearSummon, SSlotOf, SUnsocket, SShortcuts, SOwn, SOwnSpec, SCanOwn, SFitMask,
        SCommands, SPage, SEntry, SGrowCommands, SLevel, SDrawSummon, SShown, SDrawSockets, SQuickSummon, SQuickSockets, SRefresh, SRemoveOne, SlotSiteCount };
    static_assert(std::size(SlotPatterns) == SlotSiteCount);

    struct SlotFound
    {
        uintptr_t at[SlotSiteCount]{};
        uintptr_t data = 0, grow = 0, materiaRow = 0, fit = 0, names = 0;
        uint32_t mainAll = 0, mainSummons = 0, quickAll = 0, quickSummons = 0;
        uint32_t slots = 0, records = 0, rowSpec = 0, mask = 0, shownIndex = 0, shownMembers = 0;
        uint32_t stats = 0, gearRecords = 0, gearCount = 0;
        uint32_t gear() const { return stats + 8; }   // the two pointers stand side by side
    };
    inline std::string ResolveSlots(uintptr_t base, SlotFound& s)
    {
        if (std::string why = FindAll(base, SlotPatterns, s.at); !why.empty()) return why;
        s.at[SMain] = Scan::FirstIn(s.at[SMainLists] - 0x400, 0x400, MainStart);
        if (!s.at[SMain]) return "the materia menu's setup does not start as expected";
        const uintptr_t* a = s.at;
        s.mainAll = U32(a[SMainLists] + 3); s.mainSummons = U32(a[SMainLists] + 0x38);
        s.quickSummons = U32(a[SQuickLists] + 3); s.quickAll = U32(a[SQuickLists] + 0x22);
        if (a[SMainLists] < a[SMain] || a[SMainLists] > a[SMain] + 0x800 || a[SQuickLists] < a[SQuick] || a[SQuickLists] > a[SQuick] + 0x400) return "the lists are not in the screens' setup";
        s.grow = Rel32(a[SMainSplit] + 0x21, 1, 5);
        if (Rel32(a[SQuickSplit] + 0x1D, 1, 5) != s.grow) return "the two screens' lists grow differently";
        s.data = Rel32(a[SSetSummon] + 0x1A, 3, 7);
        if (Rel32(a[SClearSummon] + 10, 3, 7) != s.data || Rel32(a[SSlotOf] + 4, 3, 7) != s.data || Rel32(a[SUnsocket] + 10, 3, 7) != s.data || Rel32(a[SRefresh] + 6, 3, 7) != s.data) return "the data object is not one global";
        s.slots = U32(a[SOwn] + 0x3F); s.records = U32(a[SOwn] + 0x53) - 4;
        s.materiaRow = Rel32(a[SOwn] + 0x57, 1, 5);
        s.rowSpec = U32(a[SOwnSpec] + 9);
        if (a[SOwnSpec] < a[SOwn] || a[SOwnSpec] > a[SOwn] + 0x100) return "the summon's name is not read where expected";
        if (Rel32(a[SCanOwn] + 4, 1, 5) != a[SOwn]) return "the summon check asks another function";
        s.fit = Rel32(a[SCanOwn] + 0x16, 1, 5); s.mask = *reinterpret_cast<const uint8_t*>(a[SFitMask] + 3);
        if (a[SFitMask] != a[SCanOwn] + 0x1B) return "the summon check's mask is not where expected";
        if (Rel32(a[SPage] + 0xE, 1, 5) != a[SCommands]) return "the Summon page asks another function";
        s.names = Rel32(a[SEntry] + 0x2A, 3, 7);
        s.shownIndex = U32(a[SShown] + 3); s.shownMembers = U32(a[SShown] + 10);
        s.stats = U32(a[SRefresh] + 0x52); s.gearCount = U32(a[SRemoveOne] + 20); s.gearRecords = U32(a[SRemoveOne] + 36);
        for (uint32_t v : {s.mainAll, s.mainSummons, s.quickAll, s.quickSummons, s.shownIndex, s.shownMembers, s.rowSpec, s.gearCount, s.gearRecords}) if (v < 0x40 || v > 0x2000) return "offsets out of range";
        if (s.slots > 0x200000 || s.records > 0x200000 || s.stats > 0x400000 || !s.mask) return "data offsets out of range";
        return "";
    }
    inline std::string DescribeSlots(uintptr_t base, const SlotFound& s)
    {
        char b[420]; const auto v = [&](uintptr_t a) { return (unsigned long long)(a - base); };
        std::snprintf(b, sizeof(b), "materia: data +0x%llx, grow +0x%llx, row +0x%llx, fit +0x%llx, names +0x%llx; lists 0x%x 0x%x, 0x%x 0x%x; slots 0x%x records 0x%x spec 0x%x mask 0x%x shown 0x%x 0x%x stats 0x%x gear 0x%x 0x%x",
            v(s.data), v(s.grow), v(s.materiaRow), v(s.fit), v(s.names), s.mainAll, s.mainSummons, s.quickAll, s.quickSummons, s.slots, s.records, s.rowSpec, s.mask, s.shownIndex, s.shownMembers, s.stats, s.gearRecords, s.gearCount);
        return b;
    }
}
