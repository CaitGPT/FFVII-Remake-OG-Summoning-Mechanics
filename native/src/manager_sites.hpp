// Where the summon manager's code and fields are, found by byte patterns when the game starts. If anything is not as
// expected, only the features that need the manager stay off.
#pragma once
#include "manager.hpp"
#include "sites.hpp"

namespace OGSM::Sites
{
    constexpr Site ManagerPatterns[] = {
        // Tick(manager + delta, dt): "switch (mode)".
        {"ManagerTick", "40 57 48 83 EC 40 44 0F B6 81 ?? ?? 00 00 48 8B F9 0F 29 74 24 30 0F 28 F1 41 8D 40 FF 83 F8 08 0F 87 ?? ?? ?? ??"},
        // Mode 2: resets the gauge and the call, bar and leaving states; the wait before the next summon.
        {"Reset", "48 8D 8F ?? ?? 00 00 E8 ?? ?? ?? ?? 66 C7 87 ?? ?? 00 00 00 00 33 F6 66 C7 87 ?? ?? 00 00 00 00 66 C7 87 ?? ?? 00 00 00 00 8B 87 ?? ?? 00 00 89 87 ?? ?? 00 00"},
        // Mode 4: the time to call a summon counts down; at 0 summoning ends.
        {"ReadyTick", "48 8B 05 ?? ?? ?? ?? 0F 57 C9 48 8B 88 ?? ?? 00 00 83 B9 ?? ?? ?? ?? 00 75 ?? F3 0F 10 87 ?? ?? 00 00 0F 2F C1 76 ?? F3 0F 5C C6 F3 0F 11 87 ?? ?? 00 00 0F 2F 8F ?? ?? 00 00 0F 82 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ??"},
        // Mode 8: "mode = calls >= maximum ? 10 : 1".
        {"RestartTick", "F3 0F 5C CE 0F 2F C8 F3 0F 11 8F ?? ?? 00 00 0F 87 ?? ?? ?? ?? 8B 8F ?? ?? 00 00 33 F6 89 B7 ?? ?? 00 00 BA 01 00 00 00 44 88 87 ?? ?? 00 00 41 B8 0A 00 00 00 3B 8F ?? ?? 00 00 41 0F 4D D0 88 97 ?? ?? 00 00"},
        // The summon is gone: leaving state 3, then Tick(manager + delta, 0).
        {"SummonGone", "40 53 48 83 EC 20 0F B6 81 ?? ?? 00 00 48 8B D9 88 81 ?? ?? 00 00 C6 81 ?? ?? 00 00 03 E8 ?? ?? ?? ?? 48 8D 8B ?? ?? 00 00 0F 57 C9 48 83 C4 20 5B E9 ?? ?? ?? ??"},
        // Trigger(manager, kind): starts the gauge if the fight allows it.
        {"Trigger", "48 89 5C 24 08 57 48 83 EC 20 80 B9 ?? ?? 00 00 03 0F B6 FA 48 8B D9 75 ?? 8B 81 ?? ?? 00 00 FF C8 44 0F B6 C0 8B 41 ?? 44 0F A3 C0 73 ?? 48 8D 51 ?? E8 ?? ?? ?? ?? 84 C0 74 ?? 40 0F B6 CF B8 01 00 00 00 D3 E0 23 43 ?? 40 80 FF 05"},
        // The summon appeared: counts the call, and marks the simulator course or the scene.
        {"CallCounted", "48 8B 15 ?? ?? ?? ?? 4C 8B 05 ?? ?? ?? ?? 8B 82 ?? ?? 00 00 8B 8A ?? ?? 00 00 FF C1 3B C8 0F 4D C8 89 8A ?? ?? 00 00 49 8B 80 ?? ?? 00 00 44 39 B8 ?? ?? ?? ?? 74 ?? 48 8B 05 ?? ?? ?? ?? 44 88 B8 ?? ?? 00 00 EB ?? 48 8B 42 ?? 48 89 42 ?? 89 8A ?? ?? 00 00"},
        {"BarHideCall", "3C 02 74 ?? 3C 04 0F 85 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 32 C0"},
        {"GaugeShow", "40 53 48 83 EC 20 C6 81 ?? ?? 00 00 01 E8 ?? ?? ?? ?? 48 8B 98 ?? ?? 00 00 48 8B CB E8 ?? ?? ?? ??"},
        {"CallTickHide", "E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 81 C1 ?? ?? 00 00 E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? B2 01 E8 ?? ?? ?? ?? 48 8B 0D"},
        {"EndSummoning", "48 89 74 24 18 57 48 83 EC 20 48 89 5C 24 38 48 8B F9 E8 ?? ?? ?? ?? 0F B6 87 ?? ?? 00 00 33 F6 88 87 ?? ?? 00 00 C6 87 ?? ?? 00 00 00 8B 8F ?? ?? 00 00 89 B7 ?? ?? 00 00 89 B7 ?? ?? 00 00 E8"},
        // The summoner: a character, or null.
        {"Summoner", "40 53 48 83 EC 20 0F B6 99 ?? ?? 00 00 E8 ?? ?? ?? ?? 48 8B C8 45 33 C9 44 0F B6 C3 33 D2 E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 74 15 48 8B C8 E8 ?? ?? ?? ?? 84 C0 74 09 48 8B C3"},
        {"SummonerDead", "49 8B 87 ?? ?? 00 00 80 B8 ?? ?? 00 00 0D 75 10 49 8B 07 49 8B CF FF 90 ?? ?? 00 00 84 C0 74 ??"},
        // The summon's Update asks whether an enemy is left.
        {"EnemiesLeft", "48 8B 0D ?? ?? ?? ?? 41 B1 02 4C 89 A4 24 ?? ?? 00 00 41 B4 01 4C 89 B5 ?? ?? 00 00 4C 89 B5 ?? ?? 00 00 4C 8B 81 ?? ?? 00 00 48 8D 4D ?? 49 8D 90 ?? ?? 00 00 E8 ?? ?? ?? ??"},
        {"UltimatePlaying", "40 53 48 83 EC 20 0F B6 81 ?? ?? 00 00 2C 05 3C 02 0F 86 ?? ?? ?? ??"},
    };
    enum ManagerIndex { MTick, MReset, MReady, MRestart, MGone, MTrigger, MCounted, MBarHide, MGaugeShow, MCallHide, MEnd, MSummoner, MDead, MEnemies, MPlaying, ManagerSiteCount };
    static_assert(std::size(ManagerPatterns) == ManagerSiteCount);
    constexpr const char* HideShape = "48 83 EC 28 C6 81 ?? ?? 00 00 00 E8 ?? ?? ?? ?? 48 8B 88 ?? ?? 00 00 44 8B 81 ?? ?? 00 00 45 85 C0 74 ?? 48 63 91 ?? ?? 00 00 85 D2 78 ?? 44 8B 0D ?? ?? ?? ?? 41 3B D1 7D ?? 4C 8B 15 ?? ?? ?? ??";

    struct ManagerFound
    {
        ManagerFields f;
        uint32_t delta = 0;   // the tick gets manager + delta
        uintptr_t tick = 0, global = 0, trigger = 0, hideBar = 0, hideGauge = 0, getHud = 0, ensureWidget = 0, summoner = 0, isAlive = 0;
        uintptr_t objects = 0, objectCount = 0;              // the game's object table
        uintptr_t battle = 0, course = 0;                    // globals
        uint32_t offHud = 0, offWidget = 0, offWidgetBar = 0;
        uint32_t offCourse = 0, offCourseFlag = 0, offCourseMark = 0, offEnemies = 0, offEnemyList = 0, offBattleObject = 0, offLife = 0;
    };
    inline std::string ResolveManager(uintptr_t base, ManagerFound& r)
    {
        uintptr_t at[ManagerSiteCount]{};
        for (int i = 0; i < ManagerSiteCount; ++i) {
            int n = 0;
            at[i] = Scan::UniqueInText(base, ManagerPatterns[i].pattern, &n);
            if (!at[i]) return std::string("pattern ") + ManagerPatterns[i].name + ": " + std::to_string(n) + " matches";
        }
        r.tick = at[MTick]; r.trigger = at[MTrigger]; r.summoner = at[MSummoner];
        const uint32_t d = r.delta = U32(at[MGone] + 37);
        if (Rel32(at[MGone] + 49, 1, 5) != r.tick) return "SummonGone does not reach the tick";
        ManagerFields& f = r.f;
        f.mode = d + U32(r.tick + 10);
        f.gauge = d + U32(at[MReset] + 3) + 8;
        f.bar = d + U32(at[MReset] + 15); f.leave = d + U32(at[MReset] + 35);
        f.wait = d + U32(at[MReset] + 49); f.ready = d + U32(at[MReady] + 30);
        f.calls = d + U32(at[MRestart] + 23); f.max = d + U32(at[MRestart] + 55);
        f.ultimate = U32(at[MPlaying] + 9);
        f.savedCalls = U32(at[MCounted] + 81);
        f.out = U32(r.summoner + 9) - 8;   // the summon's weak pointer, then the summoner's number
        if (f.mode != U32(at[MEnd] + 26) || f.mode != d + U32(at[MRestart] + 65)) return "the mode is not one field";
        if (f.gauge != U32(r.trigger + 12)) return "the gauge state is not one field";
        if (f.points() != U32(at[MEnd] + 53) || f.ready != U32(at[MEnd] + 59)) return "the points or the time are not one field";
        if (f.max != U32(at[MCounted] + 16) || f.calls != U32(at[MCounted] + 22) || f.wait != d + U32(at[MRestart] + 11)) return "the calls are not one field";
        for (uint32_t v : {f.mode, f.gauge, f.bar, f.leave, f.ultimate, f.ready, f.wait, f.calls, f.max, f.savedCalls, f.out}) if (v < 0x20 || v > 0x1000) return "manager fields out of range";
        r.global = Rel32(at[MReady] + 64, 3, 7);
        r.battle = Rel32(at[MReady], 3, 7);
        if (Rel32(at[MCounted], 3, 7) != r.global || Rel32(at[MBarHide] + 12, 3, 7) != r.global || Rel32(at[MCallHide] + 5, 3, 7) != r.global) return "the manager is not one global";
        if (Rel32(at[MCounted] + 7, 3, 7) != r.battle || Rel32(at[MEnemies], 3, 7) != r.battle) return "the battle is not one global";
        r.course = Rel32(at[MCounted] + 55, 3, 7);
        r.offCourse = U32(at[MCounted] + 42); r.offCourseFlag = U32(at[MCounted] + 49); r.offCourseMark = U32(at[MCounted] + 65);
        r.hideBar = Rel32(at[MBarHide] + 19, 1, 5); r.hideGauge = Rel32(at[MCallHide], 1, 5);
        if (!Scan::At(r.hideBar, HideShape) || !Scan::At(r.hideGauge, HideShape) || r.hideBar == r.hideGauge) return "the bar's or the gauge's hide function looks different";
        f.barFlag = U32(r.hideBar + 6);
        r.getHud = Rel32(r.hideBar + 11, 1, 5);
        r.offHud = U32(r.hideBar + 19); r.offWidget = U32(r.hideBar + 38);
        if (U32(r.hideBar + 26) != r.offWidget + 4) return "the bar's widget is not a weak pointer";
        r.objectCount = Rel32(r.hideBar + 46, 3, 7); r.objects = Rel32(r.hideBar + 58, 3, 7);
        const uintptr_t w = Scan::FirstIn(r.hideBar, 0xA8, "48 8B 08 C6 81 ?? ?? 00 00 00");
        if (!w) return "the bar's flag is not where expected";
        r.offWidgetBar = U32(w + 5);
        if (Rel32(at[MGaugeShow] + 13, 1, 5) != r.getHud || U32(at[MGaugeShow] + 21) != r.offHud) return "the gauge's show function uses another HUD";
        r.ensureWidget = Rel32(at[MGaugeShow] + 28, 1, 5);
        r.offBattleObject = U32(at[MDead] + 3); r.offLife = U32(at[MDead] + 9);
        r.offEnemies = U32(at[MEnemies] + 38); r.offEnemyList = U32(at[MEnemies] + 49);
        const uintptr_t a = Scan::FirstIn(at[MEnemies], 0x100, "84 C0 75 03 49 8B CE E8");
        if (!a) return "EnemiesLeft: the check is not where expected";
        r.isAlive = Rel32(a + 7, 1, 5);
        return "";
    }
    inline std::string DescribeManager(uintptr_t base, const ManagerFound& r)
    {
        char b[600]; const auto v = [&](uintptr_t a) { return (unsigned long long)(a - base); };
        std::snprintf(b, sizeof(b), "manager +0x%llx, tick +0x%llx (+0x%x), trigger +0x%llx, hide bar +0x%llx, hide gauge +0x%llx, HUD +0x%llx, widget +0x%llx, summoner +0x%llx, alive +0x%llx, objects +0x%llx; "
            "mode 0x%x gauge 0x%x bar 0x%x leave 0x%x ultimate 0x%x ready 0x%x wait 0x%x calls 0x%x max 0x%x saved 0x%x out 0x%x; enemies 0x%x 0x%x, widget 0x%x 0x%x 0x%x, course 0x%x 0x%x 0x%x",
            v(r.global), v(r.tick), r.delta, v(r.trigger), v(r.hideBar), v(r.hideGauge), v(r.getHud), v(r.ensureWidget), v(r.summoner), v(r.isAlive), v(r.objects),
            r.f.mode, r.f.gauge, r.f.bar, r.f.leave, r.f.ultimate, r.f.ready, r.f.wait, r.f.calls, r.f.max, r.f.savedCalls, r.f.out,
            r.offEnemies, r.offEnemyList, r.offHud, r.offWidget, r.offWidgetBar, r.offCourse, r.offCourseFlag, r.offCourseMark);
        return b;
    }
}
