// seatuya.d.ts -- TypeScript declarations of seatuya.js, the idiomatic
// layer of the JavaScript binding.  Copyright (c) 2026 David Walther.  ISC
// licence: see COPYING.

/// <reference types="node" />

import * as ffi from './seatuya_ffi';

export type Pointer = ffi.Pointer;
/** a data point's value as the device gave it */
export type Value = boolean | number | string | object | null;

// ---- v1: constants
export const Command: typeof ffi.Command;
export const Protocol: typeof ffi.Protocol;
export const SessionState: typeof ffi.SessionState;
export const SocketState: typeof ffi.SocketState;
export const DEFAULT_PORT: number;
export const BUFSIZE: number;
export const DEFAULT_RETRY_LIMIT: number;
export const DEFAULT_RETRY_DELAY_MS: number;

// ---- v1: functions (deprecated with the C calls under them; seatuya(3))
export function version(): string;
/** @deprecated use new Device() */
export function create(deviceId: string, address: string, localKey: string, version: string): Pointer | null;
/** @deprecated use new Device(..., { connect: false }) */
export function alloc(version: string): Pointer | null;
/** @deprecated use Device.close() */
export function destroy(dev: Pointer | null): void;
export function setCredentials(dev: Pointer, deviceId: string, localKey: string): void;
export function getDeviceId(dev: Pointer): string | null;
export function getLocalKey(dev: Pointer): string | null;
export function getIp(dev: Pointer): string | null;
export function connect(dev: Pointer, hostname: string): boolean;
export function disconnect(dev: Pointer): void;
export function isConnected(dev: Pointer): boolean;
export function reconnect(dev: Pointer): boolean;
export function setRetryLimit(dev: Pointer, limit: number): void;
export function setRetryDelay(dev: Pointer, delayMs: number): void;
export function getRetryLimit(dev: Pointer): number;
export function getRetryDelay(dev: Pointer): number;
export function negotiateSession(dev: Pointer, key: string): boolean;
export function negotiateSessionStart(dev: Pointer, key: string): boolean;
export function negotiateSessionFinalize(dev: Pointer, buf: Buffer | Uint8Array, key: string): boolean;
export function getProtocol(dev: Pointer): number;
export function getSessionState(dev: Pointer): number;
export function getSocketState(dev: Pointer): number;
export function getLastError(dev: Pointer): number;
export function setAsyncMode(dev: Pointer, flag: boolean): void;
export function isSocketReadable(dev: Pointer): boolean;
export function isSocketWritable(dev: Pointer): boolean;
export function setSessionReady(dev: Pointer): boolean;
export function buildMessage(dev: Pointer, cmd: number, payload: string | null, key: string | null): Buffer | null;
export function decodeMessage(dev: Pointer, buf: Buffer | Uint8Array, key: string | null): string | null;
export function generatePayload(dev: Pointer, cmd: number, deviceId: string, datapoints?: string): string | null;
export function send(dev: Pointer, buf: Buffer | Uint8Array): number;
export function receive(dev: Pointer, maxsize?: number, minsize?: number): Buffer | null;
export function setValue(dev: Pointer, dp: number, value: boolean | number | string): string | null;
export function turnOn(dev: Pointer, switchDp?: number): string | null;
export function turnOff(dev: Pointer, switchDp?: number): string | null;
export function status(dev: Pointer): string | null;
export function heartbeat(dev: Pointer): string | null;
export function setDevice22(dev: Pointer, nullDpsJson?: string | null): void;
export function isDevice22(dev: Pointer): boolean;
/** the library, as koffi loaded it */
export const _lib: unknown;

// ---- 0.2.0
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
