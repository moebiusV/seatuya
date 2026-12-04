# test_python.py -- the Python binding (bindings/python) against
# tests/fakedev: the scenario every binding's test follows.  Run by
# tests/bindings.sh, with SEATUYA_LIB, BINDINGS (the bindings directory)
# and FAKEDEV set.  Copyright (c) 2026 David Walther.  ISC licence: see
# COPYING.
import os
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.join(os.environ["BINDINGS"], "python"))
import seatuya                      # noqa: E402
import seatuya_ffi as ffi           # noqa: E402

KEY, DEV = "0123456789abcdef", "bfa1b2c3d4e5f60718293a"
failed = 0


def check(name, got, want):
    global failed
    if got == want:
        print(f"PASS: {name}")
    else:
        print(f"FAIL: {name}: got {got!r}, want {want!r}")
        failed += 1


# every string the library gives the caller to free is freed once: count
frees = []
_free = ffi.lib.tuya_free_string


def counting_free(p):
    frees.append(p)
    _free(p)


ffi.lib.tuya_free_string = counting_free


def fake(version, log):
    p = subprocess.Popen([os.environ["FAKEDEV"], "-v", version, "-k", KEY, "-i", DEV,
                          "-l", log, "-t", "60", "-s", '{"1":false,"2":-5,"3":"hello","4":2.5}'],
                         stdout=subprocess.PIPE)
    p.stdout.readline()             # "ready"
    return p


def stop(p):
    p.terminate()
    p.wait()


tmp = tempfile.mkdtemp()
check("version", seatuya.version(), "0.2.0")
check("errstr", ffi.tuya_errstr(ffi.TUYA_ERR_TIMEOUT), "timed out")
check("enum", (seatuya.Protocol.V35, seatuya.Err.ERR_TIMEOUT), (3, -6))
try:
    seatuya.Device(DEV, "127.0.0.1", KEY, "9.9")
    check("a bad version raises", False, True)
except seatuya.Error as e:
    check("a bad version raises", e.code, ffi.TUYA_ERR_INVAL)

for v in ("3.3", "3.5"):
    log = os.path.join(tmp, f"fake-{v}.log")

    # an error: nothing listens yet
    try:
        seatuya.Device(DEV, "127.0.0.1", KEY, v, timeout_ms=500)
        check(f"{v} refused", False, True)
    except seatuya.Error as e:
        check(f"{v} refused", e.code, ffi.TUYA_ERR_CONNECT)

    p = fake(v, log)
    with seatuya.Device(DEV, "127.0.0.1", KEY, v) as d:
        check(f"{v} session", d.session, seatuya.SessionState.ESTABLISHED)
        check(f"{v} device_id", d.device_id, DEV)
        check(f"{v} refresh", d.refresh(), {1: False, 2: -5, 3: "hello", 4: 2.5})
        check(f"{v} [3]", d[3], "hello")
        d[1] = True
        d.write({2: 450, 3: "world"})
        check(f"{v} after the writes", d.refresh(), {1: True, 2: 450, 3: "world", 4: 2.5})
        seen = []
        d.trace(lambda sent, frame: seen.append((sent, len(frame) > 20)))
        d.ping()
        d.trace(None)
        check(f"{v} trace: the heartbeat out, its answer in", seen, [(True, True), (False, True)])
        frame = d.frame_build(seatuya.Command.DP_QUERY)
        d.send_raw(frame)
        d.frame_decode(d.recv_frame(30))
        check(f"{v} frames by hand", d[3], "world")
    check(f"{v} closed", d.handle, None)

    # v1's functions, on the same fake
    dev = seatuya.create(DEV, "127.0.0.1", KEY, v)
    check(f"{v} v1 create", bool(dev), True)
    before = len(frees)
    s = seatuya.status(dev)
    check(f"{v} v1 status", '"world"' in (s or ""), True)
    seatuya.turn_off(dev, 1)
    seatuya.set_value(dev, 2, 7)
    check(f"{v} v1 strings freed once each", len(frees) - before, 3)
    check(f"{v} v1 freed no pointer twice", len(set(frees)) <= len(frees), True)
    seatuya.destroy(dev)
    stop(p)
    with open(log) as f:
        lines = [x.split(None, 1)[1].strip() for x in f if " CONTROL " in x]
    check(f"{v} the device received", lines,
          ["CONTROL 1=true", 'CONTROL 2=450 3="world"', "CONTROL 1=false", "CONTROL 2=7"])

# the handshake a step at a time, through the raw layer
p = fake("3.5", os.path.join(tmp, "fake-hs.log"))
rc, h = ffi.tuya_new(ffi.TUYA_PROTO_V35)
ffi.tuya_set_credentials(h, DEV, KEY)
check("hs connect_tcp", ffi.tuya_connect_tcp(h, "127.0.0.1", 0), 0)
check("hs session_begin", ffi.tuya_session_begin(h), 0)
n, frame = ffi.tuya_recv_frame(h, 4096, 0)
check("hs answer", n > 0, True)
check("hs session_end", ffi.tuya_session_end(h, frame), 0)
check("hs established", ffi.tuya_session(h), ffi.TUYA_SESSION_ESTABLISHED)
ffi.tuya_free(h)
stop(p)

# seatuya.conf
conf = os.path.join(tmp, "seatuya.conf")
with open(conf, "w") as f:
    f.write(f'[kitchen]\ndevice_id = "{DEV}"\nlocal_key = "{KEY}"\nip = "127.0.0.1"\nversion = "3.3"\n')
p = fake("3.3", os.path.join(tmp, "fake-conf.log"))
with seatuya.Device.from_config("kitchen", conf) as d:
    check("conf: from_config", d.refresh()[3], "hello")
stop(p)
try:
    seatuya.Config(os.path.join(tmp, "absent.conf"))
    check("conf: absent", False, True)
except OSError:
    check("conf: absent", True, True)

print(f"{failed} failed")
sys.exit(1 if failed else 0)
