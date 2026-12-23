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

namespace OGSM
{
    constexpr const char* Version = "0.2.0-test";
    std::filesystem::path dir;
    HANDLE file = INVALID_HANDLE_VALUE;
    void LogF(const char* fmt, ...)
    {
        char b[600];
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
    using TickFn = bool(__fastcall*)(void*, float);
    TickFn tick = nullptr;
    bool __fastcall TickHook(void* s, float dt)
    {
        void* m = static_cast<char*>(s) - ms.delta;
        if (dt > 0) manager.Before(m, dt);
        const bool r = tick(s, dt);
        if (dt > 0) manager.After(m, dt);
        return r;
    }
    Detour::Page page;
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
        return "";
    }
    void LoadSettings()
    {
        std::ifstream in(dir.parent_path() / "OGSummoningMechanics.ini");
        const std::string bad = in ? Load(in, settings) : "no OGSummoningMechanics.ini: the defaults";
        if (!bad.empty()) LogF("settings: not understood: %s", bad.c_str());
        LogF("settings: Enabled=%d AfterUltimate=%s SummonFreely=%d SeveralSummons=%d NoStagger=%d SummonGauge=%d FasterMultiplier=%.1f MaxWaitSeconds=%.1f RestoreBar=%d Trace=%d", settings.enabled.load(),
            settings.stay ? "Stay" : "Leave", settings.freely.load(), settings.several.load(), settings.noStagger.load(), int(settings.gauge.load()), settings.faster.load(), settings.maxWait.load(), settings.bar.load(), settings.trace.load());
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
