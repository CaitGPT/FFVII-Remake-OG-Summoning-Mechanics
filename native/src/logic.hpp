// What the mod does with each summon, apart from the game (Game is the real one in dllmain.cpp, a fake in the tests).
#pragma once
#include <cstdint>
#include <map>

namespace OGSM
{
    namespace State { enum : uint8_t { Fighting = 0, UltimateStart = 1, UltimatePlaying = 2, SentAway = 3, Leaving = 4, Remove = 5, Gone = 6 }; }
    namespace Behavior { enum : uint8_t { BattleLoop = 2, DoNothing = 7 }; }

    struct Summon { uint8_t state; float time; uint64_t id; };   // id: tells a new object at an old address apart

    template <class Game> class Director
    {
    public:
        enum class Phase { Arrived, Ultimate, After, Leaving, Vanilla };
        struct Record { uint64_t id = 0; Phase phase = Phase::Arrived; float time = 0, spent = 0, show = 0, ended = 0; bool gaveUp = false; uint8_t last = 0; };
        explicit Director(Game& g) : game(g) {}
        bool enabled = true, stay = true;

        // Before the game's own Update of this summon.
        void Before(void* c, float dt)
        {
            const Summon s = game.Read(c);
            auto it = records.find(c);
            if (it == records.end() || it->second.id != s.id) {
                if (records.size() > 32) records.clear();
                Record r; r.id = s.id; r.time = s.time; r.last = s.state;
                if (!enabled || s.state != State::Fighting || s.time <= 0) r.phase = Phase::Vanilla;
                it = records.insert_or_assign(c, r).first;
                game.Log(c, r.phase == Phase::Vanilla ? "seen; left to the game" : "arrived; ultimate first", r.time);
            }
            Record& r = it->second;
            switch (r.phase) {
            case Phase::Arrived:
                if (s.state != State::Fighting) break;
                if (!game.EnemiesLeft()) { game.SetTime(c, r.time); break; }   // at 0 with no enemy the game ends all summoning
                r.spent += dt;
                if (r.spent > r.time - 1) {   // the game didn't let it start all this time: at the end, as unmodded
                    r.phase = Phase::Vanilla; r.gaveUp = true;
                    game.SetTime(c, r.time > r.spent ? r.time - r.spent : 0.1f);
                    game.AllowOrders();
                    game.Log(c, "the game held the ultimate all its stay; at the end, then", r.spent);
                } else game.SetTime(c, 0);
                break;
            case Phase::Ultimate:
                if (s.state == State::Remove && !(stay && game.CanStay())) { r.phase = Phase::Leaving; game.Log(c, "ultimate over; it leaves", s.time); }
                else if (s.state == State::Remove) Restore(c, r, "ultimate over; back to fighting");
                break;
            case Phase::After:
                if (s.state != State::Fighting) { r.phase = Phase::Leaving; break; }
                if (r.show > 0) { r.show -= dt; game.Show(c); }   // the game hides it once more after the cut-scene
                if (s.time <= dt + 0.02f) {
                    r.phase = Phase::Leaving;
                    game.SetTime(c, 0.01f);
                    game.RequestReturn(c);
                    game.Log(c, "its time ran out; it leaves (no second ultimate)", s.time);
                }
                break;
            case Phase::Vanilla:   // the game can hold the ultimate at the end too: the summon would stand there, and no other could come
                if (!r.gaveUp || s.state != State::Fighting || s.time > 0) { r.ended = 0; break; }
                r.ended += dt;
                if (r.ended < LastWait) break;
                r.phase = Phase::Leaving;
                game.SetTime(c, 0.01f);
                game.RequestReturn(c);
                game.Log(c, "the game held its last ultimate too long; it leaves", r.ended);
                break;
            default: break;
            }
        }
        static constexpr float Quiet = 2;
        static constexpr float LastWait = 30;   // longer than any ultimate on the field takes
        // After it.
        void After(void* c)
        {
            auto it = records.find(c);
            if (it == records.end()) return;
            Record& r = it->second;
            const Summon s = game.Read(c);
            if (s.state != r.last) { game.State(c, r.last, s.state, s.time); r.last = s.state; }
            if (r.phase == Phase::Arrived && s.state == State::UltimateStart) { r.phase = Phase::Ultimate; game.Log(c, "ultimate started", r.spent); }
            if (r.phase == Phase::Arrived && s.state == State::Fighting) {
                // A summon left at 0 has an empty bar, does nothing and takes no orders. That is best while the wait is short:
                // an attack of its own would make it longer. After Quiet, 0 is only for the game's look at it.
                const bool held = game.Held(c);
                if (r.spent <= Quiet) return;
                if (held) game.AllowOrders();
                game.SetTime(c, r.time - r.spent > 1 ? r.time - r.spent : 1);
            }
        }
        // Back from its ultimate, and fighting.
        bool IsBack(void* c) const { auto it = records.find(c); return it != records.end() && it->second.phase == Phase::After; }
        // Its ultimate is still to come or playing (the attack pace starts after it: more attacks would hold it back).
        bool Waiting(void* c) const { auto it = records.find(c); return it != records.end() && (it->second.phase == Phase::Arrived || it->second.phase == Phase::Ultimate); }
        enum class Go { None, Return, Remove };
        Go asked = Go::None;   // Dismiss Summon, or a swap
        // After After(): what to do with this summon now. Remove: the caller removes it, and must not touch it afterwards.
        Go Going(void* c)
        {
            auto it = records.find(c);
            if (asked == Go::None || it == records.end()) return Go::None;
            Record& r = it->second;
            if (game.Read(c).state != State::Fighting || r.phase == Phase::Arrived || r.phase == Phase::Ultimate) return Go::None;
            const Go now = asked; asked = Go::None; r.phase = Phase::Leaving;
            game.Log(c, now == Go::Return ? "dismissed" : "leaves for another summon", 0);
            if (now == Go::Return) { game.SetTime(c, 0.01f); game.RequestReturn(c); }
            return now;
        }
        // The game removes the summon now. True: not yet, it goes back to fighting (an ultimate on the field has ended).
        bool Removing(void* c)
        {
            auto it = records.find(c);
            if (it == records.end()) return false;
            Record& r = it->second;
            const Summon s = game.Read(c);
            if (r.id != s.id || s.state != State::Fighting || r.phase != Phase::Arrived || !stay || !game.CanStay()) return false;
            Restore(c, r, "ultimate on the field over; back to fighting");
            return true;
        }

    private:
        void Restore(void* c, Record& r, const char* why)
        {
            game.SetState(c, State::Fighting);
            game.SetTime(c, r.time);
            game.SetBehavior(c, Behavior::BattleLoop);
            game.AllowOrders();
            r.phase = Phase::After;
            r.show = 4;   // the drop from where the cut-scene ended can take 3 s
            game.Restored(c);
            game.Log(c, why, r.time);
        }
        Game& game;
        std::map<void*, Record> records;
    };
}
