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

   --  ---- Rules ----

   --  ---- Tuya command types ----

   --  ---- Protocol versions ----

   --  ---- Session state ----

   --  ---- Socket state ----

   --  ---- Opaque device handle ----

   --  ---- Constants ----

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
     (P : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_protocol_name (C.int (P), O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Protocol_Name;

   --  ---- Handles ----

   function Tuya_New
     (Out_Arg : out Tuya_Device_Ptr;
      Version : String)
      return Integer
   is
      O_Out : aliased Tuya_Device_Ptr;
      S_Version : CS.chars_ptr := New_C (Version);
      R : constant C.int :=
        C_tuya_new (O_Out'Access, S_Version);
   begin
      Out_Arg := O_Out;
      CS.Free (S_Version);
      return Integer (R);
   end Tuya_New;

   function Tuya_Open
     (Out_Arg : out Tuya_Device_Ptr;
      Device_Id : String;
      Host : String;
      Local_Key : String;
      Version : String)
      return Integer
   is
      O_Out : aliased Tuya_Device_Ptr;
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      S_Host : CS.chars_ptr := New_C (Host);
      S_Local_Key : CS.chars_ptr := New_C (Local_Key);
      S_Version : CS.chars_ptr := New_C (Version);
      R : constant C.int :=
        C_tuya_open (O_Out'Access, S_Device_Id, S_Host, S_Local_Key, S_Version);
   begin
      Out_Arg := O_Out;
      CS.Free (S_Device_Id);
      CS.Free (S_Host);
      CS.Free (S_Local_Key);
      CS.Free (S_Version);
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
      Version : String)
      return Integer
   is
      S_Version : CS.chars_ptr := New_C (Version);
      R : constant C.int :=
        C_tuya_set_protocol (Dev, S_Version);
   begin
      CS.Free (S_Version);
      return Integer (R);
   end Tuya_Set_Protocol;

   function Tuya_Overlay_Apply
     (Dev : Tuya_Device_Ptr;
      Product_Id : String;
      Config_Stem : String)
      return Integer
   is
      S_Product_Id : CS.chars_ptr := New_C (Product_Id);
      S_Config_Stem : CS.chars_ptr := New_C (Config_Stem);
      R : constant C.int :=
        C_tuya_overlay_apply (Dev, S_Product_Id, S_Config_Stem);
   begin
      CS.Free (S_Product_Id);
      CS.Free (S_Config_Stem);
      return Integer (R);
   end Tuya_Overlay_Apply;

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

   function Tuya_Device_Id
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_device_id (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Device_Id;

   function Tuya_Local_Key
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_local_key (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Local_Key;

   function Tuya_Host
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_host (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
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

   function Tuya_Errno
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_errno (Dev);
   begin
      return Integer (R);
   end Tuya_Errno;

   --  ---- Connection ----

   function Tuya_Connect
     (Dev : Tuya_Device_Ptr;
      Host : String;
      Port : Integer)
      return Integer
   is
      S_Host : CS.chars_ptr := New_C (Host);
      R : constant C.int :=
        C_tuya_connect (Dev, S_Host, C.int (Port));
   begin
      CS.Free (S_Host);
      return Integer (R);
   end Tuya_Connect;

   function Tuya_Connect_Resume
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_connect_resume (Dev);
   begin
      return Integer (R);
   end Tuya_Connect_Resume;

   procedure Tuya_Disconnect
     (Dev : Tuya_Device_Ptr)
   is
   begin
      C_tuya_disconnect (Dev);
   end Tuya_Disconnect;

   function Tuya_Reconnect
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_reconnect (Dev);
   begin
      return Integer (R);
   end Tuya_Reconnect;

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

   --  ---- device22 ----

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
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_dp_str_at (Dev, C.int (I), O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Dp_Str_At;

   function Tuya_Status_Json
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_status_json (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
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

   function Tuya_Write_Number
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Text : String)
      return Integer
   is
      S_Text : CS.chars_ptr := New_C (Text);
      R : constant C.int :=
        C_tuya_write_number (Dev, C.unsigned_short (Dp), S_Text);
   begin
      CS.Free (S_Text);
      return Integer (R);
   end Tuya_Write_Number;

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

   function Tuya_Set_Number
     (Dev : Tuya_Device_Ptr;
      Dp : Integer;
      Text : String)
      return Integer
   is
      S_Text : CS.chars_ptr := New_C (Text);
      R : constant C.int :=
        C_tuya_set_number (Dev, C.unsigned_short (Dp), S_Text);
   begin
      CS.Free (S_Text);
      return Integer (R);
   end Tuya_Set_Number;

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

   function Tuya_Recv
     (Dev : Tuya_Device_Ptr;
      Buf : out Byte_Array)
      return Integer
   is
      R : constant C.int :=
        C_tuya_recv (Dev, (if Buf'Length = 0 then System.Null_Address else Buf (Buf'First)'Address), C.int (Buf'Length));
   begin
      return Integer (R);
   end Tuya_Recv;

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

   --  ---- Configuration files ----

   function Tuya_Conf_Load
     (Path : String;
      Out_Arg : out Tuya_Conf_Ptr)
      return Integer
   is
      S_Path : CS.chars_ptr := New_C (Path);
      O_Out : aliased Tuya_Conf_Ptr;
      R : constant C.int :=
        C_tuya_conf_load (S_Path, O_Out'Access);
   begin
      CS.Free (S_Path);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Conf_Load;

   function Tuya_Conf_Load_Tinytuya
     (Path : String;
      Out_Arg : out Tuya_Conf_Ptr)
      return Integer
   is
      S_Path : CS.chars_ptr := New_C (Path);
      O_Out : aliased Tuya_Conf_Ptr;
      R : constant C.int :=
        C_tuya_conf_load_tinytuya (S_Path, O_Out'Access);
   begin
      CS.Free (S_Path);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Conf_Load_Tinytuya;

   function Tuya_Conf_Error
     (Conf : Tuya_Conf_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_conf_error (Conf, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Conf_Error;

   function Tuya_Conf_Get
     (Conf : Tuya_Conf_Ptr;
      Table : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Table : CS.chars_ptr := New_C (Table);
      S_Key : CS.chars_ptr := New_C (Key);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_conf_get (Conf, S_Table, S_Key, O_Out'Access);
   begin
      CS.Free (S_Table);
      CS.Free (S_Key);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Conf_Get;

   procedure Tuya_Conf_Free
     (Conf : Tuya_Conf_Ptr)
   is
   begin
      C_tuya_conf_free (Conf);
   end Tuya_Conf_Free;

   --  ---- Models and entities ----

   function Tuya_Model_Count
      return Integer
   is
      R : constant C.int :=
        C_tuya_model_count;
   begin
      return Integer (R);
   end Tuya_Model_Count;

   function Tuya_Model_At
     (I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_model_at (C.int (I), O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Model_At;

   function Tuya_Model_For_Product
     (Product_Id : String;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Product_Id : CS.chars_ptr := New_C (Product_Id);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_model_for_product (S_Product_Id, C.int (I), O_Out'Access);
   begin
      CS.Free (S_Product_Id);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Model_For_Product;

   function Tuya_Model_Info
     (Stem : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Stem : CS.chars_ptr := New_C (Stem);
      S_Key : CS.chars_ptr := New_C (Key);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_model_info (S_Stem, S_Key, O_Out'Access);
   begin
      CS.Free (S_Stem);
      CS.Free (S_Key);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Model_Info;

   function Tuya_Model_Load
     (Path : String)
      return Integer
   is
      S_Path : CS.chars_ptr := New_C (Path);
      R : constant C.int :=
        C_tuya_model_load (S_Path);
   begin
      CS.Free (S_Path);
      return Integer (R);
   end Tuya_Model_Load;

   function Tuya_Model_Error
     (Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_model_error (O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Model_Error;

   function Tuya_Set_Model
     (Dev : Tuya_Device_Ptr;
      Stem_Or_Product : String)
      return Integer
   is
      S_Stem_Or_Product : CS.chars_ptr := New_C (Stem_Or_Product);
      R : constant C.int :=
        C_tuya_set_model (Dev, S_Stem_Or_Product);
   begin
      CS.Free (S_Stem_Or_Product);
      return Integer (R);
   end Tuya_Set_Model;

   function Tuya_Match_Model
     (Dev : Tuya_Device_Ptr;
      Product_Id : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Product_Id : CS.chars_ptr := New_C (Product_Id);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_match_model (Dev, S_Product_Id, O_Out'Access);
   begin
      CS.Free (S_Product_Id);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Match_Model;

   function Tuya_Device_Model
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_device_model (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Device_Model;

   function Tuya_Entity_Count
     (Dev : Tuya_Device_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_entity_count (Dev);
   begin
      return Integer (R);
   end Tuya_Entity_Count;

   function Tuya_Entity_At
     (Dev : Tuya_Device_Ptr;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_entity_at (Dev, C.int (I), O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Entity_At;

   function Tuya_Entity_Info
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Key : CS.chars_ptr := New_C (Key);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_entity_info (Dev, S_Ent, S_Key, O_Out'Access);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Key);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Entity_Info;

   function Tuya_Prop_Count
     (Dev : Tuya_Device_Ptr;
      Ent : String)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      R : constant C.int :=
        C_tuya_prop_count (Dev, S_Ent);
   begin
      CS.Free (S_Ent);
      return Integer (R);
   end Tuya_Prop_Count;

   function Tuya_Prop_At
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      I : Integer;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_prop_at (Dev, S_Ent, C.int (I), O_Out'Access);
   begin
      CS.Free (S_Ent);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Prop_At;

   function Tuya_Prop_Info
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      S_Key : CS.chars_ptr := New_C (Key);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_prop_info (Dev, S_Ent, S_Prop, S_Key, O_Out'Access);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      CS.Free (S_Key);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Prop_Info;

   function Tuya_Get
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_get (Dev, S_Ent, S_Prop, O_Out'Access);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Get;

   function Tuya_Set
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : String)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      S_Value : CS.chars_ptr := New_C (Value);
      R : constant C.int :=
        C_tuya_set (Dev, S_Ent, S_Prop, S_Value);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      CS.Free (S_Value);
      return Integer (R);
   end Tuya_Set;

   function Tuya_Set_Preview
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      S_Value : CS.chars_ptr := New_C (Value);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_set_preview (Dev, S_Ent, S_Prop, S_Value, O_Out'Access);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      CS.Free (S_Value);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Set_Preview;

   function Tuya_Entity_Error
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_entity_error (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Entity_Error;

   function Tuya_Prop_Has_Value
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant C.int :=
        C_tuya_prop_has_value (Dev, S_Ent, S_Prop);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Integer (R);
   end Tuya_Prop_Has_Value;

   function Tuya_Prop_Int
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant Interfaces.Integer_32 :=
        C_tuya_prop_int (Dev, S_Ent, S_Prop);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Integer (R);
   end Tuya_Prop_Int;

   function Tuya_Prop_Float
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Long_Float
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant C.double :=
        C_tuya_prop_float (Dev, S_Ent, S_Prop);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Long_Float (R);
   end Tuya_Prop_Float;

   function Tuya_Prop_Bool
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant C.int :=
        C_tuya_prop_bool (Dev, S_Ent, S_Prop);
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Integer (R);
   end Tuya_Prop_Bool;

   function Tuya_Prop_Set_Int
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : Integer)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant C.int :=
        C_tuya_prop_set_int (Dev, S_Ent, S_Prop, Interfaces.Integer_32 (Value));
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Integer (R);
   end Tuya_Prop_Set_Int;

   function Tuya_Prop_Set_Float
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : Long_Float)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant C.int :=
        C_tuya_prop_set_float (Dev, S_Ent, S_Prop, C.double (Value));
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Integer (R);
   end Tuya_Prop_Set_Float;

   function Tuya_Prop_Set_Bool
     (Dev : Tuya_Device_Ptr;
      Ent : String;
      Prop : String;
      Value : Integer)
      return Integer
   is
      S_Ent : CS.chars_ptr := New_C (Ent);
      S_Prop : CS.chars_ptr := New_C (Prop);
      R : constant C.int :=
        C_tuya_prop_set_bool (Dev, S_Ent, S_Prop, C.int (Value));
   begin
      CS.Free (S_Ent);
      CS.Free (S_Prop);
      return Integer (R);
   end Tuya_Prop_Set_Bool;

end Seatuya_FFI;
