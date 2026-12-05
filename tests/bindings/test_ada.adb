--  test_ada.adb -- the Ada binding (bindings/ada) against tests/fakedev:
--  the scenario every binding's test follows.  Built by tests/bindings.sh
--  with gnatmake, and run with FAKEDEV and TMPDIR_BIND set.
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

with Ada.Command_Line;
with Ada.Environment_Variables;
with Ada.Strings.Fixed;
with Ada.Strings.Unbounded;
with Ada.Text_IO;
with GNAT.Expect;
with GNAT.OS_Lib;
with Seatuya;
with Seatuya.Devices;
with Seatuya_FFI;

procedure Test_Ada is

   use Ada.Strings.Unbounded;
   use Seatuya.Devices;
   package FFI renames Seatuya_FFI;
   package IO renames Ada.Text_IO;

   Key : constant String := "0123456789abcdef";
   Dev : constant String := "bfa1b2c3d4e5f60718293a";
   Tmp : constant String :=
     (if Ada.Environment_Variables.Exists ("TMPDIR_BIND")
      then Ada.Environment_Variables.Value ("TMPDIR_BIND") else ".");
   Failed : Natural := 0;

   procedure Check (Name, Got, Want : String) is
   begin
      if Got = Want then
         IO.Put_Line ("PASS: " & Name);
      else
         IO.Put_Line ("FAIL: " & Name & ": got [" & Got & "], want [" & Want & "]");
         Failed := Failed + 1;
      end if;
   end Check;

   function Img (I : Integer) return String is
     (Ada.Strings.Fixed.Trim (Integer'Image (I), Ada.Strings.Left));

   --  a map as "1=false 2=-5 3=hello 4=2.5"
   function Show (M : Value_Map) return String is
      R : Unbounded_String;
   begin
      for C in M.Iterate loop
         if Length (R) > 0 then
            Append (R, " ");
         end if;
         Append (R, Img (Value_Maps.Key (C)) & "=" & Image (Value_Maps.Element (C)));
      end loop;
      return To_String (R);
   end Show;

   --  a fakedev, started and ready
   procedure Fake (Pd : out GNAT.Expect.Process_Descriptor; Version, Log : String) is
      Args : GNAT.OS_Lib.Argument_List :=
        (new String'("-v"), new String'(Version), new String'("-k"), new String'(Key),
         new String'("-i"), new String'(Dev), new String'("-l"), new String'(Log),
         new String'("-t"), new String'("60"),
         new String'("-s"), new String'("{""1"":false,""2"":-5,""3"":""hello"",""4"":2.5}"));
      Result : GNAT.Expect.Expect_Match;
   begin
      GNAT.Expect.Non_Blocking_Spawn
        (Pd, Ada.Environment_Variables.Value ("FAKEDEV"), Args, Err_To_Out => True);
      GNAT.Expect.Expect (Pd, Result, "ready", Timeout => 10_000);
      for A of Args loop
         GNAT.OS_Lib.Free (A);
      end loop;
   end Fake;

   procedure Stop (Pd : in out GNAT.Expect.Process_Descriptor) is
      Status : Integer;
      pragma Warnings (Off, Status);
   begin
      GNAT.Expect.Interrupt (Pd);
      GNAT.Expect.Close (Pd, Status);
   end Stop;

   --  the CONTROL lines of a fakedev's log
   function Controls (Log : String) return String is
      F : IO.File_Type;
      R : Unbounded_String;
   begin
      IO.Open (F, IO.In_File, Log);
      while not IO.End_Of_File (F) loop
         declare
            L : constant String := IO.Get_Line (F);
            I : constant Natural := Ada.Strings.Fixed.Index (L, " CONTROL ");
         begin
            if I > 0 then
               if Length (R) > 0 then
                  Append (R, "|");
               end if;
               Append (R, Ada.Strings.Fixed.Trim (L (I + 1 .. L'Last), Ada.Strings.Both));
            end if;
         end;
      end loop;
      IO.Close (F);
      return To_String (R);
   end Controls;

   subtype Version_Text is String (1 .. 3);
   type Version_List is array (Positive range <>) of Version_Text;
   Versions : constant Version_List := ("3.3", "3.5");

   --  a reply not looked at
   procedure Ignore (S : String) is null;

   --  the frames the trace saw
   Seen : Unbounded_String;
   procedure Saw (Tx : Integer; Buf : FFI.Byte_Array) is
   begin
      if Length (Seen) > 0 then
         Append (Seen, ",");
      end if;
      Append (Seen, (if Tx /= 0 then "out" else "in") & (if Buf'Length > 20 then " frame" else ""));
   end Saw;

   --  opening DEV in VERSION: its error code, or 0
   function Open_Code (Version : String) return Integer is
      D : Device;
   begin
      Open (D, Dev, "127.0.0.1", Key, Version);
      return 0;
   exception
      when E : Seatuya_Error => return Error_Code (E);
   end Open_Code;

begin
   Check ("version", Seatuya.Version, "0.2.0");
   Check ("enum", Img (FFI.TUYA_ERR_TIMEOUT) & Img (FFI.Protocol.V35)
          & Img (Seatuya.Tuya_Protocol'Pos (Seatuya.Proto_V35)), "-633");
   Check ("errstr", Boolean'Image (FFI.Tuya_Errstr (-6)'Length > 0), "TRUE");
   Check ("a bad version", Img (Open_Code ("9.9")), Img (FFI.TUYA_ERR_INVAL));

   for V of Versions loop
      declare
         Log : constant String := Tmp & "/fake-ada-" & V & ".log";
         Pd : GNAT.Expect.Process_Descriptor;
         D : Device;
      begin
         Check (V & " refused", Img (Open_Code (V)), Img (FFI.TUYA_ERR_CONNECT));
         Fake (Pd, V, Log);
         Open (D, Dev, "127.0.0.1", Key, V);
         Check (V & " established", Boolean'Image (Is_Established (D)), "TRUE");
         Check (V & " device_id", Device_Id (D), Dev);
         Check (V & " protocol", Protocol (D), V);
         Check (V & " refresh", Show (Refresh (D)), "1=false 2=-5 3=hello 4=2.5");
         Check (V & " get(3)", Image (Get (D, 3)), "hello");
         Check (V & " absent", Value_Kind'Image (Get (D, 99).Kind), "NONE");
         Set (D, 1, Bool_Value (True));
         declare
            M : Value_Map;
         begin
            M.Include (3, String_Value ("world"));
            M.Include (2, Int_Value (450));
            Write (D, M);
         end;
         Check (V & " after the writes", Show (Refresh (D)), "1=true 2=450 3=world 4=2.5");
         Seen := Null_Unbounded_String;
         Trace (D, Saw'Unrestricted_Access);
         Ping (D);
         Trace (D, null);
         Check (V & " trace: the heartbeat out, its answer in", To_String (Seen), "out frame,in frame");
         declare
            Fr : constant FFI.Byte_Array := Frame_Build (D, FFI.TUYA_CMD_DP_QUERY);
            Sent : constant Natural := Send_Raw (D, Fr);
            pragma Unreferenced (Sent);
         begin
            Frame_Decode (D, Recv_Frame (D, 30));
         end;
         Check (V & " frames by hand", Image (Get (D, 3)), "world");
         Check (V & " status_json", Boolean'Image (Ada.Strings.Fixed.Index (Status_Json (D), """world""") > 0), "TRUE");
         Close (D);
         Close (D);

         --  the deprecated calls (Seatuya's own names), on the same fake
         declare
            Old : Seatuya.Tuya_Device_Access := Seatuya.Create (Dev, "127.0.0.1", Key, V);
         begin
            Check (V & " deprecated Is_Connected", Boolean'Image (Seatuya.Is_Connected (Old)), "TRUE");
            Check (V & " deprecated Status", Boolean'Image (Ada.Strings.Fixed.Index (Seatuya.Status (Old), """world""") > 0), "TRUE");
            Ignore (Seatuya.Turn_Off (Old, 1));
            Ignore (Seatuya.Set_Value_Int (Old, 2, 7));
            Check (V & " deprecated Get_Protocol", Seatuya.Tuya_Protocol'Image (Seatuya.Get_Protocol (Old)),
                   (if V = "3.3" then "PROTO_V33" else "PROTO_V35"));
            Seatuya.Destroy (Old);
            Check (V & " deprecated Destroy", Boolean'Image (Seatuya."=" (Old, null)), "TRUE");
         end;
         Stop (Pd);
         Check (V & " the device received", Controls (Log),
                "CONTROL 1=true|CONTROL 2=450 3=""world""|CONTROL 1=false|CONTROL 2=7");
      end;
   end loop;

   --  the handshake a step at a time, through the raw layer
   declare
      Pd : GNAT.Expect.Process_Descriptor;
      H : FFI.Tuya_Device_Ptr;
      Buf : FFI.Byte_Array (0 .. 4095);
      N : Integer;
   begin
      Fake (Pd, "3.5", Tmp & "/fake-ada-hs.log");
      Check ("hs new", Img (FFI.Tuya_New (H, FFI.TUYA_PROTO_V35)), "0");
      Check ("hs credentials", Img (FFI.Tuya_Set_Credentials (H, Dev, Key)), "0");
      Check ("hs connect_tcp", Img (FFI.Tuya_Connect_Tcp (H, "127.0.0.1", 0)), "0");
      Check ("hs session_begin", Img (FFI.Tuya_Session_Begin (H)), "0");
      N := FFI.Tuya_Recv_Frame (H, Buf, 0);
      Check ("hs answer", Boolean'Image (N > 0), "TRUE");
      Check ("hs session_end", Img (FFI.Tuya_Session_End (H, Buf (0 .. N - 1))), "0");
      Check ("hs established", Img (FFI.Tuya_Session (H)), Img (FFI.TUYA_SESSION_ESTABLISHED));
      FFI.Tuya_Free (H);
      Stop (Pd);
   end;

   --  seatuya.conf
   declare
      Conf : constant String := Tmp & "/seatuya-ada.conf";
      F : IO.File_Type;
      Pd : GNAT.Expect.Process_Descriptor;
   begin
      IO.Create (F, IO.Out_File, Conf);
      IO.Put_Line (F, "[kitchen]");
      IO.Put_Line (F, "device_id = """ & Dev & """");
      IO.Put_Line (F, "local_key = """ & Key & """");
      IO.Put_Line (F, "ip = ""127.0.0.1""");
      IO.Put_Line (F, "version = ""3.3""");
      IO.Close (F);
      Fake (Pd, "3.3", Tmp & "/fake-ada-conf.log");
      declare
         D : Device;
      begin
         Open_From_Config (D, "kitchen", Conf);
         Check ("conf: from_config", Image (Refresh (D).Element (3)), "hello");
      end;                                --  out of scope: Finalize frees it
      Stop (Pd);
      declare
         C : Config;
         Found : Boolean;
         Absent : constant String := Get (C, "kitchen", "version", Found);
      begin
         Check ("conf: get before load", Absent & Boolean'Image (Found), "FALSE");
         Load (C, Conf);
         Check ("conf: get", Get (C, "kitchen", "version"), "3.3");
         Check ("conf: absent key", Get (C, "kitchen", "nothing", Found) & Boolean'Image (Found), "FALSE");
         Close (C);
         Close (C);
         begin
            Load (C, Tmp & "/absent.conf");
            Check ("conf: absent file", "loaded", "raised");
         exception
            when Seatuya_Error => Check ("conf: absent file", "raised", "raised");
         end;
      end;
   end;

   IO.Put_Line (Img (Failed) & " failed");
   if Failed > 0 then
      Ada.Command_Line.Set_Exit_Status (Ada.Command_Line.Failure);
   end if;
end Test_Ada;
