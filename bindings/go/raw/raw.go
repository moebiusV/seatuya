// Package raw is the raw layer of seatuya's Go binding: every call of
// libseatuya (seatuya(3)) through cgo, named after it in Go's exported
// style (tuya_new is New, tuya_connect Connect).  A handle is a
// Device or Conf (nil for NULL); a string is a string, and one the caller
// must free is copied and freed here; bytes are a []byte; an array is a
// []uint16; an out argument is returned after the result; a buffer the
// call fills is a []byte whose length is its capacity; a callback is a Go
// function, kept while it is set.  A string argument is never NULL here:
// the idiomatic layer, package seatuya, reaches the calls that take one.
//
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package raw

/*
#cgo LDFLAGS: -lseatuya
#include <stdint.h>
#include <stdlib.h>
#include <seatuya/seatuya.h>

extern void seatuyaGo_tuya_trace_fn(void *, int, unsigned char *, int);
static void seatuya_go_tuya_set_trace(tuya_device_t *a0, int on, uintptr_t ctx)
{
	tuya_set_trace(a0, on ? (tuya_trace_fn)seatuyaGo_tuya_trace_fn : NULL, (void *)ctx);
}
*/
import "C"

import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

// Device is a tuya_device_t *, opaque.
type Device unsafe.Pointer

// Conf is a tuya_conf_t *, opaque.
type Conf unsafe.Pointer

// Obj is a tuya_obj_t *, opaque.
type Obj unsafe.Pointer

// Cloud is a tuya_cloud_t *, opaque.
type Cloud unsafe.Pointer

func bytesPtr(b []byte) *C.uchar {
	if len(b) == 0 {
		return nil
	}
	return (*C.uchar)(unsafe.Pointer(&b[0]))
}

func uint16Ptr(v []uint16) *C.uint16_t {
	if len(v) == 0 {
		return nil
	}
	return (*C.uint16_t)(unsafe.Pointer(&v[0]))
}

// a callback while it is set: the Go function and the caller's context
type entry struct {
	fn  any
	ctx unsafe.Pointer
}

// what a call with a callback passes C: on, and the handle as context
type kept struct {
	on  C.int
	ctx C.uintptr_t
}

var (
	mu        sync.Mutex
	callbacks = map[string]cgo.Handle{}
)

// keep FN (nil: none) as the callback of CALL on HANDLE, dropping the last
func keep(call string, handle unsafe.Pointer, fn any, ctx unsafe.Pointer) kept {
	k := call + " " + uintptrString(uintptr(handle))
	mu.Lock()
	defer mu.Unlock()
	if old, ok := callbacks[k]; ok {
		old.Delete()
		delete(callbacks, k)
	}
	if fn == nil || isNilFunc(fn) {
		return kept{}
	}
	h := cgo.NewHandle(&entry{fn, ctx})
	callbacks[k] = h
	return kept{1, C.uintptr_t(h)}
}

func uintptrString(u uintptr) string {
	const hex = "0123456789abcdef"
	b := make([]byte, 0, 16)
	for {
		b = append(b, hex[u&15])
		u >>= 4
		if u == 0 {
			return string(b)
		}
	}
}

func isNilFunc(fn any) bool {
	switch f := fn.(type) {
	case TraceFn:
		return f == nil
	}
	return false
}

// enum tuya_err, as C names its members
const (
	TUYA_OK           = 0
	TUYA_ERR_INVAL    = -1
	TUYA_ERR_NOMEM    = -2
	TUYA_ERR_STATE    = -3
	TUYA_ERR_RESOLVE  = -4
	TUYA_ERR_CONNECT  = -5
	TUYA_ERR_TIMEOUT  = -6
	TUYA_ERR_IO       = -7
	TUYA_ERR_PROTOCOL = -8
	TUYA_ERR_CRYPTO   = -9
	TUYA_ERR_SESSION  = -10
	TUYA_ERR_DEVICE   = -11
	TUYA_ERR_NOSPACE  = -12
	TUYA_ERR_AGAIN    = -13
	TUYA_ERR_ABSENT   = -14
)

// Err is enum tuya_err.
type Err int

// the members of Err
const (
	ErrOk       Err = 0
	ErrInval    Err = -1
	ErrNomem    Err = -2
	ErrState    Err = -3
	ErrResolve  Err = -4
	ErrConnect  Err = -5
	ErrTimeout  Err = -6
	ErrIo       Err = -7
	ErrProtocol Err = -8
	ErrCrypto   Err = -9
	ErrSession  Err = -10
	ErrDevice   Err = -11
	ErrNospace  Err = -12
	ErrAgain    Err = -13
	ErrAbsent   Err = -14
)

// enum tuya_command, as C names its members
const (
	TUYA_CMD_UDP                      = 0
	TUYA_CMD_AP_CONFIG                = 1
	TUYA_CMD_ACTIVE                   = 2
	TUYA_CMD_BIND                     = 3
	TUYA_CMD_RENAME_GW                = 4
	TUYA_CMD_RENAME_DEVICE            = 5
	TUYA_CMD_UNBIND                   = 6
	TUYA_CMD_CONTROL                  = 7
	TUYA_CMD_STATUS                   = 8
	TUYA_CMD_HEART_BEAT               = 9
	TUYA_CMD_DP_QUERY                 = 10
	TUYA_CMD_QUERY_WIFI               = 11
	TUYA_CMD_TOKEN_BIND               = 12
	TUYA_CMD_CONTROL_NEW              = 13
	TUYA_CMD_ENABLE_WIFI              = 14
	TUYA_CMD_DP_QUERY_NEW             = 16
	TUYA_CMD_SCENE_EXECUTE            = 17
	TUYA_CMD_UPDATEDPS                = 18
	TUYA_CMD_UDP_NEW                  = 19
	TUYA_CMD_AP_CONFIG_NEW            = 20
	TUYA_CMD_GET_LOCAL_TIME           = 28
	TUYA_CMD_WEATHER_OPEN             = 32
	TUYA_CMD_WEATHER_DATA             = 33
	TUYA_CMD_STATE_UPLOAD_SYN         = 34
	TUYA_CMD_STATE_UPLOAD_SYN_RECV    = 35
	TUYA_CMD_HEART_BEAT_STOP          = 37
	TUYA_CMD_STREAM_TRANS             = 38
	TUYA_CMD_GET_WIFI_STATUS          = 43
	TUYA_CMD_WIFI_CONNECT_TEST        = 44
	TUYA_CMD_GET_MAC                  = 45
	TUYA_CMD_GET_IR_STATUS            = 46
	TUYA_CMD_IR_TX_RX_TEST            = 47
	TUYA_CMD_LAN_GW_ACTIVE            = 240
	TUYA_CMD_LAN_SUB_DEV_REQUEST      = 241
	TUYA_CMD_LAN_DELETE_SUB_DEV       = 242
	TUYA_CMD_LAN_REPORT_SUB_DEV       = 243
	TUYA_CMD_LAN_SCENE                = 244
	TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
	TUYA_CMD_LAN_PUBLISH_APP_CONFIG   = 246
	TUYA_CMD_LAN_EXPORT_APP_CONFIG    = 247
	TUYA_CMD_LAN_PUBLISH_SCENE_PANEL  = 248
	TUYA_CMD_LAN_REMOVE_GW            = 249
	TUYA_CMD_LAN_CHECK_GW_UPDATE      = 250
	TUYA_CMD_LAN_GW_UPDATE            = 251
	TUYA_CMD_LAN_SET_GW_CHANNEL       = 252
)

// Command is enum tuya_command.
type Command int

// the members of Command
const (
	CommandUdp                   Command = 0
	CommandApConfig              Command = 1
	CommandActive                Command = 2
	CommandBind                  Command = 3
	CommandRenameGw              Command = 4
	CommandRenameDevice          Command = 5
	CommandUnbind                Command = 6
	CommandControl               Command = 7
	CommandStatus                Command = 8
	CommandHeartBeat             Command = 9
	CommandDpQuery               Command = 10
	CommandQueryWifi             Command = 11
	CommandTokenBind             Command = 12
	CommandControlNew            Command = 13
	CommandEnableWifi            Command = 14
	CommandDpQueryNew            Command = 16
	CommandSceneExecute          Command = 17
	CommandUpdatedps             Command = 18
	CommandUdpNew                Command = 19
	CommandApConfigNew           Command = 20
	CommandGetLocalTime          Command = 28
	CommandWeatherOpen           Command = 32
	CommandWeatherData           Command = 33
	CommandStateUploadSyn        Command = 34
	CommandStateUploadSynRecv    Command = 35
	CommandHeartBeatStop         Command = 37
	CommandStreamTrans           Command = 38
	CommandGetWifiStatus         Command = 43
	CommandWifiConnectTest       Command = 44
	CommandGetMac                Command = 45
	CommandGetIrStatus           Command = 46
	CommandIrTxRxTest            Command = 47
	CommandLanGwActive           Command = 240
	CommandLanSubDevRequest      Command = 241
	CommandLanDeleteSubDev       Command = 242
	CommandLanReportSubDev       Command = 243
	CommandLanScene              Command = 244
	CommandLanPublishCloudConfig Command = 245
	CommandLanPublishAppConfig   Command = 246
	CommandLanExportAppConfig    Command = 247
	CommandLanPublishScenePanel  Command = 248
	CommandLanRemoveGw           Command = 249
	CommandLanCheckGwUpdate      Command = 250
	CommandLanGwUpdate           Command = 251
	CommandLanSetGwChannel       Command = 252
)

// enum tuya_protocol, as C names its members
const (
	TUYA_PROTO_V31 = 0
	TUYA_PROTO_V33 = 1
	TUYA_PROTO_V34 = 2
	TUYA_PROTO_V35 = 3
)

// ProtocolEnum is enum tuya_protocol.
type ProtocolEnum int

// the members of ProtocolEnum
const (
	ProtocolV31 ProtocolEnum = 0
	ProtocolV33 ProtocolEnum = 1
	ProtocolV34 ProtocolEnum = 2
	ProtocolV35 ProtocolEnum = 3
)

// enum tuya_session_state, as C names its members
const (
	TUYA_SESSION_INVALID     = 0
	TUYA_SESSION_STARTING    = 1
	TUYA_SESSION_FINALIZING  = 2
	TUYA_SESSION_ESTABLISHED = 3
)

// SessionState is enum tuya_session_state.
type SessionState int

// the members of SessionState
const (
	SessionStateInvalid     SessionState = 0
	SessionStateStarting    SessionState = 1
	SessionStateFinalizing  SessionState = 2
	SessionStateEstablished SessionState = 3
)

// enum tuya_socket_state, as C names its members
const (
	TUYA_SOCK_NO_SUCH_HOST  = 0
	TUYA_SOCK_NO_SOCK_AVAIL = 1
	TUYA_SOCK_FAILED        = 2
	TUYA_SOCK_DISCONNECTED  = 3
	TUYA_SOCK_CONNECTING    = 4
	TUYA_SOCK_CONNECTED     = 5
	TUYA_SOCK_READY         = 6
	TUYA_SOCK_RECEIVING     = 7
)

// SocketState is enum tuya_socket_state.
type SocketState int

// the members of SocketState
const (
	SocketStateNoSuchHost   SocketState = 0
	SocketStateNoSockAvail  SocketState = 1
	SocketStateFailed       SocketState = 2
	SocketStateDisconnected SocketState = 3
	SocketStateConnecting   SocketState = 4
	SocketStateConnected    SocketState = 5
	SocketStateReady        SocketState = 6
	SocketStateReceiving    SocketState = 7
)

// TUYA_DEFAULT_PORT is the C constant.
const TUYA_DEFAULT_PORT = 6668

// TUYA_DEFAULT_RETRY_LIMIT is the C constant.
const TUYA_DEFAULT_RETRY_LIMIT = 5

// TUYA_DEFAULT_RETRY_DELAY_MS is the C constant.
const TUYA_DEFAULT_RETRY_DELAY_MS = 100

// TUYA_DEFAULT_TIMEOUT_MS is the C constant.
const TUYA_DEFAULT_TIMEOUT_MS = 1000

// enum tuya_value_type, as C names its members
const (
	TUYA_VAL_NONE   = 0
	TUYA_VAL_BOOL   = 1
	TUYA_VAL_INT    = 2
	TUYA_VAL_STR    = 3
	TUYA_VAL_JSON   = 4
	TUYA_VAL_NUMBER = 5
)

// ValueType is enum tuya_value_type.
type ValueType int

// the members of ValueType
const (
	ValueTypeNone   ValueType = 0
	ValueTypeBool   ValueType = 1
	ValueTypeInt    ValueType = 2
	ValueTypeStr    ValueType = 3
	ValueTypeJson   ValueType = 4
	ValueTypeNumber ValueType = 5
)

// TUYA_MAX_FRAME is the C constant.
const TUYA_MAX_FRAME = 4096

// TraceFn is tuya_trace_fn: told of each frame sent or received; the bytes are a copy.
type TraceFn func(ctx unsafe.Pointer, tx int, buf []byte)

// enum tuya_report_state, as C names its members
const (
	TUYA_REPORT_UNASKED  = 0
	TUYA_REPORT_DECLINED = 1
	TUYA_REPORT_ACCEPTED = 2
	TUYA_REPORT_SENT     = 3
)

// ReportStateEnum is enum tuya_report_state.
type ReportStateEnum int

// the members of ReportStateEnum
const (
	ReportStateUnasked  ReportStateEnum = 0
	ReportStateDeclined ReportStateEnum = 1
	ReportStateAccepted ReportStateEnum = 2
	ReportStateSent     ReportStateEnum = 3
)

// ---- Version ----

// Version is tuya_version: the library's version, "0.2.0".
func Version() string {
	r := C.tuya_version()
	return C.GoString(r)
}

// AbiVersion is tuya_abi_version: the ABI generation, raised only when a symbol changes meaning or goes.
func AbiVersion() int {
	r := C.tuya_abi_version()
	return int(r)
}

// ---- Status codes ----

// Errstr is tuya_errstr: the words for a status code.
func Errstr(err int) string {
	r := C.tuya_errstr(C.int(err))
	return C.GoString(r)
}

// ---- Rules ----

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Constants ----

// ---- Protocol names ----

// ProtocolParse is tuya_protocol_parse: a protocol version from its name, "3.1" to "3.5".
func ProtocolParse(s string) (int, int) {
	_s := C.CString(s)
	defer C.free(unsafe.Pointer(_s))
	var _out C.enum_tuya_protocol
	r := C.tuya_protocol_parse(_s, &_out)
	return int(r), int(_out)
}

// ProtocolName is tuya_protocol_name: the name of a protocol version, "3.3", into *out.
func ProtocolName(p int) (int, string) {
	var _out *C.char
	r := C.tuya_protocol_name(C.enum_tuya_protocol(p), &_out)
	return int(r), C.GoString(_out)
}

// ---- Handles ----

// New is tuya_new: a new handle, not connected, into *out.
func New(version string) (int, Device) {
	var _out *C.tuya_device_t
	_version := C.CString(version)
	defer C.free(unsafe.Pointer(_version))
	r := C.tuya_new(&_out, _version)
	return int(r), Device(unsafe.Pointer(_out))
}

// Open is tuya_open: a new handle into *out, its credentials set, connected and negotiated.
func Open(deviceId string, host string, localKey string, version string) (int, Device) {
	var _out *C.tuya_device_t
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_host := C.CString(host)
	defer C.free(unsafe.Pointer(_host))
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	_version := C.CString(version)
	defer C.free(unsafe.Pointer(_version))
	r := C.tuya_open(&_out, _device_id, _host, _local_key, _version)
	return int(r), Device(unsafe.Pointer(_out))
}

// Free is tuya_free: disconnect and free a handle.
func Free(dev Device) {
	C.tuya_free((*C.tuya_device_t)(dev))
}

// SetProtocol is tuya_set_protocol: change the protocol of a handle that is not connected.
func SetProtocol(dev Device, version string) int {
	_version := C.CString(version)
	defer C.free(unsafe.Pointer(_version))
	r := C.tuya_set_protocol((*C.tuya_device_t)(dev), _version)
	return int(r)
}

// OverlayApply is tuya_overlay_apply: set a handle's protocol and device22 from what is known of the product.
func OverlayApply(dev Device, productId string, configStem string) int {
	_product_id := C.CString(productId)
	defer C.free(unsafe.Pointer(_product_id))
	_config_stem := C.CString(configStem)
	defer C.free(unsafe.Pointer(_config_stem))
	r := C.tuya_overlay_apply((*C.tuya_device_t)(dev), _product_id, _config_stem)
	return int(r)
}

// SetCredentials is tuya_set_credentials: set the device id and local key.
func SetCredentials(dev Device, deviceId string, localKey string) int {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	r := C.tuya_set_credentials((*C.tuya_device_t)(dev), _device_id, _local_key)
	return int(r)
}

// DeviceId is tuya_device_id: the device id, into *out.
func DeviceId(dev Device) (int, string) {
	var _out *C.char
	r := C.tuya_device_id((*C.tuya_device_t)(dev), &_out)
	return int(r), C.GoString(_out)
}

// LocalKey is tuya_local_key: the local key, into *out.
func LocalKey(dev Device) (int, string) {
	var _out *C.char
	r := C.tuya_local_key((*C.tuya_device_t)(dev), &_out)
	return int(r), C.GoString(_out)
}

// Host is tuya_host: the host it connects to, into *out.
func Host(dev Device) (int, string) {
	var _out *C.char
	r := C.tuya_host((*C.tuya_device_t)(dev), &_out)
	return int(r), C.GoString(_out)
}

// Protocol is tuya_protocol: the protocol version.
func Protocol(dev Device) int {
	r := C.tuya_protocol((*C.tuya_device_t)(dev))
	return int(r)
}

// Session is tuya_session: the state of the session.
func Session(dev Device) int {
	r := C.tuya_session((*C.tuya_device_t)(dev))
	return int(r)
}

// Socket is tuya_socket: the state of the socket.
func Socket(dev Device) int {
	r := C.tuya_socket((*C.tuya_device_t)(dev))
	return int(r)
}

// Errno is tuya_errno: the status code of the handle's last failing call, TUYA_OK when it succeeded.
func Errno(dev Device) int {
	r := C.tuya_errno((*C.tuya_device_t)(dev))
	return int(r)
}

// ---- Connection ----

// Connect is tuya_connect: connect to a host and port and negotiate the session.
func Connect(dev Device, host string, port int) int {
	_host := C.CString(host)
	defer C.free(unsafe.Pointer(_host))
	r := C.tuya_connect((*C.tuya_device_t)(dev), _host, C.int(port))
	return int(r)
}

// ConnectResume is tuya_connect_resume: carry on a non-blocking connect.
func ConnectResume(dev Device) int {
	r := C.tuya_connect_resume((*C.tuya_device_t)(dev))
	return int(r)
}

// Disconnect is tuya_disconnect: close the connection.
func Disconnect(dev Device) {
	C.tuya_disconnect((*C.tuya_device_t)(dev))
}

// Reconnect is tuya_reconnect: reconnect to the same host, with a status code.
func Reconnect(dev Device) int {
	r := C.tuya_reconnect((*C.tuya_device_t)(dev))
	return int(r)
}

// Fd is tuya_fd: the socket, for an event loop; -1 when not connected.
func Fd(dev Device) int {
	r := C.tuya_fd((*C.tuya_device_t)(dev))
	return int(r)
}

// ---- Timing and retry ----

// SetTimeout is tuya_set_timeout: the deadline of a round trip, in milliseconds.
func SetTimeout(dev Device, ms int) int {
	r := C.tuya_set_timeout((*C.tuya_device_t)(dev), C.int(ms))
	return int(r)
}

// SetRetry is tuya_set_retry: how often, and how far apart, a failed exchange is retried.
func SetRetry(dev Device, limit int, delayMs int) int {
	r := C.tuya_set_retry((*C.tuya_device_t)(dev), C.int(limit), C.int(delayMs))
	return int(r)
}

// Timeout is tuya_timeout: the deadline of a round trip, in milliseconds.
func Timeout(dev Device) int {
	r := C.tuya_timeout((*C.tuya_device_t)(dev))
	return int(r)
}

// RetryLimit is tuya_retry_limit: how often a failed exchange is retried.
func RetryLimit(dev Device) int {
	r := C.tuya_retry_limit((*C.tuya_device_t)(dev))
	return int(r)
}

// RetryDelay is tuya_retry_delay: the milliseconds between retries.
func RetryDelay(dev Device) int {
	r := C.tuya_retry_delay((*C.tuya_device_t)(dev))
	return int(r)
}

// SetNonblocking is tuya_set_nonblocking: non-blocking mode on (1) or off (0).
func SetNonblocking(dev Device, enable int) int {
	r := C.tuya_set_nonblocking((*C.tuya_device_t)(dev), C.int(enable))
	return int(r)
}

// ---- device22 ----

// SetPollDps is tuya_set_poll_dps: the data points a device22 status query asks for.
func SetPollDps(dev Device, dps []uint16) int {
	r := C.tuya_set_poll_dps((*C.tuya_device_t)(dev), uint16Ptr(dps), C.int(len(dps)))
	return int(r)
}

// SetDevice22 is tuya_set_device22: poll the data points named (device22 mode), or stop with NULL.
func SetDevice22(dev Device, nullDpsJson string) {
	_null_dps_json := C.CString(nullDpsJson)
	defer C.free(unsafe.Pointer(_null_dps_json))
	C.tuya_set_device22((*C.tuya_device_t)(dev), _null_dps_json)
}

// IsDevice22 is tuya_is_device22: whether device22 mode is on.
func IsDevice22(dev Device) bool {
	r := C.tuya_is_device22((*C.tuya_device_t)(dev))
	return bool(r)
}

// ---- Data points ----

// Refresh is tuya_refresh: ask the device for its data points and keep them on the handle.
func Refresh(dev Device) int {
	r := C.tuya_refresh((*C.tuya_device_t)(dev))
	return int(r)
}

// Ping is tuya_ping: a heartbeat: whether the device answers.
func Ping(dev Device) int {
	r := C.tuya_ping((*C.tuya_device_t)(dev))
	return int(r)
}

// DpCount is tuya_dp_count: how many data points the handle holds.
func DpCount(dev Device) int {
	r := C.tuya_dp_count((*C.tuya_device_t)(dev))
	return int(r)
}

// DpIndex is tuya_dp_index: the position of data point dp, or -1.
func DpIndex(dev Device, dp int) int {
	r := C.tuya_dp_index((*C.tuya_device_t)(dev), C.uint16_t(dp))
	return int(r)
}

// DpIdAt is tuya_dp_id_at: the id of the data point at position i.
func DpIdAt(dev Device, i int) int {
	r := C.tuya_dp_id_at((*C.tuya_device_t)(dev), C.int(i))
	return int(r)
}

// DpTypeAt is tuya_dp_type_at: the kind of the value at position i, enum tuya_value_type.
func DpTypeAt(dev Device, i int) int {
	r := C.tuya_dp_type_at((*C.tuya_device_t)(dev), C.int(i))
	return int(r)
}

// DpIntAt is tuya_dp_int_at: the value at position i, a bool or int.
func DpIntAt(dev Device, i int) int {
	r := C.tuya_dp_int_at((*C.tuya_device_t)(dev), C.int(i))
	return int(r)
}

// DpStrAt is tuya_dp_str_at: the value at position i as text, into *out.
func DpStrAt(dev Device, i int) (int, string) {
	var _out *C.char
	r := C.tuya_dp_str_at((*C.tuya_device_t)(dev), C.int(i), &_out)
	return int(r), C.GoString(_out)
}

// StatusJson is tuya_status_json: the data points as the device sent them, JSON, into *out.
func StatusJson(dev Device) (int, string) {
	var _out *C.char
	r := C.tuya_status_json((*C.tuya_device_t)(dev), &_out)
	return int(r), C.GoString(_out)
}

// ---- Writing data points ----

// WriteBegin is tuya_write_begin: open a batch of writes.
func WriteBegin(dev Device) int {
	r := C.tuya_write_begin((*C.tuya_device_t)(dev))
	return int(r)
}

// WriteBool is tuya_write_bool: add a bool (0 or 1) to the batch.
func WriteBool(dev Device, dp int, value int) int {
	r := C.tuya_write_bool((*C.tuya_device_t)(dev), C.uint16_t(dp), C.int(value))
	return int(r)
}

// WriteInt is tuya_write_int: add an integer to the batch.
func WriteInt(dev Device, dp int, value int) int {
	r := C.tuya_write_int((*C.tuya_device_t)(dev), C.uint16_t(dp), C.int32_t(value))
	return int(r)
}

// WriteStr is tuya_write_str: add a string to the batch.
func WriteStr(dev Device, dp int, value string) int {
	_value := C.CString(value)
	defer C.free(unsafe.Pointer(_value))
	r := C.tuya_write_str((*C.tuya_device_t)(dev), C.uint16_t(dp), _value)
	return int(r)
}

// WriteNumber is tuya_write_number: add a number, given as text, to the batch.
func WriteNumber(dev Device, dp int, text string) int {
	_text := C.CString(text)
	defer C.free(unsafe.Pointer(_text))
	r := C.tuya_write_number((*C.tuya_device_t)(dev), C.uint16_t(dp), _text)
	return int(r)
}

// WriteCommit is tuya_write_commit: send the batch in one frame and keep the answer.
func WriteCommit(dev Device) int {
	r := C.tuya_write_commit((*C.tuya_device_t)(dev))
	return int(r)
}

// WriteAbort is tuya_write_abort: drop the batch.
func WriteAbort(dev Device) {
	C.tuya_write_abort((*C.tuya_device_t)(dev))
}

// SetBool is tuya_set_bool: write one bool (0 or 1).
func SetBool(dev Device, dp int, value int) int {
	r := C.tuya_set_bool((*C.tuya_device_t)(dev), C.uint16_t(dp), C.int(value))
	return int(r)
}

// SetInt is tuya_set_int: write one integer.
func SetInt(dev Device, dp int, value int) int {
	r := C.tuya_set_int((*C.tuya_device_t)(dev), C.uint16_t(dp), C.int32_t(value))
	return int(r)
}

// SetStr is tuya_set_str: write one string.
func SetStr(dev Device, dp int, value string) int {
	_value := C.CString(value)
	defer C.free(unsafe.Pointer(_value))
	r := C.tuya_set_str((*C.tuya_device_t)(dev), C.uint16_t(dp), _value)
	return int(r)
}

// SetNumber is tuya_set_number: write one number, given as text.
func SetNumber(dev Device, dp int, text string) int {
	_text := C.CString(text)
	defer C.free(unsafe.Pointer(_text))
	r := C.tuya_set_number((*C.tuya_device_t)(dev), C.uint16_t(dp), _text)
	return int(r)
}

// ---- Raw frames ----

// FrameBuild is tuya_frame_build: an encrypted frame for a command, into the caller's buffer.
func FrameBuild(dev Device, cmd int, payload string, out_ []byte) int {
	_payload := C.CString(payload)
	defer C.free(unsafe.Pointer(_payload))
	r := C.tuya_frame_build((*C.tuya_device_t)(dev), C.enum_tuya_command(cmd), _payload, bytesPtr(out_), C.int(len(out_)))
	return int(r)
}

// FrameDecode is tuya_frame_decode: decrypt a received frame and keep its data points.
func FrameDecode(dev Device, in_ []byte) int {
	r := C.tuya_frame_decode((*C.tuya_device_t)(dev), bytesPtr(in_), C.int(len(in_)))
	return int(r)
}

// Send is tuya_send: send bytes as they are.
func Send(dev Device, buf []byte) int {
	r := C.tuya_send((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)))
	return int(r)
}

// Recv is tuya_recv: receive what bytes there are.
func Recv(dev Device, buf []byte) int {
	r := C.tuya_recv((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)))
	return int(r)
}

// RecvFrame is tuya_recv_frame: receive one whole frame.
func RecvFrame(dev Device, buf []byte, minsize int) int {
	r := C.tuya_recv_frame((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)), C.int(minsize))
	return int(r)
}

// Readable is tuya_readable: 1 when a receive would not wait.
func Readable(dev Device) int {
	r := C.tuya_readable((*C.tuya_device_t)(dev))
	return int(r)
}

// Writable is tuya_writable: 1 when a send would not wait.
func Writable(dev Device) int {
	r := C.tuya_writable((*C.tuya_device_t)(dev))
	return int(r)
}

// SetTrace is tuya_set_trace: a function told of every frame, for debugging.
func SetTrace(dev Device, cb TraceFn, ctx unsafe.Pointer) {
	_cb := keep("tuya_set_trace", unsafe.Pointer(dev), cb, ctx)
	C.seatuya_go_tuya_set_trace((*C.tuya_device_t)(dev), _cb.on, _cb.ctx)
}

// ---- The handshake, step by step ----

// ConnectTcp is tuya_connect_tcp: connect to a host and port without the handshake.
func ConnectTcp(dev Device, host string, port int) int {
	_host := C.CString(host)
	defer C.free(unsafe.Pointer(_host))
	r := C.tuya_connect_tcp((*C.tuya_device_t)(dev), _host, C.int(port))
	return int(r)
}

// SessionBegin is tuya_session_begin: send the handshake's opening frame.
func SessionBegin(dev Device) int {
	r := C.tuya_session_begin((*C.tuya_device_t)(dev))
	return int(r)
}

// SessionEnd is tuya_session_end: check the device's answer and send the closing frame.
func SessionEnd(dev Device, in_ []byte) int {
	r := C.tuya_session_end((*C.tuya_device_t)(dev), bytesPtr(in_), C.int(len(in_)))
	return int(r)
}

// ---- Configuration files ----

// ConfLoad is tuya_conf_load: read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out.
func ConfLoad(path string) (int, Conf) {
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	var _out *C.tuya_conf_t
	r := C.tuya_conf_load(_path, &_out)
	return int(r), Conf(unsafe.Pointer(_out))
}

// ConfLoadTinytuya is tuya_conf_load_tinytuya: read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out.
func ConfLoadTinytuya(path string) (int, Conf) {
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	var _out *C.tuya_conf_t
	r := C.tuya_conf_load_tinytuya(_path, &_out)
	return int(r), Conf(unsafe.Pointer(_out))
}

// ConfError is tuya_conf_error: why the file was not read: the code, and the words into *out.
func ConfError(conf Conf) (int, string) {
	var _out *C.char
	r := C.tuya_conf_error((*C.tuya_conf_t)(conf), &_out)
	return int(r), C.GoString(_out)
}

// ConfGet is tuya_conf_get: the value of KEY in [TABLE], into *out.
func ConfGet(conf Conf, table string, key string) (int, string) {
	_table := C.CString(table)
	defer C.free(unsafe.Pointer(_table))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	var _out *C.char
	r := C.tuya_conf_get((*C.tuya_conf_t)(conf), _table, _key, &_out)
	return int(r), C.GoString(_out)
}

// ConfSet is tuya_conf_set: write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept.
func ConfSet(path string, table string, key string, value string) int {
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	_table := C.CString(table)
	defer C.free(unsafe.Pointer(_table))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	_value := C.CString(value)
	defer C.free(unsafe.Pointer(_value))
	r := C.tuya_conf_set(_path, _table, _key, _value)
	return int(r)
}

// ConfFree is tuya_conf_free: free the handle.
func ConfFree(conf Conf) {
	C.tuya_conf_free((*C.tuya_conf_t)(conf))
}

// ---- Models and entities ----

// ModelCount is tuya_model_count: how many models there are.
func ModelCount() int {
	r := C.tuya_model_count()
	return int(r)
}

// ModelAt is tuya_model_at: the stem of the Ith model (0 up, in the order of the stems), into *out.
func ModelAt(i int) (int, string) {
	var _out *C.char
	r := C.tuya_model_at(C.int(i), &_out)
	return int(r), C.GoString(_out)
}

// ModelForProduct is tuya_model_for_product: the stem of the Ith model that lists the product id (run-time models first), into *out.
func ModelForProduct(productId string, i int) (int, string) {
	_product_id := C.CString(productId)
	defer C.free(unsafe.Pointer(_product_id))
	var _out *C.char
	r := C.tuya_model_for_product(_product_id, C.int(i), &_out)
	return int(r), C.GoString(_out)
}

// ModelInfo is tuya_model_info: a fact about the model of STEM, into *out.
func ModelInfo(stem string, key string) (int, string) {
	_stem := C.CString(stem)
	defer C.free(unsafe.Pointer(_stem))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	var _out *C.char
	r := C.tuya_model_info(_stem, _key, &_out)
	return int(r), C.GoString(_out)
}

// ModelLoad is tuya_model_load: load the models of a .device file, or of every one in a directory, over those held: how many.
func ModelLoad(path string) int {
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	r := C.tuya_model_load(_path)
	return int(r)
}

// ModelError is tuya_model_error: what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out.
func ModelError() (int, string) {
	var _out *C.char
	r := C.tuya_model_error(&_out)
	return int(r), C.GoString(_out)
}

// SetModel is tuya_set_model: set a device's model, by stem or product id.
func SetModel(dev Device, stemOrProduct string) int {
	_stem_or_product := C.CString(stemOrProduct)
	defer C.free(unsafe.Pointer(_stem_or_product))
	r := C.tuya_set_model((*C.tuya_device_t)(dev), _stem_or_product)
	return int(r)
}

// MatchModel is tuya_match_model: the stem of the model a product id would get on this device, into *out.
func MatchModel(dev Device, productId string) (int, string) {
	_product_id := C.CString(productId)
	defer C.free(unsafe.Pointer(_product_id))
	var _out *C.char
	r := C.tuya_match_model((*C.tuya_device_t)(dev), _product_id, &_out)
	return int(r), C.GoString(_out)
}

// DeviceModel is tuya_device_model: the stem of a device's model, into *out.
func DeviceModel(dev Device) (int, string) {
	var _out *C.char
	r := C.tuya_device_model((*C.tuya_device_t)(dev), &_out)
	return int(r), C.GoString(_out)
}

// EntityCount is tuya_entity_count: how many entities a device's model has.
func EntityCount(dev Device) int {
	r := C.tuya_entity_count((*C.tuya_device_t)(dev))
	return int(r)
}

// EntityAt is tuya_entity_at: the key of the Ith entity, into *out.
func EntityAt(dev Device, i int) (int, string) {
	var _out *C.char
	r := C.tuya_entity_at((*C.tuya_device_t)(dev), C.int(i), &_out)
	return int(r), C.GoString(_out)
}

// EntityInfo is tuya_entity_info: a fact about an entity, into *out.
func EntityInfo(dev Device, ent string, key string) (int, string) {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	var _out *C.char
	r := C.tuya_entity_info((*C.tuya_device_t)(dev), _ent, _key, &_out)
	return int(r), C.GoString(_out)
}

// PropCount is tuya_prop_count: how many properties an entity has.
func PropCount(dev Device, ent string) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	r := C.tuya_prop_count((*C.tuya_device_t)(dev), _ent)
	return int(r)
}

// PropAt is tuya_prop_at: the name of the Ith property of an entity, into *out.
func PropAt(dev Device, ent string, i int) (int, string) {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	var _out *C.char
	r := C.tuya_prop_at((*C.tuya_device_t)(dev), _ent, C.int(i), &_out)
	return int(r), C.GoString(_out)
}

// PropInfo is tuya_prop_info: a fact about a property, into *out.
func PropInfo(dev Device, ent string, prop string, key string) (int, string) {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	var _out *C.char
	r := C.tuya_prop_info((*C.tuya_device_t)(dev), _ent, _prop, _key, &_out)
	return int(r), C.GoString(_out)
}

// Get is tuya_get: the value of a property, into *out.
func Get(dev Device, ent string, prop string) (int, string) {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	var _out *C.char
	r := C.tuya_get((*C.tuya_device_t)(dev), _ent, _prop, &_out)
	return int(r), C.GoString(_out)
}

// Set is tuya_set: set a property to a value, by the rules of the model.
func Set(dev Device, ent string, prop string, value string) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	_value := C.CString(value)
	defer C.free(unsafe.Pointer(_value))
	r := C.tuya_set((*C.tuya_device_t)(dev), _ent, _prop, _value)
	return int(r)
}

// SetPreview is tuya_set_preview: the ID=JSON lines tuya_set would write, into *out; writes nothing.
func SetPreview(dev Device, ent string, prop string, value string) (int, string) {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	_value := C.CString(value)
	defer C.free(unsafe.Pointer(_value))
	var _out *C.char
	r := C.tuya_set_preview((*C.tuya_device_t)(dev), _ent, _prop, _value, &_out)
	return int(r), C.GoString(_out)
}

// EntityError is tuya_entity_error: why the last entity call failed, into *out.
func EntityError(dev Device) (int, string) {
	var _out *C.char
	r := C.tuya_entity_error((*C.tuya_device_t)(dev), &_out)
	return int(r), C.GoString(_out)
}

// PropHasValue is tuya_prop_has_value: TUYA_OK when a property has a value now.
func PropHasValue(dev Device, ent string, prop string) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_has_value((*C.tuya_device_t)(dev), _ent, _prop)
	return int(r)
}

// PropInt is tuya_prop_int: a property's value as an int (0 when it has none).
func PropInt(dev Device, ent string, prop string) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_int((*C.tuya_device_t)(dev), _ent, _prop)
	return int(r)
}

// PropFloat is tuya_prop_float: a property's value as a double (0 when it has none).
func PropFloat(dev Device, ent string, prop string) float64 {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_float((*C.tuya_device_t)(dev), _ent, _prop)
	return float64(r)
}

// PropBool is tuya_prop_bool: a property's value as 0 or 1 (0 when it has none).
func PropBool(dev Device, ent string, prop string) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_bool((*C.tuya_device_t)(dev), _ent, _prop)
	return int(r)
}

// PropSetInt is tuya_prop_set_int: set a property to an int, by the rules of the model.
func PropSetInt(dev Device, ent string, prop string, value int) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_set_int((*C.tuya_device_t)(dev), _ent, _prop, C.int32_t(value))
	return int(r)
}

// PropSetFloat is tuya_prop_set_float: set a property to a double, by the rules of the model.
func PropSetFloat(dev Device, ent string, prop string, value float64) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_set_float((*C.tuya_device_t)(dev), _ent, _prop, C.double(value))
	return int(r)
}

// PropSetBool is tuya_prop_set_bool: set a property to 0 or 1, by the rules of the model.
func PropSetBool(dev Device, ent string, prop string, value int) int {
	_ent := C.CString(ent)
	defer C.free(unsafe.Pointer(_ent))
	_prop := C.CString(prop)
	defer C.free(unsafe.Pointer(_prop))
	r := C.tuya_prop_set_bool((*C.tuya_device_t)(dev), _ent, _prop, C.int(value))
	return int(r)
}

// ---- Device classes ----

// ObjOpen is tuya_obj_open: an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none).
func ObjOpen(dev Device) (int, Obj) {
	var _out *C.tuya_obj_t
	r := C.tuya_obj_open((*C.tuya_device_t)(dev), &_out)
	return int(r), Obj(unsafe.Pointer(_out))
}

// ObjFree is tuya_obj_free: free the handle.
func ObjFree(o Obj) {
	C.tuya_obj_free((*C.tuya_obj_t)(o))
}

// ObjRoleDp is tuya_obj_role_dp: obj role dp (seatuya_class(3)).
func ObjRoleDp(o Obj, role string) int {
	_role := C.CString(role)
	defer C.free(unsafe.Pointer(_role))
	r := C.tuya_obj_role_dp((*C.tuya_obj_t)(o), _role)
	return int(r)
}

// ObjHasRole is tuya_obj_has_role: obj has role (seatuya_class(3)).
func ObjHasRole(o Obj, role string) int {
	_role := C.CString(role)
	defer C.free(unsafe.Pointer(_role))
	r := C.tuya_obj_has_role((*C.tuya_obj_t)(o), _role)
	return int(r)
}

// Is is tuya_is: is (seatuya_class(3)).
func Is(o Obj, stem string) int {
	_stem := C.CString(stem)
	defer C.free(unsafe.Pointer(_stem))
	r := C.tuya_is((*C.tuya_obj_t)(o), _stem)
	return int(r)
}

// ObjGetNum is tuya_obj_get_num: obj get num (seatuya_class(3)).
func ObjGetNum(o Obj, role string) float64 {
	_role := C.CString(role)
	defer C.free(unsafe.Pointer(_role))
	r := C.tuya_obj_get_num((*C.tuya_obj_t)(o), _role)
	return float64(r)
}

// ObjGetBool is tuya_obj_get_bool: obj get bool (seatuya_class(3)).
func ObjGetBool(o Obj, role string) int {
	_role := C.CString(role)
	defer C.free(unsafe.Pointer(_role))
	r := C.tuya_obj_get_bool((*C.tuya_obj_t)(o), _role)
	return int(r)
}

// SwitchableOn is tuya_switchable_on: switchable on (seatuya_class(3)).
func SwitchableOn(o Obj) int {
	r := C.tuya_switchable_on((*C.tuya_obj_t)(o))
	return int(r)
}

// SwitchableOff is tuya_switchable_off: switchable off (seatuya_class(3)).
func SwitchableOff(o Obj) int {
	r := C.tuya_switchable_off((*C.tuya_obj_t)(o))
	return int(r)
}

// SwitchableToggle is tuya_switchable_toggle: switchable toggle (seatuya_class(3)).
func SwitchableToggle(o Obj) int {
	r := C.tuya_switchable_toggle((*C.tuya_obj_t)(o))
	return int(r)
}

// SwitchableIsOn is tuya_switchable_is_on: switchable is on (seatuya_class(3)).
func SwitchableIsOn(o Obj) int {
	r := C.tuya_switchable_is_on((*C.tuya_obj_t)(o))
	return int(r)
}

// DimmableSetPercent is tuya_dimmable_set_percent: dimmable set percent (seatuya_class(3)).
func DimmableSetPercent(o Obj, pct int) int {
	r := C.tuya_dimmable_set_percent((*C.tuya_obj_t)(o), C.int(pct))
	return int(r)
}

// DimmableGetPercent is tuya_dimmable_get_percent: dimmable get percent (seatuya_class(3)).
func DimmableGetPercent(o Obj) int {
	r := C.tuya_dimmable_get_percent((*C.tuya_obj_t)(o))
	return int(r)
}

// ModeSet is tuya_mode_set: mode set (seatuya_class(3)).
func ModeSet(o Obj, role string, mode string) int {
	_role := C.CString(role)
	defer C.free(unsafe.Pointer(_role))
	_mode := C.CString(mode)
	defer C.free(unsafe.Pointer(_mode))
	r := C.tuya_mode_set((*C.tuya_obj_t)(o), _role, _mode)
	return int(r)
}

// ClimateSetTemp is tuya_climate_set_temp: climate set temp (seatuya_class(3)).
func ClimateSetTemp(o Obj, celsius float64) int {
	r := C.tuya_climate_set_temp((*C.tuya_obj_t)(o), C.double(celsius))
	return int(r)
}

// ClimateGetTemp is tuya_climate_get_temp: climate get temp (seatuya_class(3)).
func ClimateGetTemp(o Obj) float64 {
	r := C.tuya_climate_get_temp((*C.tuya_obj_t)(o))
	return float64(r)
}

// ClimateSetMode is tuya_climate_set_mode: climate set mode (seatuya_class(3)).
func ClimateSetMode(o Obj, mode string) int {
	_mode := C.CString(mode)
	defer C.free(unsafe.Pointer(_mode))
	r := C.tuya_climate_set_mode((*C.tuya_obj_t)(o), _mode)
	return int(r)
}

// ClimateSetPreset is tuya_climate_set_preset: climate set preset (seatuya_class(3)).
func ClimateSetPreset(o Obj, preset string) int {
	_preset := C.CString(preset)
	defer C.free(unsafe.Pointer(_preset))
	r := C.tuya_climate_set_preset((*C.tuya_obj_t)(o), _preset)
	return int(r)
}

// BulbOn is tuya_bulb_on: bulb on (seatuya_class(3)).
func BulbOn(o Obj) int {
	r := C.tuya_bulb_on((*C.tuya_obj_t)(o))
	return int(r)
}

// BulbOff is tuya_bulb_off: bulb off (seatuya_class(3)).
func BulbOff(o Obj) int {
	r := C.tuya_bulb_off((*C.tuya_obj_t)(o))
	return int(r)
}

// BulbSetBrightness is tuya_bulb_set_brightness: bulb set brightness (seatuya_class(3)).
func BulbSetBrightness(o Obj, pct int) int {
	r := C.tuya_bulb_set_brightness((*C.tuya_obj_t)(o), C.int(pct))
	return int(r)
}

// BulbSetColorTemp is tuya_bulb_set_color_temp: bulb set color temp (seatuya_class(3)).
func BulbSetColorTemp(o Obj, pct int) int {
	r := C.tuya_bulb_set_color_temp((*C.tuya_obj_t)(o), C.int(pct))
	return int(r)
}

// OutletOn is tuya_outlet_on: outlet on (seatuya_class(3)).
func OutletOn(o Obj) int {
	r := C.tuya_outlet_on((*C.tuya_obj_t)(o))
	return int(r)
}

// OutletOff is tuya_outlet_off: outlet off (seatuya_class(3)).
func OutletOff(o Obj) int {
	r := C.tuya_outlet_off((*C.tuya_obj_t)(o))
	return int(r)
}

// OutletPowerW is tuya_outlet_power_w: outlet power w (seatuya_class(3)).
func OutletPowerW(o Obj) float64 {
	r := C.tuya_outlet_power_w((*C.tuya_obj_t)(o))
	return float64(r)
}

// OutletEnergyKwh is tuya_outlet_energy_kwh: outlet energy kwh (seatuya_class(3)).
func OutletEnergyKwh(o Obj) float64 {
	r := C.tuya_outlet_energy_kwh((*C.tuya_obj_t)(o))
	return float64(r)
}

// CoverOpen is tuya_cover_open: cover open (seatuya_class(3)).
func CoverOpen(o Obj) int {
	r := C.tuya_cover_open((*C.tuya_obj_t)(o))
	return int(r)
}

// CoverClose is tuya_cover_close: cover close (seatuya_class(3)).
func CoverClose(o Obj) int {
	r := C.tuya_cover_close((*C.tuya_obj_t)(o))
	return int(r)
}

// CoverStop is tuya_cover_stop: cover stop (seatuya_class(3)).
func CoverStop(o Obj) int {
	r := C.tuya_cover_stop((*C.tuya_obj_t)(o))
	return int(r)
}

// CoverSetPosition is tuya_cover_set_position: cover set position (seatuya_class(3)).
func CoverSetPosition(o Obj, pct int) int {
	r := C.tuya_cover_set_position((*C.tuya_obj_t)(o), C.int(pct))
	return int(r)
}

// CoverGetPosition is tuya_cover_get_position: cover get position (seatuya_class(3)).
func CoverGetPosition(o Obj) int {
	r := C.tuya_cover_get_position((*C.tuya_obj_t)(o))
	return int(r)
}

// FanOn is tuya_fan_on: fan on (seatuya_class(3)).
func FanOn(o Obj) int {
	r := C.tuya_fan_on((*C.tuya_obj_t)(o))
	return int(r)
}

// FanOff is tuya_fan_off: fan off (seatuya_class(3)).
func FanOff(o Obj) int {
	r := C.tuya_fan_off((*C.tuya_obj_t)(o))
	return int(r)
}

// FanSetSpeed is tuya_fan_set_speed: fan set speed (seatuya_class(3)).
func FanSetSpeed(o Obj, pct int) int {
	r := C.tuya_fan_set_speed((*C.tuya_obj_t)(o), C.int(pct))
	return int(r)
}

// FanSetPreset is tuya_fan_set_preset: fan set preset (seatuya_class(3)).
func FanSetPreset(o Obj, preset string) int {
	_preset := C.CString(preset)
	defer C.free(unsafe.Pointer(_preset))
	r := C.tuya_fan_set_preset((*C.tuya_obj_t)(o), _preset)
	return int(r)
}

// HumidifierOn is tuya_humidifier_on: humidifier on (seatuya_class(3)).
func HumidifierOn(o Obj) int {
	r := C.tuya_humidifier_on((*C.tuya_obj_t)(o))
	return int(r)
}

// HumidifierOff is tuya_humidifier_off: humidifier off (seatuya_class(3)).
func HumidifierOff(o Obj) int {
	r := C.tuya_humidifier_off((*C.tuya_obj_t)(o))
	return int(r)
}

// HumidifierSetTarget is tuya_humidifier_set_target: humidifier set target (seatuya_class(3)).
func HumidifierSetTarget(o Obj, rh int) int {
	r := C.tuya_humidifier_set_target((*C.tuya_obj_t)(o), C.int(rh))
	return int(r)
}

// HumidifierSetMode is tuya_humidifier_set_mode: humidifier set mode (seatuya_class(3)).
func HumidifierSetMode(o Obj, mode string) int {
	_mode := C.CString(mode)
	defer C.free(unsafe.Pointer(_mode))
	r := C.tuya_humidifier_set_mode((*C.tuya_obj_t)(o), _mode)
	return int(r)
}

// VacuumStart is tuya_vacuum_start: vacuum start (seatuya_class(3)).
func VacuumStart(o Obj) int {
	r := C.tuya_vacuum_start((*C.tuya_obj_t)(o))
	return int(r)
}

// VacuumStop is tuya_vacuum_stop: vacuum stop (seatuya_class(3)).
func VacuumStop(o Obj) int {
	r := C.tuya_vacuum_stop((*C.tuya_obj_t)(o))
	return int(r)
}

// VacuumReturnToBase is tuya_vacuum_return_to_base: vacuum return to base (seatuya_class(3)).
func VacuumReturnToBase(o Obj) int {
	r := C.tuya_vacuum_return_to_base((*C.tuya_obj_t)(o))
	return int(r)
}

// LockUnlock is tuya_lock_unlock: lock unlock (seatuya_class(3)).
func LockUnlock(o Obj) int {
	r := C.tuya_lock_unlock((*C.tuya_obj_t)(o))
	return int(r)
}

// LockIsLocked is tuya_lock_is_locked: lock is locked (seatuya_class(3)).
func LockIsLocked(o Obj) int {
	r := C.tuya_lock_is_locked((*C.tuya_obj_t)(o))
	return int(r)
}

// WaterHeaterOn is tuya_water_heater_on: water heater on (seatuya_class(3)).
func WaterHeaterOn(o Obj) int {
	r := C.tuya_water_heater_on((*C.tuya_obj_t)(o))
	return int(r)
}

// WaterHeaterOff is tuya_water_heater_off: water heater off (seatuya_class(3)).
func WaterHeaterOff(o Obj) int {
	r := C.tuya_water_heater_off((*C.tuya_obj_t)(o))
	return int(r)
}

// WaterHeaterSetTemp is tuya_water_heater_set_temp: water heater set temp (seatuya_class(3)).
func WaterHeaterSetTemp(o Obj, celsius float64) int {
	r := C.tuya_water_heater_set_temp((*C.tuya_obj_t)(o), C.double(celsius))
	return int(r)
}

// WaterHeaterGetTemp is tuya_water_heater_get_temp: water heater get temp (seatuya_class(3)).
func WaterHeaterGetTemp(o Obj) float64 {
	r := C.tuya_water_heater_get_temp((*C.tuya_obj_t)(o))
	return float64(r)
}

// ValveOpen is tuya_valve_open: valve open (seatuya_class(3)).
func ValveOpen(o Obj) int {
	r := C.tuya_valve_open((*C.tuya_obj_t)(o))
	return int(r)
}

// ValveClose is tuya_valve_close: valve close (seatuya_class(3)).
func ValveClose(o Obj) int {
	r := C.tuya_valve_close((*C.tuya_obj_t)(o))
	return int(r)
}

// SirenOn is tuya_siren_on: siren on (seatuya_class(3)).
func SirenOn(o Obj) int {
	r := C.tuya_siren_on((*C.tuya_obj_t)(o))
	return int(r)
}

// SirenOff is tuya_siren_off: siren off (seatuya_class(3)).
func SirenOff(o Obj) int {
	r := C.tuya_siren_off((*C.tuya_obj_t)(o))
	return int(r)
}

// SirenSetVolume is tuya_siren_set_volume: siren set volume (seatuya_class(3)).
func SirenSetVolume(o Obj, pct int) int {
	r := C.tuya_siren_set_volume((*C.tuya_obj_t)(o), C.int(pct))
	return int(r)
}

// SirenSetTone is tuya_siren_set_tone: siren set tone (seatuya_class(3)).
func SirenSetTone(o Obj, tone string) int {
	_tone := C.CString(tone)
	defer C.free(unsafe.Pointer(_tone))
	r := C.tuya_siren_set_tone((*C.tuya_obj_t)(o), _tone)
	return int(r)
}

// ---- The Tuya cloud ----

// CloudNew is tuya_cloud_new: a client of the Tuya cloud's OpenAPI, a handle into *out.
func CloudNew(region string, key string, secret string) (int, Cloud) {
	_region := C.CString(region)
	defer C.free(unsafe.Pointer(_region))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	_secret := C.CString(secret)
	defer C.free(unsafe.Pointer(_secret))
	var _out *C.tuya_cloud_t
	r := C.tuya_cloud_new(_region, _key, _secret, &_out)
	return int(r), Cloud(unsafe.Pointer(_out))
}

// CloudFree is tuya_cloud_free: free the handle.
func CloudFree(c Cloud) {
	C.tuya_cloud_free((*C.tuya_cloud_t)(c))
}

// CloudUseHttps is tuya_cloud_use_https: use the HTTPS transport of libseatuya_cloud.
func CloudUseHttps(c Cloud) int {
	r := C.tuya_cloud_use_https((*C.tuya_cloud_t)(c))
	return int(r)
}

// CloudCall is tuya_cloud_call: a signed call of the OpenAPI, the result as JSON into *out.
func CloudCall(c Cloud, method string, path string, body string) (int, string) {
	_method := C.CString(method)
	defer C.free(unsafe.Pointer(_method))
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	_body := C.CString(body)
	defer C.free(unsafe.Pointer(_body))
	var _out *C.char
	r := C.tuya_cloud_call((*C.tuya_cloud_t)(c), _method, _path, _body, &_out)
	return int(r), C.GoString(_out)
}

// CloudDeviceInfo is tuya_cloud_device_info: a fact of a device (local_key, name, ...) into *out.
func CloudDeviceInfo(c Cloud, deviceId string, key string) (int, string) {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	var _out *C.char
	r := C.tuya_cloud_device_info((*C.tuya_cloud_t)(c), _device_id, _key, &_out)
	return int(r), C.GoString(_out)
}

// CloudDevices is tuya_cloud_devices: the devices of the account of a device: how many, or a negative code.
func CloudDevices(c Cloud, deviceId string) int {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	r := C.tuya_cloud_devices((*C.tuya_cloud_t)(c), _device_id)
	return int(r)
}

// CloudDeviceAt is tuya_cloud_device_at: a fact of the I-th device listed by tuya_cloud_devices into *out.
func CloudDeviceAt(c Cloud, i int, key string) (int, string) {
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	var _out *C.char
	r := C.tuya_cloud_device_at((*C.tuya_cloud_t)(c), C.int(i), _key, &_out)
	return int(r), C.GoString(_out)
}

// CloudThingModel is tuya_cloud_thing_model: a device's thing model, as JSON text into *out.
func CloudThingModel(c Cloud, deviceId string) (int, string) {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	var _out *C.char
	r := C.tuya_cloud_thing_model((*C.tuya_cloud_t)(c), _device_id, &_out)
	return int(r), C.GoString(_out)
}

// Thing2dev is tuya_thing2dev: a thing model to the text of a .device file into *out.
func Thing2dev(c Cloud, modelJson string, productId string, productName string) (int, string) {
	_model_json := C.CString(modelJson)
	defer C.free(unsafe.Pointer(_model_json))
	_product_id := C.CString(productId)
	defer C.free(unsafe.Pointer(_product_id))
	_product_name := C.CString(productName)
	defer C.free(unsafe.Pointer(_product_name))
	var _out *C.char
	r := C.tuya_thing2dev((*C.tuya_cloud_t)(c), _model_json, _product_id, _product_name, &_out)
	return int(r), C.GoString(_out)
}

// CloudError is tuya_cloud_error: why the last call failed: the code, and the words into *out.
func CloudError(c Cloud) (int, string) {
	var _out *C.char
	r := C.tuya_cloud_error((*C.tuya_cloud_t)(c), &_out)
	return int(r), C.GoString(_out)
}

// ReportMake is tuya_report_make: make the report of a device product, the text of its .device into *out.
func ReportMake(c Cloud, deviceId string) (int, string) {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	var _out *C.char
	r := C.tuya_report_make((*C.tuya_cloud_t)(c), _device_id, &_out)
	return int(r), C.GoString(_out)
}

// ReportInstall is tuya_report_install: write the report made where tuya_model_load finds it, the path into *out.
func ReportInstall(c Cloud) (int, string) {
	var _out *C.char
	r := C.tuya_report_install((*C.tuya_cloud_t)(c), &_out)
	return int(r), C.GoString(_out)
}

// ReportState is tuya_report_state: the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code.
func ReportState(c Cloud, productId string) int {
	_product_id := C.CString(productId)
	defer C.free(unsafe.Pointer(_product_id))
	r := C.tuya_report_state((*C.tuya_cloud_t)(c), _product_id)
	return int(r)
}

// ReportAnswer is tuya_report_answer: record the user's answer (1 yes, 0 no) for the report last made.
func ReportAnswer(c Cloud, yes int) int {
	r := C.tuya_report_answer((*C.tuya_cloud_t)(c), C.int(yes))
	return int(r)
}

// ReportSend is tuya_report_send: send the kept report of a product after a yes.
func ReportSend(c Cloud, productId string) int {
	_product_id := C.CString(productId)
	defer C.free(unsafe.Pointer(_product_id))
	r := C.tuya_report_send((*C.tuya_cloud_t)(c), _product_id)
	return int(r)
}

// ReportSetUrl is tuya_report_set_url: the address reports go to, https://HOST/PATH (NULL or empty: the built-in one).
func ReportSetUrl(c Cloud, url string) int {
	_url := C.CString(url)
	defer C.free(unsafe.Pointer(_url))
	r := C.tuya_report_set_url((*C.tuya_cloud_t)(c), _url)
	return int(r)
}

// ReportUrl is tuya_report_url: the address reports go to, into *out (empty when there is none).
func ReportUrl(c Cloud) (int, string) {
	var _out *C.char
	r := C.tuya_report_url((*C.tuya_cloud_t)(c), &_out)
	return int(r), C.GoString(_out)
}
