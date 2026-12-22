// Offline tests: the director against a fake game, and the patterns against real executables (arguments).
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
#include "../native/src/logic.hpp"
#include "../native/src/sites.hpp"
using namespace OGSM;
int bad = 0, n = 0;
#define CHECK(x) do { ++n; if (!(x)) { ++bad; std::printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
struct Fake {
    Summon s{0, 60, 1}; int orders = 0, returns = 0, ultimates = 0; uint8_t behavior = 2; bool hold = false, field = false;
    Summon Read(void*) { return s; } void SetTime(void*, float t) { s.time = t; } void SetState(void*, uint8_t v) { s.state = v; }
    void SetBehavior(void*, uint8_t b) { behavior = b; } void RequestReturn(void*) { s.state = 3; ++returns; } void AllowOrders() { orders = 1; }
    bool InBattle() { return true; } void Log(void*, const char*, float) {} void State(void*, uint8_t, uint8_t, float) {}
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
    Fake g; Director<Fake> d(g); float t = 0, stayed = 0; int c;
    for (; t < 200 && g.s.state != 4 && g.s.state != 6; t += 0.05f) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); if (g.ultimates && g.s.state == 0) stayed += 0.05f;
        if (stayed > 1 && stayed < 50) { CHECK(g.orders == 1); CHECK(g.behavior == 2); } }
    CHECK(g.ultimates == 1); CHECK(g.returns == 1); CHECK(std::fabs(stayed - 60) < 0.3f); CHECK(g.s.state == 4);
}
void Held() {
    Fake g; g.hold = true; Director<Fake> d(g); int c;
    for (int i = 0; i < 300; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }   // 15 s
    CHECK(g.ultimates == 0); CHECK(g.s.time > 40 && g.s.time < 50); CHECK(g.orders == 1);
    g.hold = false; for (int i = 0; i < 1200; ++i) { d.Before(&c, 0.05f); g.Update(0.05f); d.After(&c); }
    CHECK(g.ultimates == 1); CHECK(g.s.state == 6);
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
void Exe(const char* path) {
    std::ifstream f(path, std::ios::binary); std::vector<char> raw((std::istreambuf_iterator<char>(f)), {}); CHECK(raw.size() > 0x1000); if (raw.size() < 0x1000) return;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(raw.data() + reinterpret_cast<IMAGE_DOS_HEADER*>(raw.data())->e_lfanew);
    std::vector<char> img(nt->OptionalHeader.SizeOfImage); std::memcpy(img.data(), raw.data(), nt->OptionalHeader.SizeOfHeaders);
    auto* s = IMAGE_FIRST_SECTION(nt); for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) std::memcpy(img.data() + s[i].VirtualAddress, raw.data() + s[i].PointerToRawData, s[i].SizeOfRawData);
    Sites::Found r; const auto base = uintptr_t(img.data()); const std::string why = Sites::Resolve(base, r); CHECK(why.empty());
    std::printf("%s\n  %s\n", path, why.empty() ? Sites::Describe(base, r).c_str() : why.c_str());
}
int main(int a, char** v) { Cutscene(); Held(); Field(); NewAtSameAddress(); Off(); for (int i = 1; i < a; ++i) Exe(v[i]); std::printf("%d checks, %d failed\n", n, bad); return bad != 0; }
