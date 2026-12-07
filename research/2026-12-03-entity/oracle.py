#! /usr/bin/env python3
"""oracle.py -- what tuya-local itself reads and writes, for test_entity.

    python3 -I oracle.py VENDOR_TUYA_LOCAL [STEM ...] > expected.txt

Runs tuya-local's own helpers/device_config.py (vendored in
vendor/tuya-local, unchanged) on every property of every model, against a
made-up device whose state is drawn from each dp's raw values (its maps,
its list members, its conditions' values, its range's ends and middle,
plausible bytes for packed values) and the values of the dps its rules
read (the constraint, redirect, mirror and available dps), and prints:

    G <TAB> stem <TAB> entity index <TAB> dp name <TAB> state <TAB> result
    S <TAB> stem <TAB> entity index <TAB> dp name <TAB> state <TAB> text <TAB> result

state: "ID=TAGGED|..."; a G result is TAGGED, or E when tuya-local raised;
an S result is "ID=JSON;..." (get_values_to_set's dict, in order), or E.
TAGGED is n: (None), b:1 / b:0, i:INT, f:REPR, s:TEXT.  Text fields are
%-escaped (%, TAB, newline, CR, |, ;).  A unixtime value is its integer
(seatuya keeps it so), not a datetime.

The text to set is typed as seatuya types it (entity.c, from_text): a
string value of the dp's maps that equals it stays a string; else true,
false, an integer or a decimal number are what they say; else a string.

Home Assistant is not needed: two stand-ins replace the two names
device_config.py takes from it (slugify, load_yaml: PyYAML's SafeLoader,
the YAML 1.1 that Home Assistant's loader is built on).
"""

import importlib.util
import json
import os
import sys
import types
from base64 import b64encode
from datetime import datetime

import yaml

sys.dont_write_bytecode = True   # leave the vendored tree as it is


def load(vendor):
    """tuya-local's device_config, with stand-in packages around it."""
    base = os.path.join(vendor, "custom_components", "tuya_local")
    ha = types.ModuleType("homeassistant")
    hu = types.ModuleType("homeassistant.util")
    hy = types.ModuleType("homeassistant.util.yaml")
    hu.slugify = lambda s, separator="_": s   # names only; values do not use it

    def load_yaml(path):
        with open(path, encoding="utf-8") as f:
            return yaml.load(f, Loader=yaml.SafeLoader)

    hy.load_yaml = load_yaml
    sys.modules.update({"homeassistant": ha, "homeassistant.util": hu,
                        "homeassistant.util.yaml": hy})
    for name, path in (("custom_components", os.path.join(vendor, "custom_components")),
                       ("custom_components.tuya_local", base),
                       ("custom_components.tuya_local.helpers", os.path.join(base, "helpers")),
                       ("custom_components.tuya_local.devices", os.path.join(base, "devices"))):
        m = types.ModuleType(name)
        m.__path__ = [path]
        m.__file__ = os.path.join(path, "__init__.py")
        sys.modules[name] = m
    spec = importlib.util.spec_from_file_location(
        "custom_components.tuya_local.helpers.device_config",
        os.path.join(base, "helpers", "device_config.py"))
    dc = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = dc
    spec.loader.exec_module(dc)
    return dc, os.path.join(base, "devices")


class Device:
    """tuya-local's device, as far as the rules ask of it."""

    def __init__(self, state):
        self.state = state
        self.name = "oracle"
        self.has_returned_state = True

    def get_property(self, dps_id):
        return self.state.get(dps_id)


def esc(s):
    out = []
    for ch in s:
        if ch in "%\t\n\r|;":
            out.append("%%%02X" % ord(ch))
        else:
            out.append(ch)
    return "".join(out)


def tagged(v):
    if v is None:
        return "n:"
    if isinstance(v, bool):
        return "b:1" if v else "b:0"
    if isinstance(v, datetime):
        return "i:%d" % int(v.timestamp())
    if isinstance(v, int):
        return "i:%d" % v
    if isinstance(v, float):
        return "f:" + repr(v)
    if isinstance(v, str):
        return "s:" + esc(v)
    raise TypeError(type(v))


def text_of(v):
    """a value as seatuya writes it, as text"""
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, float):
        return repr(v)
    return str(v)


def maps_of(dpconf):
    """every mapping dict of a dp: maps, their conditions, theirs"""
    for m in dpconf.get("mapping", []) or []:
        yield m
        for c in m.get("conditions", []) or []:
            yield c
            for mm in c.get("mapping", []) or []:
                yield mm


def from_text(dpconf, text):
    """entity.c's from_text"""
    for m in maps_of(dpconf):
        if isinstance(m.get("value"), str) and m["value"] == text:
            return text
    if text == "true":
        return True
    if text == "false":
        return False
    t = text[1:] if text[:1] in "+-" else text
    if t and t.isascii() and t.isdigit():
        return int(text)
    if ("." in text or "e" in text or "E" in text):
        try:
            return float(text)
        except ValueError:
            pass
    return text


def plausible_bytes(n):
    return [bytes(n), bytes([0xFF] * n), bytes((0x5A + 37 * i) & 0xFF for i in range(n))]


def candidates(dpconf):
    """raw values a device might report for this dp"""
    t = dpconf["type"]
    out = []

    def add(v):
        if v is None or any(type(v) is type(x) and v == x for x in out):
            return
        out.append(v)

    mask = dpconf.get("mask")
    if t in ("base64", "hex") and mask:
        for b in plausible_bytes(len(mask) // 2):
            add(b64encode(b).decode() if t == "base64" else b.hex())
    for m in dpconf.get("mapping", []) or []:
        dv = m.get("dps_val")
        if isinstance(dv, list):
            for x in dv:
                add(x)
        else:
            add(dv)
    r = dpconf.get("range")
    if r and "min" in r and "max" in r and t in ("integer", "bitfield", "unixtime"):
        add(r["min"])
        add(r["max"])
        add((r["min"] + r["max"]) // 2)
    if t == "boolean":
        add(True)
        add(False)
    elif t in ("integer", "bitfield"):
        add(0)
        add(1)
    elif t == "utf16b64":
        add(b64encode("abc".encode("utf-16-be")).decode())
    elif t == "base64" and not mask:
        add(b64encode(b"\x00\x01\x02").decode())
    elif t == "hex" and not mask:
        add("00ff")
    elif t in ("string", "json"):
        add("")
    return out[:8]


def referenced(dpconf):
    """the names of the dps this dp's rules read"""
    names = []
    for m in maps_of(dpconf):
        for k in ("constraint", "value_redirect", "value_mirror", "available"):
            if k in m and m[k] not in names:
                names.append(m[k])
    return names


def state_text(state):
    return "|".join("%s=%s" % (k, tagged(v)) for k, v in state.items())


def main():
    vendor = sys.argv[1]
    dc, devdir = load(vendor)
    stems = sys.argv[2:] or sorted(f[:-5] for f in os.listdir(devdir) if f.endswith(".yaml"))
    w = sys.stdout.write
    try:
        with open(os.path.join(vendor, "VERSION"), encoding="utf-8") as f:
            version = f.read().split()[0]
    except OSError:
        version = "unknown"
    w("# tuya-local %s, helpers/device_config.py, as run by\n"
      "# python3 -I research/2026-12-03-entity/oracle.py vendor/tuya-local%s\n"
      % (version, "".join(" " + x for x in sys.argv[2:])))
    for stem in stems:
        cfg = dc.TuyaDeviceConfig(stem + ".yaml")
        if not cfg._config.get("entities"):
            continue
        for ei, ent in enumerate(cfg.all_entities()):
            confs = {}
            for d in ent._config["dps"]:
                confs.setdefault(d["name"], d)
            cands = {n: candidates(d) for n, d in confs.items()}
            ids = {n: str(d["id"]) for n, d in confs.items()}
            first = {n: c[0] for n, c in cands.items() if c}
            for name, dconf in confs.items():
                myid = ids[name]
                contexts = [{}, {ids[n]: v for n, v in first.items() if n != name}]
                for r in referenced(dconf):
                    if r in cands and r != name:
                        for v in cands[r]:
                            contexts.append({ids[r]: v})
                seen = set()
                gets = []
                for ctx in contexts:
                    for v in [None] + cands[name]:
                        st = dict(ctx)
                        if v is not None:
                            st[myid] = v
                        key = state_text(st)
                        if key in seen:
                            continue
                        seen.add(key)
                        gets.append(st)
                for st in gets:
                    dp = ent.find_dps(name)
                    try:
                        res = tagged(dp.get_value(Device(st)))
                    except Exception:
                        res = "E"
                    w("G\t%s\t%d\t%s\t%s\t%s\n" % (stem, ei, esc(name), state_text(st), res))
                # writes: from the states with this dp at its first value
                for st in gets:
                    if myid not in st or st[myid] != cands[name][0]:
                        continue
                    dev = Device(st)
                    dp = ent.find_dps(name)
                    texts = []
                    try:
                        for v in dp.values(dev):
                            if v is not None:
                                texts.append(text_of(v))
                        rr = dp.range(dev)
                        if rr:
                            texts += [text_of(rr[0]), text_of(rr[1]),
                                      text_of((rr[0] + rr[1]) / 2)]
                    except Exception:
                        pass
                    if dconf["type"] == "boolean":
                        texts += ["true", "false"]
                    texts = list(dict.fromkeys(texts))[:8]
                    for text in texts:
                        dp = ent.find_dps(name)
                        try:
                            out = dp.get_values_to_set(Device(st), from_text(dconf, text))
                            res = ";".join("%s=%s" % (k, esc(json.dumps(v)))
                                           for k, v in out.items())
                        except Exception:
                            res = "E"
                        w("S\t%s\t%d\t%s\t%s\t%s\t%s\n" % (stem, ei, esc(name), state_text(st),
                                                         esc(text), res))


if __name__ == "__main__":
    main()
