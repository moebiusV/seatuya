// Package seatuya is the Go binding of libseatuya: local control of Tuya
// devices.  It is the idiomatic layer, over seatuya/raw (every C call,
// made by tools/genapi from api/seatuya.api).
//
// The 0.2.0 way:
//
//	d, err := seatuya.Open(deviceID, "192.168.1.50", localKey, "3.5")
//	if err != nil { ... }
//	defer d.Close()
//	dps, err := d.Refresh()            // map[int]any{1: true, 2: 450, 3: "hello"}
//	err = d.Set(1, true)               // one data point
//	err = d.Write(map[int]any{1: true, 2: 500})  // several, in one frame
//	k, err := seatuya.FromConfig("sousvide", "") // from seatuya.conf
//
// A failed call returns an *Error, whose Code is the TUYA_ERR_* status.
// v1's functions and methods (Create, Status, TurnOn, SetValue, Destroy
// and the rest) keep their names and work as before; they are deprecated
// with the C calls under them, and seatuya(3) says what replaces each.
// The strings they return are now freed (they leaked before).
//
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package seatuya

/*
#cgo LDFLAGS: -lseatuya
#include <stdlib.h>
#include <seatuya/seatuya.h>
*/
import "C"
import (
	"encoding/json"
	"fmt"
	"runtime"
	"sort"
	"strconv"
	"unsafe"

	"seatuya/raw"
)

// ── Enums ──
type Command int

const (
	CmdUDP Command = iota
	CmdAPConfig
	CmdActive
	CmdBind
	CmdRenameGW
	CmdRenameDevice
	CmdUnbind
	CmdControl
	CmdStatus
	CmdHeartBeat
	CmdDPQuery
	CmdQueryWiFi
	CmdTokenBind
	CmdControlNew
	CmdEnableWiFi
	_               // 15 gap
	CmdDPQueryNew   = 16
	CmdSceneExecute = 17
	CmdUpdateDPS    = 18
	CmdUDPNew       = 19
	CmdAPConfigNew  = 20
	// ... gaps ...
	CmdGetLocalTime       = 28
	CmdWeatherOpen        = 32
	CmdWeatherData        = 33
	CmdStateUploadSyn     = 34
	CmdStateUploadSynRecv = 35
	CmdHeartBeatStop      = 37
	CmdStreamTrans        = 38
	CmdGetWiFiStatus      = 43
	CmdWiFiConnectTest    = 44
	CmdGetMAC             = 45
	CmdGetIRStatus        = 46
	CmdIRTXTest           = 47
	CmdLanGWActive        = 240
	CmdLanSubDevRequest   = 241
	CmdLanDeleteSubDev    = 242
	CmdLanReportSubDev    = 243
	CmdLanScene           = 244
	CmdLanPubCloudCfg     = 245
	CmdLanPubAppCfg       = 246
	CmdLanExportAppCfg    = 247
	CmdLanPubScenePanel   = 248
	CmdLanRemoveGW        = 249
	CmdLanCheckGWUpdate   = 250
	CmdLanGWUpdate        = 251
	CmdLanSetGWChannel    = 252
)

type Protocol int

const (
	ProtoV31 Protocol = iota
	ProtoV33
	ProtoV34
	ProtoV35
)

type SessionState int

const (
	SessionInvalid SessionState = iota
	SessionStarting
	SessionFinalizing
	SessionEstablished
)

type SocketState int

const (
	SockNoSuchHost SocketState = iota
	SockNoSockAvail
	SockFailed
	SockDisconnected
	SockConnecting
	SockConnected
	SockReady
	SockReceiving
)

// ── Constants ──
const (
	DefaultPort       = 6668
	Bufsize           = 1024
	DefaultRetryLimit = 5
	DefaultRetryDelay = 100
)

// ── Device handle ──

// Device is one device: v1's handle, and the 0.2.0 one.
type Device struct {
	handle *C.tuya_device_t
}

func (d *Device) raw() raw.Device { return raw.Device(unsafe.Pointer(d.handle)) }

// Version returns the library version string.
func Version() string {
	return raw.Version()
}

// Create allocates, connects, and negotiates a session in one call.
//
// Deprecated: use Open.
func Create(deviceID, address, localKey, version string) (*Device, error) {
	h := raw.Create(deviceID, address, localKey, version)
	if h == nil {
		return nil, fmt.Errorf("tuya_create failed")
	}
	return &Device{handle: (*C.tuya_device_t)(unsafe.Pointer(h))}, nil
}

// Destroy frees the device handle and all resources (as Close does).
func (d *Device) Destroy() {
	d.Close()
}

// ── Credentials ──

func (d *Device) SetCredentials(deviceID, localKey string) {
	raw.SetCredentials(d.raw(), deviceID, localKey)
}

func (d *Device) DeviceID() string { return raw.GetDeviceId(d.raw()) }
func (d *Device) LocalKey() string { return raw.GetLocalKey(d.raw()) }
func (d *Device) IP() string       { return raw.GetIp(d.raw()) }

// ── Connection ──

func (d *Device) Connect(hostname string) bool { return raw.Connect(d.raw(), hostname) }
func (d *Device) Disconnect()                  { raw.Disconnect(d.raw()) }
func (d *Device) IsConnected() bool            { return raw.IsConnected(d.raw()) }
func (d *Device) Reconnect() bool              { return raw.Reconnect(d.raw()) }

// ── Retry ──

func (d *Device) SetRetryLimit(limit int) { raw.SetRetryLimit(d.raw(), limit) }
func (d *Device) SetRetryDelay(ms int)    { raw.SetRetryDelay(d.raw(), ms) }
func (d *Device) RetryLimit() int         { return raw.RetryLimit(d.raw()) }
func (d *Device) RetryDelay() int         { return raw.RetryDelay(d.raw()) }

// ── Session ──

func (d *Device) NegotiateSession(key string) bool { return raw.NegotiateSession(d.raw(), key) }

// ── State queries ──

func (d *Device) Protocol() Protocol         { return Protocol(raw.GetProtocol(d.raw())) }
func (d *Device) SessionState() SessionState { return SessionState(raw.GetSessionState(d.raw())) }
func (d *Device) SocketState() SocketState   { return SocketState(raw.GetSocketState(d.raw())) }
func (d *Device) LastError() int             { return raw.GetLastError(d.raw()) }

// ── Async ──

func (d *Device) SetAsyncMode(flag bool) { raw.SetAsyncMode(d.raw(), flag) }

// ── High-level round-trip ──

func (d *Device) SetValueBool(dp int, value bool) string {
	return raw.SetValueBool(d.raw(), dp, value)
}

func (d *Device) SetValueInt(dp, value int) string {
	return raw.SetValueInt(d.raw(), dp, value)
}

func (d *Device) SetValueString(dp int, value string) string {
	return raw.SetValueString(d.raw(), dp, value)
}

func (d *Device) SetValueFloat(dp int, value float64) string {
	return raw.SetValueFloat(d.raw(), dp, value)
}

func (d *Device) SetValue(dp int, value interface{}) string {
	switch v := value.(type) {
	case bool:
		return d.SetValueBool(dp, v)
	case int:
		return d.SetValueInt(dp, v)
	case float64:
		return d.SetValueFloat(dp, v)
	case string:
		return d.SetValueString(dp, v)
	default:
		return d.SetValueString(dp, fmt.Sprint(v))
	}
}

func (d *Device) TurnOn(switchDp int) string  { return raw.TurnOn(d.raw(), switchDp) }
func (d *Device) TurnOff(switchDp int) string { return raw.TurnOff(d.raw(), switchDp) }
func (d *Device) Status() string              { return raw.Status(d.raw()) }
func (d *Device) Heartbeat() string           { return raw.Heartbeat(d.raw()) }

// ── device22 ──

func (d *Device) SetDevice22(nullDPSJson string) {
	cJSON := C.CString(nullDPSJson)
	defer C.free(unsafe.Pointer(cJSON))
	C.tuya_set_device22(d.handle, cJSON)
}

func (d *Device) IsDevice22() bool { return raw.IsDevice22(d.raw()) }

// ── 0.2.0 ──

// Error is a failed call: Code is its status, a negative TUYA_ERR_*.
type Error struct {
	Code int
	What string
}

func (e *Error) Error() string {
	if e.What == "" {
		return raw.Errstr(e.Code)
	}
	return e.What + ": " + raw.Errstr(e.Code)
}

func check(rc int, what string) error {
	if rc < 0 {
		return &Error{rc, what}
	}
	return nil
}

// ParseProtocol is "3.5" as a TUYA_PROTO_* value.
func ParseProtocol(version string) (int, error) {
	rc, p := raw.ProtocolParse(version)
	if err := check(rc, "protocol "+strconv.Quote(version)); err != nil {
		return 0, err
	}
	return p, nil
}

// Options are Open's: Port 0 is the default, TimeoutMs 0 the library's;
// NoConnect leaves the device unconnected.
type Options struct {
	Port      int
	TimeoutMs int
	NoConnect bool
}

// Open makes a device and connects to it on HOST in protocol VERSION
// ("3.5"); Close frees it (and so does the collector, if it is dropped).
func Open(deviceID, host, localKey, version string, opts ...Options) (*Device, error) {
	var o Options
	if len(opts) > 0 {
		o = opts[0]
	}
	p, err := ParseProtocol(version)
	if err != nil {
		return nil, err
	}
	rc, h := raw.New(p)
	if err := check(rc, "tuya_new"); err != nil {
		return nil, err
	}
	d := &Device{handle: (*C.tuya_device_t)(unsafe.Pointer(h))}
	runtime.SetFinalizer(d, (*Device).Close)
	if err := check(raw.SetCredentials(h, deviceID, localKey), "credentials"); err != nil {
		d.Close()
		return nil, err
	}
	if o.TimeoutMs > 0 {
		if err := check(raw.SetTimeout(h, o.TimeoutMs), "timeout"); err != nil {
			d.Close()
			return nil, err
		}
	}
	if !o.NoConnect {
		if err := check(raw.ConnectPort(h, host, o.Port), "connect "+host); err != nil {
			d.Close()
			return nil, err
		}
	}
	return d, nil
}

// FromConfig opens the device [NAME] of seatuya.conf at PATH ("": the
// usual place).
func FromConfig(name, path string) (*Device, error) {
	c, err := LoadConfig(path)
	if err != nil {
		return nil, err
	}
	id, ip, key, ver := c.Get(name, "device_id"), c.Get(name, "ip"), c.Get(name, "local_key"), c.Get(name, "version")
	c.Close()
	if id == "" || ip == "" || key == "" {
		return nil, fmt.Errorf("seatuya: [%s] lacks device_id, ip or local_key", name)
	}
	if ver == "" {
		ver = "3.3"
	}
	return Open(id, ip, key, ver)
}

// Close frees the device; it may be called more than once.
func (d *Device) Close() {
	if d.handle != nil {
		h := d.raw()
		raw.SetTrace(h, nil, nil)
		raw.Free(h)
		d.handle = nil
	}
	runtime.SetFinalizer(d, nil)
}

// Handle is the raw handle, for seatuya/raw's calls: the layers stay open.
func (d *Device) Handle() raw.Device { return d.raw() }

// Host is the host it connects to.
func (d *Device) Host() string { return raw.Host(d.raw()) }

// ProtocolName is the protocol's name, "3.5".
func (d *Device) ProtocolName() string { return raw.ProtocolName(raw.Protocol(d.raw())) }

// Session is the session's state.
func (d *Device) Session() int { return raw.Session(d.raw()) }

// IsEstablished says whether the session is established.
func (d *Device) IsEstablished() bool { return d.Session() == raw.TUYA_SESSION_ESTABLISHED }

// Fd is the socket, or -1.
func (d *Device) Fd() int { return raw.Fd(d.raw()) }

// ReconnectErr reconnects, with the reason when it cannot.
func (d *Device) ReconnectErr() error { return check(raw.ReconnectRc(d.raw()), "reconnect") }

// SetTimeout sets the time any one exchange may take.
func (d *Device) SetTimeout(ms int) error { return check(raw.SetTimeout(d.raw(), ms), "timeout") }

// SetRetry sets how often, and after how long, a lost exchange is tried again.
func (d *Device) SetRetry(limit, delayMs int) error {
	return check(raw.SetRetry(d.raw(), limit, delayMs), "retry")
}

// Refresh asks the device for its data points.
func (d *Device) Refresh() (map[int]any, error) {
	if err := check(raw.Refresh(d.raw()), "refresh"); err != nil {
		return nil, err
	}
	return d.Dps(), nil
}

// Dps is the data points the last exchange left.
func (d *Device) Dps() map[int]any {
	h := d.raw()
	n := raw.DpCount(h)
	m := make(map[int]any, n)
	for i := 0; i < n; i++ {
		m[raw.DpIdAt(h, i)] = valueAt(h, i)
	}
	return m
}

// Get is one data point's value; ok is false when there is none.
func (d *Device) Get(dp int) (v any, ok bool) {
	i := raw.DpIndex(d.raw(), dp)
	if i < 0 {
		return nil, false
	}
	return valueAt(d.raw(), i), true
}

// Set writes one data point.
func (d *Device) Set(dp int, value any) error {
	return d.write([][2]any{{dp, value}})
}

// Write writes the data points in one frame, in the order of their
// numbers: a bool, an int, a float64 (a raw number), a string.
func (d *Device) Write(values map[int]any) error {
	dps := make([]int, 0, len(values))
	for dp := range values {
		dps = append(dps, dp)
	}
	sort.Ints(dps) // a map's order is random: the frame is the same every time
	pairs := make([][2]any, 0, len(values))
	for _, dp := range dps {
		pairs = append(pairs, [2]any{dp, values[dp]})
	}
	return d.write(pairs)
}

func (d *Device) write(pairs [][2]any) error {
	h := d.raw()
	if err := check(raw.WriteBegin(h), "write"); err != nil {
		return err
	}
	for _, p := range pairs {
		dp := p[0].(int)
		var rc int
		switch v := p[1].(type) {
		case bool:
			b := 0
			if v {
				b = 1
			}
			rc = raw.WriteBool(h, dp, b)
		case int:
			rc = raw.WriteInt(h, dp, v)
		case float64:
			rc = raw.WriteDouble(h, dp, v)
		case string:
			rc = raw.WriteStr(h, dp, v)
		default:
			rc = raw.WriteStr(h, dp, fmt.Sprint(v))
		}
		if err := check(rc, "dp "+strconv.Itoa(dp)); err != nil {
			raw.WriteAbort(h)
			return err
		}
	}
	return check(raw.WriteCommit(h), "write")
}

// Ping sends a heartbeat and waits for its answer.
func (d *Device) Ping() error { return check(raw.Ping(d.raw()), "ping") }

// StatusJSON is the last answer as the device sent it.
func (d *Device) StatusJSON() string { return raw.StatusJson(d.raw()) }

// FrameBuild is an encrypted frame for CMD, with PAYLOAD (nil: the
// command's own).
func (d *Device) FrameBuild(cmd int, payload *string) ([]byte, error) {
	buf := make([]byte, raw.TUYA_MAX_FRAME)
	var cp *C.char
	if payload != nil {
		cp = C.CString(*payload)
		defer C.free(unsafe.Pointer(cp))
	}
	n := int(C.tuya_frame_build(d.handle, C.enum_tuya_command(cmd), cp, (*C.uchar)(unsafe.Pointer(&buf[0])), C.int(len(buf))))
	if err := check(n, "FrameBuild"); err != nil {
		return nil, err
	}
	return buf[:n], nil
}

// FrameDecode decrypts a received frame and keeps its data points.
func (d *Device) FrameDecode(frame []byte) error {
	return check(raw.FrameDecode(d.raw(), frame), "FrameDecode")
}

// SendRaw sends bytes as they are.
func (d *Device) SendRaw(data []byte) (int, error) {
	n := raw.SendRaw(d.raw(), data)
	return n, check(n, "SendRaw")
}

// RecvFrame receives one whole frame.
func (d *Device) RecvFrame(minsize int) ([]byte, error) {
	buf := make([]byte, raw.TUYA_MAX_FRAME)
	n := raw.RecvFrame(d.raw(), buf, minsize)
	if err := check(n, "RecvFrame"); err != nil {
		return nil, err
	}
	return buf[:n], nil
}

// Trace calls fn(sent, frame) for every frame sent (true) or received;
// nil stops it.
func (d *Device) Trace(fn func(sent bool, frame []byte)) {
	if fn == nil {
		raw.SetTrace(d.raw(), nil, nil)
		return
	}
	raw.SetTrace(d.raw(), func(_ unsafe.Pointer, tx int, frame []byte) { fn(tx != 0, frame) }, nil)
}

func valueAt(h raw.Device, i int) any {
	switch raw.DpTypeAt(h, i) {
	case raw.TUYA_VAL_BOOL:
		return raw.DpIntAt(h, i) != 0
	case raw.TUYA_VAL_INT:
		return raw.DpIntAt(h, i)
	case raw.TUYA_VAL_NUMBER:
		s := raw.DpStrAt(h, i)
		if n, err := strconv.ParseInt(s, 10, 64); err == nil {
			return int(n)
		}
		f, _ := strconv.ParseFloat(s, 64)
		return f
	case raw.TUYA_VAL_JSON:
		var v any
		if json.Unmarshal([]byte(raw.DpStrAt(h, i)), &v) == nil {
			return v
		}
		return raw.DpStrAt(h, i)
	case raw.TUYA_VAL_STR:
		return raw.DpStrAt(h, i)
	}
	return nil
}

// Config is seatuya.conf (seatuya.conf(5)), or a tinytuya.json.
type Config struct {
	c raw.Conf
}

// LoadConfig reads seatuya.conf at PATH ("": the usual place).
func LoadConfig(path string) (*Config, error) { return loadConfig(path, false) }

// LoadTinytuya reads a tinytuya.json at PATH ("": the usual place).
func LoadTinytuya(path string) (*Config, error) { return loadConfig(path, true) }

func loadConfig(path string, tinytuya bool) (*Config, error) {
	var cp *C.char
	if path != "" {
		cp = C.CString(path)
		defer C.free(unsafe.Pointer(cp))
	}
	var c *C.tuya_conf_t
	if tinytuya {
		c = C.tuya_conf_load_tinytuya(cp)
	} else {
		c = C.tuya_conf_load(cp)
	}
	if c == nil {
		return nil, fmt.Errorf("seatuya: no memory for the configuration")
	}
	cfg := &Config{raw.Conf(unsafe.Pointer(c))}
	if e := C.tuya_conf_error(c); e != nil {
		err := fmt.Errorf("%s", C.GoString(e))
		cfg.Close()
		return nil, err
	}
	return cfg, nil
}

// Get is KEY in [TABLE] ("": tinytuya.json's top level), or "".
func (c *Config) Get(table, key string) string {
	var ct *C.char
	if table != "" {
		ct = C.CString(table)
		defer C.free(unsafe.Pointer(ct))
	}
	ck := C.CString(key)
	defer C.free(unsafe.Pointer(ck))
	v := C.tuya_conf_get((*C.tuya_conf_t)(unsafe.Pointer(c.c)), ct, ck)
	if v == nil {
		return ""
	}
	return C.GoString(v)
}

// Close frees the configuration.
func (c *Config) Close() {
	if c.c != nil {
		raw.ConfFree(c.c)
		c.c = nil
	}
}
