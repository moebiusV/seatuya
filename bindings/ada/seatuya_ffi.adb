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

   function Tuya_Conf_Set
     (Path : String;
      Table : String;
      Key : String;
      Value : String)
      return Integer
   is
      S_Path : CS.chars_ptr := New_C (Path);
      S_Table : CS.chars_ptr := New_C (Table);
      S_Key : CS.chars_ptr := New_C (Key);
      S_Value : CS.chars_ptr := New_C (Value);
      R : constant C.int :=
        C_tuya_conf_set (S_Path, S_Table, S_Key, S_Value);
   begin
      CS.Free (S_Path);
      CS.Free (S_Table);
      CS.Free (S_Key);
      CS.Free (S_Value);
      return Integer (R);
   end Tuya_Conf_Set;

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

   --  ---- Device classes ----

   function Tuya_Obj_Open
     (Dev : Tuya_Device_Ptr;
      Out_Arg : out Tuya_Obj_Ptr)
      return Integer
   is
      O_Out : aliased Tuya_Obj_Ptr;
      R : constant C.int :=
        C_tuya_obj_open (Dev, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Obj_Open;

   procedure Tuya_Obj_Free
     (O : Tuya_Obj_Ptr)
   is
   begin
      C_tuya_obj_free (O);
   end Tuya_Obj_Free;

   function Tuya_Obj_Role_Dp
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Integer
   is
      S_Role : CS.chars_ptr := New_C (Role);
      R : constant C.int :=
        C_tuya_obj_role_dp (O, S_Role);
   begin
      CS.Free (S_Role);
      return Integer (R);
   end Tuya_Obj_Role_Dp;

   function Tuya_Obj_Has_Role
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Integer
   is
      S_Role : CS.chars_ptr := New_C (Role);
      R : constant C.int :=
        C_tuya_obj_has_role (O, S_Role);
   begin
      CS.Free (S_Role);
      return Integer (R);
   end Tuya_Obj_Has_Role;

   function Tuya_Is
     (O : Tuya_Obj_Ptr;
      Stem : String)
      return Integer
   is
      S_Stem : CS.chars_ptr := New_C (Stem);
      R : constant C.int :=
        C_tuya_is (O, S_Stem);
   begin
      CS.Free (S_Stem);
      return Integer (R);
   end Tuya_Is;

   function Tuya_Obj_Get_Num
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Long_Float
   is
      S_Role : CS.chars_ptr := New_C (Role);
      R : constant C.double :=
        C_tuya_obj_get_num (O, S_Role);
   begin
      CS.Free (S_Role);
      return Long_Float (R);
   end Tuya_Obj_Get_Num;

   function Tuya_Obj_Get_Bool
     (O : Tuya_Obj_Ptr;
      Role : String)
      return Integer
   is
      S_Role : CS.chars_ptr := New_C (Role);
      R : constant C.int :=
        C_tuya_obj_get_bool (O, S_Role);
   begin
      CS.Free (S_Role);
      return Integer (R);
   end Tuya_Obj_Get_Bool;

   function Tuya_Switchable_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_switchable_on (O);
   begin
      return Integer (R);
   end Tuya_Switchable_On;

   function Tuya_Switchable_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_switchable_off (O);
   begin
      return Integer (R);
   end Tuya_Switchable_Off;

   function Tuya_Switchable_Toggle
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_switchable_toggle (O);
   begin
      return Integer (R);
   end Tuya_Switchable_Toggle;

   function Tuya_Switchable_Is_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_switchable_is_on (O);
   begin
      return Integer (R);
   end Tuya_Switchable_Is_On;

   function Tuya_Dimmable_Set_Percent
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_dimmable_set_percent (O, C.int (Pct));
   begin
      return Integer (R);
   end Tuya_Dimmable_Set_Percent;

   function Tuya_Dimmable_Get_Percent
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_dimmable_get_percent (O);
   begin
      return Integer (R);
   end Tuya_Dimmable_Get_Percent;

   function Tuya_Mode_Set
     (O : Tuya_Obj_Ptr;
      Role : String;
      Mode : String)
      return Integer
   is
      S_Role : CS.chars_ptr := New_C (Role);
      S_Mode : CS.chars_ptr := New_C (Mode);
      R : constant C.int :=
        C_tuya_mode_set (O, S_Role, S_Mode);
   begin
      CS.Free (S_Role);
      CS.Free (S_Mode);
      return Integer (R);
   end Tuya_Mode_Set;

   function Tuya_Climate_Set_Temp
     (O : Tuya_Obj_Ptr;
      Celsius : Long_Float)
      return Integer
   is
      R : constant C.int :=
        C_tuya_climate_set_temp (O, C.double (Celsius));
   begin
      return Integer (R);
   end Tuya_Climate_Set_Temp;

   function Tuya_Climate_Get_Temp
     (O : Tuya_Obj_Ptr)
      return Long_Float
   is
      R : constant C.double :=
        C_tuya_climate_get_temp (O);
   begin
      return Long_Float (R);
   end Tuya_Climate_Get_Temp;

   function Tuya_Climate_Set_Mode
     (O : Tuya_Obj_Ptr;
      Mode : String)
      return Integer
   is
      S_Mode : CS.chars_ptr := New_C (Mode);
      R : constant C.int :=
        C_tuya_climate_set_mode (O, S_Mode);
   begin
      CS.Free (S_Mode);
      return Integer (R);
   end Tuya_Climate_Set_Mode;

   function Tuya_Climate_Set_Preset
     (O : Tuya_Obj_Ptr;
      Preset : String)
      return Integer
   is
      S_Preset : CS.chars_ptr := New_C (Preset);
      R : constant C.int :=
        C_tuya_climate_set_preset (O, S_Preset);
   begin
      CS.Free (S_Preset);
      return Integer (R);
   end Tuya_Climate_Set_Preset;

   function Tuya_Bulb_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_bulb_on (O);
   begin
      return Integer (R);
   end Tuya_Bulb_On;

   function Tuya_Bulb_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_bulb_off (O);
   begin
      return Integer (R);
   end Tuya_Bulb_Off;

   function Tuya_Bulb_Set_Brightness
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_bulb_set_brightness (O, C.int (Pct));
   begin
      return Integer (R);
   end Tuya_Bulb_Set_Brightness;

   function Tuya_Bulb_Set_Color_Temp
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_bulb_set_color_temp (O, C.int (Pct));
   begin
      return Integer (R);
   end Tuya_Bulb_Set_Color_Temp;

   function Tuya_Outlet_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_outlet_on (O);
   begin
      return Integer (R);
   end Tuya_Outlet_On;

   function Tuya_Outlet_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_outlet_off (O);
   begin
      return Integer (R);
   end Tuya_Outlet_Off;

   function Tuya_Outlet_Power_W
     (O : Tuya_Obj_Ptr)
      return Long_Float
   is
      R : constant C.double :=
        C_tuya_outlet_power_w (O);
   begin
      return Long_Float (R);
   end Tuya_Outlet_Power_W;

   function Tuya_Outlet_Energy_Kwh
     (O : Tuya_Obj_Ptr)
      return Long_Float
   is
      R : constant C.double :=
        C_tuya_outlet_energy_kwh (O);
   begin
      return Long_Float (R);
   end Tuya_Outlet_Energy_Kwh;

   function Tuya_Cover_Open
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_cover_open (O);
   begin
      return Integer (R);
   end Tuya_Cover_Open;

   function Tuya_Cover_Close
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_cover_close (O);
   begin
      return Integer (R);
   end Tuya_Cover_Close;

   function Tuya_Cover_Stop
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_cover_stop (O);
   begin
      return Integer (R);
   end Tuya_Cover_Stop;

   function Tuya_Cover_Set_Position
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_cover_set_position (O, C.int (Pct));
   begin
      return Integer (R);
   end Tuya_Cover_Set_Position;

   function Tuya_Cover_Get_Position
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_cover_get_position (O);
   begin
      return Integer (R);
   end Tuya_Cover_Get_Position;

   function Tuya_Fan_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_fan_on (O);
   begin
      return Integer (R);
   end Tuya_Fan_On;

   function Tuya_Fan_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_fan_off (O);
   begin
      return Integer (R);
   end Tuya_Fan_Off;

   function Tuya_Fan_Set_Speed
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_fan_set_speed (O, C.int (Pct));
   begin
      return Integer (R);
   end Tuya_Fan_Set_Speed;

   function Tuya_Fan_Set_Preset
     (O : Tuya_Obj_Ptr;
      Preset : String)
      return Integer
   is
      S_Preset : CS.chars_ptr := New_C (Preset);
      R : constant C.int :=
        C_tuya_fan_set_preset (O, S_Preset);
   begin
      CS.Free (S_Preset);
      return Integer (R);
   end Tuya_Fan_Set_Preset;

   function Tuya_Humidifier_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_humidifier_on (O);
   begin
      return Integer (R);
   end Tuya_Humidifier_On;

   function Tuya_Humidifier_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_humidifier_off (O);
   begin
      return Integer (R);
   end Tuya_Humidifier_Off;

   function Tuya_Humidifier_Set_Target
     (O : Tuya_Obj_Ptr;
      Rh : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_humidifier_set_target (O, C.int (Rh));
   begin
      return Integer (R);
   end Tuya_Humidifier_Set_Target;

   function Tuya_Humidifier_Set_Mode
     (O : Tuya_Obj_Ptr;
      Mode : String)
      return Integer
   is
      S_Mode : CS.chars_ptr := New_C (Mode);
      R : constant C.int :=
        C_tuya_humidifier_set_mode (O, S_Mode);
   begin
      CS.Free (S_Mode);
      return Integer (R);
   end Tuya_Humidifier_Set_Mode;

   function Tuya_Vacuum_Start
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_vacuum_start (O);
   begin
      return Integer (R);
   end Tuya_Vacuum_Start;

   function Tuya_Vacuum_Stop
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_vacuum_stop (O);
   begin
      return Integer (R);
   end Tuya_Vacuum_Stop;

   function Tuya_Vacuum_Return_To_Base
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_vacuum_return_to_base (O);
   begin
      return Integer (R);
   end Tuya_Vacuum_Return_To_Base;

   function Tuya_Lock_Unlock
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_lock_unlock (O);
   begin
      return Integer (R);
   end Tuya_Lock_Unlock;

   function Tuya_Lock_Is_Locked
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_lock_is_locked (O);
   begin
      return Integer (R);
   end Tuya_Lock_Is_Locked;

   function Tuya_Water_Heater_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_water_heater_on (O);
   begin
      return Integer (R);
   end Tuya_Water_Heater_On;

   function Tuya_Water_Heater_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_water_heater_off (O);
   begin
      return Integer (R);
   end Tuya_Water_Heater_Off;

   function Tuya_Water_Heater_Set_Temp
     (O : Tuya_Obj_Ptr;
      Celsius : Long_Float)
      return Integer
   is
      R : constant C.int :=
        C_tuya_water_heater_set_temp (O, C.double (Celsius));
   begin
      return Integer (R);
   end Tuya_Water_Heater_Set_Temp;

   function Tuya_Water_Heater_Get_Temp
     (O : Tuya_Obj_Ptr)
      return Long_Float
   is
      R : constant C.double :=
        C_tuya_water_heater_get_temp (O);
   begin
      return Long_Float (R);
   end Tuya_Water_Heater_Get_Temp;

   function Tuya_Valve_Open
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_valve_open (O);
   begin
      return Integer (R);
   end Tuya_Valve_Open;

   function Tuya_Valve_Close
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_valve_close (O);
   begin
      return Integer (R);
   end Tuya_Valve_Close;

   function Tuya_Siren_On
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_siren_on (O);
   begin
      return Integer (R);
   end Tuya_Siren_On;

   function Tuya_Siren_Off
     (O : Tuya_Obj_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_siren_off (O);
   begin
      return Integer (R);
   end Tuya_Siren_Off;

   function Tuya_Siren_Set_Volume
     (O : Tuya_Obj_Ptr;
      Pct : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_siren_set_volume (O, C.int (Pct));
   begin
      return Integer (R);
   end Tuya_Siren_Set_Volume;

   function Tuya_Siren_Set_Tone
     (O : Tuya_Obj_Ptr;
      Tone : String)
      return Integer
   is
      S_Tone : CS.chars_ptr := New_C (Tone);
      R : constant C.int :=
        C_tuya_siren_set_tone (O, S_Tone);
   begin
      CS.Free (S_Tone);
      return Integer (R);
   end Tuya_Siren_Set_Tone;

   --  ---- The Tuya cloud ----

   function Tuya_Cloud_New
     (Region : String;
      Key : String;
      Secret : String;
      Out_Arg : out Tuya_Cloud_Ptr)
      return Integer
   is
      S_Region : CS.chars_ptr := New_C (Region);
      S_Key : CS.chars_ptr := New_C (Key);
      S_Secret : CS.chars_ptr := New_C (Secret);
      O_Out : aliased Tuya_Cloud_Ptr;
      R : constant C.int :=
        C_tuya_cloud_new (S_Region, S_Key, S_Secret, O_Out'Access);
   begin
      CS.Free (S_Region);
      CS.Free (S_Key);
      CS.Free (S_Secret);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Cloud_New;

   procedure Tuya_Cloud_Free
     (C_Arg : Tuya_Cloud_Ptr)
   is
   begin
      C_tuya_cloud_free (C_Arg);
   end Tuya_Cloud_Free;

   function Tuya_Cloud_Use_Https
     (C_Arg : Tuya_Cloud_Ptr)
      return Integer
   is
      R : constant C.int :=
        C_tuya_cloud_use_https (C_Arg);
   begin
      return Integer (R);
   end Tuya_Cloud_Use_Https;

   function Tuya_Cloud_Call
     (C_Arg : Tuya_Cloud_Ptr;
      Method : String;
      Path : String;
      Body_Arg : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Method : CS.chars_ptr := New_C (Method);
      S_Path : CS.chars_ptr := New_C (Path);
      S_Body : CS.chars_ptr := New_C (Body_Arg);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_cloud_call (C_Arg, S_Method, S_Path, S_Body, O_Out'Access);
   begin
      CS.Free (S_Method);
      CS.Free (S_Path);
      CS.Free (S_Body);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Cloud_Call;

   function Tuya_Cloud_Device_Info
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      S_Key : CS.chars_ptr := New_C (Key);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_cloud_device_info (C_Arg, S_Device_Id, S_Key, O_Out'Access);
   begin
      CS.Free (S_Device_Id);
      CS.Free (S_Key);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Cloud_Device_Info;

   function Tuya_Cloud_Devices
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String)
      return Integer
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      R : constant C.int :=
        C_tuya_cloud_devices (C_Arg, S_Device_Id);
   begin
      CS.Free (S_Device_Id);
      return Integer (R);
   end Tuya_Cloud_Devices;

   function Tuya_Cloud_Device_At
     (C_Arg : Tuya_Cloud_Ptr;
      I : Integer;
      Key : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Key : CS.chars_ptr := New_C (Key);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_cloud_device_at (C_Arg, C.int (I), S_Key, O_Out'Access);
   begin
      CS.Free (S_Key);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Cloud_Device_At;

   function Tuya_Cloud_Thing_Model
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_cloud_thing_model (C_Arg, S_Device_Id, O_Out'Access);
   begin
      CS.Free (S_Device_Id);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Cloud_Thing_Model;

   function Tuya_Thing2dev
     (C_Arg : Tuya_Cloud_Ptr;
      Model_Json : String;
      Product_Id : String;
      Product_Name : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Model_Json : CS.chars_ptr := New_C (Model_Json);
      S_Product_Id : CS.chars_ptr := New_C (Product_Id);
      S_Product_Name : CS.chars_ptr := New_C (Product_Name);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_thing2dev (C_Arg, S_Model_Json, S_Product_Id, S_Product_Name, O_Out'Access);
   begin
      CS.Free (S_Model_Json);
      CS.Free (S_Product_Id);
      CS.Free (S_Product_Name);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Thing2dev;

   function Tuya_Cloud_Error
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_cloud_error (C_Arg, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Cloud_Error;

   function Tuya_Report_Make
     (C_Arg : Tuya_Cloud_Ptr;
      Device_Id : String;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      S_Device_Id : CS.chars_ptr := New_C (Device_Id);
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_report_make (C_Arg, S_Device_Id, O_Out'Access);
   begin
      CS.Free (S_Device_Id);
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Report_Make;

   function Tuya_Report_Install
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_report_install (C_Arg, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Report_Install;

   function Tuya_Report_State
     (C_Arg : Tuya_Cloud_Ptr;
      Product_Id : String)
      return Integer
   is
      S_Product_Id : CS.chars_ptr := New_C (Product_Id);
      R : constant C.int :=
        C_tuya_report_state (C_Arg, S_Product_Id);
   begin
      CS.Free (S_Product_Id);
      return Integer (R);
   end Tuya_Report_State;

   function Tuya_Report_Answer
     (C_Arg : Tuya_Cloud_Ptr;
      Yes : Integer)
      return Integer
   is
      R : constant C.int :=
        C_tuya_report_answer (C_Arg, C.int (Yes));
   begin
      return Integer (R);
   end Tuya_Report_Answer;

   function Tuya_Report_Send
     (C_Arg : Tuya_Cloud_Ptr;
      Product_Id : String)
      return Integer
   is
      S_Product_Id : CS.chars_ptr := New_C (Product_Id);
      R : constant C.int :=
        C_tuya_report_send (C_Arg, S_Product_Id);
   begin
      CS.Free (S_Product_Id);
      return Integer (R);
   end Tuya_Report_Send;

   function Tuya_Report_Set_Url
     (C_Arg : Tuya_Cloud_Ptr;
      Url : String)
      return Integer
   is
      S_Url : CS.chars_ptr := New_C (Url);
      R : constant C.int :=
        C_tuya_report_set_url (C_Arg, S_Url);
   begin
      CS.Free (S_Url);
      return Integer (R);
   end Tuya_Report_Set_Url;

   function Tuya_Report_Url
     (C_Arg : Tuya_Cloud_Ptr;
      Out_Arg : out CS.chars_ptr)
      return Integer
   is
      O_Out : aliased CS.chars_ptr := CS.Null_Ptr;
      R : constant C.int :=
        C_tuya_report_url (C_Arg, O_Out'Access);
   begin
      Out_Arg := O_Out;
      return Integer (R);
   end Tuya_Report_Url;

end Seatuya_FFI;
