// MP costs, damage past 9,999, and the Summon Abilities the mod adds: what is decided, apart from how the game is read.
#pragma once
#include <cstdint>
#include <iterator>
#include "settings.hpp"

namespace OGSM
{
    // The command that calls each summon, its cost at this game's scale, and what it cost in 1997. The first number is the
    // 1997 cost through the line fitted for our Rebirth mod (2.378 * m^0.544). Fat Chocobo, Carbuncle, Cactuar and Chocobo
    // Chick were not summons of their own then: they cost what Chocobo & Moogle does.
    struct SummonMp { const char* row; int32_t cost, original; };
    constexpr SummonMp SummonMps[] = {
        {"M_SMN_001_atk001_01", 10, 14},    // Chocobo & Moogle
        {"M_SMN_002_atk001_01", 10, 14},    // Fat Chocobo
        {"M_SMN_003_atk001_01", 16, 34},    // Ifrit
        {"M_SMN_004_atk001_01", 16, 32},    // Shiva
        {"M_SMN_005_atk001_01", 25, 78},    // Leviathan
        {"M_SMN_006_atk001_01", 29, 100},   // Bahamut
        {"M_SMN_007_atk001_01", 10, 14},    // Carbuncle
        {"M_SMN_008_atk001_01", 10, 14},    // Cactuar
        {"M_SMN_009_atk001_01", 10, 14},    // Chocobo Chick
        {"M_SMN_010_atk001_01", 18, 40},    // Ramuh
    };
    constexpr int SummonMpCount = int(std::size(SummonMps));
    inline int32_t CostOf(const SummonMp& s, MpCost m) { return m == MpCost::Off ? 0 : m == MpCost::Original ? s.original : s.cost; }

    // A row's MP field. A cost the game or another mod put there stays.
    struct MpField
    {
        bool seen = false; int32_t original = 0, put = 0;
        int32_t Value(int32_t now, int32_t cost)
        {
            if (!seen || (now != original && now != put)) { seen = true; original = now; }
            return put = cost && original == 0 ? cost : original;
        }
    };
    constexpr int32_t DamageLimit = 9999, DamageLimitHigh = 99999;
    inline int32_t DamageAfter(int32_t before, int32_t after, bool bySummon) { return bySummon && after == DamageLimit && before > DamageLimit ? (before < DamageLimitHigh ? before : DamageLimitHigh) : after; }

    // Another summon chosen while one is out: once that one is gone and the game allows a summon, the party member calls it.
    template <class G> class Swap
    {
    public:
        explicit Swap(G& g) : game(g) {}
        void Ask(uint8_t who, uint64_t what) { member = who; command = what; waited = 0; }
        void Tick(uint8_t mode, float dt)   // the manager's mode: 4 a summon can be called, 5 called, 0 the battle is over
        {
            if (!command) return;
            waited += dt;
            if (mode == 4 && game.CanSummon(member) && game.CanPay(member, command)) { const uint64_t c = command; command = 0; game.Call(member, c); game.Log("swap: called"); }
            else if (!mode || mode == 5 || mode == 10 || waited > 20) { command = 0; game.Log("swap: not called"); }
        }
        bool Asked() const { return command != 0; }
    private:
        G& game; uint8_t member = 0; uint64_t command = 0; float waited = 0;
    };

    struct Words { const wchar_t* name; const wchar_t* help; };
    inline Words DismissWords(const wchar_t* summonName, int length)   // a summon's own name, to tell the language
    {
        for (int i = 0; summonName && i < length; ++i) if (summonName[i] >= 0x3040 && summonName[i] <= 0x30FF)
            return {L"召喚獣を帰す", L"召喚獣を帰します。"};
        return {L"Dismiss Summon", L"Dismiss the summon."};
    }
}
