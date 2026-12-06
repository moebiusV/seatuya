// Device.java -- one Tuya device, connected: the idiomatic layer of the
// Java binding, over SeatuyaFFI.  Copyright (c) 2026 David Walther.  ISC
// licence: see COPYING.
package org.seatuya;

import java.lang.foreign.MemorySegment;
import java.lang.ref.Cleaner;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.NoSuchElementException;
import java.util.function.BiConsumer;

/**
 * One device, connected; freed by {@link #close()} (try-with-resources),
 * or when it is collected.
 *
 * <pre>
 * try (Device d = new Device(id, "192.168.1.50", key, "3.5")) {
 *     System.out.println(d.refresh());    // {1=true, 2=450, 3=hello}
 *     d.set(1, true);                     // one data point
 *     d.write(Map.of(1, true, 2, 500));   // several, in one frame
 * }
 * </pre>
 *
 * A data point's value is a Boolean, an Integer, a Long or Double (a raw
 * number), a String, or, for JSON, its text as a String.  A failed call
 * throws {@link SeatuyaException}.  The lower layers stay open:
 * {@link #frameBuild}, {@link #sendRaw}, {@link #recvFrame},
 * {@link #frameDecode}, {@link #trace}, and {@link #handle()} for any call
 * of {@link SeatuyaFFI}.
 */
public final class Device implements AutoCloseable {
    private static final Cleaner CLEANER = Cleaner.create();

    /* the handle, in a cell the cleaner shares (it must not see the Device) */
    private static final class Cell implements Runnable {
        MemorySegment h;

        Cell(MemorySegment h) {
            this.h = h;
        }

        @Override
        public synchronized void run() {
            if (h != null) {
                SeatuyaFFI.tuya_set_trace(h, null, null);
                SeatuyaFFI.tuya_free(h);
            }
            h = null;
        }
    }

    private final Cell cell;
    private final Cleaner.Cleanable cleanable;

    /** connect to HOST on the default port, in protocol VERSION ("3.5") */
    public Device(String deviceId, String host, String localKey, String version) {
        this(deviceId, host, localKey, version, 0, -1, true);
    }

    /**
     * a device in protocol VERSION; PORT 0 is the default, TIMEOUT_MS -1
     * keeps the library's; connected now when CONNECT
     */
    public Device(String deviceId, String host, String localKey, String version,
            int port, int timeoutMs, boolean connect) {
        MemorySegment[] out = new MemorySegment[1];
        SeatuyaException.check(SeatuyaFFI.tuya_new(out, protocolName(parseProtocol(version))), "tuya_new");
        cell = new Cell(out[0]);
        cleanable = CLEANER.register(this, cell);
        try {
            MemorySegment h = out[0];
            SeatuyaException.check(SeatuyaFFI.tuya_set_credentials(h, deviceId, localKey), "credentials");
            if (timeoutMs >= 0)
                SeatuyaException.check(SeatuyaFFI.tuya_set_timeout(h, timeoutMs), "timeout");
            if (connect)
                SeatuyaException.check(SeatuyaFFI.tuya_connect(h, host, port), "connect " + host);
        } catch (RuntimeException e) {
            close();
            throw e;
        }
    }

    /** the device [NAME] of the usual seatuya.conf */
    public static Device fromConfig(String name) {
        return fromConfig(name, null);
    }

    /** the device [NAME] of seatuya.conf at PATH (null: the usual place) */
    public static Device fromConfig(String name, String path) {
        String id, ip, key, ver;
        try (Config c = new Config(path)) {
            id = c.get(name, "device_id");
            ip = c.get(name, "ip");
            key = c.get(name, "local_key");
            ver = c.get(name, "version");
        }
        if (id == null || ip == null || key == null)
            throw new NoSuchElementException("[" + name + "] lacks device_id, ip or local_key");
        return new Device(id, ip, key, ver == null ? "3.3" : ver);
    }

    /** "3.5" as a TUYA_PROTO_* value */
    public static int parseProtocol(String version) {
        int[] p = new int[1];
        SeatuyaException.check(SeatuyaFFI.tuya_protocol_parse(version, p), "protocol \"" + version + "\"");
        return p[0];
    }

    /** the raw handle, for SeatuyaFFI's calls: the layers stay open */
    public MemorySegment handle() {
        MemorySegment h = cell.h;
        if (h == null)
            throw new SeatuyaException(SeatuyaFFI.TUYA_ERR_STATE, "closed");
        return h;
    }

    @Override
    public void close() {
        cleanable.clean();
    }

    // -- connection

    public void reconnect() {
        SeatuyaException.check(SeatuyaFFI.tuya_reconnect(handle()), "reconnect");
    }

    public void disconnect() {
        SeatuyaFFI.tuya_disconnect(handle());
    }

    public String deviceId() {
        MemorySegment[] out = new MemorySegment[1];
        return SeatuyaFFI.tuya_device_id(handle(), out) == SeatuyaFFI.TUYA_OK ? text(out) : null;
    }

    public String localKey() {
        MemorySegment[] out = new MemorySegment[1];
        return SeatuyaFFI.tuya_local_key(handle(), out) == SeatuyaFFI.TUYA_OK ? text(out) : null;
    }

    public String host() {
        MemorySegment[] out = new MemorySegment[1];
        return SeatuyaFFI.tuya_host(handle(), out) == SeatuyaFFI.TUYA_OK ? text(out) : null;
    }

    /** the protocol's name, "3.5" */
    public String protocol() {
        return protocolName(SeatuyaFFI.tuya_protocol(handle()));
    }

    public SeatuyaFFI.SessionState session() {
        return SeatuyaFFI.SessionState.of(SeatuyaFFI.tuya_session(handle()));
    }

    public SeatuyaFFI.SocketState socket() {
        return SeatuyaFFI.SocketState.of(SeatuyaFFI.tuya_socket(handle()));
    }

    public long fd() {
        return SeatuyaFFI.tuya_fd(handle());
    }

    public boolean isConnected() {
        return fd() >= 0;
    }

    public boolean isEstablished() {
        return session() == SeatuyaFFI.SessionState.ESTABLISHED;
    }

    public int timeoutMs() {
        return SeatuyaFFI.tuya_timeout(handle());
    }

    public void setTimeoutMs(int ms) {
        SeatuyaException.check(SeatuyaFFI.tuya_set_timeout(handle(), ms), "timeout");
    }

    public void setRetry(int limit, int delayMs) {
        SeatuyaException.check(SeatuyaFFI.tuya_set_retry(handle(), limit, delayMs), "retry");
    }

    // -- data points

    /** ask the device for its data points: dp -> value, in its order */
    public Map<Integer, Object> refresh() {
        SeatuyaException.check(SeatuyaFFI.tuya_refresh(handle()), "refresh");
        return dps();
    }

    /** the data points the last exchange left: dp -> value */
    public Map<Integer, Object> dps() {
        MemorySegment h = handle();
        Map<Integer, Object> m = new LinkedHashMap<>();
        int n = SeatuyaFFI.tuya_dp_count(h);
        for (int i = 0; i < n; i++)
            m.put(SeatuyaFFI.tuya_dp_id_at(h, i), valueAt(h, i));
        return m;
    }

    /** one data point's value; NoSuchElementException when there is none */
    public Object get(int dp) {
        MemorySegment h = handle();
        int i = SeatuyaFFI.tuya_dp_index(h, dp);
        if (i < 0)
            throw new NoSuchElementException("no data point " + dp);
        return valueAt(h, i);
    }

    public void set(int dp, Object value) {
        write(List.of(Map.entry(dp, value)));
    }

    /** write dp -> value in one frame: Boolean, Integer or Long, Double, String */
    public void write(Map<Integer, ?> values) {
        write(List.copyOf(values.entrySet()));
    }

    private void write(List<? extends Map.Entry<Integer, ?>> pairs) {
        MemorySegment h = handle();
        SeatuyaException.check(SeatuyaFFI.tuya_write_begin(h), "write");
        try {
            for (Map.Entry<Integer, ?> e : pairs) {
                int dp = e.getKey();
                Object v = e.getValue();
                int rc;
                if (v instanceof Boolean b)
                    rc = SeatuyaFFI.tuya_write_bool(h, dp, b ? 1 : 0);
                else if (v instanceof Integer || v instanceof Short || v instanceof Byte)
                    rc = SeatuyaFFI.tuya_write_int(h, dp, ((Number) v).intValue());
                else if (v instanceof Number n)
                    rc = writeNumber(h, dp, n);
                else
                    rc = SeatuyaFFI.tuya_write_str(h, dp, String.valueOf(v));
                SeatuyaException.check(rc, "dp " + dp);
            }
        } catch (RuntimeException e) {
            SeatuyaFFI.tuya_write_abort(h);
            throw e;
        }
        SeatuyaException.check(SeatuyaFFI.tuya_write_commit(h), "write");
    }

    public void ping() {
        SeatuyaException.check(SeatuyaFFI.tuya_ping(handle()), "ping");
    }

    /** the last answer as the device sent it, or null */
    public String statusJson() {
        MemorySegment[] out = new MemorySegment[1];
        return SeatuyaFFI.tuya_status_json(handle(), out) == SeatuyaFFI.TUYA_OK ? text(out) : null;
    }

    // -- frames and bytes (the lower layers)

    public byte[] frameBuild(int cmd, String payload) {
        byte[] out = new byte[SeatuyaFFI.TUYA_MAX_FRAME];
        int n = SeatuyaException.check(SeatuyaFFI.tuya_frame_build(handle(), cmd, payload, out), "frameBuild");
        return Arrays.copyOf(out, n);
    }

    public void frameDecode(byte[] frame) {
        SeatuyaException.check(SeatuyaFFI.tuya_frame_decode(handle(), frame), "frameDecode");
    }

    public int sendRaw(byte[] data) {
        return SeatuyaException.check(SeatuyaFFI.tuya_send(handle(), data), "sendRaw");
    }

    public byte[] recvFrame(int minsize) {
        byte[] out = new byte[SeatuyaFFI.TUYA_MAX_FRAME];
        int n = SeatuyaException.check(SeatuyaFFI.tuya_recv_frame(handle(), out, minsize), "recvFrame");
        return Arrays.copyOf(out, n);
    }

    /** fn(sent, frame) for every frame sent (true) or received; null stops */
    public void trace(BiConsumer<Boolean, byte[]> fn) {
        SeatuyaFFI.tuya_set_trace(handle(), fn == null ? null : (ctx, tx, frame) -> fn.accept(tx != 0, frame), null);
    }

    /* a Long as it is, a double as the shortest text that round-trips, in any locale */
    private static int writeNumber(MemorySegment h, int dp, Number n) {
        if (n instanceof Long)
            return SeatuyaFFI.tuya_write_number(h, dp, n.toString());
        double d = n.doubleValue();
        if (Double.isNaN(d) || Double.isInfinite(d))
            return SeatuyaFFI.TUYA_ERR_INVAL;
        return SeatuyaFFI.tuya_write_number(h, dp, Double.toString(d));
    }

    /* the string a getter left in out[0] (the library owns it): copied; null when none */
    static String text(MemorySegment[] out) {
        return out[0] == null ? null : out[0].reinterpret(Long.MAX_VALUE).getString(0);
    }

    private static String protocolName(int p) {
        MemorySegment[] out = new MemorySegment[1];
        return SeatuyaFFI.tuya_protocol_name(p, out) == SeatuyaFFI.TUYA_OK ? text(out) : null;
    }

    private static String dpStr(MemorySegment h, int i) {
        MemorySegment[] out = new MemorySegment[1];
        return SeatuyaFFI.tuya_dp_str_at(h, i, out) == SeatuyaFFI.TUYA_OK ? text(out) : null;
    }

    private static Object valueAt(MemorySegment h, int i) {
        int t = SeatuyaFFI.tuya_dp_type_at(h, i);
        if (t == SeatuyaFFI.TUYA_VAL_BOOL)
            return SeatuyaFFI.tuya_dp_int_at(h, i) != 0;
        if (t == SeatuyaFFI.TUYA_VAL_INT)
            return SeatuyaFFI.tuya_dp_int_at(h, i);
        if (t == SeatuyaFFI.TUYA_VAL_NUMBER) {
            String s = dpStr(h, i);
            try {
                return Long.parseLong(s);
            } catch (NumberFormatException e) {
                return Double.parseDouble(s);
            }
        }
        if (t == SeatuyaFFI.TUYA_VAL_STR || t == SeatuyaFFI.TUYA_VAL_JSON)
            return dpStr(h, i);
        return null;
    }
}
