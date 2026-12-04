-- test_lua.lua -- the Lua binding (bindings/lua) against tests/fakedev: the
-- scenario every binding's test follows.  Run by tests/bindings.sh with
-- LuaJIT, LUA_PATH set to bindings/lua, and FAKEDEV, TMPDIR_BIND and
-- SEATUYA_LIB set.  Copyright (c) 2026 David Walther.  ISC licence: see
-- COPYING.

local seatuya = require("seatuya")
local F = seatuya.ffi

local KEY = "0123456789abcdef"
local DEV = "bfa1b2c3d4e5f60718293a"
local tmp = os.getenv("TMPDIR_BIND") or "."
local failed = 0

local function show(v)
  if type(v) ~= "table" then return type(v) == "string" and string.format("%q", v) or tostring(v) end
  local keys = {}
  for k in pairs(v) do keys[#keys + 1] = k end
  table.sort(keys, function(a, b) return tostring(a) < tostring(b) end)
  local parts = {}
  for _, k in ipairs(keys) do parts[#parts + 1] = "[" .. show(k) .. "]=" .. show(v[k]) end
  return "{" .. table.concat(parts, ", ") .. "}"
end

local function check(name, got, want)
  if show(got) == show(want) then
    print("PASS: " .. name)
  else
    print("FAIL: " .. name .. ": got " .. show(got) .. ", want " .. show(want))
    failed = failed + 1
  end
end

local function q(s) return "'" .. s:gsub("'", "'\\''") .. "'" end

-- a fakedev, started and ready: {pipe, pid}
local function fake(version, log)
  local cmd = "echo $$; exec " .. q(os.getenv("FAKEDEV")) .. " -v " .. version .. " -k " .. KEY
    .. " -i " .. DEV .. " -l " .. q(log) .. " -t 60 -s "
    .. q('{"1":false,"2":-5,"3":"hello","4":2.5}')
  local p = io.popen("sh -c " .. q(cmd))
  local pid = p:read("*l")
  p:read("*l")                  -- "ready"
  return { p = p, pid = pid }
end

local function stop(f)
  os.execute("kill " .. f.pid)
  f.p:close()
end

local function controls(log)
  local r = {}
  for l in io.lines(log) do
    if l:find(" CONTROL ", 1, true) then r[#r + 1] = (l:gsub("^%S+%s+", "")):gsub("%s+$", "") end
  end
  return r
end

local function code(fn, ...)
  local ok, e = pcall(fn, ...)
  if ok then return 0 end
  return type(e) == "table" and e.code or tostring(e)
end

check("version", seatuya.version(), "0.2.0")
check("enum", { F.Err.ERR_TIMEOUT, F.Protocol.V35, F.TUYA_PROTO_V35, seatuya.Protocol.V35 }, { -6, 3, 3, 3 })
check("errstr", tostring(setmetatable({ code = -6 }, seatuya.Error)), F.tuya_errstr(-6))
check("a bad version", code(seatuya.open, DEV, "127.0.0.1", KEY, "9.9"), F.TUYA_ERR_INVAL)

for _, v in ipairs({ "3.3", "3.5" }) do
  local log = tmp .. "/fake-lua-" .. v .. ".log"
  check(v .. " refused", code(seatuya.open, DEV, "127.0.0.1", KEY, v), F.TUYA_ERR_CONNECT)

  local f = fake(v, log)
  local d = seatuya.open(DEV, "127.0.0.1", KEY, v)
  check(v .. " established", d:is_established(), true)
  check(v .. " device_id", d:device_id(), DEV)
  check(v .. " protocol", d:protocol(), v)
  check(v .. " refresh", d:refresh(), { [1] = false, [2] = -5, [3] = "hello", [4] = 2.5 })
  check(v .. " get(3)", d:get(3), "hello")
  check(v .. " absent", d:get(99), nil)
  d:set(1, true)
  d:write({ [3] = "world", [2] = 450 })
  check(v .. " after the writes", d:refresh(), { [1] = true, [2] = 450, [3] = "world", [4] = 2.5 })
  local seen = {}
  d:trace(function(sent, frame) seen[#seen + 1] = tostring(sent) .. " " .. tostring(#frame > 20) end)
  for _ = 1, 3 do d:ping() end           -- more than once, as a loop the JIT might compile
  d:trace(nil)
  check(v .. " trace: the heartbeats out, their answers in", seen,
    { "true true", "false true", "true true", "false true", "true true", "false true" })
  local fr = d:frame_build(F.TUYA_CMD_DP_QUERY)
  d:send_raw(fr)
  d:frame_decode(d:recv_frame(30))
  check(v .. " frames by hand", d:get(3), "world")
  check(v .. " status_json", (d:status_json() or ""):find('"world"', 1, true) ~= nil, true)
  d:close()
  d:close()

  -- v1's functions, on the same fake
  local old = seatuya.create(DEV, "127.0.0.1", KEY, v)
  check(v .. " v1 is_connected", seatuya.is_connected(old), true)
  check(v .. " v1 status", (seatuya.status(old) or ""):find('"world"', 1, true) ~= nil, true)
  seatuya.turn_off(old, 1)
  seatuya.set_value(old, 2, 7)
  check(v .. " v1 get_protocol", seatuya.get_protocol(old), v == "3.3" and seatuya.Protocol.V33 or seatuya.Protocol.V35)
  seatuya.destroy(old)
  stop(f)
  check(v .. " the device received", controls(log),
    { "CONTROL 1=true", 'CONTROL 2=450 3="world"', "CONTROL 1=false", "CONTROL 2=7" })
end

-- the handshake a step at a time, through the raw layer
do
  local f = fake("3.5", tmp .. "/fake-lua-hs.log")
  local rc, h = F.tuya_new(F.TUYA_PROTO_V35)
  check("hs new", rc, 0)
  F.tuya_set_credentials(h, DEV, KEY)
  check("hs connect_tcp", F.tuya_connect_tcp(h, "127.0.0.1", 0), 0)
  check("hs session_begin", F.tuya_session_begin(h), 0)
  local n, buf = F.tuya_recv_frame(h, 4096, 0)
  check("hs answer", n > 0, true)
  check("hs session_end", F.tuya_session_end(h, buf), 0)
  check("hs established", F.tuya_session(h), F.TUYA_SESSION_ESTABLISHED)
  F.tuya_free(h)
  stop(f)
end

-- seatuya.conf
do
  local conf = tmp .. "/seatuya-lua.conf"
  local out = assert(io.open(conf, "w"))
  out:write('[kitchen]\ndevice_id = "' .. DEV .. '"\nlocal_key = "' .. KEY
    .. '"\nip = "127.0.0.1"\nversion = "3.3"\n')
  out:close()
  local f = fake("3.3", tmp .. "/fake-lua-conf.log")
  local d = seatuya.from_config("kitchen", conf)
  check("conf: from_config", d:refresh()[3], "hello")
  d = nil
  collectgarbage()                       -- the finalizer frees it
  stop(f)
  local c = seatuya.Config.load(conf)
  check("conf: get", c:get("kitchen", "version"), "3.3")
  check("conf: absent key", c:get("kitchen", "nothing"), nil)
  c:close()
  check("conf: absent file", (pcall(seatuya.Config.load, tmp .. "/absent.conf")), false)
end

print(failed .. " failed")
os.exit(failed > 0 and 1 or 0)
