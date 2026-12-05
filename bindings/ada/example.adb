--  example.adb -- the Ada binding, read-only: the device [sousvide] of
--  seatuya.conf, its data points, and nothing written.
--
--     gnatmake -I/path/to/bindings/ada example.adb -largs -lseatuya
--
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

with Ada.Command_Line;
with Ada.Exceptions;
with Ada.Text_IO;
with Seatuya.Devices;
with Seatuya_FFI;

procedure Example is
   use Seatuya.Devices;
   package IO renames Ada.Text_IO;
   D : Device;
begin
   IO.Put_Line ("seatuya " & Seatuya_FFI.Tuya_Version);
   Open_From_Config (D, "sousvide");
   IO.Put_Line ("device " & Device_Id (D) & " at " & Host (D) & ", protocol " & Protocol (D));
   declare
      Dps : constant Value_Map := Refresh (D);
   begin
      for C in Dps.Iterate loop
         IO.Put_Line ("dp" & Natural'Image (Value_Maps.Key (C)) & " = "
                      & Image (Value_Maps.Element (C)));
      end loop;
   end;
   Close (D);
exception
   when E : Seatuya_Error =>
      IO.Put_Line (IO.Standard_Error, "example: " & Ada.Exceptions.Exception_Message (E));
      Ada.Command_Line.Set_Exit_Status (Ada.Command_Line.Failure);
end Example;
