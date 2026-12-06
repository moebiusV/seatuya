# tinytuya and seatuya, call by call

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

seatuya is modelled after tinytuya (POLICIES 3.1a, 3.8).  This table lists
tinytuya's `Device` methods (and the classes built on it) and what answers each
in seatuya: the C call, and the newLISP class (`tuya-devices.lsp`), where newLISP
comes first (POLICIES 5.4).  "none" says plainly that seatuya has no
counterpart and why.

## Device (the base class)

| tinytuya | seatuya C | newLISP |
|----------|-----------|---------|
| `Device(dev_id, address, local_key, version=...)` | `tuya_open(&dev, id, host, key, version)`; or `tuya_new` + `tuya_set_credentials` + `tuya_connect` | `(TuyaDevice version host id key)` |
| `status()` | `tuya_refresh`, then `tuya_status_json` or the typed `tuya_dp_*_at` | `(d:status)` |
| `set_value(index, value)` | `tuya_set_bool`, `tuya_set_int`, `tuya_set_str`, `tuya_set_number` | `(d:set-value dp value)` |
| `set_multiple_values(data)` | `tuya_write_begin`, `tuya_write_*` for each, `tuya_write_commit` (one frame) | `(d:set-multiple-values '((dp value) ...))` |
| `turn_on(switch=1)`, `turn_off(switch=1)` | `tuya_set_bool(dev, switch, 1 or 0)` | `(d:turn-on [dp])`, `(d:turn-off [dp])` |
| `set_timer(num_secs, dps_id=0)` | `tuya_set_int` on the countdown data point (9, else 10) | `(d:set-timer secs [dp])` |
| `heartbeat()` | `tuya_ping` | `(d:heartbeat)` |
| `updatedps(index)` | `tuya_frame_build(dev, TUYA_CMD_UPDATEDPS, payload, ...)`, `tuya_send` | through `tuya:frame-build`, `tuya:send` |
| `detect_available_dps()` | the data points of `tuya_refresh` (`tuya_dp_count`, `tuya_dp_id_at`) | `(d:detect-dps)` |
| `generate_payload(command, data)` | `tuya_frame_build` | `tuya:frame-build` |
| `send(payload)` | `tuya_send` | `tuya:send` |
| `receive()` | `tuya_recv_frame`, `tuya_frame_decode` | `tuya:recv-frame`, `tuya:frame-decode` |
| `set_version(v)` | `tuya_set_protocol` | `tuya:set-protocol` |
| `set_socketPersistent(bool)` | the connection stays until `tuya_disconnect`; `tuya_reconnect` opens it again | `(d:reconnect)` |
| `set_socketNODELAY(bool)` | always on (set at connect) | always on |
| `set_socketRetryLimit(n)`, `set_socketRetryDelay(s)`, `set_retry(bool)` | `tuya_set_retry(dev, limit, delay_ms)` | `tuya:set-retry` |
| `set_socketTimeout(s)` | `tuya_set_timeout(dev, ms)` | `tuya:set-timeout` |
| `set_dpsUsed(dict)` | `tuya_set_poll_dps` | `tuya:set-poll-dps` |
| `close()` | `tuya_disconnect`; `tuya_free` frees the handle | `(d:destroy)` |
| `set_sendWait(s)` | none: the library does not pause between frames | none |
| `subscribe()` | none: gateway sub-devices are not supported | none |

## The classes

| tinytuya | seatuya newLISP |
|----------|-----------------|
| `OutletDevice` (`set_dimmer`) | `OutletDevice` (`set-dimmer`) |
| `CoverDevice` (`open_cover`, `close_cover`, `stop_cover`) | `CoverDevice` (`open-cover`, `close-cover`, `stop-cover`, `set-position`) |
| `BulbDevice` (`set_colour`, `set_hsv`, `set_white`, `set_brightness`, `set_colourtemp`, `set_mode`, ...) | `BulbDevice` (`set-colour`, `set-hsv`, `set-white`, `set-brightness`, `set-colourtemp`, `set-mode`, and the `-pct` forms) |
| the Contrib devices | `ThermostatDevice` (with `set-temperature-f`), `ClimateDevice`, `DoorbellDevice`, `IRRemoteControlDevice`, `RFRemoteControlDevice`, `InverterHeatPumpDevice`, `PresenceDetectorDevice`, `SocketDevice`, `BlanketDevice`, `FloorFanDevice`, `WiFiDualMeterDevice`, `TowelRailHeaterDevice`, `AtorchTemperatureControllerDevice`, `ColorfulX7Device`, `SoriaInverterDevice` |

## Module functions and tools

| tinytuya | seatuya |
|----------|---------|
| `python -m tinytuya wizard` | `seatuya-wizard` (C) and `seatuya-wizard.lsp` (newLISP) |
| `python -m tinytuya scan`, `deviceScan()`, `find_device()` | `tuyascan` (UDP discovery); the library does not scan yet |
| `Cloud(...)` | the newLISP cloud calls of `TuyaDevice` (cloud mode); the C cloud client is planned |
| `tinytuya.json`, `devices.json` | read and written as tinytuya does: `tinytuya.json(5)`; `tuya_conf_load_tinytuya` |

## Where seatuya differs

- Status is a code: every call returns an `int` (`TUYA_OK` or `TUYA_ERR_*`), and
  strings come out through `const char **` (POLICIES 3.3).  tinytuya returns a
  dict, or a dict with an `Error` key.
- Floats are text on the wire: `tuya_set_number(dev, dp, "2.5")` (POLICIES 3.2).
- A handle is not thread-safe: one thread at a time on a handle.
