#!/usr/bin/env node
// example.js -- the JavaScript binding, read-only: connect, read the data
// points, close.  Set TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and
// TUYA_VERSION, or TUYA_CONF_NAME for a device in seatuya.conf.
'use strict';

const seatuya = require('./seatuya.js');

console.log(`seatuya ${seatuya.version()}`);
const env = process.env;
const d = env.TUYA_CONF_NAME
  ? seatuya.Device.fromConfig(env.TUYA_CONF_NAME)
  : new seatuya.Device(env.TUYA_DEVICE_ID || '0123456789abcdef01234567',
    env.TUYA_IP || '192.168.1.50',
    env.TUYA_LOCAL_KEY || '0123456789abcdef',
    env.TUYA_VERSION || '3.4');
try {
  console.log(`protocol ${d.protocol}, established ${d.established}`);
  for (const [dp, value] of [...d.refresh()].sort((a, b) => a[0] - b[0]))
    console.log(`  dp ${dp}: ${JSON.stringify(value)}`);
} finally {
  d.close();
}
