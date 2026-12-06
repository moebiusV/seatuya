// Config.java -- seatuya.conf (seatuya.conf(5)), or a tinytuya.json.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package org.seatuya;

import java.io.IOException;
import java.io.UncheckedIOException;
import java.lang.foreign.MemorySegment;

/** seatuya.conf (seatuya.conf(5)), or a tinytuya.json; close() frees it. */
public final class Config implements AutoCloseable {
    private MemorySegment c;

    /** the usual seatuya.conf ($XDG_CONFIG_HOME/seatuya/seatuya.conf) */
    public Config() {
        this(null, false);
    }

    /** seatuya.conf at PATH (null: the usual place) */
    public Config(String path) {
        this(path, false);
    }

    /** the file at PATH: seatuya.conf, or a tinytuya.json when TINYTUYA */
    public Config(String path, boolean tinytuya) {
        MemorySegment[] out = new MemorySegment[1];
        if (tinytuya)
            SeatuyaFFI.tuya_conf_load_tinytuya(path, out);
        else
            SeatuyaFFI.tuya_conf_load(path, out);
        c = out[0];
        if (c == null)
            throw new OutOfMemoryError("seatuya: no memory for the configuration");
        int rc = SeatuyaFFI.tuya_conf_error(c, out);
        if (rc != SeatuyaFFI.TUYA_OK) {
            String err = Device.text(out);
            close();
            throw new UncheckedIOException(new IOException(err == null || err.isEmpty() ? SeatuyaFFI.tuya_errstr(rc) : err));
        }
    }

    /** KEY in [TABLE] (null: tinytuya.json's top level), or null */
    public String get(String table, String key) {
        if (c == null)
            throw new IllegalStateException("closed");
        MemorySegment[] out = new MemorySegment[1];
        int rc = SeatuyaFFI.tuya_conf_get(c, table, key, out);
        return rc == SeatuyaFFI.TUYA_OK ? Device.text(out) : null;
    }

    @Override
    public void close() {
        if (c != null)
            SeatuyaFFI.tuya_conf_free(c);
        c = null;
    }
}
