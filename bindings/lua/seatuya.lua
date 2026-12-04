-- seatuya.lua -- the Lua binding of libseatuya, for LuaJIT.
--
-- The idiomatic layer, over the generated raw layer seatuya_ffi.lua:
--
--   local seatuya = require("seatuya")
--   local d = seatuya.open(device_id, "192.168.1.50", local_key, "3.5")
--   local dps = d:refresh()               -- {[1] = true, [2] = 450, [3] = "hello"}
--   d:set(1, true)                        -- one data point
--   d:write({[1] = true, [2] = 500})      -- several, in one frame
--   d:close()                             -- or let it be collected
--   local k = seatuya.from_config("sousvide")   -- from seatuya.conf
--
-- A failed call raises a seatuya.Error, a table whose code is the
-- TUYA_ERR_* status (tostring gives the message); pcall catches it.
-- v1's functions (create, status, turn_on, set_value, destroy and the
-- rest) and its tables keep their names and work as they did; they are
-- deprecated with the C calls under them, and seatuya(3) says what
-- replaces each.  The raw layer is seatuya.ffi.
--
-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

local ffi = require("ffi")
local F = require("seatuya_ffi")

local M = {}
M.ffi = F

-- ---- v1 ----

function M.version() return F.tuya_version() end
function M.create(device_id, address, local_key, ver)
  return F.tuya_create(device_id, address, local_key, ver)
end
function M.alloc(ver) return F.tuya_alloc(ver) end
function M.destroy(dev) F.tuya_destroy(dev) end
function M.set_credentials(dev, device_id, local_key) F.tuya_set_credentials(dev, device_id, local_key) end
function M.get_device_id(dev) return F.tuya_get_device_id(dev) end
function M.get_local_key(dev) return F.tuya_get_local_key(dev) end
function M.get_ip(dev) return F.tuya_get_ip(dev) end
function M.connect(dev, hostname) return F.tuya_connect(dev, hostname) end
function M.disconnect(dev) F.tuya_disconnect(dev) end
function M.is_connected(dev) return F.tuya_is_connected(dev) end
function M.reconnect(dev) return F.tuya_reconnect(dev) end
function M.set_retry_limit(dev, limit) F.tuya_set_retry_limit(dev, limit) end
function M.set_retry_delay(dev, ms) F.tuya_set_retry_delay(dev, ms) end
function M.get_retry_limit(dev) return F.tuya_get_retry_limit(dev) end
function M.get_retry_delay(dev) return F.tuya_get_retry_delay(dev) end
function M.negotiate_session(dev, key) return F.tuya_negotiate_session(dev, key) end
function M.get_protocol(dev) return F.tuya_get_protocol(dev) end
function M.get_session_state(dev) return F.tuya_get_session_state(dev) end
function M.get_socket_state(dev) return F.tuya_get_socket_state(dev) end
function M.get_last_error(dev) return F.tuya_get_last_error(dev) end
function M.set_async_mode(dev, flag) F.tuya_set_async_mode(dev, flag) end

function M.build_message(dev, cmd, payload, key)
  local n, frame = F.tuya_build_message(dev, cmd, payload, key)
  if n > 0 then return frame end
  return nil
end

function M.decode_message(dev, buf, key) return F.tuya_decode_message(dev, buf, key) end

function M.generate_payload(dev, cmd, device_id, datapoints)
  return F.tuya_generate_payload(dev, cmd, device_id, datapoints or "")
end

function M.send_frame(dev, buf) return F.tuya_send(dev, buf) end

function M.receive_frame(dev, maxsize, minsize)
  local n, frame = F.tuya_receive(dev, maxsize or 1024, minsize or 0)
  if n > 0 then return frame end
  return nil
end

function M.set_value(dev, dp, value)
  if type(value) == "boolean" then
    return F.tuya_set_value_bool(dev, dp, value)
  elseif type(value) == "number" then
    if value == math.floor(value) then
      return F.tuya_set_value_int(dev, dp, value)
    end
    return F.tuya_set_value_float(dev, dp, value)
  end
  return F.tuya_set_value_string(dev, dp, tostring(value))
end

function M.turn_on(dev, switch_dp) return F.tuya_turn_on(dev, switch_dp or 1) end
function M.turn_off(dev, switch_dp) return F.tuya_turn_off(dev, switch_dp or 1) end
function M.status(dev) return F.tuya_status(dev) end
function M.heartbeat(dev) return F.tuya_heartbeat(dev) end
function M.set_device22(dev, null_dps_json) F.tuya_set_device22(dev, null_dps_json) end
function M.is_device22(dev) return F.tuya_is_device22(dev) end

M.Command = F.Command
M.Protocol = F.Protocol
M.SessionState = F.SessionState
M.SocketState = F.SocketState
M.DEFAULT_PORT = F.TUYA_DEFAULT_PORT
M.BUFSIZE = F.TUYA_RECOMMENDED_BUFSIZE

-- ---- 0.2.0 ----

-- a failed call: code is its status, a negative TUYA_ERR_*
local Error = {}
Error.__index = Error
Error.__tostring = function(e)
  local msg = F.tuya_errstr(e.code) or ("error " .. e.code)
  return e.what and (e.what .. ": " .. msg) or msg
end
M.Error = Error

local function check(rc, what)
  if rc < 0 then error(setmetatable({ code = rc, what = what }, Error), 2) end
  return rc
end
M.check = check

-- "3.5" (or a TUYA_PROTO_* value) as a TUYA_PROTO_* value
function M.parse_protocol(version)
  if type(version) == "number" then return version end
  local rc, p = F.tuya_protocol_parse(tostring(version))
  check(rc, "protocol " .. string.format("%q", tostring(version)))
  return p
end

-- seatuya.conf (seatuya.conf(5)), or a tinytuya.json
local Config = {}
Config.__index = Config
M.Config = Config

-- read PATH (nil: the usual place); raises a string when it cannot
function Config.load(path, tinytuya)
  local c = tinytuya and F.tuya_conf_load_tinytuya(path) or F.tuya_conf_load(path)
  if c == nil then error("seatuya: no memory for the configuration", 2) end
  c = ffi.gc(c, F.C.tuya_conf_free)
  local err = F.tuya_conf_error(c)
  if err then
    ffi.gc(c, nil)
    F.tuya_conf_free(c)
    error(err, 2)
  end
  return setmetatable({ c = c }, Config)
end

-- KEY in [TABLE] (nil: tinytuya.json's top level), or nil
function Config:get(table_, key)
  if not self.c then return nil end
  return F.tuya_conf_get(self.c, table_, key)
end

function Config:close()
  if self.c then
    ffi.gc(self.c, nil)
    F.tuya_conf_free(self.c)
    self.c = nil
  end
end

-- one device; closed by close(), or when it is collected
local Device = {}
Device.__index = Device
M.Device = Device

-- a device, connected to HOST (opts.port, 0: the default) in protocol
-- VERSION, unless opts.connect is false; opts.timeout_ms
function M.open(device_id, host, local_key, version, opts)
  opts = opts or {}
  local rc, h = F.tuya_new(M.parse_protocol(version or "3.3"))
  check(rc, "tuya_new")
  local d = setmetatable({ h = ffi.gc(h, F.C.tuya_free) }, Device)
  local ok, e = pcall(function()
    check(F.tuya_set_credentials(h, device_id, local_key), "credentials")
    if opts.timeout_ms then check(F.tuya_set_timeout(h, opts.timeout_ms), "timeout") end
    if opts.connect ~= false then
      check(F.tuya_connect_port(h, host, opts.port or 0), "connect " .. host)
    end
  end)
  if not ok then
    d:close()
    error(e, 2)
  end
  return d
end
Device.open = M.open

-- the device [NAME] of seatuya.conf at PATH (nil: the usual place)
function M.from_config(name, path, opts)
  local c = Config.load(path)
  local v = {}
  for _, k in ipairs({ "device_id", "ip", "local_key", "version" }) do v[k] = c:get(name, k) end
  c:close()
  if not (v.device_id and v.ip and v.local_key) then
    error("seatuya: [" .. name .. "] lacks device_id, ip or local_key", 2)
  end
  return M.open(v.device_id, v.ip, v.local_key, v.version or "3.3", opts)
end

-- the raw handle, for seatuya.ffi's calls: the layers stay open
function Device:handle()
  if not self.h then error("seatuya: the device is closed", 2) end
  return self.h
end

-- free the device; it may be called more than once
function Device:close()
  local h = self.h
  if not h then return end
  self.h = nil
  F.tuya_set_trace(h, nil)
  ffi.gc(h, nil)
  F.tuya_free(h)
end

-- connection
function Device:reconnect() check(F.tuya_reconnect_rc(self:handle()), "reconnect") end
function Device:disconnect() F.tuya_disconnect(self:handle()) end
function Device:device_id() return F.tuya_device_id(self:handle()) end
function Device:local_key() return F.tuya_local_key(self:handle()) end
function Device:host() return F.tuya_host(self:handle()) end
-- the protocol's name, "3.5"
function Device:protocol() return F.tuya_protocol_name(F.tuya_protocol(self:handle())) end
function Device:session() return F.tuya_session(self:handle()) end
function Device:socket() return F.tuya_socket(self:handle()) end
-- the socket, or -1
function Device:fd() return F.tuya_fd(self:handle()) end
function Device:is_connected() return self:fd() >= 0 end
function Device:is_established() return self:session() == F.TUYA_SESSION_ESTABLISHED end
function Device:timeout_ms() return F.tuya_timeout(self:handle()) end
function Device:set_timeout_ms(ms) check(F.tuya_set_timeout(self:handle(), ms), "timeout") end
function Device:set_retry(limit, delay_ms)
  check(F.tuya_set_retry(self:handle(), limit, delay_ms), "retry")
end

-- data points: a JSON value comes as its text
local function value_at(h, i)
  local t = F.tuya_dp_type_at(h, i)
  if t == F.TUYA_VAL_BOOL then return F.tuya_dp_int_at(h, i) ~= 0 end
  if t == F.TUYA_VAL_INT then return F.tuya_dp_int_at(h, i) end
  if t == F.TUYA_VAL_NUMBER then return tonumber(F.tuya_dp_str_at(h, i)) end
  if t == F.TUYA_VAL_JSON or t == F.TUYA_VAL_STR then return F.tuya_dp_str_at(h, i) end
  return nil
end

-- ask the device for its data points: {[dp] = value}
function Device:refresh()
  check(F.tuya_refresh(self:handle()), "refresh")
  return self:dps()
end

-- the data points the last exchange left: {[dp] = value}
function Device:dps()
  local h = self:handle()
  local m = {}
  for i = 0, F.tuya_dp_count(h) - 1 do m[F.tuya_dp_id_at(h, i)] = value_at(h, i) end
  return m
end

-- one data point's value, or nil
function Device:get(dp)
  local h = self:handle()
  local i = F.tuya_dp_index(h, dp)
  if i < 0 then return nil end
  return value_at(h, i)
end

-- write one data point
function Device:set(dp, value) self:write({ [dp] = value }) end

-- write {[dp] = value} in one frame, in the order of their numbers:
-- boolean, number (whole: an integer), string
function Device:write(values)
  local h = self:handle()
  local dps = {}
  for dp in pairs(values) do dps[#dps + 1] = dp end
  table.sort(dps)
  check(F.tuya_write_begin(h), "write")
  local ok, e = pcall(function()
    for _, dp in ipairs(dps) do
      local v, rc = values[dp], nil
      if type(v) == "boolean" then
        rc = F.tuya_write_bool(h, dp, v and 1 or 0)
      elseif type(v) == "number" and v == math.floor(v) then
        rc = F.tuya_write_int(h, dp, v)
      elseif type(v) == "number" then
        rc = F.tuya_write_double(h, dp, v)
      else
        rc = F.tuya_write_str(h, dp, tostring(v))
      end
      check(rc, "dp " .. dp)
    end
  end)
  if not ok then
    F.tuya_write_abort(h)
    error(e, 2)
  end
  check(F.tuya_write_commit(h), "write")
end

-- send a heartbeat and wait for its answer
function Device:ping() check(F.tuya_ping(self:handle()), "ping") end

-- the last answer as the device sent it, or nil
function Device:status_json() return F.tuya_status_json(self:handle()) end

-- frames and bytes (the lower layers)

-- an encrypted frame for CMD, with PAYLOAD (nil: the command's own)
function Device:frame_build(cmd, payload)
  local rc, frame = F.tuya_frame_build(self:handle(), cmd, payload, F.TUYA_MAX_FRAME)
  check(rc, "frame_build")
  return frame
end

-- decrypt a received frame and keep its data points
function Device:frame_decode(frame) check(F.tuya_frame_decode(self:handle(), frame), "frame_decode") end

-- send bytes as they are; how many were sent
function Device:send_raw(data) return check(F.tuya_send_raw(self:handle(), data), "send_raw") end

-- receive one whole frame
function Device:recv_frame(minsize)
  local rc, frame = F.tuya_recv_frame(self:handle(), F.TUYA_MAX_FRAME, minsize or 0)
  check(rc, "recv_frame")
  return frame
end

-- fn(sent, frame) for every frame sent (true) or received; nil stops it
function Device:trace(fn)
  if fn == nil then
    F.tuya_set_trace(self:handle(), nil)
  else
    F.tuya_set_trace(self:handle(), function(_, tx, frame) fn(tx ~= 0, frame) end)
  end
end

return M
