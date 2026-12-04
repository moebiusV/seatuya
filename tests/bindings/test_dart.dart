// test_dart.dart -- the Dart binding (bindings/dart) against tests/fakedev:
// the scenario every binding's test follows.  Run by tests/bindings.sh
// from a copy of the package with this file in its bin/, with FAKEDEV,
// TMPDIR_BIND and SEATUYA_LIB set.  Copyright (c) 2026 David Walther.
// ISC licence: see COPYING.

// ignore_for_file: deprecated_member_use, avoid_print

import 'dart:convert';
import 'dart:io';
import 'dart:typed_data';

import 'package:seatuya/seatuya.dart';

const key = '0123456789abcdef';
const dev = 'bfa1b2c3d4e5f60718293a';
final tmp = Platform.environment['TMPDIR_BIND'] ?? '.';
var failed = 0;

String show(Object? v) => jsonEncode(v, toEncodable: (o) => o.toString());

void check(String name, Object? got, Object? want) {
  if (show(got) == show(want)) {
    print('PASS: $name');
  } else {
    print('FAIL: $name: got ${show(got)}, want ${show(want)}');
    failed++;
  }
}

// a fakedev, started and ready
Future<Process> fake(String version, String log) async {
  final p = await Process.start(Platform.environment['FAKEDEV']!, [
    '-v', version, '-k', key, '-i', dev, '-l', log, '-t', '60',
    '-s', '{"1":false,"2":-5,"3":"hello","4":2.5}'
  ]);
  await p.stdout.transform(utf8.decoder).transform(const LineSplitter()).first;
  return p;
}

Future<void> stop(Process p) async {
  p.kill();
  await p.exitCode;
}

List<String> controls(String log) => File(log)
    .readAsLinesSync()
    .where((l) => l.contains(' CONTROL '))
    .map((l) => l.replaceFirst(RegExp(r'^\S+\s+'), '').trim())
    .toList();

Object code(void Function() fn) {
  try {
    fn();
    return 0;
  } on SeatuyaException catch (e) {
    return e.code;
  }
}

Future<void> main() async {
  check('version', version(), '0.2.0');
  check('enum', [TUYA_ERR_TIMEOUT, TuyaProtocol.V35, Proto.v35], [-6, 3, 3]);
  check('errstr', SeatuyaException(-6).message, tuya_errstr(-6));
  check('a bad version', code(() => Device.open(dev, '127.0.0.1', key, '9.9')), TUYA_ERR_INVAL);

  for (final v in ['3.3', '3.5']) {
    final log = '$tmp/fake-dart-$v.log';
    check('$v refused', code(() => Device.open(dev, '127.0.0.1', key, v)), TUYA_ERR_CONNECT);

    final f = await fake(v, log);
    final d = Device.open(dev, '127.0.0.1', key, v);
    check('$v established', d.isEstablished, true);
    check('$v deviceId', d.deviceId, dev);
    check('$v protocol', d.protocol, v);
    check('$v refresh', d.refresh(), {1: false, 2: -5, 3: 'hello', 4: 2.5});
    check('$v get(3)', d[3], 'hello');
    check('$v absent', d[99], null);
    d[1] = true;
    d.write({3: 'world', 2: 450});
    check('$v after the writes', d.refresh(), {1: true, 2: 450, 3: 'world', 4: 2.5});
    final seen = <String>[];
    d.trace((sent, frame) => seen.add('${sent ? 'out' : 'in'}${frame.length > 20 ? ' frame' : ''}'));
    d.ping();
    d.trace(null);
    check('$v trace: the heartbeat out, its answer in', seen, ['out frame', 'in frame']);
    final fr = d.frameBuild(TUYA_CMD_DP_QUERY);
    d.sendRaw(fr);
    d.frameDecode(d.recvFrame(30));
    check('$v frames by hand', d.get(3), 'world');
    check('$v statusJson', d.statusJson?.contains('"world"'), true);
    d.close();
    d.close();

    // v1's functions on the same fake
    final old = create(dev, '127.0.0.1', key, v);
    check('$v v1 isConnected', isConnected(old), true);
    check('$v v1 status', status(old)?.contains('"world"'), true);
    turnOff(old, 1);
    setValue(old, 2, 7);
    check('$v v1 getProtocol', getProtocol(old), v == '3.3' ? Proto.v33 : Proto.v35);
    destroy(old);
    await stop(f);
    check('$v the device received', controls(log),
        ['CONTROL 1=true', 'CONTROL 2=450 3="world"', 'CONTROL 1=false', 'CONTROL 2=7']);
  }

  // the handshake a step at a time, through the raw layer
  {
    final f = await fake('3.5', '$tmp/fake-dart-hs.log');
    final (rc, h) = tuya_new(TUYA_PROTO_V35);
    check('hs new', rc, 0);
    tuya_set_credentials(h, dev, key);
    check('hs connect_tcp', tuya_connect_tcp(h, '127.0.0.1', 0), 0);
    check('hs session_begin', tuya_session_begin(h), 0);
    final (n, Uint8List buf) = tuya_recv_frame(h, 0, 4096);
    check('hs answer', n > 0, true);
    check('hs session_end', tuya_session_end(h, buf), 0);
    check('hs established', tuya_session(h), TUYA_SESSION_ESTABLISHED);
    tuya_free(h);
    await stop(f);
  }

  // seatuya.conf
  {
    final conf = '$tmp/seatuya-dart.conf';
    File(conf).writeAsStringSync(
        '[kitchen]\ndevice_id = "$dev"\nlocal_key = "$key"\nip = "127.0.0.1"\nversion = "3.3"\n');
    final f = await fake('3.3', '$tmp/fake-dart-conf.log');
    final d = Device.fromConfig('kitchen', conf);
    check('conf: fromConfig', d.refresh()[3], 'hello');
    d.close();
    await stop(f);
    final c = Config.load(conf);
    check('conf: get', c.get('kitchen', 'version'), '3.3');
    check('conf: absent key', c.get('kitchen', 'nothing'), null);
    c.close();
    c.close();
    var threw = false;
    try {
      Config.load('$tmp/absent.conf');
    } on StateError {
      threw = true;
    }
    check('conf: absent file', threw, true);
  }

  print('$failed failed');
  exit(failed > 0 ? 1 : 0);
}
