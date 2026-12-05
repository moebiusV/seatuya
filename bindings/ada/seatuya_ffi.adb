--  seatuya_ffi.adb -- the body of Seatuya_FFI, the raw layer of seatuya's
--  Ada binding.
--  Made by tools/genapi from api/seatuya.api (make api): do not edit.
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

with Ada.Containers.Ordered_Maps;
with Ada.Unchecked_Deallocation;
with System.Address_To_Access_Conversions;

package body Seatuya_FFI is

   use type CS.chars_ptr;
   use type System.Address;

   --  S as a new C string, or NULL when it is empty
   function New_C (S : String) return CS.chars_ptr is
     (if S = "" then CS.Null_Ptr else CS.New_String (S));

   --  a C string, or the empty string for NULL
   function Value_Of (P : CS.chars_ptr) return String is
     (if P = CS.Null_Ptr then "" else CS.Value (P));

   --  a string the caller frees: copied, then freed
   function Take (P : CS.chars_ptr) return String is
   begin
      if P = CS.Null_Ptr then
         return "";
      end if;
      declare
         S : constant String := CS.Value (P);
      begin
         C_tuya_free_string (P);
         return S;
      end;
   end Take;

   --  the first N bytes of FROM into TO, as many as fit
   procedure Copy (From : Byte_Array; N : Integer; To : out Byte_Array) is
      K : constant Natural := Natural'Max (0, Integer'Min (N, Integer'Min (From'Length, To'Length)));
   begin
      To := (others => 0);
      To (To'First .. To'First + K - 1) := From (From'First .. From'First + K - 1);
   end Copy;

   --  tuya_trace_fn: the handler is kept in a cell, by handle; ctx is the cell
   type Tuya_Trace_Fn_Cell is record
      Handler : Tuya_Trace_Fn_Handler;
   end record;
   package Tuya_Trace_Fn_Cells is new System.Address_To_Access_Conversions (Tuya_Trace_Fn_Cell);
   type Tuya_Trace_Fn_Cell_Ptr is access all Tuya_Trace_Fn_Cell;
   procedure Free is new Ada.Unchecked_Deallocation (Tuya_Trace_Fn_Cell, Tuya_Trace_Fn_Cell_Ptr);
   package Tuya_Trace_Fn_Kept is new Ada.Containers.Ordered_Maps
     (System.Address, Tuya_Trace_Fn_Cell_Ptr, System."<");
   Tuya_Trace_Fn_Map : Tuya_Trace_Fn_Kept.Map;

   --  keep HANDLER for the handle at KEY, freeing the one before; its cell
   function Keep (Key : System.Address; Handler : Tuya_Trace_Fn_Handler)
      return System.Address
   is
      Old : Tuya_Trace_Fn_Cell_Ptr;
      Cell : Tuya_Trace_Fn_Cell_Ptr;
   begin
      if Tuya_Trace_Fn_Map.Contains (Key) then
         Old := Tuya_Trace_Fn_Map.Element (Key);
         Tuya_Trace_Fn_Map.Delete (Key);
         Free (Old);
      end if;
      if Handler = null then
         return System.Null_Address;
      end if;
      Cell := new Tuya_Trace_Fn_Cell'(Handler => Handler);
      Tuya_Trace_Fn_Map.Insert (Key, Cell);
      return Cell.all'Address;
   end Keep;

   procedure Trampoline_Tuya_Trace_Fn (Ctx : System.Address; Tx : C.int; Buf : System.Address; Len : C.int)
     with Convention => C;

   procedure Trampoline_Tuya_Trace_Fn (Ctx : System.Address; Tx : C.int; Buf : System.Address; Len : C.int)
   is
      use type Tuya_Trace_Fn_Cells.Object_Pointer;
      Cell : constant Tuya_Trace_Fn_Cells.Object_Pointer := Tuya_Trace_Fn_Cells.To_Pointer (Ctx);
      N : constant Natural := Natural'Max (0, Integer (Len));
      B : Byte_Array (0 .. N - 1)
        with Import, Address => Buf;
   begin
      if Cell /= null and then Cell.Handler /= null then
         Cell.Handler (Integer (Tx), B);
      end if;
   exception
      when others =>
         null;  --  an exception must not cross into C
   end Trampoline_Tuya_Trace_Fn;

   --  ---- Version ----

   function Tuya_Version
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_version;
   begin
      return Value_Of (R);
   end Tuya_Version;

   function Tuya_Abi_Version
      return Integer
   is
      R : constant C.int :=
        C_tuya_abi_version;
   begin
      return Integer (R);
   end Tuya_Abi_Version;

   --  ---- Status codes ----

   function Tuya_Errstr
     (Err : Integer)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_errstr (C.int (Err));
   begin
      return Value_Of (R);
   end Tuya_Errstr;

   --  ---- Tuya command types ----

   --  ---- Protocol versions ----

   --  ---- Session state ----

   --  ---- Socket state ----

   --  ---- Opaque device handle ----

   --  ---- Lifecycle ----

   function Tuya_Create
     (Device_Id : String;
      Address : String;
      Local_Key : String;
      Version : String)
      return Tuya_Device_Ptr
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      S_Address : CS.chars_ptr := New_C (Address);
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      S_Version : CS.chars_ptr := New_C (Version);
      R : constant Tuya_Device_Ptr :=
        C_tuya_create (S_Device_Id, S_Address, S_Local_Key, S_Version);
   begin
      CS.Free (S_Device_Id);
      CS.Free (S_Address);
      CS.Free (S_Local_Key);
      CS.Free (S_Version);
      return R;
   end Tuya_Create;

   function Tuya_Alloc
     (Version : String)
      return Tuya_Device_Ptr
   is
      S_Version : CS.chars_ptr := New_C (Version);
      R : constant Tuya_Device_Ptr :=
        C_tuya_alloc (S_Version);
   begin
      CS.Free (S_Version);
      return R;
   end Tuya_Alloc;

   procedure Tuya_Destroy
     (Dev : Tuya_Device_Ptr)
   is
   begin
      C_tuya_destroy (Dev);
   end Tuya_Destroy;

   --  ---- Credentials ----

   function Tuya_Set_Credentials
     (Dev : Tuya_Device_Ptr;
      Device_Id : String;
      Local_Key : String)
      return Integer
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      R : constant C.int :=
        C_tuya_set_credentials (Dev, S_Device_Id, S_Local_Key);
   begin
      CS.Free (S_Device_Id);
      CS.Free (S_Local_Key);
      return Integer (R);
   end Tuya_Set_Credentials;

   function Tuya_Get_Device_Id
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_get_device_id (Dev);
   begin
      return Value_Of (R);
   end Tuya_Get_Device_Id;

   function Tuya_Get_Local_Key
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_get_local_key (Dev);
   begin
      return Value_Of (R);
   end Tuya_Get_Local_Key;

   function Tuya_Get_Ip
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_get_ip (Dev);
   begin
      return Value_Of (R);
   end Tuya_Get_Ip;

   --  ---- Connection ----

   function Tuya_Connect
     (Dev : Tuya_Device_Ptr;
      Hostname : String)
      return Boolean
   is
      S_Hostname : CS.chars_ptr := New_C (Hostname);
      R : constant C.C_bool :=
        C_tuya_connect (Dev, S_Hostname);
   begin
      CS.Free (S_Hostname);
      return Boolean (R);
   end Tuya_Connect;

   procedure Tuya_Disconnect
     (Dev : Tuya_Device_Ptr)
   is
   begin
      C_tuya_disconnect (Dev);
   end Tuya_Disconnect;

   function Tuya_Is_Connected
     (Dev : Tuya_Device_Ptr)
      return Boolean
   is
      R : constant C.C_bool :=
        C_tuya_is_connected (Dev);
   begin
      return Boolean (R);
   end Tuya_Is_Connected;

   function Tuya_Reconnect
     (Dev : Tuya_Device_Ptr)
      return Boolean
   is
      R : constant C.C_bool :=
        C_tuya_reconnect (Dev);
   begin
      return Boolean (R);
   end Tuya_Reconnect;

   procedure Tuya_Set_Retry_Limit
     (Dev : Tuya_Device_Ptr;
      Limit : Integer)
   is
   begin
      C_tuya_set_retry_limit (Dev, C.int (Limit));
   end Tuya_Set_Retry_Limit;

   procedure Tuya_Set_Retry_Delay
     (Dev : Tuya_Device_Ptr;
      Delay_Ms : Integer)
   is
   begin
      C_tuya_set_retry_delay (Dev, C.int (Delay_Ms));
   end Tuya_Set_Retry_Delay;

   function Tuya_Get_Retry_Limit
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_get_retry_limit (Dev);
   begin
      return Integer (R);
   end Tuya_Get_Retry_Limit;

   function Tuya_Get_Retry_Delay
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_get_retry_delay (Dev);
   begin
      return Integer (R);
   end Tuya_Get_Retry_Delay;

   --  ---- Session negotiation (required for protocol 3.4+) ----

   function Tuya_Negotiate_Session
     (Dev : Tuya_Device_Ptr;
      Local_Key : String)
      return Boolean
   is
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      R : constant C.C_bool :=
        C_tuya_negotiate_session (Dev, S_Local_Key);
   begin
      CS.Free (S_Local_Key);
      return Boolean (R);
   end Tuya_Negotiate_Session;

   function Tuya_Negotiate_Session_Start
     (Dev : Tuya_Device_Ptr;
      Local_Key : String)
      return Boolean
   is
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      R : constant C.C_bool :=
        C_tuya_negotiate_session_start (Dev, S_Local_Key);
   begin
      CS.Free (S_Local_Key);
      return Boolean (R);
   end Tuya_Negotiate_Session_Start;

   function Tuya_Negotiate_Session_Finalize
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array;
      Local_Key : String)
      return Boolean
   is
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      R : constant C.C_bool :=
        C_tuya_negotiate_session_finalize (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length), S_Local_Key);
   begin
      CS.Free (S_Local_Key);
      return Boolean (R);
   end Tuya_Negotiate_Session_Finalize;

   --  ---- State queries ----

   function Tuya_Get_Protocol
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_get_protocol (Dev);
   begin
      return Integer (R);
   end Tuya_Get_Protocol;

   function Tuya_Get_Session_State
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_get_session_state (Dev);
   begin
      return Integer (R);
   end Tuya_Get_Session_State;

   function Tuya_Get_Socket_State
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_get_socket_state (Dev);
   begin
      return Integer (R);
   end Tuya_Get_Socket_State;

   function Tuya_Get_Last_Error
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_get_last_error (Dev);
   begin
      return Integer (R);
   end Tuya_Get_Last_Error;

   function Tuya_Errno
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_errno (Dev);
   begin
      return Integer (R);
   end Tuya_Errno;

   --  ---- Async mode ----

   procedure Tuya_Set_Async_Mode
     (Dev : Tuya_Device_Ptr;
      Async : Boolean)
   is
   begin
      C_tuya_set_async_mode (Dev, C.C_bool (Async));
   end Tuya_Set_Async_Mode;

   function Tuya_Is_Socket_Readable
     (Dev : Tuya_Device_Ptr)
      return Boolean
   is
      R : constant C.C_bool :=
        C_tuya_is_socket_readable (Dev);
   begin
      return Boolean (R);
   end Tuya_Is_Socket_Readable;

   function Tuya_Is_Socket_Writable
     (Dev : Tuya_Device_Ptr)
      return Boolean
   is
      R : constant C.C_bool :=
        C_tuya_is_socket_writable (Dev);
   begin
      return Boolean (R);
   end Tuya_Is_Socket_Writable;

   function Tuya_Set_Session_Ready
     (Dev : Tuya_Device_Ptr)
      return Boolean
   is
      R : constant C.C_bool :=
        C_tuya_set_session_ready (Dev);
   begin
      return Boolean (R);
   end Tuya_Set_Session_Ready;

   --  ---- Message building and decoding ----

   function Tuya_Build_Message
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array;
      Cmd : Integer;
      Payload : String;
      Key : String)
      return Integer
   is
      F_Buf : aliased Byte_Array (0 .. 1023) := (others => 0);
      S_Payload : CS.chars_ptr := New_C (Payload);
      S_Key : CS.chars_ptr := New_C (Key);
      R : constant C.int :=
        C_tuya_build_message (Dev, F_Buf (0)'Address, C.int (Cmd), S_Payload, S_Key);
   begin
      Copy (F_Buf, Integer (R), Buf);
      CS.Free (S_Payload);
      CS.Free (S_Key);
      return Integer (R);
   end Tuya_Build_Message;

   function Tuya_Decode_Message
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array;
      Key : String)
      return String
   is
      S_Key : CS.chars_ptr := New_C (Key);
      R : constant CS.chars_ptr :=
        C_tuya_decode_message (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length), S_Key);
   begin
      CS.Free (S_Key);
      return Take (R);
   end Tuya_Decode_Message;

   function Tuya_Generate_Payload
     (Dev : Tuya_Device_Ptr;
      Cmd : Integer;
      Device_Id : String;
      Datapoints : String)
      return String
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      S_Datapoints : CS.chars_ptr := New_C (Datapoints);
      R : constant CS.chars_ptr :=
        C_tuya_generate_payload (Dev, C.int (Cmd), S_Device_Id, S_Datapoints);
   begin
      CS.Free (S_Device_Id);
      CS.Free (S_Datapoints);
      return Take (R);
   end Tuya_Generate_Payload;

   --  ---- Raw send/receive ----

   function Tuya_Send
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_send (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length));
   begin
      return Integer (R);
   end Tuya_Send;

   function Tuya_Receive
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array;
      Minsize : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_receive (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length), C.int (Minsize));
   begin
      return Integer (R);
   end Tuya_Receive;

   --  ---- High-level round-trip operations ----

   procedure Tuya_Set_Device22
     (Dev : Tuya_Device_Ptr;
      Null_Dps_Json : String)
   is
      S_Null_Dps_Json : CS.chars_ptr := New_C (Null_Dps_Json);
   begin
      C_tuya_set_device22 (Dev, S_Null_Dps_Json);
      CS.Free (S_Null_Dps_Json);
   end Tuya_Set_Device22;

   function Tuya_Is_Device22
     (Dev : Tuya_Device_Ptr)
      return Boolean
   is
      R : constant C.C_bool :=
        C_tuya_is_device22 (Dev);
   begin
      return Boolean (R);
   end Tuya_Is_Device22;

   function Tuya_Set_Value_Bool
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Boolean)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_set_value_bool (Dev, C.int (Dp), C.C_bool (Value));
   begin
      return Take (R);
   end Tuya_Set_Value_Bool;

   function Tuya_Set_Value_Int
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_set_value_int (Dev, C.int (Dp), C.int (Value));
   begin
      return Take (R);
   end Tuya_Set_Value_Int;

   function Tuya_Set_Value_String
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : String)
      return String
   is
      S_Value : CS.chars_ptr := New_C (Value);
      R : constant CS.chars_ptr :=
        C_tuya_set_value_string (Dev, C.int (Dp), S_Value);
   begin
      CS.Free (S_Value);
      return Take (R);
   end Tuya_Set_Value_String;

   function Tuya_Set_Value_Float
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Long_Float)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_set_value_float (Dev, C.int (Dp), C.double (Value));
   begin
      return Take (R);
   end Tuya_Set_Value_Float;

   function Tuya_Turn_On
     (Dev : Tuya_Device_Ptr;
      Switch_Dp : Integer)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_turn_on (Dev, C.int (Switch_Dp));
   begin
      return Take (R);
   end Tuya_Turn_On;

   function Tuya_Turn_Off
     (Dev : Tuya_Device_Ptr;
      Switch_Dp : Integer)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_turn_off (Dev, C.int (Switch_Dp));
   begin
      return Take (R);
   end Tuya_Turn_Off;

   function Tuya_Status
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_status (Dev);
   begin
      return Take (R);
   end Tuya_Status;

   function Tuya_Heartbeat
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_heartbeat (Dev);
   begin
      return Take (R);
   end Tuya_Heartbeat;

   --  ---- Memory management ----

   procedure Tuya_Free_String
     (Str : String)
   is
      pragma Unreferenced (Str);
   begin
      null;  --  the strings Ada holds are copies, freed already
   end Tuya_Free_String;

   --  ---- Configuration files ----

   function Tuya_Conf_Load
     (Path : String)
      return Tuya_Conf_Ptr
   is
      S_Path : CS.chars_ptr := New_C (Path);
      R : constant Tuya_Conf_Ptr :=
        C_tuya_conf_load (S_Path);
   begin
      CS.Free (S_Path);
      return R;
   end Tuya_Conf_Load;

   function Tuya_Conf_Load_Tinytuya
     (Path : String)
      return Tuya_Conf_Ptr
   is
      S_Path : CS.chars_ptr := New_C (Path);
      R : constant Tuya_Conf_Ptr :=
        C_tuya_conf_load_tinytuya (S_Path);
   begin
      CS.Free (S_Path);
      return R;
   end Tuya_Conf_Load_Tinytuya;

   function Tuya_Conf_Error
     (Conf : Tuya_Conf_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_conf_error (Conf);
   begin
      return Value_Of (R);
   end Tuya_Conf_Error;

   function Tuya_Conf_Get
     (Conf : Tuya_Conf_Ptr;
      Table : String;
      Key : String)
      return String
   is
      S_Table : CS.chars_ptr := New_C (Table);
      S_Key : CS.chars_ptr := New_C (Key);
      R : constant CS.chars_ptr :=
        C_tuya_conf_get (Conf, S_Table, S_Key);
   begin
      CS.Free (S_Table);
      CS.Free (S_Key);
      return Value_Of (R);
   end Tuya_Conf_Get;

   procedure Tuya_Conf_Free
     (Conf : Tuya_Conf_Ptr)
   is
   begin
      C_tuya_conf_free (Conf);
   end Tuya_Conf_Free;

   --  ---- Constants ----

   --  ---- The 0.2.0 interface: rules ----

   --  ---- Protocol names ----

   function Tuya_Protocol_Parse
     (S : String;
      Out_Arg : out Integer)
      return Integer
   is
      S_S : CS.chars_ptr := New_C (S);
      O_Out : aliased C.int;
      R : constant C.int :=
        C_tuya_protocol_parse (S_S, O_Out'Access);
   begin
      CS.Free (S_S);
      Out_Arg := Integer (O_Out);
      return Integer (R);
   end Tuya_Protocol_Parse;

   function Tuya_Protocol_Name
     (P : Integer)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_protocol_name (C.int (P));
   begin
      return Value_Of (R);
   end Tuya_Protocol_Name;

   --  ---- Handles ----

   function Tuya_New
     (Out_Arg : out Tuya_Device_Ptr;
      Proto : Integer)
      return Integer
   is
      O_Out : aliased Tuya_Device_Ptr;
      R : constant C.int :=
        C_tuya_new (O_Out'Access, C.int (Proto));
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_New;

   function Tuya_Open
     (Out_Arg : out Tuya_Device_Ptr;
      Device_Id : String;
      Host : String;
      Local_Key : String;
      Proto : Integer)
      return Integer
   is
      O_Out : aliased Tuya_Device_Ptr;
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      S_Host : CS.chars_ptr := New_C (Host);
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      R : constant C.int :=
        C_tuya_open (O_Out'Access, S_Device_Id, S_Host, S_Local_Key, C.int (Proto));
   begin
      Out_Arg := O_Out;
      CS.Free (S_Device_Id);
      CS.Free (S_Host);
      CS.Free (S_Local_Key);
      return Integer (R);
   end Tuya_Open;

   procedure Tuya_Free
     (Dev : Tuya_Device_Ptr)
   is
   begin
      C_tuya_free (Dev);
   end Tuya_Free;

   function Tuya_Set_Protocol
     (Dev : Tuya_Device_Ptr;
      Proto : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_protocol (Dev, C.int (Proto));
   begin
      return Integer (R);
   end Tuya_Set_Protocol;

   function Tuya_Device_Id
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_device_id (Dev);
   begin
      return Value_Of (R);
   end Tuya_Device_Id;

   function Tuya_Local_Key
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_local_key (Dev);
   begin
      return Value_Of (R);
   end Tuya_Local_Key;

   function Tuya_Host
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_host (Dev);
   begin
      return Value_Of (R);
   end Tuya_Host;

   function Tuya_Protocol
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_protocol (Dev);
   begin
      return Integer (R);
   end Tuya_Protocol;

   function Tuya_Session
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_session (Dev);
   begin
      return Integer (R);
   end Tuya_Session;

   function Tuya_Socket
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_socket (Dev);
   begin
      return Integer (R);
   end Tuya_Socket;

   --  ---- Connection ----

   function Tuya_Connect_Port
     (Dev : Tuya_Device_Ptr;
      Host : String;
      Port : Integer)
      return Integer
   is
      S_Host : CS.chars_ptr := New_C (Host);
      R : constant C.int :=
        C_tuya_connect_port (Dev, S_Host, C.int (Port));
   begin
      CS.Free (S_Host);
      return Integer (R);
   end Tuya_Connect_Port;

   function Tuya_Connect_Resume
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_connect_resume (Dev);
   begin
      return Integer (R);
   end Tuya_Connect_Resume;

   function Tuya_Reconnect_Rc
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_reconnect_rc (Dev);
   begin
      return Integer (R);
   end Tuya_Reconnect_Rc;

   function Tuya_Fd
     (Dev : Tuya_Device_Ptr)
      return Long_Long_Integer
   is
      R : constant C.ptrdiff_t :=
        C_tuya_fd (Dev);
   begin
      return Long_Long_Integer (R);
   end Tuya_Fd;

   --  ---- Timing and retry ----

   function Tuya_Set_Timeout
     (Dev : Tuya_Device_Ptr;
      Ms : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_timeout (Dev, C.int (Ms));
   begin
      return Integer (R);
   end Tuya_Set_Timeout;

   function Tuya_Set_Retry
     (Dev : Tuya_Device_Ptr;
      Limit : Integer;
      Delay_Ms : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_retry (Dev, C.int (Limit), C.int (Delay_Ms));
   begin
      return Integer (R);
   end Tuya_Set_Retry;

   function Tuya_Timeout
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_timeout (Dev);
   begin
      return Integer (R);
   end Tuya_Timeout;

   function Tuya_Retry_Limit
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_retry_limit (Dev);
   begin
      return Integer (R);
   end Tuya_Retry_Limit;

   function Tuya_Retry_Delay
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_retry_delay (Dev);
   begin
      return Integer (R);
   end Tuya_Retry_Delay;

   function Tuya_Set_Nonblocking
     (Dev : Tuya_Device_Ptr;
      Enable : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_nonblocking (Dev, C.int (Enable));
   begin
      return Integer (R);
   end Tuya_Set_Nonblocking;

   --  ---- Poll set (device22) ----

   function Tuya_Set_Poll_Dps
     (Dev : Tuya_Device_Ptr;
      Dps : Uint16_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_poll_dps (Dev, (if Dps'Length = 0 then System.Null_Address else Dps (Dps'First)'Address), C.int (Dps'Length));
   begin
      return Integer (R);
   end Tuya_Set_Poll_Dps;

   --  ---- Data points ----

   function Tuya_Refresh
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_refresh (Dev);
   begin
      return Integer (R);
   end Tuya_Refresh;

   function Tuya_Ping
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_ping (Dev);
   begin
      return Integer (R);
   end Tuya_Ping;

   function Tuya_Dp_Count
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_dp_count (Dev);
   begin
      return Integer (R);
   end Tuya_Dp_Count;

   function Tuya_Dp_Index
     (Dev : Tuya_Device_Ptr;
      Dp : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_dp_index (Dev, C.unsigned_short (Dp));
   begin
      return Integer (R);
   end Tuya_Dp_Index;

   function Tuya_Dp_Id_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return Integer
   is
      R : constant C.unsigned_short :=
        C_tuya_dp_id_at (Dev, C.int (I));
   begin
      return Integer (R);
   end Tuya_Dp_Id_At;

   function Tuya_Dp_Type_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_dp_type_at (Dev, C.int (I));
   begin
      return Integer (R);
   end Tuya_Dp_Type_At;

   function Tuya_Dp_Int_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return Integer
   is
      R : constant Interfaces.Integer_32 :=
        C_tuya_dp_int_at (Dev, C.int (I));
   begin
      return Integer (R);
   end Tuya_Dp_Int_At;

   function Tuya_Dp_Str_At
     (Dev : Tuya_Device_Ptr;
      I : Integer)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_dp_str_at (Dev, C.int (I));
   begin
      return Value_Of (R);
   end Tuya_Dp_Str_At;

   function Tuya_Status_Json
     (Dev : Tuya_Device_Ptr)
      return String
   is
      R : constant CS.chars_ptr :=
        C_tuya_status_json (Dev);
   begin
      return Value_Of (R);
   end Tuya_Status_Json;

   --  ---- Writing data points ----

   function Tuya_Write_Begin
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_write_begin (Dev);
   begin
      return Integer (R);
   end Tuya_Write_Begin;

   function Tuya_Write_Bool
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_write_bool (Dev, C.unsigned_short (Dp), C.int (Value));
   begin
      return Integer (R);
   end Tuya_Write_Bool;

   function Tuya_Write_Int
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_write_int (Dev, C.unsigned_short (Dp), Interfaces.Integer_32 (Value));
   begin
      return Integer (R);
   end Tuya_Write_Int;

   function Tuya_Write_Str
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : String)
      return Integer
   is
      S_Value : CS.chars_ptr := New_C (Value);
      R : constant C.int :=
        C_tuya_write_str (Dev, C.unsigned_short (Dp), S_Value);
   begin
      CS.Free (S_Value);
      return Integer (R);
   end Tuya_Write_Str;

   function Tuya_Write_Double
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Long_Float)
      return Integer
   is
      R : constant C.int :=
        C_tuya_write_double (Dev, C.unsigned_short (Dp), C.double (Value));
   begin
      return Integer (R);
   end Tuya_Write_Double;

   function Tuya_Write_Commit
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_write_commit (Dev);
   begin
      return Integer (R);
   end Tuya_Write_Commit;

   procedure Tuya_Write_Abort
     (Dev : Tuya_Device_Ptr)
   is
   begin
      C_tuya_write_abort (Dev);
   end Tuya_Write_Abort;

   function Tuya_Set_Bool
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_bool (Dev, C.unsigned_short (Dp), C.int (Value));
   begin
      return Integer (R);
   end Tuya_Set_Bool;

   function Tuya_Set_Int
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_int (Dev, C.unsigned_short (Dp), Interfaces.Integer_32 (Value));
   begin
      return Integer (R);
   end Tuya_Set_Int;

   function Tuya_Set_Str
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : String)
      return Integer
   is
      S_Value : CS.chars_ptr := New_C (Value);
      R : constant C.int :=
        C_tuya_set_str (Dev, C.unsigned_short (Dp), S_Value);
   begin
      CS.Free (S_Value);
      return Integer (R);
   end Tuya_Set_Str;

   function Tuya_Set_Double
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Value : Long_Float)
      return Integer
   is
      R : constant C.int :=
        C_tuya_set_double (Dev, C.unsigned_short (Dp), C.double (Value));
   begin
      return Integer (R);
   end Tuya_Set_Double;

   --  ---- Raw frames ----

   function Tuya_Frame_Build
     (Dev : Tuya_Device_Ptr;
      Cmd : Integer;
      Payload : String;
      Out_Arg : out Byte_Array)
      return Integer
   is
      S_Payload : CS.chars_ptr := New_C (Payload);
      R : constant C.int :=
        C_tuya_frame_build (Dev, C.int (Cmd), S_Payload, (if Out_Arg'Length = 0 then System.Null_Address else Out_Arg (Out_Arg'First)'Address), C.int (Out_Arg'Length));
   begin
      CS.Free (S_Payload);
      return Integer (R);
   end Tuya_Frame_Build;

   function Tuya_Frame_Decode
     (Dev : Tuya_Device_Ptr;
      In_Arg : Byte_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_frame_decode (Dev, (if In_Arg'Length = 0 then System.Null_Address else In_Arg (In_Arg'First)'Address), C.int (In_Arg'Length));
   begin
      return Integer (R);
   end Tuya_Frame_Decode;

   function Tuya_Send_Raw
     (Dev : Tuya_Device_Ptr;
      Buf : Byte_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_send_raw (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length));
   begin
      return Integer (R);
   end Tuya_Send_Raw;

   function Tuya_Recv_Raw
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_recv_raw (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length));
   begin
      return Integer (R);
   end Tuya_Recv_Raw;

   function Tuya_Recv_Frame
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array;
      Minsize : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_recv_frame (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length), C.int (Minsize));
   begin
      return Integer (R);
   end Tuya_Recv_Frame;

   function Tuya_Readable
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_readable (Dev);
   begin
      return Integer (R);
   end Tuya_Readable;

   function Tuya_Writable
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_writable (Dev);
   begin
      return Integer (R);
   end Tuya_Writable;

   procedure Tuya_Set_Trace
     (Dev : Tuya_Device_Ptr;
      Cb : Tuya_Trace_Fn_Handler)
   is
      Kept : constant System.Address := Keep
        ((if Dev = null then System.Null_Address else Dev.all'Address), Cb);
   begin
      C_tuya_set_trace (Dev, (if Cb = null then null else Trampoline_Tuya_Trace_Fn'Access), Kept);
   end Tuya_Set_Trace;

   --  ---- The handshake, step by step ----

   function Tuya_Connect_Tcp
     (Dev : Tuya_Device_Ptr;
      Host : String;
      Port : Integer)
      return Integer
   is
      S_Host : CS.chars_ptr := New_C (Host);
      R : constant C.int :=
        C_tuya_connect_tcp (Dev, S_Host, C.int (Port));
   begin
      CS.Free (S_Host);
      return Integer (R);
   end Tuya_Connect_Tcp;

   function Tuya_Session_Begin
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_session_begin (Dev);
   begin
      return Integer (R);
   end Tuya_Session_Begin;

   function Tuya_Session_End
     (Dev : Tuya_Device_Ptr;
      In_Arg : Byte_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_session_end (Dev, (if In_Arg'Length = 0 then System.Null_Address else In_Arg (In_Arg'First)'Address), C.int (In_Arg'Length));
   begin
      return Integer (R);
   end Tuya_Session_End;

end Seatuya_FFI;
