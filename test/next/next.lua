-- A probe for pinesy-harness: logs the game on the Next as test/rules/original.lua logs the
-- original, so that test/next/next.py can give the log to the rules on this computer.
-- YAK_MAP is the link map, YAK_LOG the log, YAK_PICTURES how many pictures, YAK_PLAYERS the key
-- in the menu. YAK_KEYS and YAK_POKES are as in original.lua. YAK_SHOTS has the pictures that
-- are saved as PNG. YAK_60 sets the display to 60 Hz before the game starts.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("YAK_LOG"), "w"))
out:setvbuf("line")
local PICTURES = tonumber(os.getenv("YAK_PICTURES") or "300")
local PLAYERS = tonumber(os.getenv("YAK_PLAYERS") or "1")

local address = {}
for l in io.lines(os.getenv("YAK_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then address[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local function at(n) return assert(address[n], n) end

local keys, pokes, shots = {}, {}, {}
for l in (os.getenv("YAK_KEYS") or ""):gmatch("[^;]+") do
    local a, b, r, k = l:match("(%d+) (%d+) (%d+) (%d+)")
    keys[#keys + 1] = { tonumber(a), tonumber(b), tonumber(r), 1 << tonumber(k) }
end
for l in (os.getenv("YAK_POKES") or ""):gmatch("[^;]+") do
    local p, a, v = l:match("(%d+) (%d+) (%d+)")
    pokes[tonumber(p)] = pokes[tonumber(p)] or {}
    table.insert(pokes[tonumber(p)], { tonumber(a), tonumber(v) })
end
for s in (os.getenv("YAK_SHOTS") or ""):gmatch("%d+") do shots[tonumber(s)] = true end

local function b(n, i) return mem:read_u8(at(n) + (i or 0)) end
local function t() return math.floor(m.time:as_double() * 3500000 + .5) end
-- The state in the order of host.c.
local TIMED = { [1] = true, [2] = true, [4] = true, [12] = true }
local function state()
    local s = {}
    local function put(known, v) s[#s + 1] = known and string.format("%02x", v & 255) or "xx" end
    for who = 0, 1 do
        local f = function(i) return b("fighter", who * 8 + i) end
        local doing = b("doing", who)
        put(true, f(0)) put(true, f(1)) put(true, f(4)) put(true, f(5))
        put(f(5) & 2 ~= 0, f(3))
        put(true, doing ~= 0 and 1 or 0)
        put(TIMED[doing], b("timer", who))
        put(true, b("energy", who))
    end
    local there = b("thing", 4) ~= 0
    for i = 0, 3 do put(there, b("thing", i)) end
    put(true, b("thing", 4))
    for _, n in ipairs({ "mind_wait", "mind_walk", "mind_pace", "held", "is_far", "kicks", "distance" }) do put(true, b(n)) end
    local hit = b("hit")
    put(true, hit == 3 and 2 or hit) put(hit ~= 0, b("hit_x")) put(hit ~= 0, b("hit_y"))
    put(true, b("enemy_fixed")) put(true, b("players")) put(true, b("turn"))
    for i = 0, 21 do put(true, b("game", i)) end
    put(true, b("next_life")) put(true, b("next_life", 1))
    return table.concat(s)
end

local place = { [0xEDC3] = { "energy", 0 }, [0xEDC4] = { "energy", 1 }, [0xF301] = { "game", 1 }, [0xF300] = { "game", 0 },
    [0xF303] = { "game", 3 }, [0xF306] = { "game", 6 }, [0xF307] = { "game", 7 } }

local picture, menu, over = 0, true, false
local function started()
    done = emu.add_machine_frame_notifier(function()
        if shot and not over then
            if shot.wait > 0 then shot.wait = shot.wait - 1 return end
            m.video:snapshot()
            -- the way that each fighter still has to go, as to_go in src/game/fighters.c
            local part, parts, line = b("slide_part"), b("slide_parts"), "SHOT " .. shot.n
            for who = 0, 1 do
                for i = 0, 1 do
                    local way = b("shown", 29 * who + i)
                    if way > 127 then way = way - 256 end
                    local done = math.abs(way) * part // parts
                    line = line .. " " .. ((way < 0 and way + done or way - done) & 255)
                end
            end
            out:write(line, "\n")
            shot = nil
        end
    end)
    taps2 = {
        mem:install_write_tap(at("rnd_last"), at("rnd_last"), "random", function(_, v) if not menu then out:write("R ", v, "\n") end end),
        mem:install_write_tap(at("tiles_half"), at("tiles_half"), "picture", function()
            menu = false
            picture = picture + 1
            if over then return end
            if picture > PICTURES then
                over = true
                out:close()
                m:exit()
                return
            end
            out:write("D ", t(), " ", state(), "\n")
            for _, p in ipairs(pokes[picture] or {}) do
                local q = place[p[1]]
                mem:write_u8(at(q[1]) + q[2], p[2])
            end
            if shots[picture] then shot = { n = picture, wait = 1 } end
        end),
        -- a page or a scene: how long it takes to show
        mem:install_write_tap(at("noise_stops"), at("noise_stops"), "page", function() if not over and not menu then out:write("P ", t(), "\n") end end),
        ports:install_read_tap(0xFE, 0xFFFE, "keys", function(a, v)
            if a & 0xFF ~= 0xFE then return end
            local row = a >> 8
            if menu then
                -- a key goes up and down
                if math.floor(m.time:as_double() * 4) % 2 == 0 and row & 0x08 == 0 then v = v & ~(1 << (PLAYERS - 1)) end
                return v
            end
            for _, k in ipairs(keys) do
                if picture >= k[1] and picture < k[2] and row & k[3] == 0 then v = v & ~k[4] end
            end
            return v
        end),
    }
end

-- With YAK_SPEAKER the log also has each write to the speaker, "O time value", and to the
-- DACs, "S time value".
if os.getenv("YAK_SPEAKER") then
    sounds = ports:install_write_tap(0, 0xFFFF, "speaker", function(a, v)
        if over or menu then return end
        if a & 0xFF == 0xFE then out:write("O ", t(), " ", v, "\n") end
        if a & 0xFF == 0xDF then out:write("S ", t(), " ", v, "\n") end
    end)
end

-- The interrupts start just before the rules: frame_time is set then.
local begun = false
taps = {}
if os.getenv("YAK_60") == "1" then
    -- NextReg 5, bit 2, while the pictures load
    taps[1] = mem:install_write_tap(at("noise_at"), at("noise_at"), "60 Hz", function()
        local old = ports:read_u8(0x243B)
        ports:write_u8(0x243B, 5)
        ports:write_u8(0x253B, ports:read_u8(0x253B) | 4)
        ports:write_u8(0x243B, old)
    end)
end
taps[2] = mem:install_write_tap(at("frame_time"), at("frame_time"), "start", function(_, v)
    local pc = cpu.state["PC"].value
    if not begun and pc >= 0x8000 and pc < 0xC000 and v ~= 0 then
        begun = true
        out:write("BEGIN ", t(), "\n")
        started()
    end
end)
