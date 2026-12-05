--  seatuya_ffi.ads -- the raw layer of seatuya's Ada binding: Seatuya_FFI.
--  Made by tools/genapi from api/seatuya.api (make api): do not edit.
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
--
--  Every call of libseatuya (seatuya(3)): C_NAME is the C function,
--  imported with its exact C types; Tuya_Name, its wrapper, takes Ada's.
--  An out argument is an out parameter; a buffer the call fills is an out
--  Byte_Array whose length is its size, filled from its first element
--  (the result says how much); bytes are a Byte_Array; an array is a
--  Uint16_Array.  A string is a String: the empty string is passed as
--  NULL, and NULL comes back as the empty string; a string the caller
--  must free is copied and freed.  A callback is an access to a
--  library-level procedure, kept while it is set.  The idiomatic layer
--  is Seatuya.Devices.

with Interfaces;
with Interfaces.C;
with Interfaces.C.Strings;
with System;

package Seatuya_FFI is

   package C renames Interfaces.C;
   package CS renames Interfaces.C.Strings;

   --  bytes, and data point numbers
   type Byte_Array is array (Natural range <>) of aliased Interfaces.Unsigned_8;
   type Uint16_Array is array (Natural range <>) of aliased C.unsigned_short;

   --  enum tuya_err
   TUYA_OK : constant := 0;
   TUYA_ERR_INVAL : constant := -1;
   TUYA_ERR_NOMEM : constant := -2;
   TUYA_ERR_STATE : constant := -3;
   TUYA_ERR_RESOLVE : constant := -4;
   TUYA_ERR_CONNECT : constant := -5;
   TUYA_ERR_TIMEOUT : constant := -6;
   TUYA_ERR_IO : constant := -7;
   TUYA_ERR_PROTOCOL : constant := -8;
   TUYA_ERR_CRYPTO : constant := -9;
   TUYA_ERR_SESSION : constant := -10;
   TUYA_ERR_DEVICE : constant := -11;
   TUYA_ERR_NOSPACE : constant := -12;
   TUYA_ERR_AGAIN : constant := -13;
   package Err is
      OK : constant := 0;
      ERR_INVAL : constant := -1;
      ERR_NOMEM : constant := -2;
      ERR_STATE : constant := -3;
      ERR_RESOLVE : constant := -4;
      ERR_CONNECT : constant := -5;
      ERR_TIMEOUT : constant := -6;
      ERR_IO : constant := -7;
      ERR_PROTOCOL : constant := -8;
      ERR_CRYPTO : constant := -9;
      ERR_SESSION : constant := -10;
      ERR_DEVICE : constant := -11;
      ERR_NOSPACE : constant := -12;
      ERR_AGAIN : constant := -13;
   end Err;

   --  enum tuya_command
   TUYA_CMD_UDP : constant := 0;
   TUYA_CMD_AP_CONFIG : constant := 1;
   TUYA_CMD_ACTIVE : constant := 2;
   TUYA_CMD_BIND : constant := 3;
   TUYA_CMD_RENAME_GW : constant := 4;
   TUYA_CMD_RENAME_DEVICE : constant := 5;
   TUYA_CMD_UNBIND : constant := 6;
   TUYA_CMD_CONTROL : constant := 7;
   TUYA_CMD_STATUS : constant := 8;
   TUYA_CMD_HEART_BEAT : constant := 9;
   TUYA_CMD_DP_QUERY : constant := 10;
   TUYA_CMD_QUERY_WIFI : constant := 11;
   TUYA_CMD_TOKEN_BIND : constant := 12;
   TUYA_CMD_CONTROL_NEW : constant := 13;
   TUYA_CMD_ENABLE_WIFI : constant := 14;
   TUYA_CMD_DP_QUERY_NEW : constant := 16;
   TUYA_CMD_SCENE_EXECUTE : constant := 17;
   TUYA_CMD_UPDATEDPS : constant := 18;
   TUYA_CMD_UDP_NEW : constant := 19;
   TUYA_CMD_AP_CONFIG_NEW : constant := 20;
   TUYA_CMD_GET_LOCAL_TIME : constant := 28;
   TUYA_CMD_WEATHER_OPEN : constant := 32;
   TUYA_CMD_WEATHER_DATA : constant := 33;
   TUYA_CMD_STATE_UPLOAD_SYN : constant := 34;
   TUYA_CMD_STATE_UPLOAD_SYN_RECV : constant := 35;
   TUYA_CMD_HEART_BEAT_STOP : constant := 37;
   TUYA_CMD_STREAM_TRANS : constant := 38;
   TUYA_CMD_GET_WIFI_STATUS : constant := 43;
   TUYA_CMD_WIFI_CONNECT_TEST : constant := 44;
   TUYA_CMD_GET_MAC : constant := 45;
   TUYA_CMD_GET_IR_STATUS : constant := 46;
   TUYA_CMD_IR_TX_RX_TEST : constant := 47;
   TUYA_CMD_LAN_GW_ACTIVE : constant := 240;
   TUYA_CMD_LAN_SUB_DEV_REQUEST : constant := 241;
   TUYA_CMD_LAN_DELETE_SUB_DEV : constant := 242;
   TUYA_CMD_LAN_REPORT_SUB_DEV : constant := 243;
   TUYA_CMD_LAN_SCENE : constant := 244;
   TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG : constant := 245;
   TUYA_CMD_LAN_PUBLISH_APP_CONFIG : constant := 246;
   TUYA_CMD_LAN_EXPORT_APP_CONFIG : constant := 247;
   TUYA_CMD_LAN_PUBLISH_SCENE_PANEL : constant := 248;
   TUYA_CMD_LAN_REMOVE_GW : constant := 249;
   TUYA_CMD_LAN_CHECK_GW_UPDATE : constant := 250;
   TUYA_CMD_LAN_GW_UPDATE : constant := 251;
   TUYA_CMD_LAN_SET_GW_CHANNEL : constant := 252;
   package Command is
      UDP : constant := 0;
      AP_CONFIG : constant := 1;
      ACTIVE : constant := 2;
      BIND : constant := 3;
      RENAME_GW : constant := 4;
      RENAME_DEVICE : constant := 5;
      UNBIND : constant := 6;
      CONTROL : constant := 7;
      STATUS : constant := 8;
      HEART_BEAT : constant := 9;
      DP_QUERY : constant := 10;
      QUERY_WIFI : constant := 11;
      TOKEN_BIND : constant := 12;
      CONTROL_NEW : constant := 13;
      ENABLE_WIFI : constant := 14;
      DP_QUERY_NEW : constant := 16;
      SCENE_EXECUTE : constant := 17;
      UPDATEDPS : constant := 18;
      UDP_NEW : constant := 19;
      AP_CONFIG_NEW : constant := 20;
      GET_LOCAL_TIME : constant := 28;
      WEATHER_OPEN : constant := 32;
      WEATHER_DATA : constant := 33;
      STATE_UPLOAD_SYN : constant := 34;
      STATE_UPLOAD_SYN_RECV : constant := 35;
      HEART_BEAT_STOP : constant := 37;
      STREAM_TRANS : constant := 38;
      GET_WIFI_STATUS : constant := 43;
      WIFI_CONNECT_TEST : constant := 44;
      GET_MAC : constant := 45;
      GET_IR_STATUS : constant := 46;
      IR_TX_RX_TEST : constant := 47;
      LAN_GW_ACTIVE : constant := 240;
      LAN_SUB_DEV_REQUEST : constant := 241;
      LAN_DELETE_SUB_DEV : constant := 242;
      LAN_REPORT_SUB_DEV : constant := 243;
      LAN_SCENE : constant := 244;
      LAN_PUBLISH_CLOUD_CONFIG : constant := 245;
      LAN_PUBLISH_APP_CONFIG : constant := 246;
      LAN_EXPORT_APP_CONFIG : constant := 247;
      LAN_PUBLISH_SCENE_PANEL : constant := 248;
      LAN_REMOVE_GW : constant := 249;
      LAN_CHECK_GW_UPDATE : constant := 250;
      LAN_GW_UPDATE : constant := 251;
      LAN_SET_GW_CHANNEL : constant := 252;
   end Command;

   --  enum tuya_protocol
   TUYA_PROTO_V31 : constant := 0;
   TUYA_PROTO_V33 : constant := 1;
   TUYA_PROTO_V34 : constant := 2;
   TUYA_PROTO_V35 : constant := 3;
   package Protocol is
      V31 : constant := 0;
      V33 : constant := 1;
      V34 : constant := 2;
      V35 : constant := 3;
   end Protocol;

   --  enum tuya_session_state
   TUYA_SESSION_INVALID : constant := 0;
   TUYA_SESSION_STARTING : constant := 1;
   TUYA_SESSION_FINALIZING : constant := 2;
   TUYA_SESSION_ESTABLISHED : constant := 3;
   package SessionState is
      INVALID : constant := 0;
      STARTING : constant := 1;
      FINALIZING : constant := 2;
      ESTABLISHED : constant := 3;
   end SessionState;

   --  enum tuya_socket_state
   TUYA_SOCK_NO_SUCH_HOST : constant := 0;
   TUYA_SOCK_NO_SOCK_AVAIL : constant := 1;
   TUYA_SOCK_FAILED : constant := 2;
   TUYA_SOCK_DISCONNECTED : constant := 3;
   TUYA_SOCK_CONNECTING : constant := 4;
   TUYA_SOCK_CONNECTED : constant := 5;
   TUYA_SOCK_READY : constant := 6;
   TUYA_SOCK_RECEIVING : constant := 7;
   package SocketState is
      NO_SUCH_HOST : constant := 0;
      NO_SOCK_AVAIL : constant := 1;
      FAILED : constant := 2;
      DISCONNECTED : constant := 3;
      CONNECTING : constant := 4;
      CONNECTED : constant := 5;
      READY : constant := 6;
      RECEIVING : constant := 7;
   end SocketState;

   --  tuya_device_t, a handle
   type Tuya_Device is limited private;
   type Tuya_Device_Ptr is access all Tuya_Device
     with Convention => C;

   --  tuya_conf_t, a handle
   type Tuya_Conf is limited private;
   type Tuya_Conf_Ptr is access all Tuya_Conf
     with Convention => C;

   TUYA_DEFAULT_PORT : constant := 6668;

   TUYA_RECOMMENDED_BUFSIZE : constant := 1024;

   TUYA_DEFAULT_RETRY_LIMIT : constant := 5;

   TUYA_DEFAULT_RETRY_DELAY_MS : constant := 100;

   TUYA_DEFAULT_TIMEOUT_MS : constant := 1000;

   --  enum tuya_value_type
   TUYA_VAL_NONE : constant := 0;
   TUYA_VAL_BOOL : constant := 1;
   TUYA_VAL_INT : constant := 2;
   TUYA_VAL_STR : constant := 3;
   TUYA_VAL_JSON : constant := 4;
   TUYA_VAL_NUMBER : constant := 5;
   package ValueType is
      NONE : constant := 0;
      BOOL : constant := 1;
      INT : constant := 2;
      STR : constant := 3;
      JSON : constant := 4;
      NUMBER : constant := 5;
   end ValueType;

   TUYA_MAX_FRAME : constant := 4096;

   --  told of each frame sent or received
   type Tuya_Trace_Fn is access procedure
     (Ctx : System.Address;
      Tx : C.int;
      Buf : System.Address;
      Len : C.int)
     with Convention => C;
   --  the Ada procedure it calls
   type Tuya_Trace_Fn_Handler is access procedure (Tx : Integer; Buf : Byte_Array);

   --  ---- Version ----

   function C_tuya_version
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_version";

   --  the library's version, "0.2.0"
   function Tuya_Version
      return String;

   function C_tuya_abi_version
      return C.int
     with Import, Convention => C, External_Name => "tuya_abi_version";

   --  the ABI generation, raised only when a symbol changes meaning or goes
   function Tuya_Abi_Version
      return Integer;

   --  ---- Status codes ----

   function C_tuya_errstr
     (Err : C.int)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_errstr";

   --  the words for a status code
   function Tuya_Errstr
     (Err : Integer)
      return String;

   --  ---- Tuya command types ----

   --  ---- Protocol versions ----

   --  ---- Session state ----

   --  ---- Socket state ----

   --  ---- Opaque device handle ----

   --  ---- Lifecycle ----

   function C_tuya_create
     (Device_Id : CS.chars_ptr;
      Address : CS.chars_ptr;
      Local_Key : CS.chars_ptr;
      Version : CS.chars_ptr)
      return Tuya_Device_Ptr
     with Import, Convention => C, External_Name => "tuya_create";

   --  a handle for a device, connected and its session negotiated
   --  Deprecated: use tuya_open.
   function Tuya_Create
     (Device_Id : String;
      Address : String;
      Local_Key : String;
      Version : String)
      return Tuya_Device_Ptr;

   function C_tuya_alloc
     (Version : CS.chars_ptr)
      return Tuya_Device_Ptr
     with Import, Convention => C, External_Name => "tuya_alloc";

   --  a handle for a device that speaks VERSION, not connected
   --  Deprecated: use tuya_new.
   function Tuya_Alloc
     (Version : String)
      return Tuya_Device_Ptr;

   procedure C_tuya_destroy
     (Dev : Tuya_Device_Ptr)
     with Import, Convention => C, External_Name => "tuya_destroy";

   --  disconnect and free the handle
   --  Deprecated: use tuya_free.
   procedure Tuya_Destroy
     (Dev : Tuya_Device_Ptr);

   --  ---- Credentials ----

   function C_tuya_set_credentials
     (Dev : Tuya_Device_Ptr;
      Device_Id : CS.chars_ptr;
      Local_Key : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_credentials";

   --  set the device id and local key
   function Tuya_Set_Credentials
     (Dev : Tuya_Device_Ptr;
      Device_Id : String;
      Local_Key : String)
      return Integer;

   function C_tuya_get_device_id
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_get_device_id";

   --  the device id set
   --  Deprecated: use tuya_device_id.
   function Tuya_Get_Device_Id
     (Dev : Tuya_Device_Ptr)
      return String;

   function C_tuya_get_local_key
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_get_local_key";

   --  the local key set
   --  Deprecated: use tuya_local_key.
   function Tuya_Get_Local_Key
     (Dev : Tuya_Device_Ptr)
      return String;

   function C_tuya_get_ip
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_get_ip";

   --  the address connected to
   --  Deprecated: use tuya_host.
   function Tuya_Get_Ip
     (Dev : Tuya_Device_Ptr)
      return String;

   --  ---- Connection ----

   function C_tuya_connect
     (Dev : Tuya_Device_Ptr;
      Hostname : CS.chars_ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_connect";

   --  connect to the device at HOSTNAME, port 6668
   --  Deprecated: use tuya_connect_port.
   function Tuya_Connect
     (Dev : Tuya_Device_Ptr;
      Hostname : String)
      return Boolean;

   procedure C_tuya_disconnect
     (Dev : Tuya_Device_Ptr)
     with Import, Convention => C, External_Name => "tuya_disconnect";

   --  close the connection
   procedure Tuya_Disconnect
     (Dev : Tuya_Device_Ptr);

   function C_tuya_is_connected
     (Dev : Tuya_Device_Ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_is_connected";

   --  whether it is connected
   --  Deprecated: use tuya_fd, -1 when not connected.
   function Tuya_Is_Connected
     (Dev : Tuya_Device_Ptr)
      return Boolean;

   function C_tuya_reconnect
     (Dev : Tuya_Device_Ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_reconnect";

   --  connect again, and negotiate the session again in 3.4 and 3.5
   --  Deprecated: use tuya_reconnect_rc.
   function Tuya_Reconnect
     (Dev : Tuya_Device_Ptr)
      return Boolean;

   procedure C_tuya_set_retry_limit
     (Dev : Tuya_Device_Ptr;
      Limit : C.int)
     with Import, Convention => C, External_Name => "tuya_set_retry_limit";

   --  how many times a round trip retries
   --  Deprecated: use tuya_set_retry.
   procedure Tuya_Set_Retry_Limit
     (Dev : Tuya_Device_Ptr;
      Limit : Integer);

   procedure C_tuya_set_retry_delay
     (Dev : Tuya_Device_Ptr;
      Delay_Ms : C.int)
     with Import, Convention => C, External_Name => "tuya_set_retry_delay";

   --  the milliseconds between retries
   --  Deprecated: use tuya_set_retry.
   procedure Tuya_Set_Retry_Delay
     (Dev : Tuya_Device_Ptr;
      Delay_Ms : Integer);

   function C_tuya_get_retry_limit
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get_retry_limit";

   --  how many times a round trip retries
   --  Deprecated: use tuya_retry_limit.
   function Tuya_Get_Retry_Limit
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_get_retry_delay
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get_retry_delay";

   --  the milliseconds between retries
   --  Deprecated: use tuya_retry_delay.
   function Tuya_Get_Retry_Delay
     (Dev : Tuya_Device_Ptr)
      return Integer;

   --  ---- Session negotiation (required for protocol 3.4+) ----

   function C_tuya_negotiate_session
     (Dev : Tuya_Device_Ptr;
      Local_Key : CS.chars_ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_negotiate_session";

   --  negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
   --  Deprecated: tuya_connect_port negotiates.
   function Tuya_Negotiate_Session
     (Dev : Tuya_Device_Ptr;
      Local_Key : String)
      return Boolean;

   function C_tuya_negotiate_session_start
     (Dev : Tuya_Device_Ptr;
      Local_Key : CS.chars_ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_negotiate_session_start";

   --  send the first message of the negotiation
   --  Deprecated: tuya_connect_port negotiates.
   function Tuya_Negotiate_Session_Start
     (Dev : Tuya_Device_Ptr;
      Local_Key : String)
      return Boolean;

   function C_tuya_negotiate_session_finalize
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Size : C.int;
      Local_Key : CS.chars_ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_negotiate_session_finalize";

   --  finish the negotiation with the device's answer
   --  Deprecated: tuya_connect_port negotiates.
   function Tuya_Negotiate_Session_Finalize
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array;
      Local_Key : String)
      return Boolean;

   --  ---- State queries ----

   function C_tuya_get_protocol
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get_protocol";

   --  the protocol version
   --  Deprecated: use tuya_protocol.
   function Tuya_Get_Protocol
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_get_session_state
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get_session_state";

   --  the state of the session
   --  Deprecated: use tuya_session.
   function Tuya_Get_Session_State
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_get_socket_state
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get_socket_state";

   --  the state of the connection
   --  Deprecated: use tuya_socket.
   function Tuya_Get_Socket_State
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_get_last_error
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get_last_error";

   --  the last error of the connection, an errno value
   --  Deprecated: use tuya_errno.
   function Tuya_Get_Last_Error
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_errno
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_errno";

   --  the status code of the handle's last failing call, TUYA_OK when it succeeded
   function Tuya_Errno
     (Dev : Tuya_Device_Ptr)
      return Integer;

   --  ---- Async mode ----

   procedure C_tuya_set_async_mode
     (Dev : Tuya_Device_Ptr;
      Async : C.C_bool)
     with Import, Convention => C, External_Name => "tuya_set_async_mode";

   --  make receives return at once when nothing is waiting
   --  Deprecated: use tuya_set_nonblocking.
   procedure Tuya_Set_Async_Mode
     (Dev : Tuya_Device_Ptr;
      Async : Boolean);

   function C_tuya_is_socket_readable
     (Dev : Tuya_Device_Ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_is_socket_readable";

   --  whether something is waiting to be read
   --  Deprecated: use tuya_readable.
   function Tuya_Is_Socket_Readable
     (Dev : Tuya_Device_Ptr)
      return Boolean;

   function C_tuya_is_socket_writable
     (Dev : Tuya_Device_Ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_is_socket_writable";

   --  whether the connection can be written
   --  Deprecated: use tuya_writable.
   function Tuya_Is_Socket_Writable
     (Dev : Tuya_Device_Ptr)
      return Boolean;

   function C_tuya_set_session_ready
     (Dev : Tuya_Device_Ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_set_session_ready";

   --  mark the session ready (async use, 3.4 and 3.5)
   --  Deprecated: tuya_connect_port makes the session ready.
   function Tuya_Set_Session_Ready
     (Dev : Tuya_Device_Ptr)
      return Boolean;

   --  ---- Message building and decoding ----

   function C_tuya_build_message
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Cmd : C.int;
      Payload : CS.chars_ptr;
      Key : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_build_message";

   --  a frame for CMD carrying PAYLOAD, into BUF
   --  Deprecated: use tuya_frame_build.
   function Tuya_Build_Message
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array;
      Cmd : Integer;
      Payload : String;
      Key : String)
      return Integer;

   function C_tuya_decode_message
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Size : C.int;
      Key : CS.chars_ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_decode_message";

   --  the payload of the frames in BUF
   --  Deprecated: use tuya_frame_decode.
   function Tuya_Decode_Message
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array;
      Key : String)
      return String;

   function C_tuya_generate_payload
     (Dev : Tuya_Device_Ptr;
      Cmd : C.int;
      Device_Id : CS.chars_ptr;
      Datapoints : CS.chars_ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_generate_payload";

   --  the JSON payload of CMD for a device
   --  Deprecated: use tuya_frame_build with a NULL payload.
   function Tuya_Generate_Payload
     (Dev : Tuya_Device_Ptr;
      Cmd : Integer;
      Device_Id : String;
      Datapoints : String)
      return String;

   --  ---- Raw send/receive ----

   function C_tuya_send
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Size : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_send";

   --  send bytes as they are
   --  Deprecated: use tuya_send_raw.
   function Tuya_Send
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array)
      return Integer;

   function C_tuya_receive
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Maxsize : C.int;
      Minsize : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_receive";

   --  receive bytes as they come
   --  Deprecated: use tuya_recv_frame.
   function Tuya_Receive
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array;
      Minsize : Integer)
      return Integer;

   --  ---- High-level round-trip operations ----

   procedure C_tuya_set_device22
     (Dev : Tuya_Device_Ptr;
      Null_Dps_Json : CS.chars_ptr)
     with Import, Convention => C, External_Name => "tuya_set_device22";

   --  poll the data points named (device22 mode), or stop with NULL
   procedure Tuya_Set_Device22
     (Dev : Tuya_Device_Ptr;
      Null_Dps_Json : String);

   function C_tuya_is_device22
     (Dev : Tuya_Device_Ptr)
      return C.C_bool
     with Import, Convention => C, External_Name => "tuya_is_device22";

   --  whether device22 mode is on
   function Tuya_Is_Device22
     (Dev : Tuya_Device_Ptr)
      return Boolean;

   function C_tuya_set_value_bool
     (Dev : Tuya_Device_Ptr;
      Dp : C.int;
      Value : C.C_bool)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_set_value_bool";

   --  set data point DP to a boolean
   --  Deprecated: use tuya_set_bool.
   function Tuya_Set_Value_Bool
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Boolean)
      return String;

   function C_tuya_set_value_int
     (Dev : Tuya_Device_Ptr;
      Dp : C.int;
      Value : C.int)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_set_value_int";

   --  set data point DP to an integer
   --  Deprecated: use tuya_set_int.
   function Tuya_Set_Value_Int
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return String;

   function C_tuya_set_value_string
     (Dev : Tuya_Device_Ptr;
      Dp : C.int;
      Value : CS.chars_ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_set_value_string";

   --  set data point DP to a string
   --  Deprecated: use tuya_set_str.
   function Tuya_Set_Value_String
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : String)
      return String;

   function C_tuya_set_value_float
     (Dev : Tuya_Device_Ptr;
      Dp : C.int;
      Value : C.double)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_set_value_float";

   --  set data point DP to a number
   --  Deprecated: use tuya_set_double.
   function Tuya_Set_Value_Float
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Long_Float)
      return String;

   function C_tuya_turn_on
     (Dev : Tuya_Device_Ptr;
      Switch_Dp : C.int)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_turn_on";

   --  set the switch data point to true
   --  Deprecated: use tuya_set_bool.
   function Tuya_Turn_On
     (Dev : Tuya_Device_Ptr;
      Switch_Dp : Integer)
      return String;

   function C_tuya_turn_off
     (Dev : Tuya_Device_Ptr;
      Switch_Dp : C.int)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_turn_off";

   --  set the switch data point to false
   --  Deprecated: use tuya_set_bool.
   function Tuya_Turn_Off
     (Dev : Tuya_Device_Ptr;
      Switch_Dp : Integer)
      return String;

   function C_tuya_status
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_status";

   --  the device's data points
   --  Deprecated: use tuya_refresh and the tuya_dp_* accessors.
   function Tuya_Status
     (Dev : Tuya_Device_Ptr)
      return String;

   function C_tuya_heartbeat
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_heartbeat";

   --  send a heartbeat
   --  Deprecated: use tuya_ping.
   function Tuya_Heartbeat
     (Dev : Tuya_Device_Ptr)
      return String;

   --  ---- Memory management ----

   procedure C_tuya_free_string
     (Str : CS.chars_ptr)
     with Import, Convention => C, External_Name => "tuya_free_string";

   --  free a string the library returned to the caller
   --  Deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's.
   procedure Tuya_Free_String
     (Str : String);

   --  ---- Configuration files ----

   function C_tuya_conf_load
     (Path : CS.chars_ptr)
      return Tuya_Conf_Ptr
     with Import, Convention => C, External_Name => "tuya_conf_load";

   --  read seatuya.conf at PATH
   function Tuya_Conf_Load
     (Path : String)
      return Tuya_Conf_Ptr;

   function C_tuya_conf_load_tinytuya
     (Path : CS.chars_ptr)
      return Tuya_Conf_Ptr
     with Import, Convention => C, External_Name => "tuya_conf_load_tinytuya";

   --  read tinytuya.json at PATH
   function Tuya_Conf_Load_Tinytuya
     (Path : String)
      return Tuya_Conf_Ptr;

   function C_tuya_conf_error
     (Conf : Tuya_Conf_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_conf_error";

   --  why the file was not read, or NULL
   function Tuya_Conf_Error
     (Conf : Tuya_Conf_Ptr)
      return String;

   function C_tuya_conf_get
     (Conf : Tuya_Conf_Ptr;
      Table : CS.chars_ptr;
      Key : CS.chars_ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_conf_get";

   --  the value of KEY in [TABLE]
   function Tuya_Conf_Get
     (Conf : Tuya_Conf_Ptr;
      Table : String;
      Key : String)
      return String;

   procedure C_tuya_conf_free
     (Conf : Tuya_Conf_Ptr)
     with Import, Convention => C, External_Name => "tuya_conf_free";

   --  free the handle
   procedure Tuya_Conf_Free
     (Conf : Tuya_Conf_Ptr);

   --  ---- Constants ----

   --  ---- The 0.2.0 interface: rules ----

   --  ---- Protocol names ----

   function C_tuya_protocol_parse
     (S : CS.chars_ptr;
      Out_Arg : access C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_protocol_parse";

   --  a protocol version from its name, "3.1" to "3.5"
   function Tuya_Protocol_Parse
     (S : String;
      Out_Arg : out Integer)
      return Integer;

   function C_tuya_protocol_name
     (P : C.int)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_protocol_name";

   --  the name of a protocol version, "3.3"
   function Tuya_Protocol_Name
     (P : Integer)
      return String;

   --  ---- Handles ----

   function C_tuya_new
     (Out_Arg : access Tuya_Device_Ptr;
      Proto : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_new";

   --  a new handle, not connected, into *out
   function Tuya_New
     (Out_Arg : out Tuya_Device_Ptr;
      Proto : Integer)
      return Integer;

   function C_tuya_open
     (Out_Arg : access Tuya_Device_Ptr;
      Device_Id : CS.chars_ptr;
      Host : CS.chars_ptr;
      Local_Key : CS.chars_ptr;
      Proto : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_open";

   --  a new handle into *out, its credentials set, connected and negotiated
   function Tuya_Open
     (Out_Arg : out Tuya_Device_Ptr;
      Device_Id : String;
      Host : String;
      Local_Key : String;
      Proto : Integer)
      return Integer;

   procedure C_tuya_free
     (Dev : Tuya_Device_Ptr)
     with Import, Convention => C, External_Name => "tuya_free";

   --  disconnect and free a handle
   procedure Tuya_Free
     (Dev : Tuya_Device_Ptr);

   function C_tuya_set_protocol
     (Dev : Tuya_Device_Ptr;
      Proto : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_protocol";

   --  change the protocol of a handle that is not connected
   function Tuya_Set_Protocol
     (Dev : Tuya_Device_Ptr;
      Proto : Integer)
      return Integer;

   function C_tuya_device_id
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_device_id";

   --  the device id
   function Tuya_Device_Id
     (Dev : Tuya_Device_Ptr)
      return String;

   function C_tuya_local_key
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_local_key";

   --  the local key
   function Tuya_Local_Key
     (Dev : Tuya_Device_Ptr)
      return String;

   function C_tuya_host
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_host";

   --  the host it connects to
   function Tuya_Host
     (Dev : Tuya_Device_Ptr)
      return String;

   function C_tuya_protocol
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_protocol";

   --  the protocol version
   function Tuya_Protocol
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_session
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_session";

   --  the state of the session
   function Tuya_Session
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_socket
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_socket";

   --  the state of the socket
   function Tuya_Socket
     (Dev : Tuya_Device_Ptr)
      return Integer;

   --  ---- Connection ----

   function C_tuya_connect_port
     (Dev : Tuya_Device_Ptr;
      Host : CS.chars_ptr;
      Port : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_connect_port";

   --  connect to a host and port and negotiate the session
   function Tuya_Connect_Port
     (Dev : Tuya_Device_Ptr;
      Host : String;
      Port : Integer)
      return Integer;

   function C_tuya_connect_resume
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_connect_resume";

   --  carry on a non-blocking connect
   function Tuya_Connect_Resume
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_reconnect_rc
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_reconnect_rc";

   --  reconnect to the same host, with a status code
   function Tuya_Reconnect_Rc
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_fd
     (Dev : Tuya_Device_Ptr)
      return C.ptrdiff_t
     with Import, Convention => C, External_Name => "tuya_fd";

   --  the socket, for an event loop; -1 when not connected
   function Tuya_Fd
     (Dev : Tuya_Device_Ptr)
      return Long_Long_Integer;

   --  ---- Timing and retry ----

   function C_tuya_set_timeout
     (Dev : Tuya_Device_Ptr;
      Ms : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_timeout";

   --  the deadline of a round trip, in milliseconds
   function Tuya_Set_Timeout
     (Dev : Tuya_Device_Ptr;
      Ms : Integer)
      return Integer;

   function C_tuya_set_retry
     (Dev : Tuya_Device_Ptr;
      Limit : C.int;
      Delay_Ms : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_retry";

   --  how often, and how far apart, a failed exchange is retried
   function Tuya_Set_Retry
     (Dev : Tuya_Device_Ptr;
      Limit : Integer;
      Delay_Ms : Integer)
      return Integer;

   function C_tuya_timeout
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_timeout";

   --  the deadline of a round trip, in milliseconds
   function Tuya_Timeout
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_retry_limit
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_retry_limit";

   --  how often a failed exchange is retried
   function Tuya_Retry_Limit
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_retry_delay
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_retry_delay";

   --  the milliseconds between retries
   function Tuya_Retry_Delay
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_set_nonblocking
     (Dev : Tuya_Device_Ptr;
      Enable : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_nonblocking";

   --  non-blocking mode on (1) or off (0)
   function Tuya_Set_Nonblocking
     (Dev : Tuya_Device_Ptr;
      Enable : Integer)
      return Integer;

   --  ---- Poll set (device22) ----

   function C_tuya_set_poll_dps
     (Dev : Tuya_Device_Ptr;
      Dps : System.Address;
      N : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_poll_dps";

   --  the data points a device22 status query asks for
   function Tuya_Set_Poll_Dps
     (Dev : Tuya_Device_Ptr;
      Dps : Uint16_Array)
      return Integer;

   --  ---- Data points ----

   function C_tuya_refresh
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_refresh";

   --  ask the device for its data points and keep them on the handle
   function Tuya_Refresh
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_ping
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_ping";

   --  a heartbeat: whether the device answers
   function Tuya_Ping
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_dp_count
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_dp_count";

   --  how many data points the handle holds
   function Tuya_Dp_Count
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_dp_index
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short)
      return C.int
     with Import, Convention => C, External_Name => "tuya_dp_index";

   --  the position of data point dp, or -1
   function Tuya_Dp_Index
     (Dev : Tuya_Device_Ptr;
      Dp : Integer)
      return Integer;

   function C_tuya_dp_id_at
     (Dev : Tuya_Device_Ptr;
      I : C.int)
      return C.unsigned_short
     with Import, Convention => C, External_Name => "tuya_dp_id_at";

   --  the id of the data point at position i
   function Tuya_Dp_Id_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return Integer;

   function C_tuya_dp_type_at
     (Dev : Tuya_Device_Ptr;
      I : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_dp_type_at";

   --  the kind of the value at position i, enum tuya_value_type
   function Tuya_Dp_Type_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return Integer;

   function C_tuya_dp_int_at
     (Dev : Tuya_Device_Ptr;
      I : C.int)
      return Interfaces.Integer_32
     with Import, Convention => C, External_Name => "tuya_dp_int_at";

   --  the value at position i, a bool or int
   function Tuya_Dp_Int_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return Integer;

   function C_tuya_dp_str_at
     (Dev : Tuya_Device_Ptr;
      I : C.int)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_dp_str_at";

   --  the value at position i as text
   function Tuya_Dp_Str_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return String;

   function C_tuya_status_json
     (Dev : Tuya_Device_Ptr)
      return CS.chars_ptr
     with Import, Convention => C, External_Name => "tuya_status_json";

   --  the data points as the device sent them, JSON
   function Tuya_Status_Json
     (Dev : Tuya_Device_Ptr)
      return String;

   --  ---- Writing data points ----

   function C_tuya_write_begin
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_begin";

   --  open a batch of writes
   function Tuya_Write_Begin
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_write_bool
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_bool";

   --  add a bool (0 or 1) to the batch
   function Tuya_Write_Bool
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer;

   function C_tuya_write_int
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : Interfaces.Integer_32)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_int";

   --  add an integer to the batch
   function Tuya_Write_Int
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer;

   function C_tuya_write_str
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_str";

   --  add a string to the batch
   function Tuya_Write_Str
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : String)
      return Integer;

   function C_tuya_write_double
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : C.double)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_double";

   --  add a number with a fraction to the batch
   function Tuya_Write_Double
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Long_Float)
      return Integer;

   function C_tuya_write_commit
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_commit";

   --  send the batch in one frame and keep the answer
   function Tuya_Write_Commit
     (Dev : Tuya_Device_Ptr)
      return Integer;

   procedure C_tuya_write_abort
     (Dev : Tuya_Device_Ptr)
     with Import, Convention => C, External_Name => "tuya_write_abort";

   --  drop the batch
   procedure Tuya_Write_Abort
     (Dev : Tuya_Device_Ptr);

   function C_tuya_set_bool
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_bool";

   --  write one bool (0 or 1)
   function Tuya_Set_Bool
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer;

   function C_tuya_set_int
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : Interfaces.Integer_32)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_int";

   --  write one integer
   function Tuya_Set_Int
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer;

   function C_tuya_set_str
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_str";

   --  write one string
   function Tuya_Set_Str
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : String)
      return Integer;

   function C_tuya_set_double
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Value : C.double)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_double";

   --  write one number with a fraction
   function Tuya_Set_Double
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Long_Float)
      return Integer;

   --  ---- Raw frames ----

   function C_tuya_frame_build
     (Dev : Tuya_Device_Ptr;
      Cmd : C.int;
      Payload : CS.chars_ptr;
      Out_Arg : System.Address;
      Cap : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_frame_build";

   --  an encrypted frame for a command, into the caller's buffer
   function Tuya_Frame_Build
     (Dev : Tuya_Device_Ptr;
      Cmd : Integer;
      Payload : String;
      Out_Arg : out Byte_Array)
      return Integer;

   function C_tuya_frame_decode
     (Dev : Tuya_Device_Ptr;
      In_Arg : System.Address;
      Len : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_frame_decode";

   --  decrypt a received frame and keep its data points
   function Tuya_Frame_Decode
     (Dev : Tuya_Device_Ptr;
      In_Arg : Byte_Array)
      return Integer;

   function C_tuya_send_raw
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Len : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_send_raw";

   --  send bytes as they are
   function Tuya_Send_Raw
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array)
      return Integer;

   function C_tuya_recv_raw
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Cap : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_recv_raw";

   --  receive what bytes there are
   function Tuya_Recv_Raw
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array)
      return Integer;

   function C_tuya_recv_frame
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Cap : C.int;
      Minsize : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_recv_frame";

   --  receive one whole frame
   function Tuya_Recv_Frame
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array;
      Minsize : Integer)
      return Integer;

   function C_tuya_readable
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_readable";

   --  1 when a receive would not wait
   function Tuya_Readable
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_writable
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_writable";

   --  1 when a send would not wait
   function Tuya_Writable
     (Dev : Tuya_Device_Ptr)
      return Integer;

   procedure C_tuya_set_trace
     (Dev : Tuya_Device_Ptr;
      Cb : Tuya_Trace_Fn;
      Ctx : System.Address)
     with Import, Convention => C, External_Name => "tuya_set_trace";

   --  a function told of every frame, for debugging
   procedure Tuya_Set_Trace
     (Dev : Tuya_Device_Ptr;
      Cb : Tuya_Trace_Fn_Handler);

   --  ---- The handshake, step by step ----

   function C_tuya_connect_tcp
     (Dev : Tuya_Device_Ptr;
      Host : CS.chars_ptr;
      Port : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_connect_tcp";

   --  connect to a host and port without the handshake
   function Tuya_Connect_Tcp
     (Dev : Tuya_Device_Ptr;
      Host : String;
      Port : Integer)
      return Integer;

   function C_tuya_session_begin
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_session_begin";

   --  send the handshake's opening frame
   function Tuya_Session_Begin
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_session_end
     (Dev : Tuya_Device_Ptr;
      In_Arg : System.Address;
      Len : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_session_end";

   --  check the device's answer and send the closing frame
   function Tuya_Session_End
     (Dev : Tuya_Device_Ptr;
      In_Arg : Byte_Array)
      return Integer;

private

   type Tuya_Device is null record;

   type Tuya_Conf is null record;

end Seatuya_FFI;
