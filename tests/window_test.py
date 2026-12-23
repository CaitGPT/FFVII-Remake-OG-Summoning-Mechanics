"""The settings window's Lua against a stand-in for the game's choice window: python tests/window_test.py (needs lupa)"""
import os, sys, tempfile
import lupa.lua54 as lupa
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = os.path.join(ROOT, r"package\End\Binaries\Win64\ue4ss\Mods\OGSummoningMechanics")
lua = lupa.LuaRuntime(unpack_returned_tuples=True, encoding="utf-8")
ini = os.path.join(tempfile.mkdtemp(), "x.ini")
open(ini, "wb").write(open(os.path.join(S, "OGSummoningMechanics.ini"), "rb").read())
run = lua.execute(r"""
package.path = ... .. "\\Scripts\\?.lua;" .. package.path
return function(ini)
local G = { bits = 0, t = 0, paused = false, hides = 0, opens = 0, menu_closed = true, yes = "Yes" }
os.clock = function() return G.t end
local function obj(t) t.IsValid = t.IsValid or function() return true end return t end
local function str(s) return { ToString = function() return s end } end
FName = function(n) return n end
local function button(w, i, text)
    return obj({ Txt = obj({ text = text, SetText = function(self, s) self.text = s end }), IsVisible = function() return true end,
        Button_00 = obj({ IsHovered = function() return w.at == i end }), HasFocusedDescendants = function() return w.at == i end })
end
local objects = {
    ["/Script/EndGame.Default__EndMenuAPI"] = obj({
        ShowMessageWindow = function(_, who, text, labels, flags)
            assert(flags == 2) G.opens = G.opens + 1
            local w = obj({ at = 1, text = text, rows = {}, closed = false, GetFullName = function() return "Com_Window_01_C /T.W" .. G.opens end })
            for i, l in ipairs(labels) do assert(type(l) == "string") w.rows[i] = button(w, i, l) end
            w.SetFocusToChild = function(_, b, cause) for i, x in ipairs(w.rows) do if x == b then w.at = i end end end
            G.window = w return w
        end,
        HideMessageWindow = function(_, w) w.closed = true G.hides = G.hides + 1 end,
        IsMessageWindowClosed = function(_, w) return w.closed end, GetMessageWindowSelectedIndex = function(_, w) return w.index end,
        IsPauseMenuClosed = function() return G.menu_closed end, GetString = function() return str(G.yes) end }),
    ["/Script/EndGame.Default__EndPartyAPI"] = obj({ GetPartyLeader = function() return obj({}) end }),
    ["/Script/Engine.Default__GameplayStatics"] = obj({ IsGamePaused = function() return G.paused end, SetGamePaused = function(_, _, on) G.paused = on end }),
    ["/Script/EndGame.Default__EndSystemAPI"] = obj({ IsInputKeyDown = function(_, k) return k.KeyName == G.pad end }),
}
StaticFindObject = function(p)
    if objects[p] then return objects[p] end
    if G.window and p == "/T.W" .. G.opens .. ".WidgetTree_0.Nut_Btn" then local w = G.window return obj({ GetChildrenCount = function() return #w.rows end, GetChildAt = function(_, i) return w.rows[i + 1] end }) end
    return obj({ IsValid = function() return false end })
end
LoopInGameThreadWithDelay = function(ms, f) G.loop = f end
require("settings_window").start(function(s) G.log = (G.log or "") .. s .. "\n" end, ini, function() local b = G.bits if b & 4 ~= 0 then G.bits = b & 3 end return b end)
function G.run(sec) for _ = 1, math.floor(sec / 0.05 + 0.5) do G.t = G.t + 0.05 G.loop() end end
function G.key() G.bits = G.bits | 4 G.run(0.05) end
function G.tap(side) G.pad = side G.run(0.05) G.pad = nil G.run(0.05) end
function G.choose(i) G.window.closed = true G.window.index = i - 1 G.run(0.05) end
function G.row(i) return G.window.rows[i].Txt.text end
function G.count() return #G.window.rows end
return G
end""", S)
n = bad = 0
def check(x, what):
    global n, bad
    n += 1
    if not x: bad += 1; print("FAIL", what)
g = run(ini)
text = lambda: open(ini, encoding="utf-8").read()
before = text()
g.run(1); check(g.opens == 0, "closed at the start")
g.key(); check(g.opens == 1 and g.paused and g.count() == 13, "opens, paused, 12 rows and Close")
check(g.row(1) == "Ultimate on Arrival: On" and g.row(13) == "Close", "rows")
g.run(1.2); g.window.at = 4; g.tap("Gamepad_DPad_Right"); check(g.row(4) == "Summons Cost MP: 1997 costs", "right steps")
g.tap("Gamepad_DPad_Right"); check(g.row(4) == "Summons Cost MP: Off", "and wraps"); g.tap("Gamepad_DPad_Left"); g.run(0.8)
check("MPCost=1997 costs" in text(), "saved once the keys rest"); check(text().replace("MPCost=1997 costs", "MPCost=On") == before, "only that line changed")
g.bits = 2; g.run(0.05); check(g.row(4).endswith("Off"), "keyboard arrow"); g.run(1); check(g.row(4) != "", "held repeats"); g.bits = 0; g.run(0.7)
g.choose(9); check(g.opens == 2 and g.count() == 3 and "Summon Gauge. Now: Normal" in g.window.text, "a row opens its values"); g.run(0.3)
g.choose(3); check(g.opens == 3 and g.row(9) == "Summon Gauge: At once" and "SummonGauge=AtOnce" in text(), "a value is set and the settings come back")
g.run(0.4); check(g.window.at == 9, "on the same row"); check(g.paused, "still paused")
g.choose(13); check(not g.paused and g.opens == 3, "Close closes"); g.run(1); check(g.opens == 3, "and stays closed")
g.key(); g.key(); check(g.hides == 1 and not g.paused, "the key closes it too")
g.key(); g.menu_closed = False; g.run(0.1); check(not g.paused and g.hides == 2, "makes way for the main menu"); g.key(); check(g.opens == 5, "not over the main menu"); g.menu_closed = True
g.paused = True; g.key(); g.choose(0); check(g.paused, "another pause stays"); g.paused = False
open(ini, "ab").write(b"; end"); s = text(); s = s.replace("SummonFreely=0", "summonfreely = on").replace("FasterMultiplier=3", "FasterMultiplier=7"); open(ini, "w", encoding="utf-8", newline="").write(s)
g.key(); check(g.row(6) == "Summon Freely: On" and g.row(10) == "Summon Gauge Speed: 7", "reads what a player typed")
g.run(1.2); g.window.at = 6; g.tap("Gamepad_LeftStick_Right"); g.key(); check("summonfreely = 0" in text() and text().endswith("; end"), "closing saves at once")
print(n, "window checks,", bad, "failed"); sys.exit(bad != 0)
