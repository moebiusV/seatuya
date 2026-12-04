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
        c = tinytuya ? SeatuyaFFI.tuya_conf_load_tinytuya(path) : SeatuyaFFI.tuya_conf_load(path);
        if (c == null)
            throw new OutOfMemoryError("seatuya: no memory for the configuration");
        String err = SeatuyaFFI.tuya_conf_error(c);
        if (err != null) {
            close();
            throw new UncheckedIOException(new IOException(err));
        }
    }

    /** KEY in [TABLE] (null: tinytuya.json's top level), or null */
    public String get(String table, String key) {
        if (c == null)
            throw new IllegalStateException("closed");
        return SeatuyaFFI.tuya_conf_get(c, table, key);
    }

    @Override
    public void close() {
        if (c != null)
            SeatuyaFFI.tuya_conf_free(c);
        c = null;
    }
}
