// seatuya.d.ts -- TypeScript declarations of seatuya.js, the idiomatic
// layer of the JavaScript binding.  Copyright (c) 2026 David Walther.  ISC
// licence: see COPYING.

/// <reference types="node" />

import * as ffi from './seatuya_ffi';

export type Pointer = ffi.Pointer;
/** a data point's value as the device gave it */
export type Value = boolean | number | string | object | null;

/** the library's version, "0.2.0" */
export function version(): string;

/** the raw layer: every C call under its C name */
export { ffi };
export const Err: typeof ffi.Err;
export const ValueType: typeof ffi.ValueType;
export const MAX_FRAME: number;

/** a call failed: code is its status, a negative TUYA_ERR_* */
export class SeatuyaError extends Error {
  readonly code: number;
  constructor(code: number, what?: string);
}

/** "3.5" (or a TUYA_PROTO_* number) as a TUYA_PROTO_* number */
export function parseProtocol(v: string | number): number;

/** seatuya.conf (seatuya.conf(5)), or a tinytuya.json */
export class Config {
  constructor(path?: string | null, opts?: { tinytuya?: boolean });
  /** KEY in [TABLE] (null: tinytuya.json's top level), or null */
  get(table: string | null, key: string): string | null;
  close(): void;
}

export interface DeviceOptions {
  port?: number;
  timeoutMs?: number;
  connect?: boolean;
}

/** one device, connected; freed by close(), or when it is collected */
export class Device {
  constructor(deviceId: string, host: string, localKey: string, version?: string | number, opts?: DeviceOptions);
  /** the device [NAME] of seatuya.conf (PATH, or the usual place) */
  static fromConfig(name: string, path?: string | null, opts?: DeviceOptions): Device;
  /** the raw handle, for the calls of ffi */
  readonly handle: Pointer;
  close(): void;

  reconnect(): void;
  disconnect(): void;
  readonly deviceId: string | null;
  readonly localKey: string | null;
  readonly host: string | null;
  readonly protocol: string | null;
  readonly session: number;
  readonly socket: number;
  readonly fd: number;
  readonly connected: boolean;
  readonly established: boolean;
  timeoutMs: number;
  setRetry(limit: number, delayMs: number): void;

  /** ask the device for its data points */
  refresh(): Map<number, Value>;
  /** the data points the last exchange left */
  dps(): Map<number, Value>;
  get(dp: number): Value;
  set(dp: number, value: boolean | number | string): void;
  /** several data points in one frame */
  write(values: Record<number, boolean | number | string> | Map<number, boolean | number | string> | Array<[number, boolean | number | string]>): void;
  ping(): void;
  statusJson(): string | null;

  frameBuild(cmd: number, payload?: string | null): Buffer;
  frameDecode(frame: Buffer | Uint8Array): void;
  sendRaw(data: Buffer | Uint8Array | string): number;
  recvFrame(minsize?: number): Buffer;
  /** fn(sent, frame) for every frame sent (true) or received; null stops */
  trace(fn: ((sent: boolean, frame: Buffer) => void) | null): void;
}
