-- The settings window: the game's own choice window (UEndMenuAPI.ShowMessageWindow), as in our Dynamic Weather for
-- Rebirth. One row per setting with its value. Left and right change the highlighted row; choosing a row opens a list of
-- its values, and choosing one of those comes back to the settings. The key that opens it closes it too (MenuKey).
-- The settings are the lines of OGSummoningMechanics.ini, which the native part reads again when the file changes.
local game_lang = require("game_lang")
local M = {}

local ONOFF = { values = { "1", "0" }, words = { "on", "off" } }
local ROWS = {
    { key = "Enabled", of = ONOFF, default = "1" },
    { key = "AfterUltimate", values = { "Stay", "Leave" }, words = { "stay", "leave" }, default = "Stay" },
    { key = "SummonsInAnySlot", of = ONOFF, default = "1" },
    { key = "MPCost", values = { "Off", "On", "1997 costs" }, words = { "off", "on", "y1997" }, default = "On" },
    { key = "DismissCommand", of = ONOFF, default = "1" },
    { key = "SummonFreely", of = ONOFF, default = "0" },
    { key = "SeveralSummons", of = ONOFF, default = "0" },
    { key = "NoStagger", of = ONOFF, default = "0" },
    { key = "SummonGauge", values = { "Normal", "Faster", "AtOnce" }, words = { "normal", "faster", "atonce" }, default = "Normal" },
    { key = "FasterMultiplier", values = { "2", "3", "5", "10" }, words = { "x2", "x3", "x5", "x10" }, default = "3" },
    { key = "AttackPace", values = { "Normal", "Fast", "Fastest" }, words = { "normal", "fast", "fastest" }, default = "Normal" },
    { key = "BreakDamageLimit", of = ONOFF, default = "0" },
}
for _, r in ipairs(ROWS) do if r.of then r.values, r.words = r.of.values, r.of.words end end
M.ROWS = ROWS

M.words = {
    prompt = { en = "OG Summoning Mechanics. Left and right change a setting; choose one for a list.",
        ja = "OG Summoning Mechanicsの設定。左右で切り替え、決定で一覧から選べます。" },
    pick = { en = "{name}. Now: {value}. Choose a value.", ja = "{name}（現在：{value}）。選んでください。" },
    close = { en = "Close", ja = "閉じる" },
    Enabled = { en = "Ultimate on Arrival", ja = "登場時に必殺技" },
    AfterUltimate = { en = "After the Ultimate", ja = "必殺技のあと" },
    SummonsInAnySlot = { en = "Summon Materia in Any Slot", ja = "召喚マテリアをどの穴にも装備" },
    MPCost = { en = "Summons Cost MP", ja = "召喚の消費MP" },
    DismissCommand = { en = "Dismiss Summon Command", ja = "召喚獣を帰すコマンド" },
    SummonFreely = { en = "Summon Freely", ja = "いつでも召喚" },
    SeveralSummons = { en = "Several Summons per Battle", ja = "1回のバトルで何度も召喚" },
    NoStagger = { en = "Gauge Starts by Itself", ja = "召喚ゲージが自動で開始" },
    SummonGauge = { en = "Summon Gauge", ja = "召喚ゲージ" },
    FasterMultiplier = { en = "Summon Gauge Speed", ja = "召喚ゲージの速さ" },
    AttackPace = { en = "Summon Attack Pace", ja = "召喚獣の攻撃間隔" },
    BreakDamageLimit = { en = "Damage Past 9,999", ja = "9,999を超えるダメージ" },
    on = { en = "On", ja = "オン" }, off = { en = "Off", ja = "オフ" },
    stay = { en = "Stay", ja = "残って戦う" }, leave = { en = "Leave", ja = "帰る" },
    y1997 = { en = "1997 costs", ja = "1997年版" },
    normal = { en = "Normal", ja = "標準" }, faster = { en = "Faster", ja = "速い" }, atonce = { en = "At once", ja = "すぐ満タン" },
    fast = { en = "Fast", ja = "速い" }, fastest = { en = "Fastest", ja = "最速" },
    x2 = { en = "2 times", ja = "2倍" }, x3 = { en = "3 times", ja = "3倍" }, x5 = { en = "5 times", ja = "5倍" }, x10 = { en = "10 times", ja = "10倍" },
}

-- ---- the file: only the values of its own lines change; the notes in it stay ----
function M.read(text)
    local got = {}
    for _, r in ipairs(ROWS) do got[r.key] = r.default end
    for line in (text .. "\n"):gmatch("(.-)\r?\n") do
        local k, v = line:match("^%s*([%w_]+)%s*=%s*(.-)%s*$")
        for _, r in ipairs(ROWS) do
            if k and r.key:lower() == k:lower() then
                got[r.key] = v
                for _, x in ipairs(r.values) do if x:lower() == v:lower() then got[r.key] = x end end
                if r.of == ONOFF or r.key == "MPCost" then
                    local on, l = r.key == "MPCost" and "On" or "1", v:lower()
                    if l == "on" or l == "1" then got[r.key] = on elseif l == "off" or l == "0" then got[r.key] = r.key == "MPCost" and "Off" or "0" end
                end
            end
        end
    end
    return got
end
function M.write(text, values)
    local done = {}
    local out = text:gsub("([^\r\n]+)", function(line)
        local head, k, gap = line:match("^(%s*([%w_]+)%s*=)(%s*)")
        for _, r in ipairs(ROWS) do
            if k and r.key:lower() == k:lower() and values[r.key] then done[r.key] = true return head .. gap .. values[r.key] end
        end
        return line
    end)
    for _, r in ipairs(ROWS) do if values[r.key] and not done[r.key] then out = out .. (out:match("\n$") and "" or "\r\n") .. r.key .. "=" .. values[r.key] .. "\r\n" end end
    return out
end

local function valid(o) return o ~= nil and o:IsValid() end

function M.start(log, file, native)
    local L = game_lang.new({ log = log, words = M.words })
    local menu, party, statics, system
    local function default(path) local o = StaticFindObject(path) return valid(o) and o or nil end
    local current, dirty, dirty_at = {}, false, 0
    local window, kind, picked            -- the open window; "main" or "values"; the row whose values show
    local buttons, focus, looked, opened, focus_at = nil, nil, 0, 0, 0
    local held, repeat_at, paused, menu_was_closed = 0, 0, false, false
    local clock = os.clock

    local function load()
        local f = io.open(file, "rb")
        local text = f and f:read("a") or ""
        if f then f:close() end
        current = M.read(text)
        return text
    end
    local function save()
        if not dirty then return end
        dirty = false
        local f = io.open(file, "rb")
        local text = f and f:read("a") or ""
        if f then f:close() end
        f = io.open(file, "wb")
        if not f then log("could not write " .. file) return end
        f:write(M.write(text, current))
        f:close()
        log("settings saved")
    end
    local function index_of(r)
        for i, v in ipairs(r.values) do if v == current[r.key] then return i end end
        return nil
    end
    local function word(r)
        local i = index_of(r)
        return i and L:t(r.words[i]) or current[r.key]
    end
    local function row_text(r) return L:t(r.key) .. ": " .. word(r) end

    local function pause(on)
        local who = party:GetPartyLeader()
        if not valid(who) then return end
        if on then
            if paused or statics:IsGamePaused(who) then return end      -- something else holds the pause
            statics:SetGamePaused(who, true)
            paused = true
        elseif paused then
            statics:SetGamePaused(who, false)
            paused = false
        end
    end
    local function show(text, labels, new_kind, row)
        local who = party:GetPartyLeader()
        if not valid(who) then return false end
        local w = menu:ShowMessageWindow(who, text, labels, 2)          -- 2: PauseMenu
        if not valid(w) then log("the window did not open") return false end
        window, kind, buttons, focus, looked, opened, focus_at = w, new_kind, nil, row, 0, clock(), 0
        return true
    end
    local function close(hide)
        if hide and window and valid(window) then menu:HideMessageWindow(window) end
        window, kind, buttons = nil, nil, nil
        save()
        pause(false)
    end
    local function open_main(row)
        local labels = {}
        for i, r in ipairs(ROWS) do labels[i] = row_text(r) end
        labels[#labels + 1] = L:t("close")
        if show(L:t("prompt"), labels, "main", row) then pause(true) else close(false) end
    end
    local function open_values(row)
        local r, labels = ROWS[row], {}
        for i, w in ipairs(r.words) do labels[i] = L:t(w) end
        picked = row
        if not show(L:t("pick", { name = L:t(r.key), value = word(r) }), labels, "values", index_of(r)) then close(false) end
    end

    -- the window's row buttons, top to bottom
    local function find_buttons(want)
        local path = window:GetFullName():match(" (.+)$")
        local box = path and StaticFindObject(path .. ".WidgetTree_0.Nut_Btn")
        if not valid(box) then return nil end
        local got = {}
        for i = 0, box:GetChildrenCount() - 1 do
            local b = box:GetChildAt(i)
            if valid(b) and b:IsVisible() and valid(b.Button_00) and valid(b.Txt) then got[#got + 1] = b end
        end
        return #got == want and got or nil
    end
    local function highlighted()
        local hit
        for i, b in ipairs(buttons) do
            if not valid(b) then buttons = nil return nil end
            if b.Button_00:IsHovered() or b:HasFocusedDescendants() then
                if hit then return nil end
                hit = i
            end
        end
        return hit
    end
    local PAD = { [-1] = { "Gamepad_DPad_Left", "Gamepad_LeftStick_Left" }, [1] = { "Gamepad_DPad_Right", "Gamepad_LeftStick_Right" } }
    local pad_keys
    local function direction(bits)
        local left, right = bits & 1 ~= 0, bits & 2 ~= 0
        if not pad_keys then
            pad_keys = {}
            for side, names in pairs(PAD) do for _, n in ipairs(names) do pad_keys[#pad_keys + 1] = { side, { KeyName = FName(n) } } end end
        end
        for _, k in ipairs(pad_keys) do
            if system:IsInputKeyDown(k[2]) then if k[1] < 0 then left = true else right = true end end
        end
        return left == right and 0 or left and -1 or 1
    end
    local function sideways(bits, now)
        local dir, step = direction(bits), 0
        if dir == 0 then held = 0
        elseif dir ~= held then held, step, repeat_at = dir, dir, now + 0.45
        elseif now >= repeat_at then step, repeat_at = dir, now + 0.16 end
        if step == 0 or not buttons or kind ~= "main" then return end
        local at = highlighted()
        local r = at and ROWS[at]
        if not r then return end
        local i = index_of(r) or (step > 0 and 0 or 1)
        current[r.key] = r.values[(i - 1 + step) % #r.values + 1]
        dirty, dirty_at = true, now
        buttons[at].Txt:SetText(row_text(r))
    end
    local function watch(bits, now)
        if not valid(window) then close(false) return end
        -- the main menu opened over it (its key also reaches the field): make way
        if menu_was_closed and not menu:IsPauseMenuClosed() then close(true) return end
        if menu:IsMessageWindowClosed(window) then
            local chosen = menu:GetMessageWindowSelectedIndex(window) + 1
            window, buttons = nil, nil
            if kind == "main" then
                if ROWS[chosen] then open_values(chosen) else close(false) end
            else
                local r = ROWS[picked]
                if r.values[chosen] and r.values[chosen] ~= current[r.key] then current[r.key] = r.values[chosen] dirty = true save() end
                open_main(picked)
            end
            return
        end
        if not buttons and now - looked >= 0.15 and now - opened < 5 then
            looked = now
            buttons = find_buttons(kind == "main" and #ROWS + 1 or #ROWS[picked].values)
            if buttons then focus_at = now end
        end
        -- the game puts its cursor on the first row while the window opens, so ours is set again for the first second
        if buttons and focus then
            if now - focus_at > 1 or focus == 1 then focus = nil
            elseif valid(buttons[focus]) then window:SetFocusToChild(buttons[focus], 2) end
        end
        sideways(bits, now)
        if dirty and now - dirty_at >= 0.6 then save() end
    end

    LoopInGameThreadWithDelay(50, function()
        local bits = native()
        local wanted = bits & 4 ~= 0
        if not wanted and not window then return end
        if not menu then
            menu, party = default("/Script/EndGame.Default__EndMenuAPI"), default("/Script/EndGame.Default__EndPartyAPI")
            statics, system = default("/Script/Engine.Default__GameplayStatics"), default("/Script/EndGame.Default__EndSystemAPI")
            if not (menu and party and statics and system) then menu = nil log("the game's menu functions were not found") return end
        end
        if wanted then
            if window then close(true) return end
            if not menu:IsPauseMenuClosed() then return end             -- not over the main menu
            load()
            menu_was_closed = true
            open_main(1)
            if window then menu_was_closed = menu:IsPauseMenuClosed() end
        else
            watch(bits, clock())
        end
    end)
end
return M
