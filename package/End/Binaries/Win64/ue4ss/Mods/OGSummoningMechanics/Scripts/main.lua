-- OG Summoning Mechanics (Remake): loads the native part, which does everything but the settings window.
local here = debug.getinfo(1, "S").source:gsub("^@", ""):match("^(.*[\\/])") or ""
local function log(s) print("[OGSummoningMechanics] " .. s .. "\n") end
local dll = here .. "OGSummoningMechanics.dll"
local start, why = package.loadlib(dll, "ogsm_start")
if start then start() else log("the native part did not load: " .. tostring(why)) end
local keys = package.loadlib(dll, "ogsm_keys")
if keys then
    -- the native part answers with a number of results, 0 to 7 (dllmain.cpp)
    require("settings_window").start(log, here:gsub("[Ss]cripts[\\/]$", "") .. "OGSummoningMechanics.ini", function() return select("#", keys(0, 0, 0, 0, 0, 0, 0)) end)
end
