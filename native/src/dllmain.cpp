// OG Summoning Mechanics for FINAL FANTASY VII REMAKE INTERGRADE. Loaded by Scripts\main.lua (package.loadlib), so it
// needs no particular UE4SS version.
#include <Windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include "detour.hpp"
#include "logic.hpp"
#include "manager_sites.hpp"
#include "settings.hpp"
#include "sites.hpp"
#include "slot_sites.hpp"
#include "slots.hpp"

namespace OGSM
{
    constexpr const char* Version = "0.3.0-test";
    std::filesystem::path dir;
    HANDLE file = INVALID_HANDLE_VALUE;
    void LogF(const char* fmt, ...)
    {
        char b[1000];
        SYSTEMTIME t; GetSystemTime(&t);
        int n = std::snprintf(b, sizeof(b), "%02d:%02d:%02d.%03dZ ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        va_list a; va_start(a, fmt); const int k = std::vsnprintf(b + n, sizeof(b) - n - 2, fmt, a); va_end(a);
        n += k < 0 ? 0 : k > int(sizeof(b)) - n - 3 ? int(sizeof(b)) - n - 3 : k;
        b[n++] = '\n';
        DWORD w; if (file != INVALID_HANDLE_VALUE) WriteFile(file, b, DWORD(n), &w, nullptr);   // a few lines a summon
    }
    Sites::Found sites;
    template <class T> T& At(void* c, uint32_t off) { return *reinterpret_cast<T*>(static_cast<char*>(c) + off); }
    Settings settings;
    Sites::ManagerFound ms;
    bool managed = false;   // the manager was found as expected
    void* ManagerNow() { return managed ? *reinterpret_cast<void**>(ms.global) : nullptr; }
    using UpdateFn = void(__fastcall*)(void*, float);
    using RemoveFn = void(__fastcall*)(void*);
    UpdateFn update = nullptr;
    RemoveFn remove_now = nullptr;

    // An object by its weak pointer (index, serial), or null.
    void* Resolve(int32_t index, int32_t serial)
    {
        if (!serial || index < 0 || index >= *reinterpret_cast<int32_t*>(ms.objectCount)) return nullptr;
        char* item = *reinterpret_cast<char**>(ms.objects);
        if (!item) return nullptr;
        item += size_t(index) * 0x18;   // FUObjectItem, UE 4.18: object, flags, cluster, serial
        if (At<int32_t>(item, 0x10) != serial || At<uint32_t>(item, 8) & 0x30000000) return nullptr;
        return *reinterpret_cast<void**>(item);
    }
    bool EnemyAlive()
    {
        char* b = *reinterpret_cast<char**>(ms.battle);
        b = b ? At<char*>(b, ms.offEnemies) : nullptr;
        if (!b) return false;
        char* list = b + ms.offEnemyList;   // up to 128 inside, or elsewhere; then the count
        const int32_t n = At<int32_t>(list, 0x1408);
        if (n < 0 || n > 1024) return false;
        if (char* heap = At<char*>(list, 0x1400)) list = heap;
        for (int32_t i = 0; i < n; ++i, list += 0x28)
            if (At<uint32_t>(list, 0x20) & 2)
                if (void* who = At<void*>(list, 0); who && reinterpret_cast<bool(__fastcall*)(void*)>(ms.isAlive)(who)) return true;
        return false;
    }
    bool SummonerDown()
    {
        void* m = ManagerNow();
        void* who = m ? reinterpret_cast<void*(__fastcall*)(void*)>(ms.summoner)(m) : nullptr;
        void* b = who ? At<void*>(who, ms.offBattleObject) : nullptr;
        return b && At<uint8_t>(b, ms.offLife) == 0xD;
    }
    struct Calls
    {
        bool Alive(void* m, uint32_t off) { return Resolve(At<int32_t>(m, off), At<int32_t>(m, off + 4)) != nullptr; }
        void HideBar(void* m) { reinterpret_cast<void(__fastcall*)(void*)>(ms.hideBar)(m); }
        void HideGauge(void* m) { reinterpret_cast<void(__fastcall*)(void*)>(ms.hideGauge)(m); }
        void Trigger(void* m, uint8_t kind) { reinterpret_cast<void(__fastcall*)(void*, uint8_t)>(ms.trigger)(m, kind); }
        bool ShowBar(void* m)
        {
            char* hud = reinterpret_cast<char*(__fastcall*)()>(ms.getHud)();
            hud = hud ? At<char*>(hud, ms.offHud) : nullptr;
            if (!hud) return false;
            At<uint8_t>(m, ms.f.barFlag) = 1;
            reinterpret_cast<void(__fastcall*)(void*)>(ms.ensureWidget)(hud);
            void* w = Resolve(At<int32_t>(hud, ms.offWidget), At<int32_t>(hud, ms.offWidget + 4));
            if (w) At<uint8_t>(w, ms.offWidgetBar) = 1;
            return w != nullptr;
        }
        void ClearCourseMark()   // a simulator course marks itself as having used its summon
        {
            char* b = *reinterpret_cast<char**>(ms.battle); char* s = *reinterpret_cast<char**>(ms.course);
            void* c = b ? At<void*>(b, ms.offCourse) : nullptr;
            if (s && c && At<int32_t>(c, ms.offCourseFlag) && !At<uint8_t>(s, ms.offCourseMark)) At<uint8_t>(s, ms.offCourseMark) = 1;
        }
        void Log(const char* what) { LogF("manager: %s", what); }
        void Trace(const uint8_t* s, int points, int needed, float ready, int called, int max)
        {
            LogF("manager: mode %u, gauge %u (%d of %d), bar %u, leaving %u, ultimate %u, ready %.0f s, calls %d of %d", s[0], s[1], points, needed, s[2], s[3], s[4], ready, called, max);
        }
    } calls;
    Manager<Calls> manager(calls, settings);

    struct Game
    {
        // UObject: index at +0xC, name at +0x18 (UE 4.18, 64-bit).
        Summon Read(void* c) { return {At<uint8_t>(c, sites.offState), At<float>(c, sites.offTime), uint64_t(At<uint32_t>(c, 0xC)) << 32 ^ At<uint64_t>(c, 0x18)}; }
        void SetTime(void* c, float t) { At<float>(c, sites.offTime) = t; }
        void SetState(void* c, uint8_t s) { At<uint8_t>(c, sites.offState) = s; }
        void SetBehavior(void* c, uint8_t b) { LogF("%p SetBehavior(%u) = %d", c, b, int(reinterpret_cast<bool(__fastcall*)(void*, uint8_t)>(sites.setBehavior)(c, b))); }
        void RequestReturn(void* c) { reinterpret_cast<RemoveFn>(sites.requestReturn)(c); }
        void AllowOrders() { reinterpret_cast<void(__fastcall*)(void*, uint8_t)>(sites.allowOrders)(nullptr, 1); }
        bool EnemiesLeft() { return !managed || EnemyAlive(); }
        bool CanStay()   // the battle goes on, and whoever called the summon is not knocked out
        {
            void* m = ManagerNow();
            if (!managed) return true;
            return m && At<uint8_t>(m, ms.f.mode) && EnemyAlive() && !SummonerDown();
        }
        void Restored(void*) { manager.wantBar = managed; }
        void Log(void* c, const char* what, float v) { LogF("%p %s (%.2f s), reason %u", c, what, v, At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF); }
        void State(void* c, uint8_t a, uint8_t b, float t) { LogF("%p state %u -> %u, time %.2f, reason %u", c, a, b, t, At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF); }
    } game;
    Director<Game> director(game);

    void __fastcall UpdateHook(void* c, float dt) { director.enabled = settings.enabled; director.stay = settings.stay; director.maxWait = settings.maxWait; director.Before(c, dt); update(c, dt); director.After(c); }
    void __fastcall RemoveHook(void* c)
    {
        LogF("%p RemoveNow called, state %u", c, game.Read(c).state);
        if (!director.Removing(c)) remove_now(c);
    }
    void InstallLate();
    using TickFn = bool(__fastcall*)(void*, float);
    TickFn tick = nullptr;
    bool __fastcall TickHook(void* s, float dt)
    {
        void* m = static_cast<char*>(s) - ms.delta;
        InstallLate();
        if (dt > 0) manager.Before(m, dt);
        const bool r = tick(s, dt);
        if (dt > 0) manager.After(m, dt);
        return r;
    }
    Detour::Page page;

    // Summon materia in normal slots.
    Sites::SlotFound ss;
    bool slotted = false, late = false;
    char* Data() { return *reinterpret_cast<char**>(ss.data); }
    struct Seen   // an open screen, and whether it is still the same object
    {
        void* object = nullptr; int32_t index = 0; uint64_t name = 0;
        void Set(void* o) { object = o; index = At<int32_t>(o, 0xC); name = At<uint64_t>(o, 0x18); }
        void* Get() const
        {
            if (!managed || !object || index < 0 || index >= *reinterpret_cast<int32_t*>(ms.objectCount)) return nullptr;
            char* item = *reinterpret_cast<char**>(ms.objects) + size_t(index) * 0x18;
            return At<void*>(item, 0) == object && !(At<uint32_t>(item, 8) & 0x30000000) && At<uint64_t>(object, 0x18) == name ? object : nullptr;
        }
    } mainScreen;
    using BuildFn = void(__fastcall*)(void*);
    BuildFn main_build = nullptr, quick_build = nullptr;
    void Offer(void* menu, uint32_t all, uint32_t summons, const char* which)
    {
        if (!settings.anySlot) return;
        const int n = ListAlso(At<GameList<int32_t>>(menu, all), At<GameList<int32_t>>(menu, summons), [](GameList<int32_t>& l) { reinterpret_cast<void(__fastcall*)(void*)>(ss.grow)(&l); });
        LogF("%s: %d summon materia in the normal list", which, n);
    }
    void __fastcall MainBuildHook(void* menu) { InstallLate(); main_build(menu); mainScreen.Set(menu); Offer(menu, ss.mainAll, ss.mainSummons, "Materia & Equipment"); }
    void __fastcall QuickBuildHook(void* menu) { InstallLate(); quick_build(menu); Offer(menu, ss.quickAll, ss.quickSummons, "quick materia menu"); }

    // What the member carries: the summon slot's, then the weapon's and armour's. `known`: only those the game counts as equipped.
    int CarriedBy(uint8_t member, Carried* c)
    {
        char* d = Data();
        if (!d || member >= 8) return 0;
        char* mgr = ManagerNow() ? static_cast<char*>(ManagerNow()) : nullptr;
        int n = 0;
        const auto add = [&](int32_t id) {
            if (id < 0 || id >= 1000 || n >= CarriedMax) return;
            char* rec = d + ss.records + size_t(id) * 0x20;
            char* row = reinterpret_cast<char*(__fastcall*)(int32_t)>(ss.materiaRow)(At<int32_t>(rec, 4));
            const uint8_t level = At<uint8_t>(rec, 0);
            if (!row || At<uint8_t>(row, 0x11) != 4 || level < 1 || level > 5) return;
            const uint64_t* spec = &At<uint64_t>(row, ss.rowSpec);
            const uint64_t* name = reinterpret_cast<const uint64_t*(__fastcall**)(void*)>(ss.names)[level - 1](row);
            if (!name) return;
            uint64_t copy = *spec;
            const bool fits = !mgr || !At<uint8_t>(mgr, ms.f.mode) || (At<uint32_t>(mgr, ss.mask) & reinterpret_cast<uint32_t(__fastcall*)(void*, const uint64_t*)>(ss.fit)(mgr, &copy));
            if (!reinterpret_cast<const int32_t*(__fastcall*)(void*, uint8_t, const uint64_t*)>(ss.at[Sites::SLevel])(At<void*>(d, ss.stats), member, name)) return;
            c[n++] = {spec, *name, fits};
        };
        add(At<int32_t>(d, ss.slots + member * 4u));
        if (char* gear = At<char*>(d, ss.gear())) {
            const int32_t count = At<int32_t>(gear, ss.gearCount); char* rec = At<char*>(gear, ss.gearRecords);
            for (int32_t i = 0; rec && i < count && i < 4096; ++i, rec += 0x48)
                if (At<uint8_t>(rec, 0x38) == member) if (char* sockets = At<char*>(rec, 0x28)) for (int k = 0; k < SocketsEach; ++k) add(At<int32_t>(sockets, 0x10 + k * 4));
        }
        return n;
    }
    using CommandsFn = void(__fastcall*)(GameList<Command>*, uint8_t, uint8_t, uint8_t);
    CommandsFn get_commands = nullptr;
    void __fastcall CommandsHook(GameList<Command>* out, uint8_t member, uint8_t kind, uint8_t flag)
    {
        get_commands(out, member, kind, flag);
        if (kind != 3 || !settings.anySlot || !out || !Sane(*out)) return;
        Carried c[CarriedMax]; uint64_t names[CarriedMax];
        const int n = Listed(c, CarriedBy(member, c), names);
        if (!n || (n == 1 && out->count == 1 && out->items[0].names[0] == names[0])) return;
        out->count = 0;
        for (int i = 0; i < n; ++i) {
            const int32_t at = out->count++;
            if (out->count > out->max) reinterpret_cast<void(__fastcall*)(void*)>(ss.at[Sites::SGrowCommands])(out);
            out->items[at] = Command{1, 0, 0, 0, {names[i]}};
        }
    }
    using OwnFn = const uint64_t*(__fastcall*)(uint8_t);
    OwnFn own_summon = nullptr;
    const uint64_t* __fastcall OwnHook(uint8_t member)
    {
        const uint64_t* own = own_summon(member);
        if (!settings.anySlot) return own;
        Carried c[CarriedMax];
        const int i = OwnChoice(c, CarriedBy(member, c));
        return i < 0 ? own : c[i].spec;
    }
    uint8_t SummonSlotOf(int32_t id) { return reinterpret_cast<uint8_t(__fastcall*)(int32_t)>(ss.at[Sites::SSlotOf])(id); }
    using SocketFn = void(__fastcall*)(void*, int32_t, int32_t, int32_t);
    SocketFn set_socket = nullptr;
    void __fastcall SocketHook(void* gear, int32_t record, int32_t slot, int32_t id)
    {
        bool cleared = false;
        if (id >= 0 && id < 1000)
            if (const uint8_t m = SummonSlotOf(id); m < 8) { reinterpret_cast<void(__fastcall*)(uint8_t)>(ss.at[Sites::SClearSummon])(m); cleared = true; LogF("materia %d: out of member %u's summon slot, into gear %d slot %d", id, m, record, slot); }
        set_socket(gear, record, slot, id);
        if (cleared) if (void* menu = mainScreen.Get()) reinterpret_cast<void(__fastcall*)(void*)>(ss.at[Sites::SDrawSummon])(menu);
    }
    using SummonFn = void(__fastcall*)(uint8_t, int32_t);
    SummonFn set_summon = nullptr;
    void __fastcall SummonHook(uint8_t member, int32_t id)
    {
        bool cleared = false;
        char* d = Data();
        char* gear = d && id >= 0 && id < 1000 ? At<char*>(d, ss.gear()) : nullptr;
        if (gear) {
            const int32_t count = At<int32_t>(gear, ss.gearCount); char* rec = At<char*>(gear, ss.gearRecords);
            for (int32_t i = 0; rec && i < count && i < 4096; ++i, rec += 0x48) {
                char* sockets = At<char*>(rec, 0x28); bool here = false;
                for (int k = 0; sockets && k < SocketsEach; ++k) here = here || At<int32_t>(sockets, 0x10 + k * 4) == id;
                if (!here) continue;
                const uint8_t wearer = At<uint8_t>(rec, 0x38);
                reinterpret_cast<void(__fastcall*)(void*, int32_t)>(ss.at[Sites::SUnsocket])(rec, id);
                if (wearer < 8) reinterpret_cast<void(__fastcall*)(uint8_t)>(ss.at[Sites::SRefresh])(wearer);
                cleared = true; LogF("materia %d: out of gear %d, into member %u's summon slot", id, i, member);
            }
            if (cleared) reinterpret_cast<void(__fastcall*)(void*)>(ss.at[Sites::SShortcuts])(gear);
        }
        set_summon(member, id);
        if (cleared) if (void* menu = mainScreen.Get()) {
            const int32_t shown = At<int32_t>(menu, ss.shownIndex); const uint8_t* members = At<const uint8_t*>(menu, ss.shownMembers);
            if (members && shown >= 0 && shown < 8) reinterpret_cast<void(__fastcall*)(void*, uint8_t)>(ss.at[Sites::SDrawSockets])(menu, members[shown]);
        }
    }
    Detour::Hook hook_main, hook_quick, hook_commands, hook_own, hook_socket, hook_summon;
    // Materia Loadouts finds SetSummon by its first bytes when the game starts, so these two go in later.
    void InstallLate()
    {
        if (late || !slotted) return;
        late = true;
        std::string why = Detour::Install(hook_socket, page, ss.at[Sites::SSetSocket], "48 8B C4 44 89 40 18", 7, (void*)&SocketHook, (void**)&set_socket);
        if (why.empty()) why = Detour::Install(hook_summon, page, ss.at[Sites::SSetSummon], "48 89 5C 24 08", 5, (void*)&SummonHook, (void**)&set_summon);
        LogF("materia moves: %s", why.empty() ? "ready" : why.c_str());
    }
    std::string StartSlots(uintptr_t base)
    {
        if (!managed) return "the summon manager was not found";
        if (std::string why = Sites::ResolveSlots(base, ss); !why.empty()) return why;
        const struct { Detour::Hook& h; int at; const char* entry; void* to; void** from; } hooks[] = {
            {hook_own, Sites::SOwn, "48 89 5C 24 08", (void*)&OwnHook, (void**)&own_summon},
            {hook_commands, Sites::SCommands, "48 89 5C 24 08", (void*)&CommandsHook, (void**)&get_commands},
            {hook_main, Sites::SMain, "48 89 5C 24 10", (void*)&MainBuildHook, (void**)&main_build},
            {hook_quick, Sites::SQuick, "48 89 5C 24 10", (void*)&QuickBuildHook, (void**)&quick_build},
        };
        slotted = true;
        for (const auto& h : hooks) if (std::string why = Detour::Install(h.h, page, ss.at[h.at], h.entry, 5, h.to, h.from); !why.empty()) return why;
        return "";
    }
    Detour::Hook hook_update, hook_remove, hook_tick;

    std::string Start()
    {
        const uintptr_t base = uintptr_t(GetModuleHandleW(nullptr));
        if (const std::string why = Sites::Resolve(base, sites); !why.empty()) return why;
        LogF("%s", Sites::Describe(base, sites).c_str());
        if (const std::string why = Detour::Install(hook_update, page, sites.update, "48 89 5C 24 18", 5, (void*)&UpdateHook, (void**)&update); !why.empty()) return "Update: " + why;
        if (const std::string why = Detour::Install(hook_remove, page, sites.removeNow, "48 89 5C 24 08", 5, (void*)&RemoveHook, (void**)&remove_now); !why.empty()) return "RemoveNow: " + why;
        std::string why = Sites::ResolveManager(base, ms);
        if (why.empty()) {
            manager.f = ms.f;
            why = Detour::Install(hook_tick, page, ms.tick, "40 57 48 83 EC 40", 6, (void*)&TickHook, (void**)&tick);
        }
        managed = why.empty();
        LogF("%s", managed ? Sites::DescribeManager(base, ms).c_str() : ("gauge settings and the summon bar are off: " + why).c_str());
        why = StartSlots(base);
        LogF("%s", why.empty() ? Sites::DescribeSlots(base, ss).c_str() : ("summon materia in normal slots are off: " + why).c_str());
        return "";
    }
    void LoadSettings()
    {
        std::ifstream in(dir.parent_path() / "OGSummoningMechanics.ini");
        const std::string bad = in ? Load(in, settings) : "no OGSummoningMechanics.ini: the defaults";
        if (!bad.empty()) LogF("settings: not understood: %s", bad.c_str());
        LogF("settings: Enabled=%d AfterUltimate=%s SummonsInAnySlot=%d SummonFreely=%d SeveralSummons=%d NoStagger=%d SummonGauge=%d FasterMultiplier=%.1f MaxWaitSeconds=%.1f RestoreBar=%d Trace=%d", settings.enabled.load(),
            settings.stay ? "Stay" : "Leave", settings.anySlot.load(), settings.freely.load(), settings.several.load(), settings.noStagger.load(), int(settings.gauge.load()), settings.faster.load(), settings.maxWait.load(), settings.bar.load(), settings.trace.load());
    }
    DWORD WINAPI WatchSettings(void*)   // off the game's threads
    {
        const std::filesystem::path p = dir.parent_path() / "OGSummoningMechanics.ini";
        std::error_code e; auto was = std::filesystem::last_write_time(p, e);
        for (;;) {
            Sleep(2000);
            const auto now = std::filesystem::last_write_time(p, e);
            if (!e && now != was) { was = now; LoadSettings(); }
        }
    }
    bool started = false;
}

// Called by Lua as a C function; takes and returns nothing. A second call (a Lua reload) does nothing.
extern "C" __declspec(dllexport) int ogsm_start(void*)
{
    using namespace OGSM;
    if (started) return 0;
    started = true;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&ogsm_start), &self);
    wchar_t p[1024]; GetModuleFileNameW(self, p, 1024);
    dir = std::filesystem::path(p).parent_path();
    file = CreateFileW((dir / "OGSummoningMechanics.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    LogF("OG Summoning Mechanics (Remake) %s", Version);
    LoadSettings();
    const std::string why = Start();
    LogF(why.empty() ? "ready" : "off: %s", why.c_str());
    if (why.empty()) if (HANDLE t = CreateThread(nullptr, 0, WatchSettings, nullptr, 0, nullptr)) CloseHandle(t);
    return 0;
}
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
