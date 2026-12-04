// SeatuyaException.java -- a call of libseatuya failed.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package org.seatuya;

/** A call failed: {@link #code} is its status, a negative TUYA_ERR_*. */
public class SeatuyaException extends RuntimeException {
    private static final long serialVersionUID = 1L;

    /** the status, a negative TUYA_ERR_* */
    public final int code;

    public SeatuyaException(int code, String what) {
        super(what == null ? SeatuyaFFI.tuya_errstr(code) : what + ": " + SeatuyaFFI.tuya_errstr(code));
        this.code = code;
    }

    /** the member of {@link SeatuyaFFI.Err} for the code, or null */
    public SeatuyaFFI.Err err() {
        return SeatuyaFFI.Err.of(code);
    }

    static int check(int rc, String what) {
        if (rc < 0)
            throw new SeatuyaException(rc, what);
        return rc;
    }
}
