// Offline tests: the director against a fake game, and the patterns against real executables (arguments).
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>
#include "../native/src/logic.hpp"
#include "../native/src/manager_sites.hpp"
#include "../native/src/slot_sites.hpp"
#include "../native/src/slots.hpp"
#include "../native/src/command_sites.hpp"
#include "../native/src/commands.hpp"
using namespace OGSM;
int bad = 0, n = 0;
#define CHECK(x) do { ++n; if (!(x)) { ++bad; std::printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
struct Fake {
    Summon s{0, 60, 1}; int orders = 0, returns = 0, ultimates = 0; uint8_t behavior = 2; bool hold = false, field = false;
    Summon Read(void*) { return s; } void SetTime(void*, float t) { s.time = t; } void SetState(void*, uint8_t v) { s.state = v; }
    void SetBehavior(void*, uint8_t b) { behavior = b; } void RequestReturn(void*) { s.state = 3; ++returns; } void AllowOrders() { orders = 1; }
    bool enemies = true, canStay = true; int restored = 0; bool EnemiesLeft() { return enemies; } bool CanStay() { return canStay; } void Restored(void*) { ++restored; } int shows = 0; void Show(void*) { ++shows; } bool Held(void*) { return hold; } void Log(void*, const char*, float) {} void State(void*, uint8_t, uint8_t, float) {}
    int playing = 0;
    void Update(float dt) {   // the game's Update, as read from its code
        switch (s.state) {
        case 0: s.time -= dt; if (s.time > 0) return; s.time = 0; orders = 0; if (hold) return; behavior = 6; if (field) { playing = 5; return; } s.state = 1; ++ultimates; return;
        case 1: s.state = 2; playing = 5; return;
        case 2: if (--playing <= 0) { orders = 1; s.state = 5; } return;
        case 3: s.state = 4; return;
        case 5: s.state = 6; return; } }
};
void Cutscene() {
    Fake g; Director<Fake> d(g); float t = 0, stayed = 0; int c; d.Before(&c, 0.05f); CHECK(d.Waiting(&c));
    for (; t < 200 && g.s.state != 4 && g.s.state != 6; t += 0.05f) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); if (g.ultimates && g.s.state == 0) stayed += 0.05f;
        if (stayed > 1 && stayed < 50) { CHECK(!d.Waiting(&c)); CHECK(g.orders == 1); CHECK(g.behavior == 2); } }
    CHECK(g.ultimates == 1); CHECK(g.returns == 1); CHECK(std::fabs(stayed - 60) < 0.3f); CHECK(g.s.state == 4);
}
void Held() {
    Fake g; g.hold = true; Director<Fake> d(g); int c;
    for (int i = 0; i < 300; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }   // 15 s
    CHECK(g.ultimates == 0); CHECK(g.s.time > 40 && g.s.time < 50); CHECK(g.orders == 1);
    for (int i = 0; i < 1000; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }   // 65 s: at the end, its last one
    g.hold = false; for (int i = 0; i < 400; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }
    CHECK(g.ultimates == 1); CHECK(g.s.state == 6);
}
void Busy() {   // a busy party: as long as it takes
    Fake g; g.hold = true; Director<Fake> d(g); int c; for (int i = 0; i < 500; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); } CHECK(!g.ultimates);
    CHECK(std::fabs(g.s.time - 35) < 0.3f); CHECK(g.orders == 1);   // it fights meanwhile
    g.hold = false; for (int i = 0; i < 3; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); } CHECK(g.ultimates == 1);
}
void HeldForEver() {
    Fake g; g.hold = true; Director<Fake> d(g); int c, i = 0; for (; i < 4000 && g.s.state == 0; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }
    CHECK(!g.ultimates && g.returns == 1); CHECK(std::fabs(i * 0.05f - 90) < 1.5f);
}
void Field() {
    Fake g; g.field = true; Director<Fake> d(g); int c; d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c);
    CHECK(d.Removing(&c)); CHECK(g.s.state == 0 && g.s.time == 60 && g.orders == 1); CHECK(!d.Removing(&c));
}
void NewAtSameAddress() {
    Fake g; Director<Fake> d(g); int c; for (int i = 0; i < 20; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }
    CHECK(g.ultimates == 1); g.s = {0, 60, 2}; for (int i = 0; i < 20; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); } CHECK(g.ultimates == 2);
}
void Off() { Fake g; Director<Fake> d(g); d.enabled = false; int c; d.Before(&c, 0.05f); g.Update(0.05f); CHECK(g.s.time > 59 && !g.ultimates); }
void LastEnemy() {   // the ultimate ends the battle: the game removes the summon
    Fake g; Director<Fake> d(g); int c; for (int i = 0; i < 3; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }
    g.canStay = false; for (int i = 0; i < 40; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); } CHECK(g.s.state == 6 && !g.restored);
}
void Leave() { Fake g; Director<Fake> d(g); d.stay = false; int c; for (int i = 0; i < 40; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); } CHECK(g.s.state == 6 && g.ultimates == 1 && !g.restored); }
void NoEnemyYet() {   // between waves it waits with its full time
    Fake g; g.enemies = false; Director<Fake> d(g); int c; for (int i = 0; i < 600; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }
    CHECK(!g.ultimates && g.s.time > 59); g.enemies = true; for (int i = 0; i < 5; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); } CHECK(g.ultimates == 1);
}
// The summon manager, as read from the game's code.
struct FakeCalls {
    char* m = nullptr; ManagerFields f; bool alive = false, widget = true; int hides = 0, triggers = 0, shows = 0, marks = 0;
    template <class T> T& A(uint32_t o) { return *reinterpret_cast<T*>(m + o); }
    bool Alive(void*, uint32_t) { return alive; } void HideBar(void*) { ++hides; } void HideGauge(void*) {} bool ShowBar(void*) { if (widget) ++shows; return widget; }
    void Trigger(void*, uint8_t k) { CHECK(k == 5); if (A<uint8_t>(f.gauge) == 3) { A<uint8_t>(f.gauge) = 4; ++triggers; } }
    void ClearCourseMark() { ++marks; } void Log(const char*) {} void Trace(const uint8_t*, int, int, float, int, int) {}
};
struct World {
    char mem[0x400]{}; FakeCalls c; Settings s; Manager<FakeCalls> mgr{c, s}; int ended = 0;
    World() { ManagerFields& f = c.f; f.mode = 0x2B0; f.gauge = 0x2C0; f.bar = 0x2F0; f.leave = 0x300; f.ultimate = 0x310; f.wait = 0x3DC; f.ready = 0x328; f.calls = 0x324; f.max = 0x320; f.savedCalls = 0x80; f.out = 0x330; f.barFlag = 0x3D9; c.m = mem; mgr.f = f;
        U(f.mode) = 2; I(f.max) = 1; I(f.needed()) = 200; }
    uint8_t& U(uint32_t o) { return c.A<uint8_t>(o); } int32_t& I(uint32_t o) { return c.A<int32_t>(o); } float& R(uint32_t o) { return c.A<float>(o); }
    void Game(float dt) {
        const auto& f = c.f;
        switch (U(f.mode)) {
        case 1: U(f.mode) = 2; [[fallthrough]];
        case 2: U(f.gauge) = 1; R(f.count()) = 0; I(f.points()) = 0; U(f.leave) = 0; R(f.wait) = 3; U(f.mode) = 3; [[fallthrough]];
        case 3: if (U(f.gauge) < 3) ++U(f.gauge); else if (U(f.gauge) == 4) U(f.gauge) = 5; else if (U(f.gauge) == 5) { R(f.count()) += 10 * dt; I(f.points()) = int(R(f.count())); if (I(f.points()) >= I(f.needed())) { U(f.gauge) = 6; R(f.ready) = 600; U(f.mode) = 4; } } break;
        case 4: R(f.ready) -= dt; if (R(f.ready) <= 0) { ++ended; U(f.mode) = 0; } break;
        case 6: if (U(f.ultimate) == 8) { U(f.mode) = 7; U(f.leave) = 2; } break;
        case 7: if (U(f.leave) == 3) U(f.mode) = 8; break;
        case 8: R(f.wait) -= dt; if (R(f.wait) <= 0) U(f.mode) = I(f.calls) >= I(f.max) ? 10 : 1; break; }
    }
    void Run(float t) { for (; t > 0; t -= 0.05f) { mgr.Before(mem, 0.05f); Game(0.05f); mgr.After(mem, 0.05f); } }
    float Until(uint8_t mode, float limit) { float t = 0; while (t < limit && U(c.f.mode) != mode) { Run(0.04f); t += 0.05f; } return t; }
    void Call() { ++I(c.f.calls); R(c.f.wait) = 3; U(c.f.mode) = 6; U(c.f.ultimate) = 4; c.alive = true; }
    void Gone() { c.alive = false; U(c.f.leave) = 3; }
};
void ManagerTests() {
    { World w; w.Run(30); CHECK(w.U(0x2B0) == 3 && w.U(0x2C0) == 3 && !w.c.triggers); w.U(0x2C0) = 4; CHECK(std::fabs(w.Until(4, 60) - 20) < 0.5f); }          // unmodded
    { World w; w.s.noStagger = true; CHECK(std::fabs(w.Until(4, 60) - 20.6f) < 0.8f); CHECK(w.c.triggers == 1); }
    { World w; w.s.gauge = Gauge::Faster; w.U(0x2B0) = 3; w.U(0x2C0) = 4; const float t = w.Until(4, 60); CHECK(std::fabs(t - 6.7f) < 0.5f); }
    { World w; w.s.gauge = Gauge::AtOnce; w.U(0x2B0) = 3; w.U(0x2C0) = 4; CHECK(w.Until(4, 60) < 0.3f); }
    { World w; w.s.freely = true; CHECK(w.Until(4, 60) < 1.5f); w.Run(700); CHECK(w.U(0x2B0) == 4 && !w.ended); w.Call(); w.Run(1); w.U(0x310) = 8; w.mgr.wantBar = true; w.Run(1); CHECK(w.c.shows == 1 && !w.c.hides);
      w.Gone(); CHECK(w.Until(4, 60) < 1.5f); CHECK(w.c.hides == 1); }
    { World w; w.s.several = true; w.U(0x2C0) = 0; w.Call(); w.Run(1); w.U(0x310) = 8; w.Run(1); w.Gone(); const float t = w.Until(3, 60); CHECK(t > 2.5f && t < 3.5f); }
    { World w; w.Call(); w.Run(1); w.U(0x310) = 8; w.Run(1); w.Gone(); CHECK(w.Until(10, 60) < 3.5f); w.Run(60); CHECK(w.U(0x2B0) == 10); }                       // one summon a fight
    { World w; w.s.several = true; w.U(0x2B0) = 4; w.R(0x328) = 1; w.Run(2); CHECK(!w.ended && w.U(0x2B0) == 3); }                                              // not called in time
    { World w; w.s.several = true; w.Call(); w.Run(1); w.Gone(); w.U(0x300) = 3; CHECK(w.Until(3, 60) < 4); }                                                   // left with no ultimate
    { World w; w.Call(); w.U(0x2F0) = 3; w.mgr.wantBar = true; w.Run(1); CHECK(!w.c.shows); w.U(0x2F0) = 4; w.Run(1); CHECK(w.c.shows == 1 && !w.c.hides && w.U(0x2F0) == 3);   // an ultimate on the field, one summon a fight
      w.Gone(); CHECK(w.Until(10, 60) < 3.5f); CHECK(w.c.hides); w.Run(60); CHECK(w.U(0x2B0) == 10); }
    { World w; w.s.freely = true; w.I(0x320) = 0; w.U(0x2B0) = 0; w.Run(60); CHECK(w.U(0x2B0) == 0); }                                                           // a fight without summons
    { World w; w.c.widget = false; w.Call(); w.U(0x310) = 8; w.Run(1); w.mgr.wantBar = true; w.Run(1); CHECK(!w.c.shows); w.c.widget = true; w.Run(1); CHECK(w.c.shows == 1); w.U(0x2B0) = 0; w.Run(1); CHECK(w.c.hides == 1); }
}
void SlotTests() {
    int32_t room[8] = {5, 7}, more[3] = {7, 9, 11}; GameList<int32_t> all{room, 2, 2}, summons{more, 3, 4}; int grown = 0;
    CHECK(ListAlso(all, summons, [&](GameList<int32_t>& l) { ++grown; l.max = 8; }) == 2); CHECK(all.count == 4 && room[2] == 9 && room[3] == 11 && grown == 1);
    CHECK(ListAlso(all, summons, [](GameList<int32_t>&) {}) == 0);
    const uint64_t s1 = 1, s2 = 2; uint64_t out[CarriedMax];
    const Carried c[] = {{&s1, 10, false}, {&s2, 20, true}, {&s2, 20, true}, {&s1, 30, true}};
    CHECK(Listed(c, 4, out) == 2 && out[0] == 20 && out[1] == 30); CHECK(OwnChoice(c, 4) == 1); CHECK(OwnChoice(c, 1) == 0); CHECK(Listed(c, 1, out) == 0); CHECK(OwnChoice(c, 0) == -1);
}
struct SwapFake { bool can = false, pay = true; int called = 0; bool CanSummon(uint8_t) { return can; } bool CanPay(uint8_t, uint64_t) { return pay; } void Call(uint8_t m, uint64_t c) { CHECK(m == 2 && c == 77); ++called; } void Log(const char*) {} };
void CommandTests() {
    MpField f; CHECK(f.Value(0, 16) == 16); CHECK(f.Value(16, 16) == 16); CHECK(f.Value(16, 34) == 34); CHECK(f.Value(34, 0) == 0); CHECK(f.Value(0, 16) == 16); CHECK(f.Value(5, 16) == 5);   // another mod's 5 stays
    CHECK(DamageAfter(50000, 9999, true) == 50000 && DamageAfter(500000, 9999, true) == 99999 && DamageAfter(50000, 9999, false) == 9999 && DamageAfter(80, 80, true) == 80);
    SwapFake g; Swap<SwapFake> s(g); s.Ask(2, 77); s.Tick(7, 1); s.Tick(8, 1); s.Tick(4, 1); CHECK(!g.called); g.can = true; s.Tick(4, 1); CHECK(g.called == 1 && !s.Asked());
    s.Ask(2, 77); s.Tick(0, 1); CHECK(!s.Asked()); s.Ask(2, 77); g.pay = false; for (int i = 0; i < 25; ++i) s.Tick(4, 1); CHECK(!s.Asked() && g.called == 1);
    CHECK(DismissWords(L"Ifrit", 6).name[0] == L'D'); CHECK(DismissWords(L"\u30A4\u30D5\u30EA\u30FC\u30C8", 6).name[0] == L'\u53EC');
    Fake k; Director<Fake> d(k); int c; const auto go = [&](int n) { auto r = Director<Fake>::Go::None; for (int i = 0; i < n; ++i) { d.Before(&c, 0.05f); k.Update(0.05f); d.After(&c); const auto w = d.Going(&c); if (w != Director<Fake>::Go::None) r = w; } return r; };
    d.asked = Director<Fake>::Go::Return; CHECK(go(3) == Director<Fake>::Go::None && k.ultimates == 1); CHECK(go(20) == Director<Fake>::Go::Return && k.returns == 1 && k.s.state >= 3);   // waits for the ultimate's end
}
void SettingsTests() {
    std::istringstream in("\xEF\xBB\xBF; x\n[a]\nEnabled = 0\r\nAfterUltimate=Leave\nSummonGauge=AtOnce\nFasterMultiplier=5\nNoStagger=2\nWhat=1\n"); Settings s; const std::string named = Load(in, s);
    CHECK(!s.enabled && !s.stay && s.gauge == Gauge::AtOnce && s.faster == 5 && !s.noStagger); CHECK(named == "NoStagger=2, What=1");
    std::istringstream words("[Summons]\r\nEnabled=false\r\nSummonFreely=true ; a note\r\nNoStagger=yes\r\nSummonGauge=At once\r\nMPCost=1997 costs # note\r\n"); Settings w; CHECK(Load(words, w).empty()); CHECK(!w.enabled && w.freely && w.noStagger && w.gauge == Gauge::AtOnce && w.mp == MpCost::Original);
    CHECK(Pack(ParseChord("ctrl+shift+s")) == (0x300u | 'S')); CHECK(ParseChord("f8").key == 0x77); CHECK(!ParseChord("ctrl").key && !ParseChord("a+b").key && !ParseChord("fx").key);
    std::ifstream f("package/End/Binaries/Win64/ue4ss/Mods/OGSummoningMechanics/OGSummoningMechanics.ini"); Settings d; CHECK(bool(f)); CHECK(Load(f, d).empty()); CHECK(d.enabled && d.stay && !d.freely && d.gauge == Gauge::Normal && d.bar && !d.trace);
}
void Exe(const char* path) {
    std::ifstream f(path, std::ios::binary); std::vector<char> raw((std::istreambuf_iterator<char>(f)), {}); CHECK(raw.size() > 0x1000); if (raw.size() < 0x1000) return;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(raw.data() + reinterpret_cast<IMAGE_DOS_HEADER*>(raw.data())->e_lfanew);
    std::vector<char> img(nt->OptionalHeader.SizeOfImage); std::memcpy(img.data(), raw.data(), nt->OptionalHeader.SizeOfHeaders);
    auto* s = IMAGE_FIRST_SECTION(nt); for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) std::memcpy(img.data() + s[i].VirtualAddress, raw.data() + s[i].PointerToRawData, s[i].SizeOfRawData);
    Sites::Found r; const auto base = uintptr_t(img.data()); const std::string why = Sites::Resolve(base, r); CHECK(why.empty());
    std::printf("%s\n  %s\n", path, why.empty() ? Sites::Describe(base, r).c_str() : why.c_str());
    const Sites::EngineSlots e = Sites::ResolveEngine(base); CHECK(e.restartLogic == 0x3f0 && e.setHidden == 0x2c0); CHECK(e.animator == 0x810 && e.resetHeight - base > 0x700000 && e.resetHeight - base < 0x800000); CHECK(e.parts.root == 0x160 && e.parts.parent == 0x108 && e.parts.socket == 0x110 && e.parts.children == 0x118 && e.parts.owner == 0xE0 && e.parts.attach - base > 0x2e00000 && e.parts.attach - base < 0x2f00000); CHECK(e.fade.set > base && e.fade.slot == 0x8a8 && e.fade.value == 0x8fc); std::printf("  engine 0x%x 0x%x height +0x%llx attach +0x%llx\n", e.restartLogic, e.setHidden, (unsigned long long)(e.resetHeight - base), (unsigned long long)(e.parts.attach - base));
    Sites::ManagerFound m; const std::string w2 = Sites::ResolveManager(base, m); CHECK(w2.empty()); std::printf("  %s\n", w2.empty() ? Sites::DescribeManager(base, m).c_str() : w2.c_str());
    Sites::SlotFound k; const std::string w3 = Sites::ResolveSlots(base, k); CHECK(w3.empty()); std::printf("  %s\n", w3.empty() ? Sites::DescribeSlots(base, k).c_str() : w3.c_str());
    Sites::CommandFound q; const std::string w4 = Sites::ResolveCommands(base, k.at[Sites::SOwn], q); CHECK(w4.empty()); std::printf("  %s\n", w4.empty() ? Sites::DescribeCommands(base, q).c_str() : w4.c_str());
}
int main(int a, char** v) { Cutscene(); Held(); Busy(); HeldForEver(); Field(); NewAtSameAddress(); Off(); LastEnemy(); Leave(); NoEnemyYet(); ManagerTests(); SlotTests(); CommandTests(); SettingsTests(); for (int i = 1; i < a; ++i) Exe(v[i]); std::printf("%d checks, %d failed\n", n, bad); return bad != 0; }
