// test_node.js -- the JavaScript binding (bindings/node) against
// tests/fakedev: the scenario every binding's test follows.  Run by
// tests/bindings.sh, with SEATUYA_LIB, BINDINGS, FAKEDEV and TMPDIR_BIND
// set.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
'use strict';

const path = require('path');
const fs = require('fs');
const { spawn } = require('child_process');
const assert = require('assert');

const B = path.join(process.env.BINDINGS, 'node');
const seatuya = require(path.join(B, 'seatuya.js'));
const F = seatuya.ffi;

const KEY = '0123456789abcdef';
const DEV = 'bfa1b2c3d4e5f60718293a';
const TMP = process.env.TMPDIR_BIND || '.';
let failed = 0;

function check(name, got, want) {
  try {
    assert.deepStrictEqual(got, want);
    console.log(`PASS: ${name}`);
  } catch (e) {
    console.log(`FAIL: ${name}: got ${JSON.stringify(got)}, want ${JSON.stringify(want)}`);
    failed++;
  }
}

// every string the library gives the caller to free is freed once: count
const frees = [];
const realFree = F.c.tuya_free_string;
F.c.tuya_free_string = (p) => { frees.push(F.koffi.address(p)); realFree(p); };

function fake(version, log) {
  const p = spawn(process.env.FAKEDEV, ['-v', version, '-k', KEY, '-i', DEV, '-l', log, '-t', '60',
    '-s', '{"1":false,"2":-5,"3":"hello","4":2.5}'], { stdio: ['ignore', 'pipe', 'inherit'] });
  return new Promise((resolve) => p.stdout.once('data', () => resolve(p)));
}

function stop(p) {
  return new Promise((resolve) => { p.once('exit', resolve); p.kill('SIGTERM'); });
}

function controls(log) {
  return fs.readFileSync(log, 'utf8').split('\n').filter((l) => l.includes(' CONTROL '))
    .map((l) => l.slice(l.indexOf(' ') + 1).trim());
}

function code(fn) {
  try { fn(); return null; } catch (e) { return e instanceof seatuya.SeatuyaError ? e.code : String(e); }
}

async function main() {
  check('version', seatuya.version(), '0.2.0');
  check('enum', [seatuya.Err.ERR_TIMEOUT, seatuya.Protocol.V35], [-6, 3]);
  check('a bad version throws', code(() => new seatuya.Device(DEV, '127.0.0.1', KEY, '9.9')), F.TUYA_ERR_INVAL);

  for (const v of ['3.3', '3.5']) {
    const log = path.join(TMP, `fake-node-${v}.log`);
    check(`${v} refused`, code(() => new seatuya.Device(DEV, '127.0.0.1', KEY, v)), F.TUYA_ERR_CONNECT);

    const f = await fake(v, log);
    const d = new seatuya.Device(DEV, '127.0.0.1', KEY, v);
    check(`${v} established`, d.established, true);
    check(`${v} deviceId`, d.deviceId, DEV);
    check(`${v} refresh`, d.refresh(), new Map([[1, false], [2, -5], [3, 'hello'], [4, 2.5]]));
    check(`${v} get(3)`, d.get(3), 'hello');
    d.set(1, true);
    d.write({ 2: 450, 3: 'world' });
    check(`${v} after the writes`, d.refresh(), new Map([[1, true], [2, 450], [3, 'world'], [4, 2.5]]));
    const seen = [];
    d.trace((sent, frame) => seen.push([sent, frame.length > 20]));
    d.ping();
    d.trace(null);
    check(`${v} trace: the heartbeat out, its answer in`, seen, [[true, true], [false, true]]);
    d.sendRaw(d.frameBuild(F.TUYA_CMD_DP_QUERY));
    d.frameDecode(d.recvFrame(30));
    check(`${v} frames by hand`, d.get(3), 'world');
    d.close();
    d.close();

    // v1's functions, on the same fake
    const dev = seatuya.create(DEV, '127.0.0.1', KEY, v);
    check(`${v} v1 isConnected`, seatuya.isConnected(dev), true);
    const before = frees.length;
    check(`${v} v1 status`, String(seatuya.status(dev)).includes('"world"'), true);
    seatuya.turnOff(dev, 1);
    seatuya.setValue(dev, 2, 7);
    check(`${v} v1 strings freed once each`, frees.length - before, 3);
    seatuya.destroy(dev);
    await stop(f);
    check(`${v} the device received`, controls(log),
      ['CONTROL 1=true', 'CONTROL 2=450 3="world"', 'CONTROL 1=false', 'CONTROL 2=7']);
  }

  // the handshake a step at a time, through the raw layer
  {
    const f = await fake('3.5', path.join(TMP, 'fake-node-hs.log'));
    const [rc, h] = F.tuya_new(F.TUYA_PROTO_V35);
    check('hs new', rc, 0);
    F.tuya_set_credentials(h, DEV, KEY);
    check('hs connect_tcp', F.tuya_connect_tcp(h, '127.0.0.1', 0), 0);
    check('hs session_begin', F.tuya_session_begin(h), 0);
    const [n, frame] = F.tuya_recv_frame(h, 4096, 0);
    check('hs answer', n > 0 && frame.length === n, true);
    check('hs session_end', F.tuya_session_end(h, frame), 0);
    check('hs established', F.tuya_session(h), F.TUYA_SESSION_ESTABLISHED);
    F.tuya_free(h);
    await stop(f);
  }

  // seatuya.conf
  {
    const conf = path.join(TMP, 'seatuya-node.conf');
    fs.writeFileSync(conf, `[kitchen]\ndevice_id = "${DEV}"\nlocal_key = "${KEY}"\nip = "127.0.0.1"\nversion = "3.3"\n`);
    const f = await fake('3.3', path.join(TMP, 'fake-node-conf.log'));
    const d = seatuya.Device.fromConfig('kitchen', conf);
    check('conf: fromConfig', d.refresh().get(3), 'hello');
    d.close();
    await stop(f);
    let threw = false;
    try { new seatuya.Config(path.join(TMP, 'absent.conf')); } catch (e) { threw = true; }
    check('conf: absent', threw, true);
  }

  console.log(`${failed} failed`);
  process.exit(failed ? 1 : 0);
}

main().catch((e) => { console.log(`FAIL: ${e.stack}`); process.exit(1); });
