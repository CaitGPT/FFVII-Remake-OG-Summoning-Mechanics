// The summon manager (one object for the whole game): its gauge, whether another summon can be called, and the HUD's
// summon bar. Runs around the manager's own tick. Offsets come from manager_sites.hpp; Calls is the game, or a fake.
//   mode: 0 off, 1-2 start, 3 gauge, 4 a summon can be called, 5 called, 6 out, 7 leaving, 8 wait, then 1 or 10 (used up)
//   gauge: 1-2 start (2 waits for damage), 3 waits for a trigger such as a stagger, 4 started, 5 counts, 6 full
#pragma once
#include <cstdint>
#include "settings.hpp"

namespace OGSM
{
    struct ManagerFields   // from the manager's start; "last" fields are the byte after
    {
        uint32_t mode = 0, gauge = 0, bar = 0, leave = 0, ultimate = 0, ready = 0, wait = 0, calls = 0, max = 0, savedCalls = 0, out = 0, barFlag = 0;
        uint32_t points() const { return gauge + 4; } uint32_t needed() const { return gauge + 8; } uint32_t count() const { return gauge + 16; }
    };
    template <class Calls> class Manager
    {
    public:
        Manager(Calls& c, Settings& s) : game(c), set(s) {}
        ManagerFields f;
        bool wantBar = false;   // set when a summon goes back to fighting

        template <class T> T& At(void* m, uint32_t off) { return *reinterpret_cast<T*>(static_cast<char*>(m) + off); }
        bool Several() const { return set.several || set.freely; }
        bool NoStagger() const { return set.noStagger || set.freely; }

        void Before(void* m, float dt)
        {
            uint8_t& mode = At<uint8_t>(m, f.mode);
            const Gauge g = set.freely ? Gauge::AtOnce : set.gauge.load();
            if (mode == 3 && At<uint8_t>(m, f.gauge) == 5 && g == Gauge::AtOnce) At<float>(m, f.count()) = float(At<int32_t>(m, f.needed()));
            if (mode != 4) readyFull = 0;
            else {
                float& ready = At<float>(m, f.ready);
                if (ready > readyFull) readyFull = ready;
                if (set.freely) ready = readyFull;
                else if (set.several && ready <= dt && At<int32_t>(m, f.max) > 0) {   // not called in time: the gauge starts again
                    game.HideGauge(m); ready = 0; Switch(m, 1); game.Log("a summon was not called in time: the gauge starts again");
                }
            }
            if (mode == 8 && Several() && At<int32_t>(m, f.max) > 0) {
                At<uint8_t>(m, f.ultimate) = 0;
                if (set.freely) At<float>(m, f.wait) = 0;
            }
            if (mode == 10 && Several() && At<int32_t>(m, f.max) > 0) { At<uint8_t>(m, f.ultimate) = 0; Switch(m, 1); game.Log("another summon: the gauge starts again"); }
            // Sent away before any ultimate: the game would wait for that ultimate for ever.
            if (mode == 6 && At<uint8_t>(m, f.leave) == 3 && !game.Alive(m, f.out)) {
                game.HideBar(m); Switch(m, 7); game.Log("the summon left without an ultimate: the manager moves on");
            }
        }
        void After(void* m, float dt)
        {
            const uint8_t mode = At<uint8_t>(m, f.mode);
            const uint8_t state = At<uint8_t>(m, f.gauge);
            Report(m, mode, state);
            if (mode == 3 && state == 5 && !set.freely && set.gauge == Gauge::Faster) {   // the game counts afresh from "count" each frame, unless paused
                int32_t& points = At<int32_t>(m, f.points());
                const int32_t needed = At<int32_t>(m, f.needed());
                if (points != written) {
                    const float more = float(points) * set.faster;
                    written = points = more >= float(needed) ? needed : int32_t(more);
                    if (points >= needed) At<float>(m, f.count()) = float(needed);
                }
            } else written = -1;
            if (Several() && mode && At<int32_t>(m, f.max) > 0) { At<int32_t>(m, f.calls) = 0; At<int32_t>(m, f.savedCalls) = 0; game.ClearCourseMark(); }
            if (mode == 3 && NoStagger() && state >= 1 && state <= 3) {
                if ((since += dt) >= 0.5f) {
                    since = 0;
                    if (state == 2) { At<uint8_t>(m, f.gauge + 1) = 2; At<uint8_t>(m, f.gauge) = 3; }
                    if (state >= 2) game.Trigger(m, 5);
                }
            } else since = 0;
            Bar(m, mode);
        }

    private:
        void Switch(void* m, uint8_t to) { At<uint8_t>(m, f.mode + 1) = At<uint8_t>(m, f.mode); At<uint8_t>(m, f.mode) = to; }
        void Bar(void* m, uint8_t mode)
        {
            // 7: back from an ultimate with a cut-scene. 6: from one on the field; there bar state 4 hides the bar every frame,
            // and 3 is "shown", which the game leaves by itself when the summon goes.
            uint8_t& bar = At<uint8_t>(m, f.bar);
            const bool field = mode == 6 && (shown || bar == 4);
            const bool out = (field || (mode == 7 && At<uint8_t>(m, f.leave) == 2)) && game.Alive(m, f.out);
            if (wantBar && (!set.bar || !mode || mode > 7)) wantBar = false;
            if (wantBar && out && game.ShowBar(m)) { if (field) bar = 3; wantBar = false; shown = true; game.Log("the summon bar is shown again"); }
            if (shown && !out) { shown = false; game.HideBar(m); game.Log("the summon bar is hidden"); }
        }
        void Report(void* m, uint8_t mode, uint8_t state)
        {
            const uint8_t now[5] = {mode, state, At<uint8_t>(m, f.bar), At<uint8_t>(m, f.leave), At<uint8_t>(m, f.ultimate)};
            bool same = true; for (int i = 0; i < 5; ++i) { same = same && now[i] == seen[i]; seen[i] = now[i]; }
            if (!same && set.trace) game.Trace(now, At<int32_t>(m, f.points()), At<int32_t>(m, f.needed()), At<float>(m, f.ready), At<int32_t>(m, f.calls), At<int32_t>(m, f.max));
        }
        Calls& game;
        Settings& set;
        bool shown = false;
        int32_t written = -1;
        float since = 0, readyFull = 0;
        uint8_t seen[5]{};
    };
}
