-- Runs the original in a 48K Spectrum in MAME, from the bytes of the tape, and logs it.
-- test/rules/original.sh starts it. Lines of the log:
--   R n          a random number, 0 to 255
--   D t work hex a picture: its time in T-states, the T-states since the end of the last wait, the state
--   d t          the T-states that the drawing took after the wait
--   N n t        a noise starts, 1 to 3
--   T n t, t t   a tune starts, by the address of its notes, and the end of each of its notes
--   M t          the menu waits for a key
--   C t, L t hex a game starts, and each level
-- YAK_KEYS has "FROM TO ROW BIT": from picture FROM to picture TO a key is down. In the menu the
-- picture is 0 and the key 1 or 2 of YAK_PLAYERS is down. YAK_POKES has "PICTURE ADDRESS VALUE".
local out = assert(io.open(os.getenv("YAK_LOG"), "w"))
out:setvbuf("line")
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local PICTURES = tonumber(os.getenv("YAK_PICTURES") or "300")
local PLAYERS = tonumber(os.getenv("YAK_PLAYERS") or "1")
local keys, pokes = {}, {}
for l in (os.getenv("YAK_KEYS") or ""):gmatch("[^;]+") do
    local a, b, r, k = l:match("(%d+) (%d+) (%d+) (%d+)")
    keys[#keys + 1] = { tonumber(a), tonumber(b), tonumber(r), 1 << tonumber(k) }
end
for l in (os.getenv("YAK_POKES") or ""):gmatch("[^;]+") do
    local p, a, v = l:match("(%d+) (%d+) (%d+)")
    pokes[tonumber(p)] = pokes[tonumber(p)] or {}
    table.insert(pokes[tonumber(p)], { tonumber(a), tonumber(v) })
end
local shots = {}
for s in (os.getenv("YAK_SHOTS") or ""):gmatch("%d+") do shots[tonumber(s)] = true end

local picture, menu, stopped, last = 0, false, false, 0
local function t() return math.floor(m.time:as_double() * 3500000 + .5) end
local function hex(a, n)
    local s = {}
    for i = a, a + n - 1 do s[#s + 1] = string.format("%02x", mem:read_u8(i)) end
    return table.concat(s)
end
local function finish()
    if stopped then return end
    stopped = true
    out:close()
    m:exit()
end
-- A function for the moment when the byte at an address is read as an operand. A tap does not
-- see the fetch of an opcode.
local function at(a, name, f)
    taps[#taps + 1] = mem:install_read_tap(a, a, name, function()
        if not stopped then f() end
    end)
end

taps = {}
local function start()
    local f = assert(io.open(os.getenv("YAK_TAPE"), "rb"))
    f:seek("set", 1927)
    local code = f:read(48128)
    f:close()
    for i = 1, #code do mem:write_u8(0x4000 + i - 1, code:byte(i)) end
    at(0xE3AE, "random", function() out:write("R ", cpu.state["C"].value, "\n") end)
    at(0xE9B1, "ready", function() ready = t() end)
    at(0xE7D4, "picture", function()
        local now = t()
        picture = picture + 1
        if picture > PICTURES then return finish() end
        out:write("D ", now, " ", (ready or now) - last, " ", hex(0x792C, 20), " ", hex(0xED66, 0x5F), " ", hex(0xF0CE, 6), hex(0xF138, 1), hex(0xF2FD, 36), "\n")
        last = now
        for _, p in ipairs(pokes[picture] or {}) do mem:write_u8(p[1], p[2]) end
        if shots[picture] then want = 1 end
    end)
    at(0xE81A, "drawn", function()
        out:write("d ", t() - last, "\n")
        if want then
            want = nil
            local s = assert(io.open(os.getenv("YAK_LOG") .. "." .. picture .. ".scr", "wb"))
            for i = 0x4000, 0x5AFF do s:write(string.char(mem:read_u8(i))) end
            s:close()
        end
    end)
    at(0xF3BC, "noise", function() out:write("N ", cpu.state["E"].value // 8 + 1, " ", t(), "\n") end)
    at(0xBA3E, "tune", function() out:write(string.format("T %04x %d\n", cpu.state["IX"].value, t())) end)
    at(0xBA7B, "note", function() out:write("t ", t(), "\n") end)
    at(0xB888, "menu", function() if not menu then menu = true out:write("M ", t(), "\n") end end)
    at(0x731D, "chosen", function() menu = false out:write("C ", t(), "\n") end)
    at(0x7419, "level", function() out:write("L ", t(), " ", hex(0xF2FD, 36), "\n") end)
    taps[#taps + 1] = ports:install_read_tap(0xFE, 0xFFFE, "keys", function(a, v)
        if a & 0xFF ~= 0xFE then return end
        local row = a >> 8
        if menu then
            if row & 0x08 == 0 then v = v & ~(1 << (PLAYERS - 1)) end
            return v
        end
        for _, k in ipairs(keys) do
            if picture >= k[1] and picture < k[2] and row & k[3] == 0 then v = v & ~k[4] end
        end
        return v
    end)
    if os.getenv("YAK_SPEAKER") then
        taps[#taps + 1] = ports:install_write_tap(0xFE, 0xFFFE, "speaker", function(a, v)
            if a & 0xFF == 0xFE then out:write("O ", t(), " ", v, "\n") end
        end)
    end
    cpu.state["SP"].value = 0x64FE
    cpu.state["PC"].value = 0x6A80
end

local frames = 0
emu.register_frame_done(function()
    frames = frames + 1
    if frames == 100 then
        local ok, e = pcall(start)
        if not ok then out:write("ERROR ", tostring(e), "\n") finish() end
    end
end)
