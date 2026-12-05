--  seatuya-devices.adb -- the body of Seatuya.Devices, seatuya's Ada
--  binding's idiomatic layer.
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

with Ada.Long_Float_Text_IO;
with Interfaces.C.Strings;

package body Seatuya.Devices is

   use Ada.Strings.Unbounded;
   use type FFI.Tuya_Device_Ptr;
   use type FFI.Tuya_Conf_Ptr;

   package CS renames Interfaces.C.Strings;

   --  RC when it is not negative; else raises Seatuya_Error
   function Check (Rc : Integer; What : String) return Integer is
   begin
      if Rc < 0 then
         raise Seatuya_Error with
           Integer'Image (Rc) & ": " & What & ": " & FFI.Tuya_Errstr (Rc);
      end if;
      return Rc;
   end Check;

   procedure Check (Rc : Integer; What : String) is
      Ignored : constant Integer := Check (Rc, What);
      pragma Unreferenced (Ignored);
   begin
      null;
   end Check;

   function Error_Code (E : Ada.Exceptions.Exception_Occurrence) return Integer is
      M : constant String := Ada.Exceptions.Exception_Message (E);
   begin
      for I in M'Range loop
         if M (I) = ':' then
            return Integer'Value (M (M'First .. I - 1));
         end if;
      end loop;
      return 0;
   end Error_Code;

   function Trim (S : String) return String is
     (if S'Length > 0 and then S (S'First) = ' ' then S (S'First + 1 .. S'Last) else S);

   --  N in plain decimals, without trailing zeros: 2.5, 450.0 is 450
   function Decimal (N : Long_Float) return String is
      S : String (1 .. 64);
      Last : Natural;
   begin
      Ada.Long_Float_Text_IO.Put (S, N, Aft => 9, Exp => 0);
      Last := S'Last;
      while Last > 1 and then S (Last) = '0' loop
         Last := Last - 1;
      end loop;
      if S (Last) = '.' then
         Last := Last - 1;
      end if;
      for First in S'Range loop
         if S (First) /= ' ' then
            return S (First .. Last);
         end if;
      end loop;
      return S (1 .. Last);
   end Decimal;

   function Image (V : Value) return String is
   begin
      case V.Kind is
         when None => return "";
         when Bool => return (if V.B then "true" else "false");
         when Int => return Trim (Integer'Image (V.I));
         when Number => return Decimal (V.N);
         when Str | JSON => return To_String (V.S);
      end case;
   end Image;

   --  Config

   procedure Load (C : in out Config; Path : String := ""; Tinytuya : Boolean := False) is
   begin
      Close (C);
      C.C := (if Tinytuya then FFI.Tuya_Conf_Load_Tinytuya (Path) else FFI.Tuya_Conf_Load (Path));
      if C.C = null then
         raise Seatuya_Error with "-3: seatuya: no memory for the configuration";
      end if;
      declare
         Err : constant String := FFI.Tuya_Conf_Error (C.C);
      begin
         if Err /= "" then
            Close (C);
            raise Seatuya_Error with "-1: " & Err;
         end if;
      end;
   end Load;

   function Get (C : Config; Table, Key : String; Found : out Boolean) return String is
      T : CS.chars_ptr := (if Table = "" then CS.Null_Ptr else CS.New_String (Table));
      K : CS.chars_ptr := CS.New_String (Key);
      P : CS.chars_ptr := CS.Null_Ptr;
      use type CS.chars_ptr;
   begin
      if C.C /= null then
         P := FFI.C_tuya_conf_get (C.C, T, K);
      end if;
      CS.Free (T);
      CS.Free (K);
      Found := P /= CS.Null_Ptr;
      return (if Found then CS.Value (P) else "");
   end Get;

   function Get (C : Config; Table, Key : String; Default : String := "") return String is
      Found : Boolean;
      V : constant String := Get (C, Table, Key, Found);
   begin
      return (if Found then V else Default);
   end Get;

   procedure Close (C : in out Config) is
   begin
      if C.C /= null then
         FFI.Tuya_Conf_Free (C.C);
         C.C := null;
      end if;
   end Close;

   overriding procedure Finalize (C : in out Config) is
   begin
      Close (C);
   end Finalize;

   --  Device

   function Parse_Protocol (Version : String) return Integer is
      P : Integer;
   begin
      Check (FFI.Tuya_Protocol_Parse (Version, P), "protocol """ & Version & """");
      return P;
   end Parse_Protocol;

   procedure Open (D : in out Device; Device_Id, Host, Local_Key : String;
                   Version : String := "3.3"; Port : Natural := 0;
                   Timeout_Ms : Integer := -1; Connect : Boolean := True) is
      H : FFI.Tuya_Device_Ptr;
   begin
      Close (D);
      Check (FFI.Tuya_New (H, FFI.Tuya_Protocol_Name (Parse_Protocol (Version))), "tuya_new");
      D.H := H;
      begin
         Check (FFI.Tuya_Set_Credentials (H, Device_Id, Local_Key), "credentials");
         if Timeout_Ms >= 0 then
            Check (FFI.Tuya_Set_Timeout (H, Timeout_Ms), "timeout");
         end if;
         if Connect then
            Check (FFI.Tuya_Connect (H, Host, Port), "connect " & Host);
         end if;
      exception
         when others =>
            Close (D);
            raise;
      end;
   end Open;

   procedure Open_From_Config (D : in out Device; Name : String; Path : String := "") is
      C : Config;
   begin
      Load (C, Path);
      declare
         Id : constant String := Get (C, Name, "device_id");
         Ip : constant String := Get (C, Name, "ip");
         Key : constant String := Get (C, Name, "local_key");
         Ver : constant String := Get (C, Name, "version", "3.3");
      begin
         Close (C);
         if Id = "" or else Ip = "" or else Key = "" then
            raise Seatuya_Error with "-1: seatuya: [" & Name & "] lacks device_id, ip or local_key";
         end if;
         Open (D, Id, Ip, Key, Ver);
      end;
   end Open_From_Config;

   procedure Close (D : in out Device) is
   begin
      if D.H /= null then
         FFI.Tuya_Set_Trace (D.H, null);
         FFI.Tuya_Free (D.H);
         D.H := null;
      end if;
   end Close;

   overriding procedure Finalize (D : in out Device) is
   begin
      Close (D);
   end Finalize;

   function Handle (D : Device) return FFI.Tuya_Device_Ptr is
   begin
      if D.H = null then
         raise Seatuya_Error with "-1: seatuya: the device is closed";
      end if;
      return D.H;
   end Handle;

   procedure Reconnect (D : Device) is
   begin
      Check (FFI.Tuya_Reconnect (Handle (D)), "reconnect");
   end Reconnect;

   function Device_Id (D : Device) return String is (FFI.Tuya_Device_Id (Handle (D)));
   function Host (D : Device) return String is (FFI.Tuya_Host (Handle (D)));
   function Protocol (D : Device) return String is
     (FFI.Tuya_Protocol_Name (FFI.Tuya_Protocol (Handle (D))));
   function Session (D : Device) return Integer is (FFI.Tuya_Session (Handle (D)));
   function Is_Connected (D : Device) return Boolean is (FFI.Tuya_Fd (Handle (D)) >= 0);
   function Is_Established (D : Device) return Boolean is
     (Session (D) = FFI.TUYA_SESSION_ESTABLISHED);

   --  the value of the data point at position I
   function Value_At (H : FFI.Tuya_Device_Ptr; I : Natural) return Value is
      T : constant Integer := FFI.Tuya_Dp_Type_At (H, I);
   begin
      case T is
         when FFI.TUYA_VAL_BOOL => return Bool_Value (FFI.Tuya_Dp_Int_At (H, I) /= 0);
         when FFI.TUYA_VAL_INT => return Int_Value (FFI.Tuya_Dp_Int_At (H, I));
         when FFI.TUYA_VAL_NUMBER =>
            return Number_Value (Long_Float'Value (FFI.Tuya_Dp_Str_At (H, I)));
         when FFI.TUYA_VAL_STR => return String_Value (FFI.Tuya_Dp_Str_At (H, I));
         when FFI.TUYA_VAL_JSON =>
            return (Kind => JSON, S => To_Unbounded_String (FFI.Tuya_Dp_Str_At (H, I)));
         when others => return (Kind => None);
      end case;
   end Value_At;

   function Dps (D : Device) return Value_Map is
      H : constant FFI.Tuya_Device_Ptr := Handle (D);
      M : Value_Map;
   begin
      for I in 0 .. FFI.Tuya_Dp_Count (H) - 1 loop
         M.Include (FFI.Tuya_Dp_Id_At (H, I), Value_At (H, I));
      end loop;
      return M;
   end Dps;

   function Refresh (D : Device) return Value_Map is
   begin
      Check (FFI.Tuya_Refresh (Handle (D)), "refresh");
      return Dps (D);
   end Refresh;

   function Get (D : Device; Dp : Natural) return Value is
      H : constant FFI.Tuya_Device_Ptr := Handle (D);
      I : constant Integer := FFI.Tuya_Dp_Index (H, Dp);
   begin
      return (if I < 0 then (Kind => None) else Value_At (H, I));
   end Get;

   procedure Set (D : Device; Dp : Natural; V : Value) is
      M : Value_Map;
   begin
      M.Include (Dp, V);
      Write (D, M);
   end Set;

   procedure Write (D : Device; Values : Value_Map) is
      H : constant FFI.Tuya_Device_Ptr := Handle (D);
   begin
      Check (FFI.Tuya_Write_Begin (H), "write");
      begin
         for C in Values.Iterate loop
            declare
               Dp : constant Natural := Value_Maps.Key (C);
               V : constant Value := Value_Maps.Element (C);
               What : constant String := "dp" & Natural'Image (Dp);
            begin
               case V.Kind is
                  when Bool => Check (FFI.Tuya_Write_Bool (H, Dp, (if V.B then 1 else 0)), What);
                  when Int => Check (FFI.Tuya_Write_Int (H, Dp, V.I), What);
                  when Number => Check (FFI.Tuya_Write_Double (H, Dp, V.N), What);
                  when Str | JSON => Check (FFI.Tuya_Write_Str (H, Dp, To_String (V.S)), What);
                  when None => Check (FFI.TUYA_ERR_INVAL, What);
               end case;
            end;
         end loop;
      exception
         when others =>
            FFI.Tuya_Write_Abort (H);
            raise;
      end;
      Check (FFI.Tuya_Write_Commit (H), "write");
   end Write;

   procedure Ping (D : Device) is
   begin
      Check (FFI.Tuya_Ping (Handle (D)), "ping");
   end Ping;

   function Status_Json (D : Device) return String is (FFI.Tuya_Status_Json (Handle (D)));

   function Frame_Build (D : Device; Cmd : Integer; Payload : String := "") return Byte_Array is
      B : Byte_Array (0 .. FFI.TUYA_MAX_FRAME - 1);
      N : constant Integer := Check (FFI.Tuya_Frame_Build (Handle (D), Cmd, Payload, B), "frame_build");
   begin
      return B (0 .. N - 1);
   end Frame_Build;

   procedure Frame_Decode (D : Device; Frame : Byte_Array) is
   begin
      Check (FFI.Tuya_Frame_Decode (Handle (D), Frame), "frame_decode");
   end Frame_Decode;

   function Send_Raw (D : Device; Bytes : Byte_Array) return Natural is
     (Check (FFI.Tuya_Send (Handle (D), Bytes), "send_raw"));

   function Recv_Frame (D : Device; Minsize : Natural := 0) return Byte_Array is
      B : Byte_Array (0 .. FFI.TUYA_MAX_FRAME - 1);
      N : constant Integer := Check (FFI.Tuya_Recv_Frame (Handle (D), B, Minsize), "recv_frame");
   begin
      return B (0 .. N - 1);
   end Recv_Frame;

   procedure Trace (D : Device; Handler : FFI.Tuya_Trace_Fn_Handler) is
   begin
      FFI.Tuya_Set_Trace (Handle (D), Handler);
   end Trace;

end Seatuya.Devices;
