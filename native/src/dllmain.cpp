// OG Summoning Mechanics for FINAL FANTASY VII REMAKE INTERGRADE. Loaded by Scripts\main.lua (package.loadlib), so it
// needs no particular UE4SS version. Test build: arrival ultimate, stay, leave.
#include <Windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include "detour.hpp"
#include "logic.hpp"
#include "sites.hpp"

namespace OGSM
{
    constexpr const char* Version = "0.1.0-test";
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
    using UpdateFn = void(__fastcall*)(void*, float);
    using RemoveFn = void(__fastcall*)(void*);
    UpdateFn update = nullptr;
    RemoveFn remove_now = nullptr;
    template <class T> T& At(void* c, uint32_t off) { return *reinterpret_cast<T*>(static_cast<char*>(c) + off); }

    struct Game
    {
        // UObject: index at +0xC, name at +0x18 (UE 4.18, 64-bit).
        Summon Read(void* c) { return {At<uint8_t>(c, sites.offState), At<float>(c, sites.offTime), uint64_t(At<uint32_t>(c, 0xC)) << 32 ^ At<uint64_t>(c, 0x18)}; }
        void SetTime(void* c, float t) { At<float>(c, sites.offTime) = t; }
        void SetState(void* c, uint8_t s) { At<uint8_t>(c, sites.offState) = s; }
        void SetBehavior(void* c, uint8_t b) { LogF("%p SetBehavior(%u) = %d", c, b, int(reinterpret_cast<bool(__fastcall*)(void*, uint8_t)>(sites.setBehavior)(c, b))); }
        void RequestReturn(void* c) { reinterpret_cast<RemoveFn>(sites.requestReturn)(c); }
        void AllowOrders() { reinterpret_cast<void(__fastcall*)(void*, uint8_t)>(sites.allowOrders)(nullptr, 1); }
        bool InBattle() { return true; }   // to do: the game's own check
        void Log(void* c, const char* what, float v) { LogF("%p %s (%.2f s), reason %u", c, what, v, At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF); }
        void State(void* c, uint8_t a, uint8_t b, float t) { LogF("%p state %u -> %u, time %.2f, reason %u", c, a, b, t, At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF); }
    } game;
    Director<Game> director(game);

    void __fastcall UpdateHook(void* c, float dt) { director.Before(c, dt); update(c, dt); director.After(c); }
    void __fastcall RemoveHook(void* c)
    {
        LogF("%p RemoveNow called, state %u", c, game.Read(c).state);
        if (!director.Removing(c)) remove_now(c);
    }
    Detour::Page page;
    Detour::Hook hook_update, hook_remove;

    std::string Start()
    {
        const uintptr_t base = uintptr_t(GetModuleHandleW(nullptr));
        if (const std::string why = Sites::Resolve(base, sites); !why.empty()) return why;
        LogF("%s", Sites::Describe(base, sites).c_str());
        if (const std::string why = Detour::Install(hook_update, page, sites.update, "48 89 5C 24 18", 5, (void*)&UpdateHook, (void**)&update); !why.empty()) return "Update: " + why;
        if (const std::string why = Detour::Install(hook_remove, page, sites.removeNow, "48 89 5C 24 08", 5, (void*)&RemoveHook, (void**)&remove_now); !why.empty()) return "RemoveNow: " + why;
        return "";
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
    const std::string why = Start();
    LogF(why.empty() ? "ready" : "off: %s", why.c_str());
    return 0;
}
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
