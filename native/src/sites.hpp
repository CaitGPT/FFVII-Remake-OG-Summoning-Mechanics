// OG Summoning Mechanics for FINAL FANTASY VII REMAKE INTERGRADE: where the game's summon code is, found by byte
// patterns when the game starts. No per-build addresses.
//
// Every summon is driven by an AEndBattleAISummonBaseController (or a subclass). One function runs its state byte:
//   0 fighting: the time counts down; at 0 the ultimate starts (cut-scene: 1 -> 2 -> 5 -> 6)
//   3 sent away (RequestReturn) -> 4; 5 remove the summon (RemoveNow) -> 6 gone
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "scan.hpp"

namespace OGSM::Sites
{
    struct Site { const char* name; const char* pattern; };
    constexpr Site Patterns[] = {
        // Update(this, dt): its prologue, then "switch (state)".
        {"Update", "48 89 5C 24 18 48 89 74 24 20 55 57 41 55 41 56 41 57 48 8D AC 24 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 2B E0 0F 29 B4 24 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 0F 28 F1 48 8B F1 E8 ?? ?? ?? ?? 80 3D ?? ?? ?? ?? 01 0F B6 8E ?? ?? 00 00 41 0F 94 C5 85 C9"},
        // RequestReturn: "state = 3; SetBattleBehavior(this, eDoNothing)" (a tail jump).
        {"RequestReturn", "B2 07 C6 81 ?? ?? 00 00 03 E9"},
        // RemoveNow (a virtual; a summon's own Blueprint ends an on-field ultimate with it): "state = 5; ...; state = 6".
        {"RemoveNow", "48 89 5C 24 08 57 48 83 EC 20 C6 81 ?? ?? 00 00 05 33 FF 44 8B 81 ?? ?? 00 00 48 8B D9"},
        // SetBattleBehavior(this, behaviour).
        {"SetBehavior", "48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 48 8B 99 ?? ?? 00 00 0F B6 F2 48 8B F9 48 85 DB 0F 84 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? 0F B6 D0 48 8B CB E8 ?? ?? ?? ?? 0F B6 D8 40 3A F0"},
        // AllowOrders(on): a byte on every party member's battle object; 0 keeps the summon abilities closed.
        {"AllowOrders", "40 53 48 83 EC 30 48 8D 4C 24 20 0F B6 DA E8 ?? ?? ?? ?? 4C 8B 5C 24 20 48 63 44 24 28 4D 8B CB 49 8D 0C C3 33 C0"},
    };
    enum Index { Update, RequestReturn, RemoveNow, SetBehavior, AllowOrders, SiteCount };
    static_assert(std::size(Patterns) == SiteCount);
    // Update, state 0: "if (!paused) time -= dt; if (0 < time) return; reason = ...; time = 0; AllowOrders(false)".
    constexpr const char* Countdown = "F3 0F 10 8E ?? ?? 00 00 48 8B 88 ?? ?? 00 00 83 B9 ?? ?? ?? ?? 00 75 ?? F3 0F 5C CE F3 0F 11 8E ?? ?? 00 00 0F 57 C0 0F 2F C8 0F 87 ?? ?? ?? ?? 45 33 F6 C7 86 ?? ?? 00 00 00 00 00 80 33 D2 44 89 B6 ?? ?? 00 00 E8";

    inline uint32_t U32(uintptr_t at) { return *reinterpret_cast<const uint32_t*>(at); }
    // The game's script functions are registered as {name, function}: the one of that name whose code matches, or 0.
    inline uintptr_t ScriptFunction(uintptr_t base, const char* name, const char* pattern, size_t span)
    {
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
        const auto* s = IMAGE_FIRST_SECTION(nt);
        const uintptr_t preferred = nt->OptionalHeader.ImageBase;   // tests read the file, where pointers are not moved yet
        const size_t len = std::strlen(name) + 1;
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            if (std::memcmp(s[i].Name, ".rdata", 6) != 0) continue;
            const char* from = reinterpret_cast<const char*>(base + s[i].VirtualAddress); const size_t size = s[i].Misc.VirtualSize;
            for (const char* p = from; p + len < from + size; ++p) {
                p = static_cast<const char*>(std::memchr(p, name[0], size_t(from + size - p) - len));
                if (!p) break;
                if (std::memcmp(p, name, len) != 0 || (p > from && p[-1])) continue;
                for (unsigned k = 0; k < nt->FileHeader.NumberOfSections; ++k) {
                    if (s[k].Characteristics & IMAGE_SCN_MEM_EXECUTE || s[k].Misc.VirtualSize < 16) continue;
                    const auto* q = reinterpret_cast<const uint64_t*>(base + s[k].VirtualAddress);
                    for (size_t n = s[k].Misc.VirtualSize / 8 - 1, at = 0; at < n; ++at) {
                        if (q[at] != uint64_t(uintptr_t(p)) && q[at] != uint64_t(uintptr_t(p)) - base + preferred) continue;
                        uint64_t f = q[at + 1];
                        if (q[at] != uint64_t(uintptr_t(p))) f = f - preferred + base;
                        const auto [text, text_size] = Scan::Text(base);
                        if (f < uintptr_t(text) || f >= uintptr_t(text) + text_size) continue;
                        if (const uintptr_t hit = Scan::FirstIn(uintptr_t(f), span, pattern)) return hit;
                    }
                }
            }
        }
        return 0;
    }
    // Where two virtual functions of the engine are in their objects' tables, read from the script versions of them.
    struct EngineSlots { uint32_t restartLogic = 0, setHidden = 0; };
    inline EngineSlots ResolveEngine(uintptr_t base)
    {
        EngineSlots e;
        if (const uintptr_t r = ScriptFunction(base, "RestartLogic", "48 89 42 20 48 8B 01 48 FF A0 ?? ?? 00 00", 0x20)) e.restartLogic = U32(r + 10);
        else if (const uintptr_t r2 = ScriptFunction(base, "RestartLogic", "4C 89 42 20 48 8B 01 48 FF A0 ?? ?? 00 00", 0x20)) e.restartLogic = U32(r2 + 10);
        if (const uintptr_t h = ScriptFunction(base, "SetActorHiddenInGame", "48 8B 06 0F 95 C2 FF 90 ?? ?? 00 00", 0xE0)) e.setHidden = U32(h + 8);
        return e;
    }

    struct Found
    {
        uintptr_t update = 0, requestReturn = 0, removeNow = 0, setBehavior = 0, allowOrders = 0;
        uint32_t offState = 0, offTime = 0, offReason = 0;
    };
    inline uintptr_t Rel32(uintptr_t insn, size_t disp_at, size_t len) { return insn + len + uintptr_t(intptr_t(int32_t(U32(insn + disp_at)))); }

    // Fills `f`; "" when everything was found and agrees, or why not.
    inline std::string Resolve(uintptr_t base, Found& f)
    {
        uintptr_t at[SiteCount]{};
        for (int i = 0; i < SiteCount; ++i) {
            int n = 0;
            at[i] = Scan::UniqueInText(base, Patterns[i].pattern, &n);
            if (!at[i]) return std::string("pattern ") + Patterns[i].name + ": " + std::to_string(n) + " matches";
        }
        f.update = at[Update]; f.requestReturn = at[RequestReturn]; f.removeNow = at[RemoveNow];
        f.setBehavior = at[SetBehavior]; f.allowOrders = at[AllowOrders];
        f.offState = U32(f.requestReturn + 4);
        if (U32(f.update + 85) != f.offState) return "Update switches on another field";
        if (U32(f.removeNow + 12) != f.offState) return "RemoveNow writes another field";
        if (Rel32(f.requestReturn + 9, 1, 5) != f.setBehavior) return "RequestReturn does not reach SetBehavior";
        const uintptr_t c = Scan::FirstIn(f.update, 0x500, Countdown);
        if (!c) return "Update: the countdown is not where expected";
        f.offTime = U32(c + 4);
        f.offReason = U32(c + 53);
        if (U32(c + 32) != f.offTime || U32(c + 66) != f.offTime) return "the countdown uses several fields";
        if (Rel32(c + 70, 1, 5) != f.allowOrders) return "the countdown does not reach AllowOrders";
        for (uint32_t v : {f.offState, f.offTime, f.offReason}) if (v < 0x800 || v > 0x4000) return "field offsets out of range";
        return "";
    }
    inline std::string Describe(uintptr_t base, const Found& f)
    {
        char b[320];
        std::snprintf(b, sizeof(b), "Update +0x%llx, RequestReturn +0x%llx, RemoveNow +0x%llx, SetBehavior +0x%llx, AllowOrders +0x%llx; state +0x%x time +0x%x reason +0x%x",
            (unsigned long long)(f.update - base), (unsigned long long)(f.requestReturn - base), (unsigned long long)(f.removeNow - base),
            (unsigned long long)(f.setBehavior - base), (unsigned long long)(f.allowOrders - base), f.offState, f.offTime, f.offReason);
        return b;
    }
}
