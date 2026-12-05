// test_node_types.ts -- the TypeScript declarations of the JavaScript
// binding, checked by tsc --noEmit in tests/bindings.sh (never run).
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
import * as seatuya from 'seatuya';
import { Device, SeatuyaError, ffi } from 'seatuya';

const d: Device = new Device('id', '192.168.1.50', 'key', '3.5', { timeoutMs: 2000 });
const m: Map<number, seatuya.Value> = d.refresh();
d.set(1, true);
d.write({ 1: true, 2: 450, 3: 'x' });
d.trace((sent: boolean, frame: Buffer) => { void sent; void frame; });
const f: Buffer = d.frameBuild(ffi.Command.DP_QUERY);
d.frameDecode(f);
const [rc, h] = ffi.tuya_new(ffi.TUYA_PROTO_V35);
const n: number = rc;
if (h) ffi.tuya_free(h);
const s: string | null = d.statusJson();
const v: string = seatuya.version();
try { d.ping(); } catch (e) { if (e instanceof SeatuyaError) { const c: number = e.code; void c; } }
void m; void n; void s; void v;
d.close();
