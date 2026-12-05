# Ada binding for libseatuya

GNAT (Ada 2012 or later) and libseatuya installed.  Three packages, built
together with the program that uses them:

```sh
gnatmake -I/path/to/bindings/ada main.adb -largs -lseatuya
```

- **`Seatuya_FFI`, the raw layer** (`seatuya_ffi.ads`, `seatuya_ffi.adb`):
  every call of the C library.  `C_tuya_new` is the C function, imported
  with its exact C types; `Tuya_New` is its wrapper, which takes Ada's.
  Every constant is a named number (`TUYA_PROTO_V35`), and each enum is
  also a package of them (`Protocol.V35`); handles are access types to
  limited private types (`Tuya_Device_Ptr`).  It is made by
  `tools/genapi` from `api/seatuya.api` (`make api`), and `make check`
  fails when it differs from what the description makes.  In the
  wrappers an out argument is an `out` parameter; a buffer the call
  fills is an `out Byte_Array` whose length is its size, as
  `Ada.Streams.Read` has it (the result says how much was filled); bytes
  are a `Byte_Array`, an array a `Uint16_Array`.  A string is a `String`:
  the empty string is passed as NULL, and NULL comes back as the empty
  string; a string the caller must free is copied and freed for you.
  The trace callback is an access to a library-level procedure, kept
  while it is set.
- **`Seatuya.Devices`, the idiomatic layer** (`seatuya-devices.ads`,
  `.adb`): `Device` and `Config`, controlled types freed by `Close` or
  when they go out of scope, `Value` (a data point's value, by kind) and
  `Value_Map`, and the exception `Seatuya_Error`.
- **`Seatuya`** (`seatuya.ads`, `seatuya.adb`): the original calls, with
  their names and profiles as they were, now over `Seatuya_FFI`.

## Usage

```ada
with Seatuya.Devices; use Seatuya.Devices;

D : Device;
...
Open (D, Device_Id, "192.168.1.50", Local_Key, "3.5");
declare
   Dps : constant Value_Map := Refresh (D);   --  1 => true, 2 => 450 ...
begin
   Set (D, 1, Bool_Value (True));           --  one data point
end;
Close (D);                                  --  or let D go out of scope

Open_From_Config (K, "sousvide");           --  from seatuya.conf
```

A failed call raises `Seatuya_Error`; its message begins with the
`TUYA_ERR_*` status, and `Error_Code (E)` gives it.  `Write (D, Values)`
sends a `Value_Map` in one frame, in the order of the data points'
numbers.  A data point that is an object or array comes back as a
`Value` of kind `JSON` holding its text.  The lower layers stay open:
`Frame_Build`, `Send_Raw`, `Recv_Frame`, `Frame_Decode` and `Trace` on
the same device, and `Handle (D)` for any call of `Seatuya_FFI`.

The original calls (`Create`, `Status`, `Turn_On`, `Set_Value_Int`,
`Destroy` and the rest) keep their names and profiles; seatuya(3) gives
the newer form of each.  Their body did not compile before 0.2.0; it now
does, sends `Tuya_Command` by its value (it sent its position, so
`Cmd_DP_Query_New` went out as 15, not 16), and frees the strings it
passes.  `seatuya_test.adb` is their example program.

## Tests

`tests/bindings/test_ada.adb`, run by `make check` when GNAT is
installed: built with every warning an error (`-gnatwa -gnatwe`), it
drives all three packages against the pretend device `tests/fakedev`, in
protocols 3.3 and 3.5; `seatuya_test.adb` must compile too.
