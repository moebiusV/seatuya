--  seatuya.ads -- the parent package of seatuya's Ada binding, local
--  control of Tuya devices.  It holds nothing of its own: the idiomatic
--  layer is its child Seatuya.Devices (seatuya-devices.ads), over the
--  generated raw layer Seatuya_FFI (seatuya_ffi.ads), which has every
--  call of the C library.
--
--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

package Seatuya is
   pragma Pure;
end Seatuya;
