-- OG Summoning Mechanics (Remake): loads the native part, which does everything.
local here = debug.getinfo(1, "S").source:gsub("^@", ""):match("^(.*[\\/])") or ""
local start, why = package.loadlib(here .. "OGSummoningMechanics.dll", "ogsm_start")
if start then start() else print("[OGSummoningMechanics] the native part did not load: " .. tostring(why) .. "\n") end
