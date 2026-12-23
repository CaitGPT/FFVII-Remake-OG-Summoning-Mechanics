// Summon materia in normal slots: what the mod decides, apart from how the game is read.
//
// Remake lets any materia into a weapon or armour slot, and a summon materia there gives its stats and its command like any
// other. Four things know the summon slot alone: the materia screens, which offer summon materia for it only; the list of
// summons in the Commands menu; "the party member's summon", which the game's checks ask for; and the two "put it in"
// functions, which would leave one materia in two places.
#pragma once
#include <cstdint>

namespace OGSM
{
    constexpr int SocketsEach = 8, CarriedMax = 1 + 2 * SocketsEach;
    template <class T> struct GameList { T* items; int32_t count, max; };   // TArray
    template <class T> bool Sane(const GameList<T>& l) { return l.count >= 0 && l.count <= l.max && l.max <= 0x4000 && (l.items || !l.count); }

    // Adds `from` to `to`, each once. `grow(list)` makes room after the count went up.
    template <class Grow> int ListAlso(GameList<int32_t>& to, const GameList<int32_t>& from, Grow grow)
    {
        if (!Sane(to) || !Sane(from)) return 0;
        int added = 0;
        for (int32_t i = 0; i < from.count; ++i) {
            bool has = false;
            for (int32_t k = 0; k < to.count && !has; ++k) has = to.items[k] == from.items[i];
            if (has) continue;
            const int32_t at = to.count++;
            if (to.count > to.max) grow(to);
            to.items[at] = from.items[i];
            ++added;
        }
        return added;
    }
    // One command in the Commands menu's list.
    struct Command { int64_t count; int64_t a, b, c; uint64_t names[8]; };
    static_assert(sizeof(Command) == 0x60);
    struct Carried { const uint64_t* spec; uint64_t command; bool fits; };   // a summon materia a party member carries

    // The summons to list: all that fit this fight. None of them does: the game's own list stays, greyed.
    inline int Listed(const Carried* c, int n, uint64_t* out)
    {
        int k = 0;
        for (int i = 0; i < n; ++i) {
            bool twice = false;
            for (int j = 0; j < k; ++j) twice = twice || out[j] == c[i].command;
            if (c[i].fits && c[i].command && !twice) out[k++] = c[i].command;
        }
        return k;
    }
    // "The party member's summon": the first that fits, else the first; -1 for none.
    inline int OwnChoice(const Carried* c, int n)
    {
        for (int i = 0; i < n; ++i) if (c[i].fits) return i;
        return n > 0 ? 0 : -1;
    }
}
