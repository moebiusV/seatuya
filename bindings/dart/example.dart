// example.dart -- the Dart binding, read-only: dart run example.dart (from
// a package that depends on seatuya), with TUYA_DEVICE_ID, TUYA_LOCAL_KEY,
// TUYA_IP and TUYA_VERSION set.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

import 'dart:io';

import 'package:seatuya/seatuya.dart';

void main() {
  final env = Platform.environment;
  final deviceId = env['TUYA_DEVICE_ID'] ?? '0123456789abcdef01234567';
  final localKey = env['TUYA_LOCAL_KEY'] ?? '0123456789abcdef';
  final ip = env['TUYA_IP'] ?? '192.168.1.50';
  final ver = env['TUYA_VERSION'] ?? '3.4';

  stdout.writeln('seatuya version: ${tuya_version()}');
  final d = Device.open(deviceId, ip, localKey, ver);
  try {
    final dps = d.refresh();
    for (final dp in dps.keys.toList()..sort()) {
      stdout.writeln('dp $dp: ${dps[dp]}');
    }
  } finally {
    d.close();
  }
}
