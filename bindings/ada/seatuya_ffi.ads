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
   TUYA_ERR_ABSENT : constant := -14;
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
      ERR_ABSENT : constant := -14;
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

   TUYA_DEFAULT_PORT : constant := 6668;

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

   --  tuya_conf_t, a handle
   type Tuya_Conf is limited private;
   type Tuya_Conf_Ptr is access all Tuya_Conf
     with Convention => C;

   --  tuya_obj_t, a handle
   type Tuya_Obj is limited private;
   type Tuya_Obj_Ptr is access all Tuya_Obj
     with Convention => C;

   --  tuya_cloud_t, a handle
   type Tuya_Cloud is limited private;
   type Tuya_Cloud_Ptr is access all Tuya_Cloud
     with Convention => C;

   --  enum tuya_report_state
   TUYA_REPORT_UNASKED : constant := 0;
   TUYA_REPORT_DECLINED : constant := 1;
   TUYA_REPORT_ACCEPTED : constant := 2;
   TUYA_REPORT_SENT : constant := 3;
   package ReportState is
      UNASKED : constant := 0;
      DECLINED : constant := 1;
      ACCEPTED : constant := 2;
      SENT : constant := 3;
   end ReportState;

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

   --  ---- Rules ----

   --  ---- Tuya command types ----

   --  ---- Protocol versions ----

   --  ---- Session state ----

   --  ---- Socket state ----

   --  ---- Opaque device handle ----

   --  ---- Constants ----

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
     (P : C.int;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_protocol_name";

   --  the name of a protocol version, "3.3", into *out
   function Tuya_Protocol_Name
     (P : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   --  ---- Handles ----

   function C_tuya_new
     (Out_Arg : access Tuya_Device_Ptr;
      Version : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_new";

   --  a new handle, not connected, into *out
   function Tuya_New
     (Out_Arg : out Tuya_Device_Ptr;
      Version : String)
      return Integer;

   function C_tuya_open
     (Out_Arg : access Tuya_Device_Ptr;
      Device_Id : CS.chars_ptr;
      Host : CS.chars_ptr;
      Local_Key : CS.chars_ptr;
      Version : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_open";

   --  a new handle into *out, its credentials set, connected and negotiated
   function Tuya_Open
     (Out_Arg : out Tuya_Device_Ptr;
      Device_Id : String;
      Host : String;
      Local_Key : String;
      Version : String)
      return Integer;

   procedure C_tuya_free
     (Dev : Tuya_Device_Ptr)
     with Import, Convention => C, External_Name => "tuya_free";

   --  disconnect and free a handle
   procedure Tuya_Free
     (Dev : Tuya_Device_Ptr);

   function C_tuya_set_protocol
     (Dev : Tuya_Device_Ptr;
      Version : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_protocol";

   --  change the protocol of a handle that is not connected
   function Tuya_Set_Protocol
     (Dev : Tuya_Device_Ptr;
      Version : String)
      return Integer;

   function C_tuya_overlay_apply
     (Dev : Tuya_Device_Ptr;
      Product_Id : CS.chars_ptr;
      Config_Stem : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_overlay_apply";

   --  set a handle's protocol and device22 from what is known of the product
   function Tuya_Overlay_Apply
     (Dev : Tuya_Device_Ptr;
      Product_Id : String;
      Config_Stem : String)
      return Integer;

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

   function C_tuya_device_id
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_device_id";

   --  the device id, into *out
   function Tuya_Device_Id
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_local_key
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_local_key";

   --  the local key, into *out
   function Tuya_Local_Key
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_host
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_host";

   --  the host it connects to, into *out
   function Tuya_Host
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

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

   function C_tuya_errno
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_errno";

   --  the status code of the handle's last failing call, TUYA_OK when it succeeded
   function Tuya_Errno
     (Dev : Tuya_Device_Ptr)
      return Integer;

   --  ---- Connection ----

   function C_tuya_connect
     (Dev : Tuya_Device_Ptr;
      Host : CS.chars_ptr;
      Port : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_connect";

   --  connect to a host and port and negotiate the session
   function Tuya_Connect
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

   procedure C_tuya_disconnect
     (Dev : Tuya_Device_Ptr)
     with Import, Convention => C, External_Name => "tuya_disconnect";

   --  close the connection
   procedure Tuya_Disconnect
     (Dev : Tuya_Device_Ptr);

   function C_tuya_reconnect
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_reconnect";

   --  reconnect to the same host, with a status code
   function Tuya_Reconnect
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

   --  ---- device22 ----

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
      I : C.int;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_dp_str_at";

   --  the value at position i as text, into *out
   function Tuya_Dp_Str_At
     (Dev : Tuya_Device_Ptr;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_status_json
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_status_json";

   --  the data points as the device sent them, JSON, into *out
   function Tuya_Status_Json
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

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

   function C_tuya_write_number
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Text : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_write_number";

   --  add a number, given as text, to the batch
   function Tuya_Write_Number
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Text : String)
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

   function C_tuya_set_number
     (Dev : Tuya_Device_Ptr;
      Dp : C.unsigned_short;
      Text : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_number";

   --  write one number, given as text
   function Tuya_Set_Number
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Text : String)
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

   function C_tuya_send
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Len : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_send";

   --  send bytes as they are
   function Tuya_Send
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array)
      return Integer;

   function C_tuya_recv
     (Dev : Tuya_Device_Ptr;
      Buf : System.Address;
      Cap : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_recv";

   --  receive what bytes there are
   function Tuya_Recv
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

   --  ---- Configuration files ----

   function C_tuya_conf_load
     (Path : CS.chars_ptr;
      Out_Arg : access Tuya_Conf_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_conf_load";

   --  read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
   function Tuya_Conf_Load
     (Path : String;
      Out_Arg : out Tuya_Conf_Ptr)
      return Integer;

   function C_tuya_conf_load_tinytuya
     (Path : CS.chars_ptr;
      Out_Arg : access Tuya_Conf_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_conf_load_tinytuya";

   --  read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
   function Tuya_Conf_Load_Tinytuya
     (Path : String;
      Out_Arg : out Tuya_Conf_Ptr)
      return Integer;

   function C_tuya_conf_error
     (Conf : Tuya_Conf_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_conf_error";

   --  why the file was not read: the code, and the words into *out
   function Tuya_Conf_Error
     (Conf : Tuya_Conf_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_conf_get
     (Conf : Tuya_Conf_Ptr;
      Table : CS.chars_ptr;
      Key : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_conf_get";

   --  the value of KEY in [TABLE], into *out
   function Tuya_Conf_Get
     (Conf : Tuya_Conf_Ptr;
      Table : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_conf_set
     (Path : CS.chars_ptr;
      Table : CS.chars_ptr;
      Key : CS.chars_ptr;
      Value : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_conf_set";

   --  write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
   function Tuya_Conf_Set
     (Path : String;
      Table : String;
      Key : String;
      Value : String)
      return Integer;

   procedure C_tuya_conf_free
     (Conf : Tuya_Conf_Ptr)
     with Import, Convention => C, External_Name => "tuya_conf_free";

   --  free the handle
   procedure Tuya_Conf_Free
     (Conf : Tuya_Conf_Ptr);

   --  ---- Models and entities ----

   function C_tuya_model_count
      return C.int
     with Import, Convention => C, External_Name => "tuya_model_count";

   --  how many models there are
   function Tuya_Model_Count
      return Integer;

   function C_tuya_model_at
     (I : C.int;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_model_at";

   --  the stem of the Ith model (0 up, in the order of the stems), into *out
   function Tuya_Model_At
     (I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_model_for_product
     (Product_Id : CS.chars_ptr;
      I : C.int;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_model_for_product";

   --  the stem of the Ith model that lists the product id (run-time models first), into *out
   function Tuya_Model_For_Product
     (Product_Id : String;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_model_info
     (Stem : CS.chars_ptr;
      Key : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_model_info";

   --  a fact about the model of STEM, into *out
   function Tuya_Model_Info
     (Stem : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_model_load
     (Path : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_model_load";

   --  load the models of a .device file, or of every one in a directory, over those held: how many
   function Tuya_Model_Load
     (Path : String)
      return Integer;

   function C_tuya_model_error
     (Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_model_error";

   --  what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
   function Tuya_Model_Error
     (Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_set_model
     (Dev : Tuya_Device_Ptr;
      Stem_Or_Product : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_model";

   --  set a device's model, by stem or product id
   function Tuya_Set_Model
     (Dev : Tuya_Device_Ptr;
      Stem_Or_Product : String)
      return Integer;

   function C_tuya_match_model
     (Dev : Tuya_Device_Ptr;
      Product_Id : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_match_model";

   --  the stem of the model a product id would get on this device, into *out
   function Tuya_Match_Model
     (Dev : Tuya_Device_Ptr;
      Product_Id : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_device_model
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_device_model";

   --  the stem of a device's model, into *out
   function Tuya_Device_Model
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_entity_count
     (Dev : Tuya_Device_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_entity_count";

   --  how many entities a device's model has
   function Tuya_Entity_Count
     (Dev : Tuya_Device_Ptr)
      return Integer;

   function C_tuya_entity_at
     (Dev : Tuya_Device_Ptr;
      I : C.int;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_entity_at";

   --  the key of the Ith entity, into *out
   function Tuya_Entity_At
     (Dev : Tuya_Device_Ptr;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_entity_info
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Key : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_entity_info";

   --  a fact about an entity, into *out
   function Tuya_Entity_Info
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_prop_count
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_count";

   --  how many properties an entity has
   function Tuya_Prop_Count
     (Dev : Tuya_Device_Ptr;
      Ent : String)
      return Integer;

   function C_tuya_prop_at
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      I : C.int;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_at";

   --  the name of the Ith property of an entity, into *out
   function Tuya_Prop_At
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_prop_info
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Key : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_info";

   --  a fact about a property, into *out
   function Tuya_Prop_Info
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_get
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_get";

   --  the value of a property, into *out
   function Tuya_Get
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_set
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Value : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set";

   --  set a property to a value, by the rules of the model
   function Tuya_Set
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : String)
      return Integer;

   function C_tuya_set_preview
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Value : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_set_preview";

   --  the ID=JSON lines tuya_set would write, into *out; writes nothing
   function Tuya_Set_Preview
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_entity_error
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_entity_error";

   --  why the last entity call failed, into *out
   function Tuya_Entity_Error
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_prop_has_value
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_has_value";

   --  TUYA_OK when a property has a value now
   function Tuya_Prop_Has_Value
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Integer;

   function C_tuya_prop_int
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr)
      return Interfaces.Integer_32
     with Import, Convention => C, External_Name => "tuya_prop_int";

   --  a property's value as an int (0 when it has none)
   function Tuya_Prop_Int
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Integer;

   function C_tuya_prop_float
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr)
      return C.double
     with Import, Convention => C, External_Name => "tuya_prop_float";

   --  a property's value as a double (0 when it has none)
   function Tuya_Prop_Float
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Long_Float;

   function C_tuya_prop_bool
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_bool";

   --  a property's value as 0 or 1 (0 when it has none)
   function Tuya_Prop_Bool
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Integer;

   function C_tuya_prop_set_int
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Value : Interfaces.Integer_32)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_set_int";

   --  set a property to an int, by the rules of the model
   function Tuya_Prop_Set_Int
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : Integer)
      return Integer;

   function C_tuya_prop_set_float
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Value : C.double)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_set_float";

   --  set a property to a double, by the rules of the model
   function Tuya_Prop_Set_Float
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : Long_Float)
      return Integer;

   function C_tuya_prop_set_bool
     (Dev : Tuya_Device_Ptr;
      Ent : CS.chars_ptr;
      Prop : CS.chars_ptr;
      Value : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_prop_set_bool";

   --  set a property to 0 or 1, by the rules of the model
   function Tuya_Prop_Set_Bool
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : Integer)
      return Integer;

   --  ---- Device classes ----

   function C_tuya_obj_open
     (Dev : Tuya_Device_Ptr;
      Out_Arg : access Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_obj_open";

   --  an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
   function Tuya_Obj_Open
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out Tuya_Obj_Ptr)
      return Integer;

   procedure C_tuya_obj_free
     (O : Tuya_Obj_Ptr)
     with Import, Convention => C, External_Name => "tuya_obj_free";

   --  free the handle
   procedure Tuya_Obj_Free
     (O : Tuya_Obj_Ptr);

   function C_tuya_obj_role_dp
     (O : Tuya_Obj_Ptr;
      Role : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_obj_role_dp";

   --  obj role dp (seatuya_class(3))
   function Tuya_Obj_Role_Dp
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Integer;

   function C_tuya_obj_has_role
     (O : Tuya_Obj_Ptr;
      Role : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_obj_has_role";

   --  obj has role (seatuya_class(3))
   function Tuya_Obj_Has_Role
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Integer;

   function C_tuya_is
     (O : Tuya_Obj_Ptr;
      Stem : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_is";

   --  is (seatuya_class(3))
   function Tuya_Is
     (O : Tuya_Obj_Ptr;
      Stem : String)
      return Integer;

   function C_tuya_obj_get_num
     (O : Tuya_Obj_Ptr;
      Role : CS.chars_ptr)
      return C.double
     with Import, Convention => C, External_Name => "tuya_obj_get_num";

   --  obj get num (seatuya_class(3))
   function Tuya_Obj_Get_Num
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Long_Float;

   function C_tuya_obj_get_bool
     (O : Tuya_Obj_Ptr;
      Role : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_obj_get_bool";

   --  obj get bool (seatuya_class(3))
   function Tuya_Obj_Get_Bool
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Integer;

   function C_tuya_switchable_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_switchable_on";

   --  switchable on (seatuya_class(3))
   function Tuya_Switchable_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_switchable_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_switchable_off";

   --  switchable off (seatuya_class(3))
   function Tuya_Switchable_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_switchable_toggle
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_switchable_toggle";

   --  switchable toggle (seatuya_class(3))
   function Tuya_Switchable_Toggle
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_switchable_is_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_switchable_is_on";

   --  switchable is on (seatuya_class(3))
   function Tuya_Switchable_Is_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_dimmable_set_percent
     (O : Tuya_Obj_Ptr;
      Pct : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_dimmable_set_percent";

   --  dimmable set percent (seatuya_class(3))
   function Tuya_Dimmable_Set_Percent
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer;

   function C_tuya_dimmable_get_percent
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_dimmable_get_percent";

   --  dimmable get percent (seatuya_class(3))
   function Tuya_Dimmable_Get_Percent
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_mode_set
     (O : Tuya_Obj_Ptr;
      Role : CS.chars_ptr;
      Mode : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_mode_set";

   --  mode set (seatuya_class(3))
   function Tuya_Mode_Set
     (O : Tuya_Obj_Ptr;
      Role : String;
      Mode : String)
      return Integer;

   function C_tuya_climate_set_temp
     (O : Tuya_Obj_Ptr;
      Celsius : C.double)
      return C.int
     with Import, Convention => C, External_Name => "tuya_climate_set_temp";

   --  climate set temp (seatuya_class(3))
   function Tuya_Climate_Set_Temp
     (O : Tuya_Obj_Ptr;
      Celsius : Long_Float)
      return Integer;

   function C_tuya_climate_get_temp
     (O : Tuya_Obj_Ptr)
      return C.double
     with Import, Convention => C, External_Name => "tuya_climate_get_temp";

   --  climate get temp (seatuya_class(3))
   function Tuya_Climate_Get_Temp
     (O : Tuya_Obj_Ptr)
      return Long_Float;

   function C_tuya_climate_set_mode
     (O : Tuya_Obj_Ptr;
      Mode : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_climate_set_mode";

   --  climate set mode (seatuya_class(3))
   function Tuya_Climate_Set_Mode
     (O : Tuya_Obj_Ptr;
      Mode : String)
      return Integer;

   function C_tuya_climate_set_preset
     (O : Tuya_Obj_Ptr;
      Preset : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_climate_set_preset";

   --  climate set preset (seatuya_class(3))
   function Tuya_Climate_Set_Preset
     (O : Tuya_Obj_Ptr;
      Preset : String)
      return Integer;

   function C_tuya_bulb_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_bulb_on";

   --  bulb on (seatuya_class(3))
   function Tuya_Bulb_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_bulb_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_bulb_off";

   --  bulb off (seatuya_class(3))
   function Tuya_Bulb_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_bulb_set_brightness
     (O : Tuya_Obj_Ptr;
      Pct : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_bulb_set_brightness";

   --  bulb set brightness (seatuya_class(3))
   function Tuya_Bulb_Set_Brightness
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer;

   function C_tuya_bulb_set_color_temp
     (O : Tuya_Obj_Ptr;
      Pct : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_bulb_set_color_temp";

   --  bulb set color temp (seatuya_class(3))
   function Tuya_Bulb_Set_Color_Temp
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer;

   function C_tuya_outlet_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_outlet_on";

   --  outlet on (seatuya_class(3))
   function Tuya_Outlet_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_outlet_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_outlet_off";

   --  outlet off (seatuya_class(3))
   function Tuya_Outlet_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_outlet_power_w
     (O : Tuya_Obj_Ptr)
      return C.double
     with Import, Convention => C, External_Name => "tuya_outlet_power_w";

   --  outlet power w (seatuya_class(3))
   function Tuya_Outlet_Power_W
     (O : Tuya_Obj_Ptr)
      return Long_Float;

   function C_tuya_outlet_energy_kwh
     (O : Tuya_Obj_Ptr)
      return C.double
     with Import, Convention => C, External_Name => "tuya_outlet_energy_kwh";

   --  outlet energy kwh (seatuya_class(3))
   function Tuya_Outlet_Energy_Kwh
     (O : Tuya_Obj_Ptr)
      return Long_Float;

   function C_tuya_cover_open
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cover_open";

   --  cover open (seatuya_class(3))
   function Tuya_Cover_Open
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_cover_close
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cover_close";

   --  cover close (seatuya_class(3))
   function Tuya_Cover_Close
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_cover_stop
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cover_stop";

   --  cover stop (seatuya_class(3))
   function Tuya_Cover_Stop
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_cover_set_position
     (O : Tuya_Obj_Ptr;
      Pct : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cover_set_position";

   --  cover set position (seatuya_class(3))
   function Tuya_Cover_Set_Position
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer;

   function C_tuya_cover_get_position
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cover_get_position";

   --  cover get position (seatuya_class(3))
   function Tuya_Cover_Get_Position
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_fan_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_fan_on";

   --  fan on (seatuya_class(3))
   function Tuya_Fan_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_fan_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_fan_off";

   --  fan off (seatuya_class(3))
   function Tuya_Fan_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_fan_set_speed
     (O : Tuya_Obj_Ptr;
      Pct : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_fan_set_speed";

   --  fan set speed (seatuya_class(3))
   function Tuya_Fan_Set_Speed
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer;

   function C_tuya_fan_set_preset
     (O : Tuya_Obj_Ptr;
      Preset : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_fan_set_preset";

   --  fan set preset (seatuya_class(3))
   function Tuya_Fan_Set_Preset
     (O : Tuya_Obj_Ptr;
      Preset : String)
      return Integer;

   function C_tuya_humidifier_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_humidifier_on";

   --  humidifier on (seatuya_class(3))
   function Tuya_Humidifier_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_humidifier_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_humidifier_off";

   --  humidifier off (seatuya_class(3))
   function Tuya_Humidifier_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_humidifier_set_target
     (O : Tuya_Obj_Ptr;
      Rh : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_humidifier_set_target";

   --  humidifier set target (seatuya_class(3))
   function Tuya_Humidifier_Set_Target
     (O : Tuya_Obj_Ptr;
      Rh : Integer)
      return Integer;

   function C_tuya_humidifier_set_mode
     (O : Tuya_Obj_Ptr;
      Mode : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_humidifier_set_mode";

   --  humidifier set mode (seatuya_class(3))
   function Tuya_Humidifier_Set_Mode
     (O : Tuya_Obj_Ptr;
      Mode : String)
      return Integer;

   function C_tuya_vacuum_start
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_vacuum_start";

   --  vacuum start (seatuya_class(3))
   function Tuya_Vacuum_Start
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_vacuum_stop
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_vacuum_stop";

   --  vacuum stop (seatuya_class(3))
   function Tuya_Vacuum_Stop
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_vacuum_return_to_base
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_vacuum_return_to_base";

   --  vacuum return to base (seatuya_class(3))
   function Tuya_Vacuum_Return_To_Base
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_lock_unlock
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_lock_unlock";

   --  lock unlock (seatuya_class(3))
   function Tuya_Lock_Unlock
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_lock_is_locked
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_lock_is_locked";

   --  lock is locked (seatuya_class(3))
   function Tuya_Lock_Is_Locked
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_water_heater_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_water_heater_on";

   --  water heater on (seatuya_class(3))
   function Tuya_Water_Heater_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_water_heater_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_water_heater_off";

   --  water heater off (seatuya_class(3))
   function Tuya_Water_Heater_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_water_heater_set_temp
     (O : Tuya_Obj_Ptr;
      Celsius : C.double)
      return C.int
     with Import, Convention => C, External_Name => "tuya_water_heater_set_temp";

   --  water heater set temp (seatuya_class(3))
   function Tuya_Water_Heater_Set_Temp
     (O : Tuya_Obj_Ptr;
      Celsius : Long_Float)
      return Integer;

   function C_tuya_water_heater_get_temp
     (O : Tuya_Obj_Ptr)
      return C.double
     with Import, Convention => C, External_Name => "tuya_water_heater_get_temp";

   --  water heater get temp (seatuya_class(3))
   function Tuya_Water_Heater_Get_Temp
     (O : Tuya_Obj_Ptr)
      return Long_Float;

   function C_tuya_valve_open
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_valve_open";

   --  valve open (seatuya_class(3))
   function Tuya_Valve_Open
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_valve_close
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_valve_close";

   --  valve close (seatuya_class(3))
   function Tuya_Valve_Close
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_siren_on
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_siren_on";

   --  siren on (seatuya_class(3))
   function Tuya_Siren_On
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_siren_off
     (O : Tuya_Obj_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_siren_off";

   --  siren off (seatuya_class(3))
   function Tuya_Siren_Off
     (O : Tuya_Obj_Ptr)
      return Integer;

   function C_tuya_siren_set_volume
     (O : Tuya_Obj_Ptr;
      Pct : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_siren_set_volume";

   --  siren set volume (seatuya_class(3))
   function Tuya_Siren_Set_Volume
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer;

   function C_tuya_siren_set_tone
     (O : Tuya_Obj_Ptr;
      Tone : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_siren_set_tone";

   --  siren set tone (seatuya_class(3))
   function Tuya_Siren_Set_Tone
     (O : Tuya_Obj_Ptr;
      Tone : String)
      return Integer;

   --  ---- The Tuya cloud ----

   function C_tuya_cloud_new
     (Region : CS.chars_ptr;
      Key : CS.chars_ptr;
      Secret : CS.chars_ptr;
      Out_Arg : access Tuya_Cloud_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_new";

   --  a client of the Tuya cloud's OpenAPI, a handle into *out
   function Tuya_Cloud_New
     (Region : String;
      Key : String;
      Secret : String;
      Out_Arg : out Tuya_Cloud_Ptr)
      return Integer;

   procedure C_tuya_cloud_free
     (C_Arg : Tuya_Cloud_Ptr)
     with Import, Convention => C, External_Name => "tuya_cloud_free";

   --  free the handle
   procedure Tuya_Cloud_Free
     (C_Arg : Tuya_Cloud_Ptr);

   function C_tuya_cloud_use_https
     (C_Arg : Tuya_Cloud_Ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_use_https";

   --  use the HTTPS transport of libseatuya_cloud
   function Tuya_Cloud_Use_Https
     (C_Arg : Tuya_Cloud_Ptr)
      return Integer;

   function C_tuya_cloud_call
     (C_Arg : Tuya_Cloud_Ptr;
      Method : CS.chars_ptr;
      Path : CS.chars_ptr;
      Body_Arg : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_call";

   --  a signed call of the OpenAPI, the result as JSON into *out
   function Tuya_Cloud_Call
     (C_Arg : Tuya_Cloud_Ptr;
      Method : String;
      Path : String;
      Body_Arg : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_cloud_device_info
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : CS.chars_ptr;
      Key : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_device_info";

   --  a fact of a device (local_key, name, ...) into *out
   function Tuya_Cloud_Device_Info
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_cloud_devices
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_devices";

   --  the devices of the account of a device: how many, or a negative code
   function Tuya_Cloud_Devices
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String)
      return Integer;

   function C_tuya_cloud_device_at
     (C_Arg : Tuya_Cloud_Ptr;
      I : C.int;
      Key : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_device_at";

   --  a fact of the I-th device listed by tuya_cloud_devices into *out
   function Tuya_Cloud_Device_At
     (C_Arg : Tuya_Cloud_Ptr;
      I : Integer;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_cloud_thing_model
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_thing_model";

   --  a device's thing model, as JSON text into *out
   function Tuya_Cloud_Thing_Model
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_thing2dev
     (C_Arg : Tuya_Cloud_Ptr;
      Model_Json : CS.chars_ptr;
      Product_Id : CS.chars_ptr;
      Product_Name : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_thing2dev";

   --  a thing model to the text of a .device file into *out
   function Tuya_Thing2dev
     (C_Arg : Tuya_Cloud_Ptr;
      Model_Json : String;
      Product_Id : String;
      Product_Name : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_cloud_error
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_cloud_error";

   --  why the last call failed: the code, and the words into *out
   function Tuya_Cloud_Error
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_report_make
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : CS.chars_ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_make";

   --  make the report of a device product, the text of its .device into *out
   function Tuya_Report_Make
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_report_install
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_install";

   --  write the report made where tuya_model_load finds it, the path into *out
   function Tuya_Report_Install
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

   function C_tuya_report_state
     (C_Arg : Tuya_Cloud_Ptr;
      Product_Id : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_state";

   --  the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
   function Tuya_Report_State
     (C_Arg : Tuya_Cloud_Ptr;
      Product_Id : String)
      return Integer;

   function C_tuya_report_answer
     (C_Arg : Tuya_Cloud_Ptr;
      Yes : C.int)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_answer";

   --  record the user's answer (1 yes, 0 no) for the report last made
   function Tuya_Report_Answer
     (C_Arg : Tuya_Cloud_Ptr;
      Yes : Integer)
      return Integer;

   function C_tuya_report_send
     (C_Arg : Tuya_Cloud_Ptr;
      Product_Id : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_send";

   --  send the kept report of a product after a yes
   function Tuya_Report_Send
     (C_Arg : Tuya_Cloud_Ptr;
      Product_Id : String)
      return Integer;

   function C_tuya_report_set_url
     (C_Arg : Tuya_Cloud_Ptr;
      Url : CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_set_url";

   --  the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
   function Tuya_Report_Set_Url
     (C_Arg : Tuya_Cloud_Ptr;
      Url : String)
      return Integer;

   function C_tuya_report_url
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : access CS.chars_ptr)
      return C.int
     with Import, Convention => C, External_Name => "tuya_report_url";

   --  the address reports go to, into *out (empty when there is none)
   function Tuya_Report_Url
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer;

private

   type Tuya_Device is null record;

   type Tuya_Conf is null record;

   type Tuya_Obj is null record;

   type Tuya_Cloud is null record;

end Seatuya_FFI;
