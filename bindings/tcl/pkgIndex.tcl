# pkgIndex.tcl -- the packages seatuya_ffi (the extension, raw layer) and
# seatuya (the idiomatic layer), for a directory on auto_path that holds
# this file, libseatuya_ffi.so (built from seatuya_ffi.c) and seatuya.tcl.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package ifneeded seatuya_ffi 0.2.0 \
    [list load [file join $dir libseatuya_ffi[info sharedlibextension]] Seatuya_ffi]
package ifneeded seatuya 0.2.0 [list source [file join $dir seatuya.tcl]]
