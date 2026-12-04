// The trampolines that carry libseatuya's callbacks to Go functions.
// cgo allows //export only in a file whose preamble defines nothing.
//
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package raw

/*
#include <seatuya/seatuya.h>
*/
import "C"

import (
	"fmt"
	"os"
	"runtime/cgo"
	"unsafe"
)

//export seatuyaGo_tuya_trace_fn
func seatuyaGo_tuya_trace_fn(ctx unsafe.Pointer, tx C.int, buf *C.uchar, len_ C.int) {
	e := cgo.Handle(uintptr(ctx)).Value().(*entry)
	defer func() {
		if p := recover(); p != nil {
			fmt.Fprintln(os.Stderr, "seatuya/raw: a callback panicked:", p) // it must not cross into C
		}
	}()
	e.fn.(TraceFn)(e.ctx, int(tx), C.GoBytes(unsafe.Pointer(buf), len_))
}
