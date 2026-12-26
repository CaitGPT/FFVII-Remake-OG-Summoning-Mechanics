// The settings file, OGSummoningMechanics.ini in the mod's folder: read at the start and again when it changes.
#pragma once
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <istream>
#include <string>

namespace OGSM
{
    enum class Gauge : int { Normal, Faster, AtOnce };
    enum class MpCost : int { Off, On, Original };
    enum class Pace : int { Normal, Fast, Fastest };
    struct Settings
    {
        std::atomic<bool> enabled{true}, stay{true}, freely{false}, several{false}, noStagger{false}, anySlot{true}, dismiss{true}, breakLimit{false}, bar{true}, trace{false};
        std::atomic<Gauge> gauge{Gauge::Normal};
        std::atomic<MpCost> mp{MpCost::On};
        std::atomic<Pace> pace{Pace::Normal};
        std::atomic<float> faster{3};
        std::atomic<uint32_t> menuKey{0x300u | 'S'};   // Pack(Chord)
    };
    inline std::string Trim(std::string s)
    {
        while (!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back();
        size_t i = 0; while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
        return s.substr(i);
    }
    inline std::string Lower(std::string s) { for (char& c : s) c = char(std::tolower((unsigned char)c)); return s; }
    // The key that opens the settings window: "Ctrl+Shift+S", "F8". key 0: not understood.
    struct Chord { int key = 0; bool ctrl = false, shift = false, alt = false; };
    inline Chord ParseChord(const std::string& text)   // `text` in lower case
    {
        Chord c; std::string part; int keys = 0;
        for (size_t i = 0; i <= text.size(); ++i) {
            if (i < text.size() && text[i] != '+') { if (text[i] != ' ') part += text[i]; continue; }
            if (part == "ctrl") c.ctrl = true; else if (part == "shift") c.shift = true; else if (part == "alt") c.alt = true;
            else {
                ++keys;
                if (part.size() == 1 && std::isalnum((unsigned char)part[0])) c.key = std::toupper((unsigned char)part[0]);
                else if (part.size() > 1 && part[0] == 'f') { const int n = std::atoi(part.c_str() + 1); if (n >= 1 && n <= 12) c.key = 0x70 + n - 1; }
                else if (part == "insert") c.key = 0x2D; else if (part == "home") c.key = 0x24; else if (part == "end") c.key = 0x23;
            }
            part.clear();
        }
        return keys == 1 && c.key ? c : Chord{};
    }
    inline uint32_t Pack(const Chord& c) { return uint32_t(c.key) | (c.ctrl ? 0x100u : 0) | (c.shift ? 0x200u : 0) | (c.alt ? 0x400u : 0); }
    // Unknown names and bad values are left out, each named in the result.
    inline std::string Load(std::istream& in, Settings& s)
    {
        std::string line, bad;
        while (std::getline(in, line)) {
            if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);
            line = Trim(line);
            if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
            const size_t eq = line.find('=');
            const std::string k = Lower(Trim(line.substr(0, eq))), v = eq == std::string::npos ? "" : Lower(Trim(line.substr(eq + 1, line.find_first_of(";#", eq + 1) - eq - 1)));   // a note may follow
            const auto flag = [&](std::atomic<bool>& to) { if (v == "1" || v == "on" || v == "true" || v == "yes") to = true; else if (v == "0" || v == "off" || v == "false" || v == "no") to = false; else return false; return true; };
            const auto number = [&](std::atomic<float>& to, float lo, float hi) { char* e; const float f = std::strtof(v.c_str(), &e); if (v.empty() || *e || !(f >= lo && f <= hi)) return false; to = f; return true; };
            bool ok = false;
            if (k == "enabled") ok = flag(s.enabled);
            else if (k == "afterultimate") { ok = v == "stay" || v == "leave"; if (ok) s.stay = v == "stay"; }
            else if (k == "summonfreely") ok = flag(s.freely);
            else if (k == "severalsummons") ok = flag(s.several);
            else if (k == "nostagger") ok = flag(s.noStagger);
            else if (k == "summongauge") { ok = true; if (v == "normal") s.gauge = Gauge::Normal; else if (v == "faster") s.gauge = Gauge::Faster; else if (v == "atonce" || v == "at once") s.gauge = Gauge::AtOnce; else ok = false; }
            else if (k == "fastermultiplier") ok = number(s.faster, 1, 100);
            else if (k == "maxwaitseconds") ok = true;   // no longer used
            else if (k == "summonsinanyslot") ok = flag(s.anySlot);
            else if (k == "dismisscommand") ok = flag(s.dismiss);
            else if (k == "breakdamagelimit") ok = flag(s.breakLimit);
            else if (k == "mpcost") { ok = true; if (v == "on" || v == "1") s.mp = MpCost::On; else if (v == "off" || v == "0") s.mp = MpCost::Off; else if (v == "1997 costs" || v == "1997") s.mp = MpCost::Original; else ok = false; }
            else if (k == "attackpace") { ok = true; if (v == "normal") s.pace = Pace::Normal; else if (v == "fast") s.pace = Pace::Fast; else if (v == "fastest") s.pace = Pace::Fastest; else ok = false; }
            else if (k == "menukey") { const uint32_t p = Pack(ParseChord(v)); ok = (p & 0xFF) != 0; if (ok) s.menuKey = p; }
            else if (k == "restorebar") ok = flag(s.bar);
            else if (k == "trace") ok = flag(s.trace);
            if (!ok) bad += (bad.empty() ? "" : ", ") + line;
        }
        return bad;
    }
}
