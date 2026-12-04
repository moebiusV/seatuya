// Package raw is the raw layer of seatuya's Go binding: every call of
// libseatuya (seatuya(3)) through cgo, named after it in Go's exported
// style (tuya_new is New, tuya_connect_port ConnectPort).  A handle is a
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

// a string the caller frees: copied, then freed
func take(p *C.char) string {
	if p == nil {
		return ""
	}
	s := C.GoString(p)
	C.tuya_free_string(p)
	return s
}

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

// TUYA_RECOMMENDED_BUFSIZE is the C constant.
const TUYA_RECOMMENDED_BUFSIZE = 1024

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

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Lifecycle ----

// Create is tuya_create: a handle for a device, connected and its session negotiated.
//
// Deprecated: use tuya_open.
func Create(deviceId string, address string, localKey string, version string) Device {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_address := C.CString(address)
	defer C.free(unsafe.Pointer(_address))
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	_version := C.CString(version)
	defer C.free(unsafe.Pointer(_version))
	r := C.tuya_create(_device_id, _address, _local_key, _version)
	return Device(unsafe.Pointer(r))
}

// Alloc is tuya_alloc: a handle for a device that speaks VERSION, not connected.
//
// Deprecated: use tuya_new.
func Alloc(version string) Device {
	_version := C.CString(version)
	defer C.free(unsafe.Pointer(_version))
	r := C.tuya_alloc(_version)
	return Device(unsafe.Pointer(r))
}

// Destroy is tuya_destroy: disconnect and free the handle.
//
// Deprecated: use tuya_free.
func Destroy(dev Device) {
	C.tuya_destroy((*C.tuya_device_t)(dev))
}

// ---- Credentials ----

// SetCredentials is tuya_set_credentials: set the device id and local key.
func SetCredentials(dev Device, deviceId string, localKey string) int {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	r := C.tuya_set_credentials((*C.tuya_device_t)(dev), _device_id, _local_key)
	return int(r)
}

// GetDeviceId is tuya_get_device_id: the device id set.
//
// Deprecated: use tuya_device_id.
func GetDeviceId(dev Device) string {
	r := C.tuya_get_device_id((*C.tuya_device_t)(dev))
	return C.GoString(r)
}

// GetLocalKey is tuya_get_local_key: the local key set.
//
// Deprecated: use tuya_local_key.
func GetLocalKey(dev Device) string {
	r := C.tuya_get_local_key((*C.tuya_device_t)(dev))
	return C.GoString(r)
}

// GetIp is tuya_get_ip: the address connected to.
//
// Deprecated: use tuya_host.
func GetIp(dev Device) string {
	r := C.tuya_get_ip((*C.tuya_device_t)(dev))
	return C.GoString(r)
}

// ---- Connection ----

// Connect is tuya_connect: connect to the device at HOSTNAME, port 6668.
//
// Deprecated: use tuya_connect_port.
func Connect(dev Device, hostname string) bool {
	_hostname := C.CString(hostname)
	defer C.free(unsafe.Pointer(_hostname))
	r := C.tuya_connect((*C.tuya_device_t)(dev), _hostname)
	return bool(r)
}

// Disconnect is tuya_disconnect: close the connection.
func Disconnect(dev Device) {
	C.tuya_disconnect((*C.tuya_device_t)(dev))
}

// IsConnected is tuya_is_connected: whether it is connected.
//
// Deprecated: use tuya_fd, -1 when not connected.
func IsConnected(dev Device) bool {
	r := C.tuya_is_connected((*C.tuya_device_t)(dev))
	return bool(r)
}

// Reconnect is tuya_reconnect: connect again, and negotiate the session again in 3.4 and 3.5.
//
// Deprecated: use tuya_reconnect_rc.
func Reconnect(dev Device) bool {
	r := C.tuya_reconnect((*C.tuya_device_t)(dev))
	return bool(r)
}

// SetRetryLimit is tuya_set_retry_limit: how many times a round trip retries.
//
// Deprecated: use tuya_set_retry.
func SetRetryLimit(dev Device, limit int) {
	C.tuya_set_retry_limit((*C.tuya_device_t)(dev), C.int(limit))
}

// SetRetryDelay is tuya_set_retry_delay: the milliseconds between retries.
//
// Deprecated: use tuya_set_retry.
func SetRetryDelay(dev Device, delayMs int) {
	C.tuya_set_retry_delay((*C.tuya_device_t)(dev), C.int(delayMs))
}

// GetRetryLimit is tuya_get_retry_limit: how many times a round trip retries.
//
// Deprecated: use tuya_retry_limit.
func GetRetryLimit(dev Device) int {
	r := C.tuya_get_retry_limit((*C.tuya_device_t)(dev))
	return int(r)
}

// GetRetryDelay is tuya_get_retry_delay: the milliseconds between retries.
//
// Deprecated: use tuya_retry_delay.
func GetRetryDelay(dev Device) int {
	r := C.tuya_get_retry_delay((*C.tuya_device_t)(dev))
	return int(r)
}

// ---- Session negotiation (required for protocol 3.4+) ----

// NegotiateSession is tuya_negotiate_session: negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3).
//
// Deprecated: tuya_connect_port negotiates.
func NegotiateSession(dev Device, localKey string) bool {
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	r := C.tuya_negotiate_session((*C.tuya_device_t)(dev), _local_key)
	return bool(r)
}

// NegotiateSessionStart is tuya_negotiate_session_start: send the first message of the negotiation.
//
// Deprecated: tuya_connect_port negotiates.
func NegotiateSessionStart(dev Device, localKey string) bool {
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	r := C.tuya_negotiate_session_start((*C.tuya_device_t)(dev), _local_key)
	return bool(r)
}

// NegotiateSessionFinalize is tuya_negotiate_session_finalize: finish the negotiation with the device's answer.
//
// Deprecated: tuya_connect_port negotiates.
func NegotiateSessionFinalize(dev Device, buf []byte, localKey string) bool {
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	r := C.tuya_negotiate_session_finalize((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)), _local_key)
	return bool(r)
}

// ---- State queries ----

// GetProtocol is tuya_get_protocol: the protocol version.
//
// Deprecated: use tuya_protocol.
func GetProtocol(dev Device) int {
	r := C.tuya_get_protocol((*C.tuya_device_t)(dev))
	return int(r)
}

// GetSessionState is tuya_get_session_state: the state of the session.
//
// Deprecated: use tuya_session.
func GetSessionState(dev Device) int {
	r := C.tuya_get_session_state((*C.tuya_device_t)(dev))
	return int(r)
}

// GetSocketState is tuya_get_socket_state: the state of the connection.
//
// Deprecated: use tuya_socket.
func GetSocketState(dev Device) int {
	r := C.tuya_get_socket_state((*C.tuya_device_t)(dev))
	return int(r)
}

// GetLastError is tuya_get_last_error: the last error of the connection, an errno value.
//
// Deprecated: use tuya_errno.
func GetLastError(dev Device) int {
	r := C.tuya_get_last_error((*C.tuya_device_t)(dev))
	return int(r)
}

// Errno is tuya_errno: the status code of the handle's last failing call, TUYA_OK when it succeeded.
func Errno(dev Device) int {
	r := C.tuya_errno((*C.tuya_device_t)(dev))
	return int(r)
}

// ---- Async mode ----

// SetAsyncMode is tuya_set_async_mode: make receives return at once when nothing is waiting.
//
// Deprecated: use tuya_set_nonblocking.
func SetAsyncMode(dev Device, async bool) {
	C.tuya_set_async_mode((*C.tuya_device_t)(dev), C.bool(async))
}

// IsSocketReadable is tuya_is_socket_readable: whether something is waiting to be read.
//
// Deprecated: use tuya_readable.
func IsSocketReadable(dev Device) bool {
	r := C.tuya_is_socket_readable((*C.tuya_device_t)(dev))
	return bool(r)
}

// IsSocketWritable is tuya_is_socket_writable: whether the connection can be written.
//
// Deprecated: use tuya_writable.
func IsSocketWritable(dev Device) bool {
	r := C.tuya_is_socket_writable((*C.tuya_device_t)(dev))
	return bool(r)
}

// SetSessionReady is tuya_set_session_ready: mark the session ready (async use, 3.4 and 3.5).
//
// Deprecated: tuya_connect_port makes the session ready.
func SetSessionReady(dev Device) bool {
	r := C.tuya_set_session_ready((*C.tuya_device_t)(dev))
	return bool(r)
}

// ---- Message building and decoding ----

// BuildMessage is tuya_build_message: a frame for CMD carrying PAYLOAD, into BUF.
//
// Deprecated: use tuya_frame_build.
func BuildMessage(dev Device, buf []byte, cmd int, payload string, key string) int {
	if len(buf) < 1024 {
		panic("seatuya/raw: buf: fewer than 1024 bytes")
	}
	_payload := C.CString(payload)
	defer C.free(unsafe.Pointer(_payload))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	r := C.tuya_build_message((*C.tuya_device_t)(dev), bytesPtr(buf), C.enum_tuya_command(cmd), _payload, _key)
	return int(r)
}

// DecodeMessage is tuya_decode_message: the payload of the frames in BUF.
//
// Deprecated: use tuya_frame_decode.
func DecodeMessage(dev Device, buf []byte, key string) string {
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	r := C.tuya_decode_message((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)), _key)
	return take(r)
}

// GeneratePayload is tuya_generate_payload: the JSON payload of CMD for a device.
//
// Deprecated: use tuya_frame_build with a NULL payload.
func GeneratePayload(dev Device, cmd int, deviceId string, datapoints string) string {
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_datapoints := C.CString(datapoints)
	defer C.free(unsafe.Pointer(_datapoints))
	r := C.tuya_generate_payload((*C.tuya_device_t)(dev), C.enum_tuya_command(cmd), _device_id, _datapoints)
	return take(r)
}

// ---- Raw send/receive ----

// Send is tuya_send: send bytes as they are.
//
// Deprecated: use tuya_send_raw.
func Send(dev Device, buf []byte) int {
	r := C.tuya_send((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)))
	return int(r)
}

// Receive is tuya_receive: receive bytes as they come.
//
// Deprecated: use tuya_recv_frame.
func Receive(dev Device, buf []byte, minsize int) int {
	r := C.tuya_receive((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)), C.int(minsize))
	return int(r)
}

// ---- High-level round-trip operations ----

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

// SetValueBool is tuya_set_value_bool: set data point DP to a boolean.
//
// Deprecated: use tuya_set_bool.
func SetValueBool(dev Device, dp int, value bool) string {
	r := C.tuya_set_value_bool((*C.tuya_device_t)(dev), C.int(dp), C.bool(value))
	return take(r)
}

// SetValueInt is tuya_set_value_int: set data point DP to an integer.
//
// Deprecated: use tuya_set_int.
func SetValueInt(dev Device, dp int, value int) string {
	r := C.tuya_set_value_int((*C.tuya_device_t)(dev), C.int(dp), C.int(value))
	return take(r)
}

// SetValueString is tuya_set_value_string: set data point DP to a string.
//
// Deprecated: use tuya_set_str.
func SetValueString(dev Device, dp int, value string) string {
	_value := C.CString(value)
	defer C.free(unsafe.Pointer(_value))
	r := C.tuya_set_value_string((*C.tuya_device_t)(dev), C.int(dp), _value)
	return take(r)
}

// SetValueFloat is tuya_set_value_float: set data point DP to a number.
//
// Deprecated: use tuya_set_double.
func SetValueFloat(dev Device, dp int, value float64) string {
	r := C.tuya_set_value_float((*C.tuya_device_t)(dev), C.int(dp), C.double(value))
	return take(r)
}

// TurnOn is tuya_turn_on: set the switch data point to true.
//
// Deprecated: use tuya_set_bool.
func TurnOn(dev Device, switchDp int) string {
	r := C.tuya_turn_on((*C.tuya_device_t)(dev), C.int(switchDp))
	return take(r)
}

// TurnOff is tuya_turn_off: set the switch data point to false.
//
// Deprecated: use tuya_set_bool.
func TurnOff(dev Device, switchDp int) string {
	r := C.tuya_turn_off((*C.tuya_device_t)(dev), C.int(switchDp))
	return take(r)
}

// Status is tuya_status: the device's data points.
//
// Deprecated: use tuya_refresh and the tuya_dp_* accessors.
func Status(dev Device) string {
	r := C.tuya_status((*C.tuya_device_t)(dev))
	return take(r)
}

// Heartbeat is tuya_heartbeat: send a heartbeat.
//
// Deprecated: use tuya_ping.
func Heartbeat(dev Device) string {
	r := C.tuya_heartbeat((*C.tuya_device_t)(dev))
	return take(r)
}

// ---- Memory management ----

// FreeString is tuya_free_string: free a string the library returned to the caller (this layer frees the strings it returns already).
func FreeString(str unsafe.Pointer) {
	C.tuya_free_string((*C.char)(str))
}

// ---- Configuration files ----

// ConfLoad is tuya_conf_load: read seatuya.conf at PATH.
func ConfLoad(path string) Conf {
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	r := C.tuya_conf_load(_path)
	return Conf(unsafe.Pointer(r))
}

// ConfLoadTinytuya is tuya_conf_load_tinytuya: read tinytuya.json at PATH.
func ConfLoadTinytuya(path string) Conf {
	_path := C.CString(path)
	defer C.free(unsafe.Pointer(_path))
	r := C.tuya_conf_load_tinytuya(_path)
	return Conf(unsafe.Pointer(r))
}

// ConfError is tuya_conf_error: why the file was not read, or NULL.
func ConfError(conf Conf) string {
	r := C.tuya_conf_error((*C.tuya_conf_t)(conf))
	return C.GoString(r)
}

// ConfGet is tuya_conf_get: the value of KEY in [TABLE].
func ConfGet(conf Conf, table string, key string) string {
	_table := C.CString(table)
	defer C.free(unsafe.Pointer(_table))
	_key := C.CString(key)
	defer C.free(unsafe.Pointer(_key))
	r := C.tuya_conf_get((*C.tuya_conf_t)(conf), _table, _key)
	return C.GoString(r)
}

// ConfFree is tuya_conf_free: free the handle.
func ConfFree(conf Conf) {
	C.tuya_conf_free((*C.tuya_conf_t)(conf))
}

// ---- Constants ----

// ---- The 0.2.0 interface: rules ----

// ---- Protocol names ----

// ProtocolParse is tuya_protocol_parse: a protocol version from its name, "3.1" to "3.5".
func ProtocolParse(s string) (int, int) {
	_s := C.CString(s)
	defer C.free(unsafe.Pointer(_s))
	var _out C.enum_tuya_protocol
	r := C.tuya_protocol_parse(_s, &_out)
	return int(r), int(_out)
}

// ProtocolName is tuya_protocol_name: the name of a protocol version, "3.3".
func ProtocolName(p int) string {
	r := C.tuya_protocol_name(C.enum_tuya_protocol(p))
	return C.GoString(r)
}

// ---- Handles ----

// New is tuya_new: a new handle, not connected, into *out.
func New(proto int) (int, Device) {
	var _out *C.tuya_device_t
	r := C.tuya_new(&_out, C.enum_tuya_protocol(proto))
	return int(r), Device(unsafe.Pointer(_out))
}

// Open is tuya_open: a new handle into *out, its credentials set, connected and negotiated.
func Open(deviceId string, host string, localKey string, proto int) (int, Device) {
	var _out *C.tuya_device_t
	_device_id := C.CString(deviceId)
	defer C.free(unsafe.Pointer(_device_id))
	_host := C.CString(host)
	defer C.free(unsafe.Pointer(_host))
	_local_key := C.CString(localKey)
	defer C.free(unsafe.Pointer(_local_key))
	r := C.tuya_open(&_out, _device_id, _host, _local_key, C.enum_tuya_protocol(proto))
	return int(r), Device(unsafe.Pointer(_out))
}

// Free is tuya_free: disconnect and free a handle.
func Free(dev Device) {
	C.tuya_free((*C.tuya_device_t)(dev))
}

// SetProtocol is tuya_set_protocol: change the protocol of a handle that is not connected.
func SetProtocol(dev Device, proto int) int {
	r := C.tuya_set_protocol((*C.tuya_device_t)(dev), C.enum_tuya_protocol(proto))
	return int(r)
}

// DeviceId is tuya_device_id: the device id.
func DeviceId(dev Device) string {
	r := C.tuya_device_id((*C.tuya_device_t)(dev))
	return C.GoString(r)
}

// LocalKey is tuya_local_key: the local key.
func LocalKey(dev Device) string {
	r := C.tuya_local_key((*C.tuya_device_t)(dev))
	return C.GoString(r)
}

// Host is tuya_host: the host it connects to.
func Host(dev Device) string {
	r := C.tuya_host((*C.tuya_device_t)(dev))
	return C.GoString(r)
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

// ---- Connection ----

// ConnectPort is tuya_connect_port: connect to a host and port and negotiate the session.
func ConnectPort(dev Device, host string, port int) int {
	_host := C.CString(host)
	defer C.free(unsafe.Pointer(_host))
	r := C.tuya_connect_port((*C.tuya_device_t)(dev), _host, C.int(port))
	return int(r)
}

// ConnectResume is tuya_connect_resume: carry on a non-blocking connect.
func ConnectResume(dev Device) int {
	r := C.tuya_connect_resume((*C.tuya_device_t)(dev))
	return int(r)
}

// ReconnectRc is tuya_reconnect_rc: reconnect to the same host, with a status code.
func ReconnectRc(dev Device) int {
	r := C.tuya_reconnect_rc((*C.tuya_device_t)(dev))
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

// ---- Poll set (device22) ----

// SetPollDps is tuya_set_poll_dps: the data points a device22 status query asks for.
func SetPollDps(dev Device, dps []uint16) int {
	r := C.tuya_set_poll_dps((*C.tuya_device_t)(dev), uint16Ptr(dps), C.int(len(dps)))
	return int(r)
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

// DpStrAt is tuya_dp_str_at: the value at position i as text.
func DpStrAt(dev Device, i int) string {
	r := C.tuya_dp_str_at((*C.tuya_device_t)(dev), C.int(i))
	return C.GoString(r)
}

// StatusJson is tuya_status_json: the data points as the device sent them, JSON.
func StatusJson(dev Device) string {
	r := C.tuya_status_json((*C.tuya_device_t)(dev))
	return C.GoString(r)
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

// WriteDouble is tuya_write_double: add a number with a fraction to the batch.
func WriteDouble(dev Device, dp int, value float64) int {
	r := C.tuya_write_double((*C.tuya_device_t)(dev), C.uint16_t(dp), C.double(value))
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

// SetDouble is tuya_set_double: write one number with a fraction.
func SetDouble(dev Device, dp int, value float64) int {
	r := C.tuya_set_double((*C.tuya_device_t)(dev), C.uint16_t(dp), C.double(value))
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

// SendRaw is tuya_send_raw: send bytes as they are.
func SendRaw(dev Device, buf []byte) int {
	r := C.tuya_send_raw((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)))
	return int(r)
}

// RecvRaw is tuya_recv_raw: receive what bytes there are.
func RecvRaw(dev Device, buf []byte) int {
	r := C.tuya_recv_raw((*C.tuya_device_t)(dev), bytesPtr(buf), C.int(len(buf)))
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
