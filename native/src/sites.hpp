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
    // Finds a whole table; "" or the first that has not exactly one match.
    template <size_t N> std::string FindAll(uintptr_t base, const Site (&table)[N], uintptr_t* at)
    {
        const char* patterns[N]; int counts[N];
        for (size_t i = 0; i < N; ++i) patterns[i] = table[i].pattern;
        Scan::UniqueInTextAll(base, patterns, N, at, counts);
        for (size_t i = 0; i < N; ++i) if (!at[i]) return std::string("pattern ") + table[i].name + ": " + std::to_string(counts[i]) + " matches";
        return "";
    }
    // The game's script functions are registered as {name, function}: the one of that name whose code matches, or 0.
    inline uintptr_t ScriptFunction(uintptr_t base, const char* name, const char* pattern, size_t span)
    {
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
        const auto* s = IMAGE_FIRST_SECTION(nt);
        const uint64_t preferred = nt->OptionalHeader.ImageBase;   // tests read the file, where pointers are not moved yet
        const auto [text, text_size] = Scan::Text(base);
        const size_t len = std::strlen(name) + 1;
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i) {   // both the names and the tables are in read-only data
            if (std::memcmp(s[i].Name, ".rdata", 6) != 0) continue;
            const char* from = reinterpret_cast<const char*>(base + s[i].VirtualAddress); const size_t size = s[i].Misc.VirtualSize;
            const auto* q = reinterpret_cast<const uint64_t*>(from);
            for (size_t at = 0; at + 1 < size / 8; ++at) {
                for (const uint64_t origin : {uint64_t(base), preferred}) {
                    const uint64_t p = q[at] - origin, f = q[at + 1] - origin + base;
                    if (p < s[i].VirtualAddress || p + len >= s[i].VirtualAddress + size || f < uintptr_t(text) || f >= uintptr_t(text) + text_size) continue;
                    if (std::memcmp(reinterpret_cast<const char*>(base + p), name, len) != 0) continue;
                    if (const uintptr_t hit = Scan::FirstIn(uintptr_t(f), span, pattern)) return hit;
                }
            }
        }
        return 0;
    }
    // Where two virtual functions of the engine are in their objects' tables, read from the script versions of them.
    inline uintptr_t Rel32(uintptr_t insn, size_t disp_at, size_t len) { return insn + len + uintptr_t(intptr_t(int32_t(U32(insn + disp_at)))); }
    // Attached parts: Actor.RootComponent; SceneComponent.AttachParent, its socket's name and AttachChildren; ActorComponent's owner; and
    // AttachToComponent(this, parent, &{location, rotation, scale, weld}, socket). `attach` is 0 unless all of them were found.
    struct Parts { uint32_t root = 0, parent = 0, socket = 0, children = 0, owner = 0; uintptr_t attach = 0; };
    // A mesh's fade, 0 to 1: a virtual "drawn mesh.fade = this.fade = value". `set` is 0 unless its code and the call that gives its slot agree.
    struct Fade { uintptr_t set = 0; uint32_t slot = 0, value = 0; };
    inline Fade ResolveFade(uintptr_t base)
    {
        constexpr Site t[] = {
            {"SetFade", "48 8B 81 ?? ?? 00 00 48 85 C0 74 08 F3 0F 11 88 ?? 00 00 00 F3 0F 11 89 ?? ?? 00 00 C3"},
            {"FadeAtStart", "0F 2E 83 ?? ?? 00 00 75 1A 48 8B 03 48 8B CB F3 0F 10 8B ?? ?? 00 00 48 83 C4 20 5B 48 FF A0 ?? ?? 00 00"},
        };
        uintptr_t at[2]{};
        if (!FindAll(base, t, at).empty() || U32(at[0] + 24) != U32(at[1] + 3)) return {};
        return {at[0], U32(at[1] + 31), U32(at[1] + 3)};
    }
    struct EngineSlots { uint32_t restartLogic = 0, setHidden = 0, animator = 0; uintptr_t resetHeight = 0; Parts parts; Fade fade; };
    inline EngineSlots ResolveEngine(uintptr_t base)
    {
        EngineSlots e;
        if (const uintptr_t r = ScriptFunction(base, "RestartLogic", "48 89 42 20 48 8B 01 48 FF A0 ?? ?? 00 00", 0x20)) e.restartLogic = U32(r + 10);
        else if (const uintptr_t r2 = ScriptFunction(base, "RestartLogic", "4C 89 42 20 48 8B 01 48 FF A0 ?? ?? 00 00", 0x20)) e.restartLogic = U32(r2 + 10);
        if (const uintptr_t h = ScriptFunction(base, "SetActorHiddenInGame", "48 8B 06 0F 95 C2 FF 90 ?? ?? 00 00", 0xE0)) e.setHidden = U32(h + 8);
        // Character: "if (animator.has()) reset(animator.get())". A cut-scene leaves its character drawn at another height than it stands at.
        if (const uintptr_t c = ScriptFunction(base, "ResetEndCutSceneCorrectionHeight", "48 8D 99 ?? ?? 00 00 45 33 C0 48 8B CB", 0x20)) {
            const uintptr_t j = Scan::FirstIn(c, 0x40, "FF 50 38 84 C0 74 ?? 48 8B 03 48 8B CB FF 50 48 48 8B C8 48 83 C4 20 5B E9");
            if (j) { e.animator = U32(c + 3); e.resetHeight = Rel32(j + 24, 1, 5); }
        }
        const uintptr_t up = ScriptFunction(base, "GetAttachParentActor", "48 8B 81 ?? ?? 00 00 48 85 C0 74 ?? 48 8B 80 ?? ?? 00 00 48 85 C0 74 ?? 48 8B 80 ?? ?? 00 00 49 89 00", 0x40);
        const uintptr_t count = ScriptFunction(base, "GetNumChildrenComponents", "8B 81 ?? ?? 00 00 41 89 00", 0x30);
        const uintptr_t socket = ScriptFunction(base, "GetAttachSocketName", "48 8B 81 ?? ?? 00 00 49 89 00", 0x30);
        const uintptr_t call = ScriptFunction(base, "K2_AttachToComponent", "48 8B 55 F0 48 85 D2 74 ?? 4C 8B 4D E8 4C 8D 45 E0 E8", 0x400);
        if (up && count && socket && call) e.parts = {U32(up + 3), U32(up + 15), U32(socket + 3), U32(count + 2) - 8, U32(up + 27), Rel32(call + 17, 1, 5)};
        e.fade = ResolveFade(base);
        return e;
    }

    struct Found
    {
        uintptr_t update = 0, requestReturn = 0, removeNow = 0, setBehavior = 0, allowOrders = 0;
        uint32_t offState = 0, offTime = 0, offReason = 0;
    };

    // Fills `f`; "" when everything was found and agrees, or why not.
    inline std::string Resolve(uintptr_t base, Found& f)
    {
        uintptr_t at[SiteCount]{};
        if (std::string why = FindAll(base, Patterns, at); !why.empty()) return why;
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
