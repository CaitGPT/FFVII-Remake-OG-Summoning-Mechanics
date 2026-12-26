// OG Summoning Mechanics for FINAL FANTASY VII REMAKE INTERGRADE. Loaded by Scripts\main.lua (package.loadlib), so it
// needs no particular UE4SS version.
#include <Windows.h>
#include <intrin.h>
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
#include "command_sites.hpp"
#include "commands.hpp"

namespace OGSM
{
    constexpr const char* Version = "1.1.0";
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
    Sites::EngineSlots engine;
    uint32_t brain_at = 0;   // the controller's BrainComponent
    // The cut-scene system goes on hiding the summon after its ultimate; for one that fights on, those calls are left out.
    void* awake = nullptr;
    // Who rides on the summon (the Moogle, an actor of its own on the chocobo's back): the ultimate takes it off and hides it.
    struct Rider { void* actor = nullptr; int32_t index = 0; uint64_t name = 0; void* on = nullptr; uint64_t socket = 0; };
    Rider riders[8]; int riderCount = 0; void* carrier = nullptr; bool sorted = false;
    void* Live(const Rider& r)
    {
        if (!r.actor || r.index < 0 || r.index >= *reinterpret_cast<int32_t*>(ms.objectCount)) return nullptr;
        char* item = *reinterpret_cast<char**>(ms.objects) + size_t(r.index) * 0x18;
        return At<void*>(item, 0) == r.actor && !(At<uint32_t>(item, 8) & 0x30000000) && At<uint64_t>(r.actor, 0x18) == r.name ? r.actor : nullptr;
    }
    bool Rides(void* actor) { for (int i = 0; i < riderCount; ++i) if (riders[i].actor == actor) return true; return false; }
    void NoteRiders(void* pawn)   // while the summon waits for its ultimate; a character's body is a capsule, an effect's or a weapon's is not
    {
        const Sites::Parts& p = engine.parts;
        if (carrier != pawn) { carrier = pawn; riderCount = 0; }
        void* root = p.attach && pawn ? At<void*>(pawn, p.root) : nullptr;
        if (!root) return;
        Rider found[8]; int n = 0;
        const auto look = [&](void* on) {
            void** list = At<void**>(on, p.children); const int32_t count = At<int32_t>(on, p.children + 8);
            for (int32_t i = 0; list && i < count && i < 64 && n < 8; ++i) {
                void* a = list[i] ? At<void*>(list[i], p.owner) : nullptr;
                if (a && a != pawn && At<void*>(a, p.root) == list[i] && At<void*>(list[i], 0) == At<void*>(root, 0)) found[n++] = {a, At<int32_t>(a, 0xC), At<uint64_t>(a, 0x18), on, At<uint64_t>(list[i], p.socket)};
            }
        };
        look(root);
        void** list = At<void**>(root, p.children); const int32_t count = At<int32_t>(root, p.children + 8);
        for (int32_t i = 0; list && i < count && i < 64; ++i) if (list[i] && At<void*>(list[i], p.owner) == pawn) look(list[i]);
        if (!n) return;
        if (!riderCount && settings.trace) LogF("%d on the summon's back", n);
        sorted = false; riderCount = n; for (int i = 0; i < n; ++i) riders[i] = found[i];
    }
    using HideFn = void(__fastcall*)(void*, bool);
    HideFn set_hidden = nullptr;
    Detour::Hook hook_hide;
    Detour::Page hide_page;
    void __fastcall HideHook(void* actor, bool hide)
    {
        if (hide && actor && awake && (actor == awake || Rides(actor))) {
            static uintptr_t told[8]{}; const uintptr_t from = uintptr_t(_ReturnAddress()) - uintptr_t(GetModuleHandleW(nullptr));
            for (uintptr_t& t : told) { if (t == from) break; if (!t) { t = from; LogF("a call to hide the summon is left out (from +0x%llx)", (unsigned long long)from); break; } }
            return;
        }
        set_hidden(actor, hide);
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
        // The ultimate can leave the meshes of its actor faded out: not hidden, but not drawn (Fat Chocobo).
        static void Unfade(void* actor)
        {
            const Sites::Parts& p = engine.parts; const Sites::Fade& f = engine.fade;
            void* root = p.attach && f.set ? At<void*>(actor, p.root) : nullptr;
            if (!root) return;
            void** list = At<void**>(root, p.children); const int32_t count = At<int32_t>(root, p.children + 8);
            for (int32_t i = 0; list && i < count && i < 64; ++i) {
                void* mesh = list[i];
                if (!mesh || At<void*>(mesh, p.owner) != actor || At<uintptr_t>(*static_cast<void**>(mesh), f.slot) != f.set) continue;
                const float v = At<float>(mesh, f.value);
                if (!(v >= 0 && v < 1)) continue;   // -1: never faded
                reinterpret_cast<void(__fastcall*)(void*, float)>(f.set)(mesh, 1.0f);
                LogF("a faded mesh is shown again (%.2f)", v);
            }
        }
        void Show(void*)
        {
            void* m = ManagerNow();
            void* pawn = m ? Resolve(At<int32_t>(m, ms.f.out), At<int32_t>(m, ms.f.out + 4)) : nullptr;
            if (!pawn || !engine.setHidden) return;
            const HideFn show = At<HideFn>(*static_cast<void**>(pawn), engine.setHidden);
            static bool tried = false;
            if (!tried) {
                tried = true;
                const std::string why = Detour::Install(hook_hide, hide_page, uintptr_t(show), "44 0F B6 81 ?? 00 00 00 41 0F B6 C0 D0 E8 24 01", 14, (void*)&HideHook, (void**)&set_hidden);
                LogF("hide calls: %s", why.empty() ? "watched" : why.c_str());
            }
            awake = pawn;
            show(pawn, false); Unfade(pawn);
            if (carrier == pawn && !sorted) {   // only who the ultimate took off: effects are attached too
                sorted = true; int n = 0;
                for (int i = 0; i < riderCount; ++i) {
                    void* a = Live(riders[i]); void* r = a ? At<void*>(a, engine.parts.root) : nullptr;
                    if (r && !At<void*>(r, engine.parts.parent)) riders[n++] = riders[i];
                }
                riderCount = n;
            }
            for (int i = 0; carrier == pawn && i < riderCount; ++i) {
                void* a = Live(riders[i]);
                if (!a) { riders[i].actor = nullptr; continue; }
                void* r = At<void*>(a, engine.parts.root);
                if (r && !At<void*>(r, engine.parts.parent)) {
                    const uint8_t rules[4] = {2, 2, 2, 0};   // on the socket, as before
                    reinterpret_cast<bool(__fastcall*)(void*, void*, const uint8_t*, uint64_t)>(engine.parts.attach)(r, riders[i].on, rules, riders[i].socket);
                    LogF("its rider is back in its place");
                }
                At<HideFn>(*static_cast<void**>(a), engine.setHidden)(a, false); Unfade(a);
            }
            if (engine.resetHeight) {
                void* a = static_cast<char*>(pawn) + engine.animator; void** t = *static_cast<void***>(a);
                if (reinterpret_cast<bool(__fastcall*)(void*)>(t[7])(a)) reinterpret_cast<void(__fastcall*)(void*)>(engine.resetHeight)(reinterpret_cast<void*(__fastcall*)(void*)>(t[9])(a));
            }
        }
        uint32_t held = 0;
        // Is it held (and not playing on the field, reason 7)?
        bool Held(void* c) { const uint32_t why = At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF; if (why != held && settings.trace) LogF("%p the game holds the ultimate: reason %u", c, why); held = why; return why && why != 7; }
        // The ultimate's cut-scene leaves the summon hidden, with its AI stopped.
        void Restored(void* c)
        {
            manager.wantBar = managed;
            void* brain = brain_at ? At<void*>(c, brain_at) : nullptr;
            if (brain && engine.restartLogic) At<void(__fastcall*)(void*)>(*static_cast<void**>(brain), engine.restartLogic)(brain);
            LogF("%p awake: %s", c, brain && engine.restartLogic ? "its AI runs" : "its AI NOT started");
        }
        void Log(void* c, const char* what, float v) { LogF("%p %s (%.2f s), reason %u", c, what, v, At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF); }
        void State(void* c, uint8_t a, uint8_t b, float t) { LogF("%p state %u -> %u, time %.2f, reason %u", c, a, b, t, At<uint32_t>(c, sites.offReason) & 0x7FFFFFFF); }
    } game;
    Director<Game> director(game);

    void AfterUpdate(void* c);
    void __fastcall UpdateHook(void* c, float dt) { director.enabled = settings.enabled; director.stay = settings.stay; director.Before(c, dt); update(c, dt); director.After(c); AfterUpdate(c); }
    void __fastcall RemoveHook(void* c)
    {
        LogF("%p RemoveNow called, state %u", c, game.Read(c).state);
        if (!director.Removing(c)) remove_now(c);
    }
    void InstallLate();
    void TickCommands(void* m, float dt);
    using TickFn = bool(__fastcall*)(void*, float);
    TickFn tick = nullptr;
    bool __fastcall TickHook(void* s, float dt)
    {
        void* m = static_cast<char*>(s) - ms.delta;
        InstallLate();
        if (dt > 0) manager.Before(m, dt);
        const bool r = tick(s, dt);
        if (dt > 0) { manager.After(m, dt); TickCommands(m, dt); }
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

    // What the member carries: the summon slot's, then the weapon's and armour's.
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
    bool SummonCall(uint64_t name);
    using CommandsFn = void(__fastcall*)(GameList<Command>*, uint8_t, uint8_t, uint8_t);
    CommandsFn get_commands = nullptr;
    void __fastcall CommandsHook(GameList<Command>* out, uint8_t member, uint8_t kind, uint8_t flag)
    {
        get_commands(out, member, kind, flag);
        if (!out || !Sane(*out)) return;
        if (kind != 3) {   // the game lists what a materia in a normal slot gives under Abilities too: a summon belongs under Summon only
            int32_t kept = 0;
            for (int32_t i = 0; i < out->count; ++i) if (!SummonCall(out->items[i].names[0])) { if (kept != i) out->items[kept] = out->items[i]; ++kept; }
            out->count = kept;
            return;
        }
        if (!settings.anySlot) return;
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

    // Commands: MP costs, the Summon Abilities the mod adds, damage, attack pace.
    Sites::CommandFound cs;
    bool commanded = false;
    uint64_t dismiss_name = 0, summon_names[SummonMpCount]{};
    MpField mp_fields[SummonMpCount];
    char* Row(uintptr_t tables, uint64_t name)   // three tables, the first that has it
    {
        for (int i = 0; name && i < 3; ++i)
            if (void* t = reinterpret_cast<void**>(tables)[i])
                if (char* r = At<char*(__fastcall*)(void*, uint64_t)>(*static_cast<void**>(t), 0x250)(t, name)) return r;
        return nullptr;
    }
    namespace AbilityRow { constexpr uint32_t Name = 0x10, Help = 0x20, Type = 0x50, Target = 0x51, Atb = 0x54, Mp = 0x58, Select = 0x81; }
    bool IsSummonCall(const char* row) { return row && static_cast<uint8_t>(row[AbilityRow::Select]) == 0x17; }
    bool SummonCall(uint64_t name) { return commanded && IsSummonCall(Row(cs.abilities, name)); }
    void MakeNames()
    {
        const auto make = [](const char* s) { uint64_t n = 0; reinterpret_cast<void*(__fastcall*)(uint64_t*, const char*, int)>(cs.at[Sites::CMakeName])(&n, s, 1); return n; };
        dismiss_name = make("M_SMN_charge");
        for (int i = 0; i < SummonMpCount; ++i) summon_names[i] = make(SummonMps[i].row);
    }
    void ApplyCosts()
    {
        for (int i = 0; i < SummonMpCount; ++i)
            if (char* row = Row(cs.abilities, summon_names[i]); IsSummonCall(row)) {
                int32_t& mp = At<int32_t>(row, AbilityRow::Mp);
                const int32_t want = mp_fields[i].Value(mp, CostOf(SummonMps[i], settings.mp));
                if (mp != want) { LogF("MP cost of %s: %d -> %d", SummonMps[i].row, mp, want); mp = want; }
            }
    }
    int32_t CostFor(void* row, uint8_t member) { return reinterpret_cast<int32_t(__fastcall*)(void*, uint8_t)>(cs.at[Sites::CCostMember])(row, member); }
    int32_t MpOf(uint8_t member) { return reinterpret_cast<int32_t(__fastcall*)(uint8_t)>(cs.at[Sites::CMemberMp])(member); }
    struct FText { wchar_t* text; int32_t length, max; };
    // The row for Dismiss Summon: one the game has but lists nowhere.
    bool DismissReady()
    {
        static char* ready = nullptr;
        char* row = Row(cs.abilities, dismiss_name);
        if (!row) return false;
        if (row == ready) return true;
        // the language, from a summon's own name
        const wchar_t* name = nullptr; int length = 0;
        alignas(16) static char text[0x100]; FText none{};
        std::memset(text, 0, sizeof(text));
        if (char* summon = Row(cs.abilities, summon_names[2]))
            if (auto* r = reinterpret_cast<FText*(__fastcall*)(void*, void*, void*)>(cs.at[Sites::CReadText])(text, summon + AbilityRow::Name, &none)) { name = r->text; length = r->length; }
        const Words w = DismissWords(name, length);
        const auto put = [&](uint32_t off, const wchar_t* s) { const int32_t n = int32_t(wcslen(s)) + 1; const FText t{const_cast<wchar_t*>(s), n, n}; reinterpret_cast<void(__fastcall*)(void*, const FText*)>(cs.at[Sites::CAssign])(row + off, &t); };
        put(AbilityRow::Name, w.name); put(AbilityRow::Help, w.help);
        At<int32_t>(row, AbilityRow::Atb) = 0; At<int32_t>(row, AbilityRow::Mp) = 0; At<uint8_t>(row, AbilityRow::Target) = 4;
        ready = row; LogF("Dismiss Summon: its row is ready (%s)", w.name[0] == L'D' ? "English" : "Japanese");
        return true;
    }
    using PageFn = void(__fastcall*)(void*);
    PageFn ability_open = nullptr;
    void __fastcall OpenHook(char* page)
    {
        char* menu = At<char*>(page, 0x10); void* m = ManagerNow();
        char* actor = m && menu && !At<int32_t>(page, 8) ? static_cast<char*>(Resolve(At<int32_t>(m, ms.f.out), At<int32_t>(m, ms.f.out + 4))) : nullptr;
        char* battle = actor ? At<char*>(actor, cs.offBattleObject) : nullptr;
        char* spec = battle ? Row(cs.specs, At<uint64_t>(battle, cs.offSpecName)) : nullptr;
        if (!spec) return ability_open(page);
        auto& list = At<GameList<uint64_t>>(spec, 0xD8);   // AbilityID_Array
        uint64_t names[16]; int n = 0;
        if (!Sane(list) || list.count > 64) return ability_open(page);
        for (int i = 0; i < list.count && n < 16; ++i) if (const char* r = Row(cs.abilities, list.items[i]); r && r[AbilityRow::Type]) names[n++] = list.items[i];
        const int own = n;
        if (settings.freely) {
            const int32_t a = At<int32_t>(menu, 0x2C), i = a >= 0 ? a : At<int32_t>(menu, 0x28);
            if (i >= 0 && i < At<int32_t>(menu, 0x10)) {
                const uint8_t member = At<uint8_t>(At<char*>(menu, 8) + size_t(i) * 0xC8, 0x64);
                Carried c[CarriedMax]; uint64_t more[CarriedMax];
                for (int k = 0, count = Listed(c, CarriedBy(member, c), more); k < count && n < 15; ++k) names[n++] = more[k];
            }
        }
        if (settings.dismiss && n < 16 && DismissReady()) names[n++] = dismiss_name;
        if (n == own) return ability_open(page);
        const GameList<uint64_t> game_list = list;
        list = {names, n, n};
        ability_open(page);
        list = game_list;
    }
    using IssueFn = bool(__fastcall*)(void*, char*);
    IssueFn issue = nullptr;
    struct SwapCalls
    {
        void* Actor(uint8_t member)
        {
            void* world = reinterpret_cast<void*(__fastcall*)()>(Sites::Rel32(ms.summoner + 0xD, 1, 5))();
            void* a = reinterpret_cast<void*(__fastcall*)(void*, void*, uint32_t, void*)>(Sites::Rel32(ms.summoner + 0x1E, 1, 5))(world, nullptr, member, nullptr);
            return a && reinterpret_cast<bool(__fastcall*)(void*)>(Sites::Rel32(ms.summoner + 0x2E, 1, 5))(a) ? a : nullptr;
        }
        bool CanSummon(uint8_t member) { return reinterpret_cast<bool(__fastcall*)(void*, uint8_t)>(cs.at[Sites::CCanSummon])(ManagerNow(), member); }
        bool CanPay(uint8_t member, uint64_t command) { return Actor(member) && reinterpret_cast<bool(__fastcall*)(uint8_t, uint64_t, uint8_t)>(cs.at[Sites::CCanPay])(member, command, 0); }
        void Call(uint8_t member, uint64_t command)
        {
            void* a = Actor(member);
            struct { void* object; char* counts; } self{At<void*>(a, cs.offBattleObject + 8), At<char*>(a, cs.offBattleObject + 0x10)};
            if (self.counts) InterlockedIncrement(reinterpret_cast<volatile LONG*>(self.counts + 0xC));   // the request gives one back
            reinterpret_cast<void(__fastcall*)(uint8_t, uint64_t, void*, uint8_t, uint64_t, uint8_t, uint8_t, uint64_t)>(cs.at[Sites::CRequest])(member, command, &self, 0, 0, 9, 0, 0);
        }
        void Log(const char* what) { LogF("%s", what); }
    } swap_calls;
    Swap<SwapCalls> swap(swap_calls);
    bool __fastcall IssueHook(void* menu, char* entry)
    {
        if (entry && At<int32_t>(entry, 8) == 13) {
            const uint64_t name = At<uint64_t>(entry, 0x38);
            if (name == dismiss_name) { director.asked = Director<Game>::Go::Return; LogF("chosen: Dismiss Summon"); return true; }
            if (IsSummonCall(Row(cs.abilities, name))) {
                const uint8_t member = At<uint8_t>(entry, 4);
                director.asked = Director<Game>::Go::Remove; swap.Ask(member, name); LogF("chosen: another summon, by member %u", member);
                return true;
            }
        }
        return issue(menu, entry);
    }
    void AfterUpdate(void* c)
    {
        if (managed && director.Waiting(c) && game.Read(c).state == State::Fighting)
            if (void* m = ManagerNow()) NoteRiders(Resolve(At<int32_t>(m, ms.f.out), At<int32_t>(m, ms.f.out + 4)));
        if (awake && !director.IsBack(c)) awake = nullptr; if (director.Going(c) == Director<Game>::Go::Remove) remove_now(c);
    }
    void SetPace(void* m)
    {
        char* actor = static_cast<char*>(Resolve(At<int32_t>(m, ms.f.out), At<int32_t>(m, ms.f.out + 4)));
        void* c = actor ? At<void*>(actor, cs.offBattleObject - 8) : nullptr;   // its AI controller
        if (!c || director.Waiting(c)) return;
        static void* paced = nullptr; static float base = 0;
        float& interval = At<float>(c, cs.offInterval);
        if (paced != c) { if (settings.pace == Pace::Normal) return; paced = c; base = interval; }
        const float want = settings.pace == Pace::Fast ? base * 0.5f : settings.pace == Pace::Fastest ? base * 0.1f : base;
        if (interval == want || !(base > 0 && base < 100)) return;
        interval = want;
        if (void* bb = At<void*>(c, cs.offBlackboard)) {
            const uint8_t key = reinterpret_cast<uint8_t(__fastcall*)(void*, const void*)>(cs.keyId)(bb, reinterpret_cast<const void*>(cs.keyName));
            reinterpret_cast<void(__fastcall*)(void*, uint8_t, float)>(cs.setFloat)(bb, key, want);
        }
        LogF("attack pace: %.2f s between its own attacks", want);
    }
    void TickCommands(void* m, float dt)
    {
        if (!commanded) return;
        static float since = 1;
        if ((since += dt) >= 1) { since = 0; ApplyCosts(); if (At<uint8_t>(m, ms.f.mode) == 7) SetPace(m); }
        swap.Tick(At<uint8_t>(m, ms.f.mode), dt);
        if (At<uint8_t>(m, ms.f.mode) != 7) awake = nullptr;
        if (At<uint8_t>(m, ms.f.mode) != 7 && At<uint8_t>(m, ms.f.mode) != 6) director.asked = Director<Game>::Go::None;
    }
    using GreyFn = bool(__fastcall*)(char*, const uint64_t*);
    GreyFn summon_grey = nullptr, ability_grey = nullptr;
    bool EnoughMp(char* page, const uint64_t* name)
    {
        char* row = Row(cs.abilities, *name); const uint8_t member = At<uint8_t>(page, 0x40);
        return !IsSummonCall(row) || member >= 8 || CostFor(row, member) <= MpOf(member);
    }
    bool __fastcall SummonGreyHook(char* page, const uint64_t* name) { return summon_grey(page, name) && EnoughMp(page, name); }
    bool __fastcall AbilityGreyHook(char* page, const uint64_t* name) { return ability_grey(page, name) && EnoughMp(page, name); }
    using DrawFn = void(__fastcall*)(char*, void*, int32_t);
    using TextFn = void(__fastcall*)(void*, char*, uint32_t);
    DrawFn summon_draw = nullptr, ability_draw = nullptr;
    TextFn row_text = nullptr;
    char* drawn_page = nullptr; int32_t drawn_row = 0;
    void Draw(DrawFn game_draw, char* page, void* widget, int32_t index) { drawn_page = page; drawn_row = index; game_draw(page, widget, index); drawn_page = nullptr; }
    void __fastcall SummonDrawHook(char* page, void* widget, int32_t index) { Draw(summon_draw, page, widget, index); }
    void __fastcall AbilityDrawHook(char* page, void* widget, int32_t index) { Draw(ability_draw, page, widget, index); }
    void __fastcall TextHook(void* widgets, char* block, uint32_t kind)
    {
        if (drawn_page && block && !(kind & 0xFF)) {
            const auto& list = At<GameList<Command>>(drawn_page, 0x20); const uint8_t member = At<uint8_t>(drawn_page, 0x40);
            if (Sane(list) && drawn_row >= 0 && drawn_row < list.count && member < 8)
                if (char* row = Row(cs.abilities, list.items[drawn_row].names[0]); IsSummonCall(row))
                    if (const int32_t cost = CostFor(row, member); cost > 0) {
                        At<int32_t>(block, 0x20) = cost; At<uint8_t>(block, 0x24) = 1; At<int32_t>(block, 0x58) = cost <= MpOf(member); kind = 1;
                    }
        }
        row_text(widgets, block, kind);
    }
    using LimitFn = void(__fastcall*)(int32_t*, void*, void*, char*, uint8_t);
    LimitFn limit_damage = nullptr;
    void __fastcall LimitHook(int32_t* damage, void* attacker, void* target, char* hit, uint8_t flag)
    {
        const int32_t before = *damage;
        limit_damage(damage, attacker, target, hit, flag);
        if (before <= DamageLimit || *damage != DamageLimit || !settings.breakLimit || (hit && hit[8] == 1)) return;   // 1: MP damage
        char* b = attacker ? At<char*>(attacker, cs.offBattleObject) : nullptr; void* m = ManagerNow();
        const bool cutscene = m && At<uint8_t>(m, ms.f.ultimate) >= 5 && At<uint8_t>(m, ms.f.ultimate) <= 7;
        *damage = DamageAfter(before, *damage, (b && b[cs.offIsSummon]) || cutscene);
        if (settings.trace) LogF("damage: %d, cut to %d (%s)", before, *damage, cutscene ? "cut-scene" : b && b[cs.offIsSummon] ? "summon" : "not a summon");
    }
    Detour::Hook hook_open, hook_issue, hook_sgrey, hook_agrey, hook_sdraw, hook_adraw, hook_text, hook_limit;
    std::string StartCommands(uintptr_t base)
    {
        if (!slotted) return "the materia code was not found";
        if (std::string why = Sites::ResolveCommands(base, ss.at[Sites::SOwn], cs); !why.empty()) return why;
        if (cs.offBattleObject != ms.offBattleObject) return "the battle object is not one field";
        MakeNames();
        const struct { Detour::Hook& h; int at; const char* entry; size_t length; void* to; void** from; } hooks[] = {
            {hook_open, Sites::COpen, "40 55 41 57 48 8D 6C 24 B1", 9, (void*)&OpenHook, (void**)&ability_open},
            {hook_issue, Sites::CIssue, "48 8B C4 48 89 48 08", 7, (void*)&IssueHook, (void**)&issue},
            {hook_sgrey, Sites::CSummonGrey, "48 89 5C 24 10", 5, (void*)&SummonGreyHook, (void**)&summon_grey},
            {hook_agrey, Sites::CAbilityGrey, "40 53 57 41 57", 5, (void*)&AbilityGreyHook, (void**)&ability_grey},
            {hook_sdraw, Sites::CSummonDraw, "4C 8B DC 55 56", 5, (void*)&SummonDrawHook, (void**)&summon_draw},
            {hook_adraw, Sites::CAbilityDraw, "4C 8B DC 55 41 54", 6, (void*)&AbilityDrawHook, (void**)&ability_draw},
            {hook_text, Sites::CRowText, "4C 8B DC 55 53", 5, (void*)&TextHook, (void**)&row_text},
            {hook_limit, Sites::CLimit, "40 53 56 41 54", 5, (void*)&LimitHook, (void**)&limit_damage},
        };
        for (const auto& h : hooks) if (std::string why = Detour::Install(h.h, page, cs.at[h.at], h.entry, h.length, h.to, h.from); !why.empty()) return why;
        commanded = true;
        brain_at = cs.offBlackboard - 0x18;   // AIController: BrainComponent, PerceptionComponent, ActionsComp, Blackboard
        return "";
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
        engine = Sites::ResolveEngine(base);
        LogF("engine: RestartLogic slot 0x%x, SetActorHiddenInGame slot 0x%x, height reset +0x%llx (+0x%x), riders %s, fade +0x%llx (slot 0x%x, +0x%x)", engine.restartLogic, engine.setHidden, engine.resetHeight ? (unsigned long long)(engine.resetHeight - uintptr_t(GetModuleHandleW(nullptr))) : 0ull, engine.animator, engine.parts.attach ? "found" : "not found", engine.fade.set ? (unsigned long long)(engine.fade.set - uintptr_t(GetModuleHandleW(nullptr))) : 0ull, engine.fade.slot, engine.fade.value);
        std::string why = Sites::ResolveManager(base, ms);
        if (why.empty()) {
            manager.f = ms.f;
            why = Detour::Install(hook_tick, page, ms.tick, "40 57 48 83 EC 40", 6, (void*)&TickHook, (void**)&tick);
        }
        managed = why.empty();
        LogF("%s", managed ? Sites::DescribeManager(base, ms).c_str() : ("gauge settings and the summon bar are off: " + why).c_str());
        why = StartSlots(base);
        LogF("%s", why.empty() ? Sites::DescribeSlots(base, ss).c_str() : ("summon materia in normal slots are off: " + why).c_str());
        why = StartCommands(base);
        LogF("%s", why.empty() ? Sites::DescribeCommands(base, cs).c_str() : ("MP costs, Dismiss Summon, swaps, damage and pace are off: " + why).c_str());
        return "";
    }
    bool LoadSettings()   // false: the file could not be read
    {
        std::ifstream in(dir.parent_path() / "OGSummoningMechanics.ini");
        const std::string bad = in ? Load(in, settings) : "no OGSummoningMechanics.ini: the defaults";
        if (!bad.empty()) LogF("settings: not understood: %s", bad.c_str());
        LogF("settings: Enabled=%d AfterUltimate=%s SummonsInAnySlot=%d SummonFreely=%d SeveralSummons=%d NoStagger=%d SummonGauge=%d FasterMultiplier=%.1f RestoreBar=%d Trace=%d", settings.enabled.load(),
            settings.stay ? "Stay" : "Leave", settings.anySlot.load(), settings.freely.load(), settings.several.load(), settings.noStagger.load(), int(settings.gauge.load()), settings.faster.load(), settings.bar.load(), settings.trace.load());
        return bool(in) || in.eof();
    }
    // The keys of the settings window (settings_window.lua): the one that opens it, and left and right, which the game's own
    // key state may keep to itself while a window is open. Read off the game's threads, only while the game is in front.
    std::atomic<bool> menu_wanted{false};
    std::atomic<int> sideways{0};   // 1 left, 2 right
    bool InFront() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
    void WatchKeys()
    {
        static bool was = true;
        const auto down = [](int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; };
        const bool front = InFront();
        const uint32_t k = settings.menuKey;
        const bool now = front && down(int(k & 0xFF)) && down(VK_CONTROL) == ((k & 0x100) != 0) && down(VK_SHIFT) == ((k & 0x200) != 0) && down(VK_MENU) == ((k & 0x400) != 0);
        if (now && !was) menu_wanted = true;
        was = now;
        sideways = front ? (down(VK_LEFT) ? 1 : 0) | (down(VK_RIGHT) ? 2 : 0) : 0;
    }
    DWORD WINAPI WatchSettings(void*)   // off the game's threads
    {
        const std::filesystem::path p = dir.parent_path() / "OGSummoningMechanics.ini";
        std::error_code e; auto was = std::filesystem::last_write_time(p, e);
        for (;;) {
            for (int i = 0; i < 25; ++i) { Sleep(20); WatchKeys(); }
            const auto now = std::filesystem::last_write_time(p, e);
            if (!e && now != was && LoadSettings()) was = now;   // someone may still be writing it: again in half a second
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
    if (HANDLE t = CreateThread(nullptr, 0, WatchSettings, nullptr, 0, nullptr)) CloseHandle(t);
    return 0;
}
// A Lua C function with at least 7 arguments: how many of them it hands back is the answer (1 left, 2 right, 4 the settings
// key was pressed), so it needs nothing of Lua's own.
extern "C" __declspec(dllexport) int ogsm_keys(void*) { return OGSM::sideways.load() | (OGSM::menu_wanted.exchange(false) ? 4 : 0); }
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
