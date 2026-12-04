#!/usr/bin/env luajit
-- example.lua -- the Lua binding, read-only: luajit example.lua, with
-- TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION set.
-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

package.path = "./?.lua;" .. package.path
local seatuya = require("seatuya")

local device_id = os.getenv("TUYA_DEVICE_ID") or "0123456789abcdef01234567"
local local_key = os.getenv("TUYA_LOCAL_KEY") or "0123456789abcdef"
local ip        = os.getenv("TUYA_IP") or "192.168.1.50"
local ver       = os.getenv("TUYA_VERSION") or "3.4"

print("seatuya version:", seatuya.version())

local ok, err = pcall(function()
  local d = seatuya.open(device_id, ip, local_key, ver)
  local dps = d:refresh()
  local ids = {}
  for dp in pairs(dps) do ids[#ids + 1] = dp end
  table.sort(ids)
  for _, dp in ipairs(ids) do print("dp " .. dp .. ":", dps[dp]) end
  d:close()
end)
if not ok then
  io.stderr:write("ERROR: " .. tostring(err) .. "\n")
  os.exit(1)
end
