// Where Remake's command menu, MP and damage code is, found by byte patterns when the game starts.
#pragma once
#include "sites.hpp"

namespace OGSM::Sites
{
    constexpr Site CommandPatterns[] = {
        {"MenuIssue", "48 8B C4 48 89 48 08 55 56 41 55 48 8D 68 A1"},
        {"MenuDismiss", "83 FF 0D 0F 85 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 49 39 46 38 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ??"},
        {"AbilityOpen", "40 55 41 57 48 8D 6C 24 B1 48 81 EC E8 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 27 8B 51 08"},
        {"AbilitySpec", "48 8B 98 ?? ?? ?? ?? 48 85 DB 0F 84 ?? ?? ?? ?? 41 8B 47 2C 48 8B 9B ?? ?? ?? ??"},
        {"AbilityDraw", "4C 8B DC 55 41 54 41 57 49 8D 6B 98 48 81 EC 50 01 00 00"},
        {"AbilityGrey", "40 53 57 41 57 48 83 EC 20 0F B6 59 40 48 8B FA"},
        {"SummonDraw", "4C 8B DC 55 56 41 56 41 57 48 8D 6C 24 98"},
        {"SummonGrey", "48 89 5C 24 10 48 89 7C 24 18 41 56 48 83 EC 20 0F B6 59 40 48 8B FA"},
        {"RowText", "4C 8B DC 55 53 41 56 41 57 49 8D 6B A1 48 81 EC D8 00 00 00 45 8B F0"},
        {"MpCostMember", "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 0F B6 DA 48 8B F1 E8 ?? ?? ?? ?? 48 8B C8"},
        {"MpCost", "48 89 5C 24 10 48 89 74 24 20 57 48 83 EC 30 8B 79 58 48 8B DA"},
        {"MemberMp", "40 53 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 0F B6 D9 48 85 C0 75 3A 48 8B 0D ?? ?? ?? ?? 48 85 C9 75 0C E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 8B 01 45 33 C0 BA F0 6D 0B 00 FF 50 10 48 85 C0 74 08 48 8B C8 E8 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 80 FB 08 72 08 33 C0 48 83 C4 20 5B C3 48 8B 80 ?? ?? ?? ?? 0F B6 CB 48 C1 E1 06 48 8B 80 ?? ?? ?? ?? 8B 44 08 38 48 83 C4 20 5B"},
        {"CanPay", "48 89 5C 24 08 48 89 6C 24 18 48 89 74 24 20 48 89 54 24 10 57 48 83 EC 20 48 8B DA 41 0F B6 E8"},
        {"Request", "48 89 5C 24 08 48 89 74 24 20 48 89 54 24 10 55 57 41 56"},
        {"CanSummon", "48 89 5C 24 08 48 89 6C 24 18 48 89 74 24 20 57 41 56 41 57 B8 60 14 00 00 E8 ?? ?? ?? ??"},
        {"LimitDamage", "40 53 56 41 54 41 57 48 83 EC 28 45 0F B6 61 08"},
        {"IsSummonRead", "48 8B 82 ?? ?? ?? ?? 48 8B 5C 24 30 0F B6 88 ?? ?? ?? ?? 88 0E 48 8B 74 24 40 48 83 C4 20"},
        {"StringAssign", "40 53 48 83 EC 20 48 8B D9 48 3B CA 74 59 44 8B 41 0C"},
        {"ReadText", "40 55 53 56 57 41 54 48 8D 6C 24 C9 48 81 EC D0 00 00 00 48 8B 05 ?? ?? ?? ??"},
        // FName(this, const char*).
        {"MakeName", "40 53 48 83 EC 30 48 89 54 24 20 48 8B D9 48 85 D2 74 1C 48 C7 C0 FF FF FF FF 66 0F 1F 44 00 00 48 FF C0 80 3C 02 00 75 F7 89 44 24 28"},
        {"Pace", "8B 41 58 41 89 86 ?? ?? ?? ?? 8B 41 5C 41 89 86 ?? ?? ?? ?? 8B 41 64 41 89 86 ?? ?? ?? ??"},
        {"PaceKey", "49 8B 9E ?? ?? ?? ?? F3 41 0F 11 8E ?? ?? ?? ?? 48 85 DB 74 ?? 48 8D 15 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? F3 41 0F 10 96 ?? ?? ?? ?? 0F B6 D0 48 8B CB E8 ?? ?? ?? ??"},
    };
    enum CommandIndex { CIssue, CDismiss, COpen, CSpec, CAbilityDraw, CAbilityGrey, CSummonDraw, CSummonGrey, CRowText, CCostMember, CCost, CMemberMp, CCanPay, CRequest, CCanSummon, CLimit, CIsSummon, CAssign, CReadText, CMakeName, CPace, CPaceKey, CommandSiteCount };
    static_assert(std::size(CommandPatterns) == CommandSiteCount);
    struct CommandFound
    {
        uintptr_t at[CommandSiteCount]{};
        uintptr_t abilities = 0, specs = 0;   // three table pointers each
        uintptr_t keyId = 0, setFloat = 0, keyName = 0;
        uint32_t offSpecName = 0, offIsSummon = 0, offBattleObject = 0, offInterval = 0, offBlackboard = 0;
    };
    inline std::string ResolveCommands(uintptr_t base, uintptr_t ownSummon, CommandFound& c)
    {
        for (int i = 0; i < CommandSiteCount; ++i) {
            int n = 0;
            c.at[i] = Scan::UniqueInText(base, CommandPatterns[i].pattern, &n);
            if (!c.at[i]) return std::string("pattern ") + CommandPatterns[i].name + ": " + std::to_string(n) + " matches";
        }
        const uintptr_t* a = c.at;
        if (!Scan::At(a[CSummonGrey] + 0x57, "48 8D 35 ?? ?? ?? ?? 66 90 48 8B 0E 48 85 C9") || !Scan::At(ownSummon + 0x9C, "48 8D 35 ?? ?? ?? ?? 48 8B 0E 48 85 C9")) return "the tables are not where expected";
        c.abilities = Rel32(a[CSummonGrey] + 0x57, 3, 7); c.specs = Rel32(ownSummon + 0x9C, 3, 7);
        c.offBattleObject = U32(a[CSpec] + 3); c.offSpecName = U32(a[CSpec] + 23);
        c.offIsSummon = U32(a[CIsSummon] + 15);
        if (U32(a[CIsSummon] + 3) != c.offBattleObject) return "the battle object is not one field";
        c.offInterval = U32(a[CPace] + 6); c.offBlackboard = U32(a[CPaceKey] + 3);
        if (U32(a[CPaceKey] + 41) != c.offInterval) return "the pace is not one field";
        c.keyName = Rel32(a[CPaceKey] + 21, 3, 7); c.keyId = Rel32(a[CPaceKey] + 31, 1, 5); c.setFloat = Rel32(a[CPaceKey] + 51, 1, 5);
        for (uint32_t v : {c.offBattleObject, c.offSpecName, c.offIsSummon, c.offInterval, c.offBlackboard}) if (v < 0x100 || v > 0x4000) return "offsets out of range";
        return "";
    }
    inline std::string DescribeCommands(uintptr_t base, const CommandFound& c)
    {
        char b[320]; const auto v = [&](uintptr_t x) { return (unsigned long long)(x - base); };
        std::snprintf(b, sizeof(b), "commands: abilities +0x%llx, specs +0x%llx, key +0x%llx name +0x%llx set +0x%llx; battle object 0x%x spec 0x%x summon 0x%x interval 0x%x blackboard 0x%x",
            v(c.abilities), v(c.specs), v(c.keyId), v(c.keyName), v(c.setFloat), c.offBattleObject, c.offSpecName, c.offIsSummon, c.offInterval, c.offBlackboard);
        return b;
    }
}
