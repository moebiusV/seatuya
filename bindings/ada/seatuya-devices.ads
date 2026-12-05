--  seatuya-devices.ads -- the idiomatic layer of seatuya's Ada binding,
--  over the generated raw layer Seatuya_FFI:
--
--     D : Device;
--     Open (D, Device_Id, "192.168.1.50", Local_Key, "3.5");
--     Dps := Refresh (D);                       --  1 => True, 2 => 450 ...
--     Set (D, 1, Bool_Value (True));            --  one data point
--     Write (D, Values);                        --  several, in one frame
--     Close (D);                                --  or let it go out of scope
--     Open_From_Config (K, "sousvide");         --  from seatuya.conf
--
--  A failed call raises Seatuya_Error, whose message begins with the
--  TUYA_ERR_* status (Error_Code gives it).
--
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

with Ada.Containers.Ordered_Maps;
with Ada.Exceptions;
with Ada.Finalization;
with Ada.Strings.Unbounded;
with Seatuya_FFI;

package Seatuya.Devices is

   package FFI renames Seatuya_FFI;
   subtype Byte_Array is FFI.Byte_Array;

   --  a failed call: its message is "CODE: what: why"
   Seatuya_Error : exception;
   --  the TUYA_ERR_* status of a Seatuya_Error
   function Error_Code (E : Ada.Exceptions.Exception_Occurrence) return Integer;

   --  a data point's value
   type Value_Kind is (None, Bool, Int, Number, Str, JSON);
   type Value (Kind : Value_Kind := None) is record
      case Kind is
         when None => null;
         when Bool => B : Boolean;
         when Int => I : Integer;
         when Number => N : Long_Float;
         when Str | JSON => S : Ada.Strings.Unbounded.Unbounded_String;
      end case;
   end record;
   function Bool_Value (B : Boolean) return Value is (Kind => Bool, B => B);
   function Int_Value (I : Integer) return Value is (Kind => Int, I => I);
   function Number_Value (N : Long_Float) return Value is (Kind => Number, N => N);
   function String_Value (S : String) return Value is
     (Kind => Str, S => Ada.Strings.Unbounded.To_Unbounded_String (S));
   --  the value as text: true, 450, 2.5, hello, or a JSON value's text
   function Image (V : Value) return String;

   --  data points by number, in the order of their numbers
   package Value_Maps is new Ada.Containers.Ordered_Maps (Natural, Value);
   subtype Value_Map is Value_Maps.Map;

   --  seatuya.conf (seatuya.conf(5)), or a tinytuya.json
   type Config is new Ada.Finalization.Limited_Controlled with private;
   --  the file at PATH ("": the usual place); raises Seatuya_Error with
   --  the reason when it cannot be read
   procedure Load (C : in out Config; Path : String := ""; Tinytuya : Boolean := False);
   --  KEY in [TABLE] ("": tinytuya.json's top level): FOUND, and its value
   function Get (C : Config; Table, Key : String; Found : out Boolean) return String;
   --  KEY in [TABLE], or DEFAULT
   function Get (C : Config; Table, Key : String; Default : String := "") return String;
   --  frees it; it may be called more than once
   procedure Close (C : in out Config);

   --  one device, freed by Close or when it goes out of scope
   type Device is new Ada.Finalization.Limited_Controlled with private;

   --  "3.5" as a TUYA_PROTO_* value
   function Parse_Protocol (Version : String) return Integer;

   --  connected to HOST (PORT 0: the default) in protocol VERSION, unless
   --  CONNECT is False; TIMEOUT_MS < 0 keeps the default
   procedure Open (D : in out Device; Device_Id, Host, Local_Key : String;
                   Version : String := "3.3"; Port : Natural := 0;
                   Timeout_Ms : Integer := -1; Connect : Boolean := True);
   --  the device [NAME] of seatuya.conf at PATH ("": the usual place)
   procedure Open_From_Config (D : in out Device; Name : String; Path : String := "");
   --  frees the device; it may be called more than once
   procedure Close (D : in out Device);
   --  the raw handle, for Seatuya_FFI's calls: the layers stay open
   function Handle (D : Device) return FFI.Tuya_Device_Ptr;

   --  connection
   procedure Reconnect (D : Device);
   function Device_Id (D : Device) return String;
   function Host (D : Device) return String;
   --  the protocol's name, "3.5"
   function Protocol (D : Device) return String;
   function Session (D : Device) return Integer;
   function Is_Connected (D : Device) return Boolean;
   function Is_Established (D : Device) return Boolean;

   --  data points
   --  asks the device for its data points
   function Refresh (D : Device) return Value_Map;
   --  the data points the last exchange left
   function Dps (D : Device) return Value_Map;
   --  one data point's value, or None
   function Get (D : Device; Dp : Natural) return Value;
   --  writes one data point
   procedure Set (D : Device; Dp : Natural; V : Value);
   --  writes VALUES in one frame, in the order of their numbers
   procedure Write (D : Device; Values : Value_Map);
   --  sends a heartbeat and waits for its answer
   procedure Ping (D : Device);
   --  the last answer as the device sent it, or ""
   function Status_Json (D : Device) return String;

   --  frames and bytes (the lower layers)
   --  an encrypted frame for CMD, with PAYLOAD ("": the command's own)
   function Frame_Build (D : Device; Cmd : Integer; Payload : String := "") return Byte_Array;
   --  decrypts a received frame and keeps its data points
   procedure Frame_Decode (D : Device; Frame : Byte_Array);
   --  sends bytes as they are; how many were sent
   function Send_Raw (D : Device; Bytes : Byte_Array) return Natural;
   --  receives one whole frame
   function Recv_Frame (D : Device; Minsize : Natural := 0) return Byte_Array;
   --  HANDLER (Tx, Frame) for every frame sent (Tx /= 0) or received; null
   --  stops it.  HANDLER is a library-level procedure.
   procedure Trace (D : Device; Handler : FFI.Tuya_Trace_Fn_Handler);

private

   type Config is new Ada.Finalization.Limited_Controlled with record
      C : FFI.Tuya_Conf_Ptr := null;
   end record;
   overriding procedure Finalize (C : in out Config);

   type Device is new Ada.Finalization.Limited_Controlled with record
      H : FFI.Tuya_Device_Ptr := null;
   end record;
   overriding procedure Finalize (D : in out Device);

end Seatuya.Devices;
