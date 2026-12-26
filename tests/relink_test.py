"""The settings window and reLink for Remake on one file: python tests/relink_test.py <relink_cli.exe>
relink_cli is a small program around reLink's own settings.cpp and ini.cpp: "DIR get" prints ID=VALUE, "DIR set ID VALUE" saves one."""
import json, os, shutil, subprocess, sys, tempfile
import lupa.lua54 as lupa
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = os.path.join(ROOT, r"package\End\Binaries\Win64\ue4ss\Mods\OGSummoningMechanics")
CLI = sys.argv[1]
lua = lupa.LuaRuntime(unpack_returned_tuples=True, encoding="utf-8")
lua.execute(r'package.path = ... .. "\\Scripts\\?.lua;" .. package.path', S)
M = lua.eval('(require("settings_window"))')
page = json.load(open(os.path.join(S, "reFramework.json"), encoding="utf-8"))["settings"]
rows = {r["key"]: list(r["values"].values()) for r in M.ROWS.values()}
words = {k: (v["en"], v["ja"]) for k, v in M.words.items()}
d = tempfile.mkdtemp(); shutil.copy(os.path.join(S, "reFramework.json"), d); ini = os.path.join(d, "OGSummoningMechanics.ini")
n = bad = 0
def check(x, what):
    global n, bad
    n += 1
    if not x: bad += 1; print("FAIL", what)
put = lambda t: open(ini, "w", encoding="utf-8", newline="").write(t)
text = lambda: open(ini, encoding="utf-8", newline="").read()
def relink(*a):
    r = subprocess.run([CLI, d, *a], capture_output=True, text=True, encoding="utf-8")
    check(r.returncode == 0, "reLink %s: %s" % (a, r.stdout)); return dict(l.split("=", 1) for l in r.stdout.splitlines() if "=" in l)
flag = {"1": "true", "0": "false"}
def agree(what):
    ours, theirs = dict(M.read(text())), relink("get")
    for k, vals in rows.items():
        v = flag[ours[k]] if set(vals) == {"0", "1"} else ours[k]
        check(theirs[k] == v, "%s: %s is %s here, %s in reLink" % (what, k, v, theirs[k]))
check([s["id"] for s in page] == list(rows) + ["MenuKey"], "the same settings in the same order")
for s in page[:-1]:
    check(s["label"] == words[s["id"]][0], "label of " + s["id"]); check(s.get("choices", ["1", "0"]) == rows[s["id"]], "choices of " + s["id"])
check(all(s["apply"] == "live" for s in page) and "Trace" not in str(page), "live, no Trace")
shipped = open(os.path.join(S, "OGSummoningMechanics.ini"), encoding="utf-8", newline="").read()
old = shipped.replace("[OGSummoningMechanics]", "").replace("At once", "AtOnce").replace("AttackPace=Normal", "AttackPace=Fastest").replace("SummonGauge=Normal", "SummonGauge=AtOnce").replace("MPCost=On", "MPCost=1997").replace("Enabled=1", "Enabled=0 ; mine")
for name, start in (("shipped", shipped), ("1.0 file with its player's settings", old), ("short", "Enabled=0\n"), ("empty", "")):
    put(M.tidy(start)); agree(name)
    for s in page[:-1]:                                             # every value, set by each side
        for v in rows[s["id"]]:
            relink("set", s["id"], flag[v] if isinstance(s["default"], bool) else v); check(dict(M.read(text()))[s["id"]] == v, "%s: reLink sets %s to %s" % (name, s["id"], v))
            before = text(); put(M.write(M.tidy(before), lua.table_from({s["id"]: v}))); agree("%s: our window sets %s to %s" % (name, s["id"], v)) if v == rows[s["id"]][-1] else None
    check(text().count("[OGSummoningMechanics]") == 1, name + ": one section"); check(M.tidy(text()) == text(), name + ": in order")
    if name.startswith("1.0"): check("; mine" in text() and "MenuKey=Ctrl+Shift+S" in text() and "; For testing." in text(), "notes and other lines stay")
print(n, "reLink checks,", bad, "failed"); shutil.rmtree(d); sys.exit(bad != 0)
