--  seatuya.adb -- v1's Ada binding, kept: the body of the package Seatuya,
--  now over the generated raw layer Seatuya_FFI.  The spec is v1's, as it
--  was; v1's body did not compile, passed Tuya_Command'Pos (the position,
--  not the value: Cmd_DP_Query_New was sent as 15, not 16) and leaked
--  every string it passed.  v1's C calls are deprecated; seatuya(3) says
--  what replaces each, and Seatuya.Devices is the 0.2.0 layer.
--
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

with Ada.Unchecked_Conversion;
with System;
with Seatuya_FFI;

package body Seatuya is

   package CS renames Interfaces.C.Strings;
   package F renames Seatuya_FFI;

   use type CS.chars_ptr;

   function To_FFI is new Ada.Unchecked_Conversion
     (Tuya_Device_Access, F.Tuya_Device_Ptr);
   function To_V1 is new Ada.Unchecked_Conversion
     (F.Tuya_Device_Ptr, Tuya_Device_Access);
   function To_Address is new Ada.Unchecked_Conversion
     (CS.chars_ptr, System.Address);

   --  P's bytes, SIZE of them, as a Byte_Array
   function Bytes (P : CS.chars_ptr; Size : Integer) return F.Byte_Array is
   begin
      if P = CS.Null_Ptr or else Size <= 0 then
         return F.Byte_Array'(1 .. 0 => 0);
      end if;
      declare
         B : F.Byte_Array (0 .. Size - 1)
           with Import, Address => To_Address (P);
      begin
         return B;
      end;
   end Bytes;

   --  B as a new block of C memory, the caller's to free (CS.Free)
   function New_Block (B : F.Byte_Array) return CS.chars_ptr is
      P : constant CS.chars_ptr :=
        CS.New_Char_Array ((1 .. C.size_t (Natural'Max (1, B'Length)) => C.nul));
      Dest : F.Byte_Array (B'Range)
        with Import, Address => To_Address (P);
   begin
      Dest := B;
      return P;
   end New_Block;

   --  Lifecycle

   function Version return String is (F.Tuya_Version);

   function Create (Device_Id, Address, Local_Key, Ver : String)
                    return Tuya_Device_Access is
     (To_V1 (F.Tuya_Create (Device_Id, Address, Local_Key, Ver)));

   function Alloc (Ver : String) return Tuya_Device_Access is
     (To_V1 (F.Tuya_Alloc (Ver)));

   procedure Destroy (Dev : in out Tuya_Device_Access) is
   begin
      if Dev /= null then
         F.Tuya_Destroy (To_FFI (Dev));
      end if;
      Dev := null;
   end Destroy;

   --  Credentials

   procedure Set_Credentials (Dev : Tuya_Device_Access;
                              Device_Id, Local_Key : String) is
      Rc : constant Integer :=
        F.Tuya_Set_Credentials (To_FFI (Dev), Device_Id, Local_Key);
      pragma Unreferenced (Rc);  --  v1's was a procedure
   begin
      null;
   end Set_Credentials;

   function Get_Device_Id (Dev : Tuya_Device_Access) return String is
     (F.Tuya_Get_Device_Id (To_FFI (Dev)));

   function Get_Local_Key (Dev : Tuya_Device_Access) return String is
     (F.Tuya_Get_Local_Key (To_FFI (Dev)));

   function Get_IP (Dev : Tuya_Device_Access) return String is
     (F.Tuya_Get_Ip (To_FFI (Dev)));

   --  Connection

   function Connect (Dev : Tuya_Device_Access; Hostname : String)
                     return Boolean is
     (F.Tuya_Connect (To_FFI (Dev), Hostname));

   procedure Disconnect (Dev : Tuya_Device_Access) is
   begin
      F.Tuya_Disconnect (To_FFI (Dev));
   end Disconnect;

   function Is_Connected (Dev : Tuya_Device_Access) return Boolean is
     (F.Tuya_Is_Connected (To_FFI (Dev)));

   function Reconnect (Dev : Tuya_Device_Access) return Boolean is
     (F.Tuya_Reconnect (To_FFI (Dev)));

   --  Retry settings

   procedure Set_Retry_Limit (Dev : Tuya_Device_Access; Limit : Integer) is
   begin
      F.Tuya_Set_Retry_Limit (To_FFI (Dev), Limit);
   end Set_Retry_Limit;

   procedure Set_Retry_Delay (Dev : Tuya_Device_Access; Delay_Ms : Integer) is
   begin
      F.Tuya_Set_Retry_Delay (To_FFI (Dev), Delay_Ms);
   end Set_Retry_Delay;

   function Get_Retry_Limit (Dev : Tuya_Device_Access) return Integer is
     (F.Tuya_Get_Retry_Limit (To_FFI (Dev)));

   function Get_Retry_Delay (Dev : Tuya_Device_Access) return Integer is
     (F.Tuya_Get_Retry_Delay (To_FFI (Dev)));

   --  Session negotiation

   function Negotiate_Session (Dev : Tuya_Device_Access; Key : String)
                               return Boolean is
     (F.Tuya_Negotiate_Session (To_FFI (Dev), Key));

   function Negotiate_Session_Start (Dev : Tuya_Device_Access; Key : String)
                                     return Boolean is
     (F.Tuya_Negotiate_Session_Start (To_FFI (Dev), Key));

   function Negotiate_Session_Finalize (Dev : Tuya_Device_Access;
                                        Buf : C.Strings.chars_ptr;
                                        Size : Integer; Key : String)
                                        return Boolean is
     (F.Tuya_Negotiate_Session_Finalize (To_FFI (Dev), Bytes (Buf, Size), Key));

   --  State queries

   function Get_Protocol (Dev : Tuya_Device_Access) return Tuya_Protocol is
     (Tuya_Protocol'Val (F.Tuya_Get_Protocol (To_FFI (Dev))));

   function Get_Session_State (Dev : Tuya_Device_Access)
                               return Tuya_Session_State is
     (Tuya_Session_State'Val (F.Tuya_Get_Session_State (To_FFI (Dev))));

   function Get_Socket_State (Dev : Tuya_Device_Access)
                              return Tuya_Socket_State is
     (Tuya_Socket_State'Val (F.Tuya_Get_Socket_State (To_FFI (Dev))));

   function Get_Last_Error (Dev : Tuya_Device_Access) return Integer is
     (F.Tuya_Get_Last_Error (To_FFI (Dev)));

   --  Async mode

   procedure Set_Async_Mode (Dev : Tuya_Device_Access; Flag : Boolean) is
   begin
      F.Tuya_Set_Async_Mode (To_FFI (Dev), Flag);
   end Set_Async_Mode;

   function Is_Socket_Readable (Dev : Tuya_Device_Access) return Boolean is
     (F.Tuya_Is_Socket_Readable (To_FFI (Dev)));

   function Is_Socket_Writable (Dev : Tuya_Device_Access) return Boolean is
     (F.Tuya_Is_Socket_Writable (To_FFI (Dev)));

   function Set_Session_Ready (Dev : Tuya_Device_Access) return Boolean is
     (F.Tuya_Set_Session_Ready (To_FFI (Dev)));

   --  Message building / decoding: BUF comes back as a new block of
   --  Recommended_Bufsize bytes, the caller's to free (Free_String)

   function Build_Message (Dev : Tuya_Device_Access;
                           Buf : out C.Strings.chars_ptr;
                           Cmd : Tuya_Command;
                           Payload, Key : String) return Integer is
      B : F.Byte_Array (0 .. Recommended_Bufsize - 1);
      N : constant Integer :=
        F.Tuya_Build_Message (To_FFI (Dev), B, Tuya_Command'Enum_Rep (Cmd),
                              Payload, Key);
   begin
      Buf := New_Block (B);
      return N;
   end Build_Message;

   function Decode_Message (Dev : Tuya_Device_Access;
                            Buf : C.Strings.chars_ptr;
                            Size : Integer; Key : String) return String is
     (F.Tuya_Decode_Message (To_FFI (Dev), Bytes (Buf, Size), Key));

   function Generate_Payload (Dev : Tuya_Device_Access;
                              Cmd : Tuya_Command;
                              Device_Id, Datapoints : String)
                              return String is
     (F.Tuya_Generate_Payload (To_FFI (Dev), Tuya_Command'Enum_Rep (Cmd),
                               Device_Id, Datapoints));

   --  Raw send / receive

   function Send_Frame (Dev : Tuya_Device_Access;
                        Buf : C.Strings.chars_ptr;
                        Size : Integer) return Integer is
     (F.Tuya_Send (To_FFI (Dev), Bytes (Buf, Size)));

   --  BUF comes back as a new block of MAXSIZE bytes, the caller's to free
   --  (Free_String)
   function Receive_Frame (Dev : Tuya_Device_Access;
                           Buf : out C.Strings.chars_ptr;
                           Maxsize, Minsize : Integer) return Integer is
      B : F.Byte_Array (0 .. Natural'Max (1, Maxsize) - 1);
      N : constant Integer := F.Tuya_Receive (To_FFI (Dev), B, Minsize);
   begin
      Buf := New_Block (B);
      return N;
   end Receive_Frame;

   --  High-level round-trip

   function Set_Value_Bool (Dev : Tuya_Device_Access; Dp : Integer;
                            Value : Boolean) return String is
     (F.Tuya_Set_Value_Bool (To_FFI (Dev), Dp, Value));

   function Set_Value_Int (Dev : Tuya_Device_Access; Dp, Value : Integer)
                           return String is
     (F.Tuya_Set_Value_Int (To_FFI (Dev), Dp, Value));

   function Set_Value_String (Dev : Tuya_Device_Access; Dp : Integer;
                              Value : String) return String is
     (F.Tuya_Set_Value_String (To_FFI (Dev), Dp, Value));

   function Set_Value_Float (Dev : Tuya_Device_Access; Dp : Integer;
                             Value : Long_Float) return String is
     (F.Tuya_Set_Value_Float (To_FFI (Dev), Dp, Value));

   function Turn_On (Dev : Tuya_Device_Access; Switch_Dp : Integer)
                     return String is
     (F.Tuya_Turn_On (To_FFI (Dev), Switch_Dp));

   function Turn_Off (Dev : Tuya_Device_Access; Switch_Dp : Integer)
                      return String is
     (F.Tuya_Turn_Off (To_FFI (Dev), Switch_Dp));

   function Status (Dev : Tuya_Device_Access) return String is
     (F.Tuya_Status (To_FFI (Dev)));

   function Heartbeat (Dev : Tuya_Device_Access) return String is
     (F.Tuya_Heartbeat (To_FFI (Dev)));

   --  Memory management: the strings above are copies, freed already; this
   --  frees a block Build_Message or Receive_Frame made

   procedure Free_String (Str : in out C.Strings.chars_ptr) is
   begin
      CS.Free (Str);
   end Free_String;

   --  device22 mode

   procedure Set_Device22 (Dev : Tuya_Device_Access;
                           Null_Dps_Json : String) is
   begin
      F.Tuya_Set_Device22 (To_FFI (Dev), Null_Dps_Json);
   end Set_Device22;

   function Is_Device22 (Dev : Tuya_Device_Access) return Boolean is
     (F.Tuya_Is_Device22 (To_FFI (Dev)));

end Seatuya;
