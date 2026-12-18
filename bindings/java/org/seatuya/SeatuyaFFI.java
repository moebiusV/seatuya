// SeatuyaFFI.java -- the raw layer of seatuya's Java binding.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package org.seatuya;

import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.nio.file.Path;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_BOOLEAN;
import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;
import static java.lang.foreign.ValueLayout.JAVA_SHORT;

/**
 * Every call of libseatuya (seatuya(3)) through the Foreign Function and
 * Memory API, as a static method under its C name.  A handle is a
 * MemorySegment (null for NULL); a string is a String, and one the caller
 * must free is copied and freed here; bytes are a byte[] (their length goes
 * with them); an array is an int[]; an out argument is a one-element array
 * the call fills; a buffer the call fills is a byte[] whose length is its
 * capacity; a callback is a functional interface, kept alive while it is
 * set.  The library is SEATUYA_LIB, or libseatuya found the usual way.
 * Run with --enable-native-access=ALL-UNNAMED (or the module's name).
 */
@SuppressWarnings("unused")
public final class SeatuyaFFI {
    private SeatuyaFFI() {
    }

    private static final Linker LINKER = Linker.nativeLinker();
    private static final SymbolLookup LIB = lookup();
    /** intptr_t: as wide as a pointer */
    private static final ValueLayout INTPTR = ADDRESS.byteSize() == 8 ? JAVA_LONG : JAVA_INT;
    /** callbacks, kept alive while they are set: "call address" -> their arena */
    private static final Map<String, Arena> CALLBACKS = new ConcurrentHashMap<>();

    private static SymbolLookup lookup() {
        String p = System.getenv("SEATUYA_LIB");
        if (p != null && !p.isEmpty())
            return SymbolLookup.libraryLookup(Path.of(p), Arena.global());
        try {
            return SymbolLookup.libraryLookup(System.mapLibraryName("seatuya"), Arena.global());
        } catch (IllegalArgumentException e) {
            return SymbolLookup.libraryLookup("libseatuya.so.2", Arena.global());
        }
    }

    /* the C function NAME; WIDEN: its intptr_t result is a long even
       where intptr_t is 32 bits */
    private static MethodHandle down(String name, boolean widen, FunctionDescriptor fd) {
        MethodHandle h = LINKER.downcallHandle(LIB.find(name).orElseThrow(
            () -> new UnsatisfiedLinkError("libseatuya has no " + name)), fd);
        if (widen && INTPTR == JAVA_INT)
            h = MethodHandles.explicitCastArguments(h, h.type().changeReturnType(long.class));
        return h;
    }

    private static RuntimeException rethrow(Throwable t) {
        if (t instanceof RuntimeException r)
            throw r;
        if (t instanceof Error e)
            throw e;
        return new IllegalStateException(t);
    }

    private static MemorySegment nn(MemorySegment p) {
        return p == null ? MemorySegment.NULL : p;
    }

    private static MemorySegment ptr(MemorySegment p) {
        return p == null || p.equals(MemorySegment.NULL) ? null : p;
    }

    private static MemorySegment str(Arena ar, String s) {
        return s == null ? MemorySegment.NULL : ar.allocateFrom(s);
    }

    private static String string(MemorySegment p) {
        return ptr(p) == null ? null : p.reinterpret(Long.MAX_VALUE).getString(0);
    }

    private static MemorySegment bytes(Arena ar, byte[] b) {
        if (b == null)
            return MemorySegment.NULL;
        MemorySegment m = ar.allocate(Math.max(b.length, 1));
        MemorySegment.copy(b, 0, m, JAVA_BYTE, 0, b.length);
        return m;
    }

    private static MemorySegment shorts(Arena ar, int[] v) {
        MemorySegment m = ar.allocate(JAVA_SHORT, Math.max(v.length, 1));
        for (int i = 0; i < v.length; i++)
            m.setAtIndex(JAVA_SHORT, i, (short) v[i]);
        return m;
    }

    private static void keep(String call, MemorySegment handle, Arena a) {
        String k = call + " " + (handle == null ? 0 : handle.address());
        Arena old = a == null ? CALLBACKS.remove(k) : CALLBACKS.put(k, a);
        if (old != null)
            old.close();
    }

    // enum tuya_err
    public static final int TUYA_OK = 0;
    public static final int TUYA_ERR_INVAL = -1;
    public static final int TUYA_ERR_NOMEM = -2;
    public static final int TUYA_ERR_STATE = -3;
    public static final int TUYA_ERR_RESOLVE = -4;
    public static final int TUYA_ERR_CONNECT = -5;
    public static final int TUYA_ERR_TIMEOUT = -6;
    public static final int TUYA_ERR_IO = -7;
    public static final int TUYA_ERR_PROTOCOL = -8;
    public static final int TUYA_ERR_CRYPTO = -9;
    public static final int TUYA_ERR_SESSION = -10;
    public static final int TUYA_ERR_DEVICE = -11;
    public static final int TUYA_ERR_NOSPACE = -12;
    public static final int TUYA_ERR_AGAIN = -13;
    public static final int TUYA_ERR_ABSENT = -14;

    /** enum tuya_err */
    public enum Err {
        OK(0),
        ERR_INVAL(-1),
        ERR_NOMEM(-2),
        ERR_STATE(-3),
        ERR_RESOLVE(-4),
        ERR_CONNECT(-5),
        ERR_TIMEOUT(-6),
        ERR_IO(-7),
        ERR_PROTOCOL(-8),
        ERR_CRYPTO(-9),
        ERR_SESSION(-10),
        ERR_DEVICE(-11),
        ERR_NOSPACE(-12),
        ERR_AGAIN(-13),
        ERR_ABSENT(-14);

        public final int value;

        Err(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static Err of(int v) {
            for (Err m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    // enum tuya_command
    public static final int TUYA_CMD_UDP = 0;
    public static final int TUYA_CMD_AP_CONFIG = 1;
    public static final int TUYA_CMD_ACTIVE = 2;
    public static final int TUYA_CMD_BIND = 3;
    public static final int TUYA_CMD_RENAME_GW = 4;
    public static final int TUYA_CMD_RENAME_DEVICE = 5;
    public static final int TUYA_CMD_UNBIND = 6;
    public static final int TUYA_CMD_CONTROL = 7;
    public static final int TUYA_CMD_STATUS = 8;
    public static final int TUYA_CMD_HEART_BEAT = 9;
    public static final int TUYA_CMD_DP_QUERY = 10;
    public static final int TUYA_CMD_QUERY_WIFI = 11;
    public static final int TUYA_CMD_TOKEN_BIND = 12;
    public static final int TUYA_CMD_CONTROL_NEW = 13;
    public static final int TUYA_CMD_ENABLE_WIFI = 14;
    public static final int TUYA_CMD_DP_QUERY_NEW = 16;
    public static final int TUYA_CMD_SCENE_EXECUTE = 17;
    public static final int TUYA_CMD_UPDATEDPS = 18;
    public static final int TUYA_CMD_UDP_NEW = 19;
    public static final int TUYA_CMD_AP_CONFIG_NEW = 20;
    public static final int TUYA_CMD_GET_LOCAL_TIME = 28;
    public static final int TUYA_CMD_WEATHER_OPEN = 32;
    public static final int TUYA_CMD_WEATHER_DATA = 33;
    public static final int TUYA_CMD_STATE_UPLOAD_SYN = 34;
    public static final int TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
    public static final int TUYA_CMD_HEART_BEAT_STOP = 37;
    public static final int TUYA_CMD_STREAM_TRANS = 38;
    public static final int TUYA_CMD_GET_WIFI_STATUS = 43;
    public static final int TUYA_CMD_WIFI_CONNECT_TEST = 44;
    public static final int TUYA_CMD_GET_MAC = 45;
    public static final int TUYA_CMD_GET_IR_STATUS = 46;
    public static final int TUYA_CMD_IR_TX_RX_TEST = 47;
    public static final int TUYA_CMD_LAN_GW_ACTIVE = 240;
    public static final int TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
    public static final int TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
    public static final int TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
    public static final int TUYA_CMD_LAN_SCENE = 244;
    public static final int TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
    public static final int TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
    public static final int TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
    public static final int TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
    public static final int TUYA_CMD_LAN_REMOVE_GW = 249;
    public static final int TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
    public static final int TUYA_CMD_LAN_GW_UPDATE = 251;
    public static final int TUYA_CMD_LAN_SET_GW_CHANNEL = 252;

    /** enum tuya_command */
    public enum Command {
        UDP(0),
        AP_CONFIG(1),
        ACTIVE(2),
        BIND(3),
        RENAME_GW(4),
        RENAME_DEVICE(5),
        UNBIND(6),
        CONTROL(7),
        STATUS(8),
        HEART_BEAT(9),
        DP_QUERY(10),
        QUERY_WIFI(11),
        TOKEN_BIND(12),
        CONTROL_NEW(13),
        ENABLE_WIFI(14),
        DP_QUERY_NEW(16),
        SCENE_EXECUTE(17),
        UPDATEDPS(18),
        UDP_NEW(19),
        AP_CONFIG_NEW(20),
        GET_LOCAL_TIME(28),
        WEATHER_OPEN(32),
        WEATHER_DATA(33),
        STATE_UPLOAD_SYN(34),
        STATE_UPLOAD_SYN_RECV(35),
        HEART_BEAT_STOP(37),
        STREAM_TRANS(38),
        GET_WIFI_STATUS(43),
        WIFI_CONNECT_TEST(44),
        GET_MAC(45),
        GET_IR_STATUS(46),
        IR_TX_RX_TEST(47),
        LAN_GW_ACTIVE(240),
        LAN_SUB_DEV_REQUEST(241),
        LAN_DELETE_SUB_DEV(242),
        LAN_REPORT_SUB_DEV(243),
        LAN_SCENE(244),
        LAN_PUBLISH_CLOUD_CONFIG(245),
        LAN_PUBLISH_APP_CONFIG(246),
        LAN_EXPORT_APP_CONFIG(247),
        LAN_PUBLISH_SCENE_PANEL(248),
        LAN_REMOVE_GW(249),
        LAN_CHECK_GW_UPDATE(250),
        LAN_GW_UPDATE(251),
        LAN_SET_GW_CHANNEL(252);

        public final int value;

        Command(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static Command of(int v) {
            for (Command m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    // enum tuya_protocol
    public static final int TUYA_PROTO_V31 = 0;
    public static final int TUYA_PROTO_V33 = 1;
    public static final int TUYA_PROTO_V34 = 2;
    public static final int TUYA_PROTO_V35 = 3;

    /** enum tuya_protocol */
    public enum Protocol {
        V31(0),
        V33(1),
        V34(2),
        V35(3);

        public final int value;

        Protocol(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static Protocol of(int v) {
            for (Protocol m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    // enum tuya_session_state
    public static final int TUYA_SESSION_INVALID = 0;
    public static final int TUYA_SESSION_STARTING = 1;
    public static final int TUYA_SESSION_FINALIZING = 2;
    public static final int TUYA_SESSION_ESTABLISHED = 3;

    /** enum tuya_session_state */
    public enum SessionState {
        INVALID(0),
        STARTING(1),
        FINALIZING(2),
        ESTABLISHED(3);

        public final int value;

        SessionState(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static SessionState of(int v) {
            for (SessionState m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    // enum tuya_socket_state
    public static final int TUYA_SOCK_NO_SUCH_HOST = 0;
    public static final int TUYA_SOCK_NO_SOCK_AVAIL = 1;
    public static final int TUYA_SOCK_FAILED = 2;
    public static final int TUYA_SOCK_DISCONNECTED = 3;
    public static final int TUYA_SOCK_CONNECTING = 4;
    public static final int TUYA_SOCK_CONNECTED = 5;
    public static final int TUYA_SOCK_READY = 6;
    public static final int TUYA_SOCK_RECEIVING = 7;

    /** enum tuya_socket_state */
    public enum SocketState {
        NO_SUCH_HOST(0),
        NO_SOCK_AVAIL(1),
        FAILED(2),
        DISCONNECTED(3),
        CONNECTING(4),
        CONNECTED(5),
        READY(6),
        RECEIVING(7);

        public final int value;

        SocketState(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static SocketState of(int v) {
            for (SocketState m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    public static final int TUYA_DEFAULT_PORT = 6668;

    public static final int TUYA_DEFAULT_RETRY_LIMIT = 5;

    public static final int TUYA_DEFAULT_RETRY_DELAY_MS = 100;

    public static final int TUYA_DEFAULT_TIMEOUT_MS = 1000;

    // enum tuya_value_type
    public static final int TUYA_VAL_NONE = 0;
    public static final int TUYA_VAL_BOOL = 1;
    public static final int TUYA_VAL_INT = 2;
    public static final int TUYA_VAL_STR = 3;
    public static final int TUYA_VAL_JSON = 4;
    public static final int TUYA_VAL_NUMBER = 5;

    /** enum tuya_value_type */
    public enum ValueType {
        NONE(0),
        BOOL(1),
        INT(2),
        STR(3),
        JSON(4),
        NUMBER(5);

        public final int value;

        ValueType(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static ValueType of(int v) {
            for (ValueType m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    public static final int TUYA_MAX_FRAME = 4096;

    /** told of each frame sent or received; bytes come as a byte[] */
    @FunctionalInterface
    public interface TraceFn {
        void call(MemorySegment ctx, int tx, byte[] buf);
    }

    private static void tuya_trace_fn$call(TraceFn fn, MemorySegment ctx, int tx, MemorySegment buf, int len) {
        try {
            fn.call(ctx, tx, buf.reinterpret(Math.max(len, 0)).toArray(JAVA_BYTE));
        } catch (Throwable t) {
            t.printStackTrace();    // an exception must not cross into C
        }
    }

    private static MemorySegment _tuya_trace_fn(TraceFn fn, Arena a) throws ReflectiveOperationException {
        if (fn == null)
            return MemorySegment.NULL;
        MethodHandle h = MethodHandles.lookup().findStatic(SeatuyaFFI.class, "tuya_trace_fn$call",
            MethodType.methodType(void.class, TraceFn.class, MemorySegment.class, int.class, MemorySegment.class, int.class));
        return LINKER.upcallStub(MethodHandles.insertArguments(h, 0, fn),
            FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, ADDRESS, JAVA_INT), a);
    }

    // enum tuya_report_state
    public static final int TUYA_REPORT_UNASKED = 0;
    public static final int TUYA_REPORT_DECLINED = 1;
    public static final int TUYA_REPORT_ACCEPTED = 2;
    public static final int TUYA_REPORT_SENT = 3;

    /** enum tuya_report_state */
    public enum ReportState {
        UNASKED(0),
        DECLINED(1),
        ACCEPTED(2),
        SENT(3);

        public final int value;

        ReportState(int value) {
            this.value = value;
        }

        /** the member whose value is V, or null */
        public static ReportState of(int v) {
            for (ReportState m : values())
                if (m.value == v)
                    return m;
            return null;
        }
    }

    // ---- Version ----

    private static final MethodHandle tuya_version$ = down("tuya_version", false, FunctionDescriptor.of(ADDRESS));

    /** the library's version, "0.2.0" */
    public static String tuya_version() {
        try {
            MemorySegment r = (MemorySegment) tuya_version$.invokeExact();
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_abi_version$ = down("tuya_abi_version", false, FunctionDescriptor.of(JAVA_INT));

    /** the ABI generation, raised only when a symbol changes meaning or goes */
    public static int tuya_abi_version() {
        try {
            int r = (int) tuya_abi_version$.invokeExact();
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Status codes ----

    private static final MethodHandle tuya_errstr$ = down("tuya_errstr", false, FunctionDescriptor.of(ADDRESS, JAVA_INT));

    /** the words for a status code */
    public static String tuya_errstr(int err) {
        try {
            MemorySegment r = (MemorySegment) tuya_errstr$.invokeExact(err);
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Rules ----

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Constants ----

    // ---- Protocol names ----

    private static final MethodHandle tuya_protocol_parse$ = down("tuya_protocol_parse", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** a protocol version from its name, "3.1" to "3.5" */
    public static int tuya_protocol_parse(String s, int[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _s = str(ar, s);
            MemorySegment _out = ar.allocate(JAVA_INT);
            int r = (int) tuya_protocol_parse$.invokeExact(_s, _out);
            if (out != null && out.length > 0)
                out[0] = _out.get(JAVA_INT, 0);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_protocol_name$ = down("tuya_protocol_name", false, FunctionDescriptor.of(JAVA_INT, JAVA_INT, ADDRESS));

    /** the name of a protocol version, "3.3", into *out */
    public static int tuya_protocol_name(int p, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_protocol_name$.invokeExact(p, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Handles ----

    private static final MethodHandle tuya_new$ = down("tuya_new", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** a new handle, not connected, into *out */
    public static int tuya_new(MemorySegment[] out, String version) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            MemorySegment _version = str(ar, version);
            int r = (int) tuya_new$.invokeExact(_out, _version);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_open$ = down("tuya_open", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a new handle into *out, its credentials set, connected and negotiated */
    public static int tuya_open(MemorySegment[] out, String device_id, String host, String local_key, String version) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _host = str(ar, host);
            MemorySegment _local_key = str(ar, local_key);
            MemorySegment _version = str(ar, version);
            int r = (int) tuya_open$.invokeExact(_out, _device_id, _host, _local_key, _version);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_free$ = down("tuya_free", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** disconnect and free a handle */
    public static void tuya_free(MemorySegment dev) {
        try {
            tuya_free$.invokeExact(nn(dev));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_protocol$ = down("tuya_set_protocol", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** change the protocol of a handle that is not connected */
    public static int tuya_set_protocol(MemorySegment dev, String version) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _version = str(ar, version);
            int r = (int) tuya_set_protocol$.invokeExact(nn(dev), _version);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_overlay_apply$ = down("tuya_overlay_apply", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** set a handle's protocol and device22 from what is known of the product */
    public static int tuya_overlay_apply(MemorySegment dev, String product_id, String config_stem) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _product_id = str(ar, product_id);
            MemorySegment _config_stem = str(ar, config_stem);
            int r = (int) tuya_overlay_apply$.invokeExact(nn(dev), _product_id, _config_stem);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_credentials$ = down("tuya_set_credentials", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** set the device id and local key */
    public static int tuya_set_credentials(MemorySegment dev, String device_id, String local_key) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _local_key = str(ar, local_key);
            int r = (int) tuya_set_credentials$.invokeExact(nn(dev), _device_id, _local_key);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_device_id$ = down("tuya_device_id", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the device id, into *out */
    public static int tuya_device_id(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_device_id$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_local_key$ = down("tuya_local_key", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the local key, into *out */
    public static int tuya_local_key(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_local_key$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_host$ = down("tuya_host", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the host it connects to, into *out */
    public static int tuya_host(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_host$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_protocol$ = down("tuya_protocol", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the protocol version */
    public static int tuya_protocol(MemorySegment dev) {
        try {
            int r = (int) tuya_protocol$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_session$ = down("tuya_session", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the state of the session */
    public static int tuya_session(MemorySegment dev) {
        try {
            int r = (int) tuya_session$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_socket$ = down("tuya_socket", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the state of the socket */
    public static int tuya_socket(MemorySegment dev) {
        try {
            int r = (int) tuya_socket$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_errno$ = down("tuya_errno", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the status code of the handle's last failing call, TUYA_OK when it succeeded */
    public static int tuya_errno(MemorySegment dev) {
        try {
            int r = (int) tuya_errno$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Connection ----

    private static final MethodHandle tuya_connect$ = down("tuya_connect", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** connect to a host and port and negotiate the session */
    public static int tuya_connect(MemorySegment dev, String host, int port) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _host = str(ar, host);
            int r = (int) tuya_connect$.invokeExact(nn(dev), _host, port);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_connect_resume$ = down("tuya_connect_resume", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** carry on a non-blocking connect */
    public static int tuya_connect_resume(MemorySegment dev) {
        try {
            int r = (int) tuya_connect_resume$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_disconnect$ = down("tuya_disconnect", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** close the connection */
    public static void tuya_disconnect(MemorySegment dev) {
        try {
            tuya_disconnect$.invokeExact(nn(dev));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_reconnect$ = down("tuya_reconnect", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** reconnect to the same host, with a status code */
    public static int tuya_reconnect(MemorySegment dev) {
        try {
            int r = (int) tuya_reconnect$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_fd$ = down("tuya_fd", true, FunctionDescriptor.of(INTPTR, ADDRESS));

    /** the socket, for an event loop; -1 when not connected */
    public static long tuya_fd(MemorySegment dev) {
        try {
            long r = (long) tuya_fd$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Timing and retry ----

    private static final MethodHandle tuya_set_timeout$ = down("tuya_set_timeout", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** the deadline of a round trip, in milliseconds */
    public static int tuya_set_timeout(MemorySegment dev, int ms) {
        try {
            int r = (int) tuya_set_timeout$.invokeExact(nn(dev), ms);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_retry$ = down("tuya_set_retry", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT));

    /** how often, and how far apart, a failed exchange is retried */
    public static int tuya_set_retry(MemorySegment dev, int limit, int delay_ms) {
        try {
            int r = (int) tuya_set_retry$.invokeExact(nn(dev), limit, delay_ms);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_timeout$ = down("tuya_timeout", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the deadline of a round trip, in milliseconds */
    public static int tuya_timeout(MemorySegment dev) {
        try {
            int r = (int) tuya_timeout$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_retry_limit$ = down("tuya_retry_limit", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** how often a failed exchange is retried */
    public static int tuya_retry_limit(MemorySegment dev) {
        try {
            int r = (int) tuya_retry_limit$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_retry_delay$ = down("tuya_retry_delay", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the milliseconds between retries */
    public static int tuya_retry_delay(MemorySegment dev) {
        try {
            int r = (int) tuya_retry_delay$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_nonblocking$ = down("tuya_set_nonblocking", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** non-blocking mode on (1) or off (0) */
    public static int tuya_set_nonblocking(MemorySegment dev, int enable) {
        try {
            int r = (int) tuya_set_nonblocking$.invokeExact(nn(dev), enable);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- device22 ----

    private static final MethodHandle tuya_set_poll_dps$ = down("tuya_set_poll_dps", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** the data points a device22 status query asks for */
    public static int tuya_set_poll_dps(MemorySegment dev, int[] dps) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _dps = shorts(ar, dps);
            int r = (int) tuya_set_poll_dps$.invokeExact(nn(dev), _dps, dps.length);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_device22$ = down("tuya_set_device22", false, FunctionDescriptor.ofVoid(ADDRESS, ADDRESS));

    /** poll the data points named (device22 mode), or stop with NULL */
    public static void tuya_set_device22(MemorySegment dev, String null_dps_json) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _null_dps_json = str(ar, null_dps_json);
            tuya_set_device22$.invokeExact(nn(dev), _null_dps_json);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_is_device22$ = down("tuya_is_device22", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS));

    /** whether device22 mode is on */
    public static boolean tuya_is_device22(MemorySegment dev) {
        try {
            boolean r = (boolean) tuya_is_device22$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Data points ----

    private static final MethodHandle tuya_refresh$ = down("tuya_refresh", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** ask the device for its data points and keep them on the handle */
    public static int tuya_refresh(MemorySegment dev) {
        try {
            int r = (int) tuya_refresh$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_ping$ = down("tuya_ping", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** a heartbeat: whether the device answers */
    public static int tuya_ping(MemorySegment dev) {
        try {
            int r = (int) tuya_ping$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dp_count$ = down("tuya_dp_count", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** how many data points the handle holds */
    public static int tuya_dp_count(MemorySegment dev) {
        try {
            int r = (int) tuya_dp_count$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dp_index$ = down("tuya_dp_index", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT));

    /** the position of data point dp, or -1 */
    public static int tuya_dp_index(MemorySegment dev, int dp) {
        try {
            int r = (int) tuya_dp_index$.invokeExact(nn(dev), (short) dp);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dp_id_at$ = down("tuya_dp_id_at", false, FunctionDescriptor.of(JAVA_SHORT, ADDRESS, JAVA_INT));

    /** the id of the data point at position i */
    public static int tuya_dp_id_at(MemorySegment dev, int i) {
        try {
            short r = (short) tuya_dp_id_at$.invokeExact(nn(dev), i);
            return Short.toUnsignedInt(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dp_type_at$ = down("tuya_dp_type_at", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** the kind of the value at position i, enum tuya_value_type */
    public static int tuya_dp_type_at(MemorySegment dev, int i) {
        try {
            int r = (int) tuya_dp_type_at$.invokeExact(nn(dev), i);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dp_int_at$ = down("tuya_dp_int_at", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** the value at position i, a bool or int */
    public static int tuya_dp_int_at(MemorySegment dev, int i) {
        try {
            int r = (int) tuya_dp_int_at$.invokeExact(nn(dev), i);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dp_str_at$ = down("tuya_dp_str_at", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS));

    /** the value at position i as text, into *out */
    public static int tuya_dp_str_at(MemorySegment dev, int i, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_dp_str_at$.invokeExact(nn(dev), i, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_status_json$ = down("tuya_status_json", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the data points as the device sent them, JSON, into *out */
    public static int tuya_status_json(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_status_json$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Writing data points ----

    private static final MethodHandle tuya_write_begin$ = down("tuya_write_begin", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** open a batch of writes */
    public static int tuya_write_begin(MemorySegment dev) {
        try {
            int r = (int) tuya_write_begin$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_write_bool$ = down("tuya_write_bool", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, JAVA_INT));

    /** add a bool (0 or 1) to the batch */
    public static int tuya_write_bool(MemorySegment dev, int dp, int value) {
        try {
            int r = (int) tuya_write_bool$.invokeExact(nn(dev), (short) dp, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_write_int$ = down("tuya_write_int", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, JAVA_INT));

    /** add an integer to the batch */
    public static int tuya_write_int(MemorySegment dev, int dp, int value) {
        try {
            int r = (int) tuya_write_int$.invokeExact(nn(dev), (short) dp, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_write_str$ = down("tuya_write_str", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, ADDRESS));

    /** add a string to the batch */
    public static int tuya_write_str(MemorySegment dev, int dp, String value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _value = str(ar, value);
            int r = (int) tuya_write_str$.invokeExact(nn(dev), (short) dp, _value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_write_number$ = down("tuya_write_number", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, ADDRESS));

    /** add a number, given as text, to the batch */
    public static int tuya_write_number(MemorySegment dev, int dp, String text) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _text = str(ar, text);
            int r = (int) tuya_write_number$.invokeExact(nn(dev), (short) dp, _text);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_write_commit$ = down("tuya_write_commit", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** send the batch in one frame and keep the answer */
    public static int tuya_write_commit(MemorySegment dev) {
        try {
            int r = (int) tuya_write_commit$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_write_abort$ = down("tuya_write_abort", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** drop the batch */
    public static void tuya_write_abort(MemorySegment dev) {
        try {
            tuya_write_abort$.invokeExact(nn(dev));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_bool$ = down("tuya_set_bool", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, JAVA_INT));

    /** write one bool (0 or 1) */
    public static int tuya_set_bool(MemorySegment dev, int dp, int value) {
        try {
            int r = (int) tuya_set_bool$.invokeExact(nn(dev), (short) dp, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_int$ = down("tuya_set_int", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, JAVA_INT));

    /** write one integer */
    public static int tuya_set_int(MemorySegment dev, int dp, int value) {
        try {
            int r = (int) tuya_set_int$.invokeExact(nn(dev), (short) dp, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_str$ = down("tuya_set_str", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, ADDRESS));

    /** write one string */
    public static int tuya_set_str(MemorySegment dev, int dp, String value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _value = str(ar, value);
            int r = (int) tuya_set_str$.invokeExact(nn(dev), (short) dp, _value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_number$ = down("tuya_set_number", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, ADDRESS));

    /** write one number, given as text */
    public static int tuya_set_number(MemorySegment dev, int dp, String text) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _text = str(ar, text);
            int r = (int) tuya_set_number$.invokeExact(nn(dev), (short) dp, _text);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Raw frames ----

    private static final MethodHandle tuya_frame_build$ = down("tuya_frame_build", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** an encrypted frame for a command, into the caller's buffer */
    public static int tuya_frame_build(MemorySegment dev, int cmd, String payload, byte[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _payload = str(ar, payload);
            MemorySegment _out = ar.allocate(Math.max(out.length, 1));
            int r = (int) tuya_frame_build$.invokeExact(nn(dev), cmd, _payload, _out, out.length);
            MemorySegment.copy(_out, JAVA_BYTE, 0, out, 0, (int) Math.min(out.length, _out.byteSize()));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_frame_decode$ = down("tuya_frame_decode", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** decrypt a received frame and keep its data points */
    public static int tuya_frame_decode(MemorySegment dev, byte[] in) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _in = bytes(ar, in);
            int r = (int) tuya_frame_decode$.invokeExact(nn(dev), _in, (in == null ? 0 : in.length));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_send$ = down("tuya_send", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** send bytes as they are */
    public static int tuya_send(MemorySegment dev, byte[] buf) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = bytes(ar, buf);
            int r = (int) tuya_send$.invokeExact(nn(dev), _buf, (buf == null ? 0 : buf.length));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_recv$ = down("tuya_recv", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** receive what bytes there are */
    public static int tuya_recv(MemorySegment dev, byte[] buf) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = ar.allocate(Math.max(buf.length, 1));
            int r = (int) tuya_recv$.invokeExact(nn(dev), _buf, buf.length);
            MemorySegment.copy(_buf, JAVA_BYTE, 0, buf, 0, (int) Math.min(buf.length, _buf.byteSize()));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_recv_frame$ = down("tuya_recv_frame", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT));

    /** receive one whole frame */
    public static int tuya_recv_frame(MemorySegment dev, byte[] buf, int minsize) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = ar.allocate(Math.max(buf.length, 1));
            int r = (int) tuya_recv_frame$.invokeExact(nn(dev), _buf, buf.length, minsize);
            MemorySegment.copy(_buf, JAVA_BYTE, 0, buf, 0, (int) Math.min(buf.length, _buf.byteSize()));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_readable$ = down("tuya_readable", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** 1 when a receive would not wait */
    public static int tuya_readable(MemorySegment dev) {
        try {
            int r = (int) tuya_readable$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_writable$ = down("tuya_writable", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** 1 when a send would not wait */
    public static int tuya_writable(MemorySegment dev) {
        try {
            int r = (int) tuya_writable$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_trace$ = down("tuya_set_trace", false, FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS));

    /** a function told of every frame, for debugging */
    public static void tuya_set_trace(MemorySegment dev, TraceFn cb, MemorySegment ctx) {
        try {
            Arena _cbA = cb == null ? null : Arena.ofShared();
            MemorySegment _cb = _tuya_trace_fn(cb, _cbA);
            tuya_set_trace$.invokeExact(nn(dev), _cb, nn(ctx));
            keep("tuya_set_trace", dev, _cbA);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- The handshake, step by step ----

    private static final MethodHandle tuya_connect_tcp$ = down("tuya_connect_tcp", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** connect to a host and port without the handshake */
    public static int tuya_connect_tcp(MemorySegment dev, String host, int port) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _host = str(ar, host);
            int r = (int) tuya_connect_tcp$.invokeExact(nn(dev), _host, port);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_session_begin$ = down("tuya_session_begin", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** send the handshake's opening frame */
    public static int tuya_session_begin(MemorySegment dev) {
        try {
            int r = (int) tuya_session_begin$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_session_end$ = down("tuya_session_end", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** check the device's answer and send the closing frame */
    public static int tuya_session_end(MemorySegment dev, byte[] in) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _in = bytes(ar, in);
            int r = (int) tuya_session_end$.invokeExact(nn(dev), _in, (in == null ? 0 : in.length));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Configuration files ----

    private static final MethodHandle tuya_conf_load$ = down("tuya_conf_load", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
    public static int tuya_conf_load(String path, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _path = str(ar, path);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_conf_load$.invokeExact(_path, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_load_tinytuya$ = down("tuya_conf_load_tinytuya", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
    public static int tuya_conf_load_tinytuya(String path, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _path = str(ar, path);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_conf_load_tinytuya$.invokeExact(_path, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_error$ = down("tuya_conf_error", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** why the file was not read: the code, and the words into *out */
    public static int tuya_conf_error(MemorySegment conf, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_conf_error$.invokeExact(nn(conf), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_get$ = down("tuya_conf_get", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** the value of KEY in [TABLE], into *out */
    public static int tuya_conf_get(MemorySegment conf, String table, String key, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _table = str(ar, table);
            MemorySegment _key = str(ar, key);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_conf_get$.invokeExact(nn(conf), _table, _key, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_set$ = down("tuya_conf_set", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
    public static int tuya_conf_set(String path, String table, String key, String value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _path = str(ar, path);
            MemorySegment _table = str(ar, table);
            MemorySegment _key = str(ar, key);
            MemorySegment _value = str(ar, value);
            int r = (int) tuya_conf_set$.invokeExact(_path, _table, _key, _value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_free$ = down("tuya_conf_free", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** free the handle */
    public static void tuya_conf_free(MemorySegment conf) {
        try {
            tuya_conf_free$.invokeExact(nn(conf));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Models and entities ----

    private static final MethodHandle tuya_model_count$ = down("tuya_model_count", false, FunctionDescriptor.of(JAVA_INT));

    /** how many models there are */
    public static int tuya_model_count() {
        try {
            int r = (int) tuya_model_count$.invokeExact();
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_model_at$ = down("tuya_model_at", false, FunctionDescriptor.of(JAVA_INT, JAVA_INT, ADDRESS));

    /** the stem of the Ith model (0 up, in the order of the stems), into *out */
    public static int tuya_model_at(int i, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_model_at$.invokeExact(i, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_model_for_product$ = down("tuya_model_for_product", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS));

    /** the stem of the Ith model that lists the product id (run-time models first), into *out */
    public static int tuya_model_for_product(String product_id, int i, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _product_id = str(ar, product_id);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_model_for_product$.invokeExact(_product_id, i, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_model_info$ = down("tuya_model_info", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** a fact about the model of STEM, into *out */
    public static int tuya_model_info(String stem, String key, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _stem = str(ar, stem);
            MemorySegment _key = str(ar, key);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_model_info$.invokeExact(_stem, _key, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_model_load$ = down("tuya_model_load", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** load the models of a .device file, or of every one in a directory, over those held: how many */
    public static int tuya_model_load(String path) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _path = str(ar, path);
            int r = (int) tuya_model_load$.invokeExact(_path);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_model_error$ = down("tuya_model_error", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
    public static int tuya_model_error(MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_model_error$.invokeExact(_out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_model$ = down("tuya_set_model", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** set a device's model, by stem or product id */
    public static int tuya_set_model(MemorySegment dev, String stem_or_product) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _stem_or_product = str(ar, stem_or_product);
            int r = (int) tuya_set_model$.invokeExact(nn(dev), _stem_or_product);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_match_model$ = down("tuya_match_model", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** the stem of the model a product id would get on this device, into *out */
    public static int tuya_match_model(MemorySegment dev, String product_id, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _product_id = str(ar, product_id);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_match_model$.invokeExact(nn(dev), _product_id, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_device_model$ = down("tuya_device_model", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the stem of a device's model, into *out */
    public static int tuya_device_model(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_device_model$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_entity_count$ = down("tuya_entity_count", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** how many entities a device's model has */
    public static int tuya_entity_count(MemorySegment dev) {
        try {
            int r = (int) tuya_entity_count$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_entity_at$ = down("tuya_entity_at", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS));

    /** the key of the Ith entity, into *out */
    public static int tuya_entity_at(MemorySegment dev, int i, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_entity_at$.invokeExact(nn(dev), i, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_entity_info$ = down("tuya_entity_info", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a fact about an entity, into *out */
    public static int tuya_entity_info(MemorySegment dev, String ent, String key, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _key = str(ar, key);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_entity_info$.invokeExact(nn(dev), _ent, _key, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_count$ = down("tuya_prop_count", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** how many properties an entity has */
    public static int tuya_prop_count(MemorySegment dev, String ent) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            int r = (int) tuya_prop_count$.invokeExact(nn(dev), _ent);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_at$ = down("tuya_prop_at", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS));

    /** the name of the Ith property of an entity, into *out */
    public static int tuya_prop_at(MemorySegment dev, String ent, int i, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_prop_at$.invokeExact(nn(dev), _ent, i, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_info$ = down("tuya_prop_info", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a fact about a property, into *out */
    public static int tuya_prop_info(MemorySegment dev, String ent, String prop, String key, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            MemorySegment _key = str(ar, key);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_prop_info$.invokeExact(nn(dev), _ent, _prop, _key, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get$ = down("tuya_get", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** the value of a property, into *out */
    public static int tuya_get(MemorySegment dev, String ent, String prop, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_get$.invokeExact(nn(dev), _ent, _prop, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set$ = down("tuya_set", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** set a property to a value, by the rules of the model */
    public static int tuya_set(MemorySegment dev, String ent, String prop, String value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            MemorySegment _value = str(ar, value);
            int r = (int) tuya_set$.invokeExact(nn(dev), _ent, _prop, _value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_preview$ = down("tuya_set_preview", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** the ID=JSON lines tuya_set would write, into *out; writes nothing */
    public static int tuya_set_preview(MemorySegment dev, String ent, String prop, String value, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            MemorySegment _value = str(ar, value);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_set_preview$.invokeExact(nn(dev), _ent, _prop, _value, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_entity_error$ = down("tuya_entity_error", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** why the last entity call failed, into *out */
    public static int tuya_entity_error(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_entity_error$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_has_value$ = down("tuya_prop_has_value", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** TUYA_OK when a property has a value now */
    public static int tuya_prop_has_value(MemorySegment dev, String ent, String prop) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            int r = (int) tuya_prop_has_value$.invokeExact(nn(dev), _ent, _prop);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_int$ = down("tuya_prop_int", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** a property's value as an int (0 when it has none) */
    public static int tuya_prop_int(MemorySegment dev, String ent, String prop) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            int r = (int) tuya_prop_int$.invokeExact(nn(dev), _ent, _prop);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_float$ = down("tuya_prop_float", false, FunctionDescriptor.of(JAVA_DOUBLE, ADDRESS, ADDRESS, ADDRESS));

    /** a property's value as a double (0 when it has none) */
    public static double tuya_prop_float(MemorySegment dev, String ent, String prop) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            double r = (double) tuya_prop_float$.invokeExact(nn(dev), _ent, _prop);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_bool$ = down("tuya_prop_bool", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** a property's value as 0 or 1 (0 when it has none) */
    public static int tuya_prop_bool(MemorySegment dev, String ent, String prop) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            int r = (int) tuya_prop_bool$.invokeExact(nn(dev), _ent, _prop);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_set_int$ = down("tuya_prop_set_int", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT));

    /** set a property to an int, by the rules of the model */
    public static int tuya_prop_set_int(MemorySegment dev, String ent, String prop, int value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            int r = (int) tuya_prop_set_int$.invokeExact(nn(dev), _ent, _prop, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_set_float$ = down("tuya_prop_set_float", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_DOUBLE));

    /** set a property to a double, by the rules of the model */
    public static int tuya_prop_set_float(MemorySegment dev, String ent, String prop, double value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            int r = (int) tuya_prop_set_float$.invokeExact(nn(dev), _ent, _prop, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_prop_set_bool$ = down("tuya_prop_set_bool", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT));

    /** set a property to 0 or 1, by the rules of the model */
    public static int tuya_prop_set_bool(MemorySegment dev, String ent, String prop, int value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _ent = str(ar, ent);
            MemorySegment _prop = str(ar, prop);
            int r = (int) tuya_prop_set_bool$.invokeExact(nn(dev), _ent, _prop, value);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Device classes ----

    private static final MethodHandle tuya_obj_open$ = down("tuya_obj_open", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
    public static int tuya_obj_open(MemorySegment dev, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_obj_open$.invokeExact(nn(dev), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_obj_free$ = down("tuya_obj_free", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** free the handle */
    public static void tuya_obj_free(MemorySegment o) {
        try {
            tuya_obj_free$.invokeExact(nn(o));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_obj_role_dp$ = down("tuya_obj_role_dp", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** obj role dp (seatuya_class(3)) */
    public static int tuya_obj_role_dp(MemorySegment o, String role) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _role = str(ar, role);
            int r = (int) tuya_obj_role_dp$.invokeExact(nn(o), _role);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_obj_has_role$ = down("tuya_obj_has_role", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** obj has role (seatuya_class(3)) */
    public static int tuya_obj_has_role(MemorySegment o, String role) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _role = str(ar, role);
            int r = (int) tuya_obj_has_role$.invokeExact(nn(o), _role);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_is$ = down("tuya_is", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** is (seatuya_class(3)) */
    public static int tuya_is(MemorySegment o, String stem) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _stem = str(ar, stem);
            int r = (int) tuya_is$.invokeExact(nn(o), _stem);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_obj_get_num$ = down("tuya_obj_get_num", false, FunctionDescriptor.of(JAVA_DOUBLE, ADDRESS, ADDRESS));

    /** obj get num (seatuya_class(3)) */
    public static double tuya_obj_get_num(MemorySegment o, String role) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _role = str(ar, role);
            double r = (double) tuya_obj_get_num$.invokeExact(nn(o), _role);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_obj_get_bool$ = down("tuya_obj_get_bool", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** obj get bool (seatuya_class(3)) */
    public static int tuya_obj_get_bool(MemorySegment o, String role) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _role = str(ar, role);
            int r = (int) tuya_obj_get_bool$.invokeExact(nn(o), _role);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_switchable_on$ = down("tuya_switchable_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** switchable on (seatuya_class(3)) */
    public static int tuya_switchable_on(MemorySegment o) {
        try {
            int r = (int) tuya_switchable_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_switchable_off$ = down("tuya_switchable_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** switchable off (seatuya_class(3)) */
    public static int tuya_switchable_off(MemorySegment o) {
        try {
            int r = (int) tuya_switchable_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_switchable_toggle$ = down("tuya_switchable_toggle", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** switchable toggle (seatuya_class(3)) */
    public static int tuya_switchable_toggle(MemorySegment o) {
        try {
            int r = (int) tuya_switchable_toggle$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_switchable_is_on$ = down("tuya_switchable_is_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** switchable is on (seatuya_class(3)) */
    public static int tuya_switchable_is_on(MemorySegment o) {
        try {
            int r = (int) tuya_switchable_is_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dimmable_set_percent$ = down("tuya_dimmable_set_percent", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** dimmable set percent (seatuya_class(3)) */
    public static int tuya_dimmable_set_percent(MemorySegment o, int pct) {
        try {
            int r = (int) tuya_dimmable_set_percent$.invokeExact(nn(o), pct);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_dimmable_get_percent$ = down("tuya_dimmable_get_percent", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** dimmable get percent (seatuya_class(3)) */
    public static int tuya_dimmable_get_percent(MemorySegment o) {
        try {
            int r = (int) tuya_dimmable_get_percent$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_mode_set$ = down("tuya_mode_set", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** mode set (seatuya_class(3)) */
    public static int tuya_mode_set(MemorySegment o, String role, String mode) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _role = str(ar, role);
            MemorySegment _mode = str(ar, mode);
            int r = (int) tuya_mode_set$.invokeExact(nn(o), _role, _mode);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_climate_set_temp$ = down("tuya_climate_set_temp", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_DOUBLE));

    /** climate set temp (seatuya_class(3)) */
    public static int tuya_climate_set_temp(MemorySegment o, double celsius) {
        try {
            int r = (int) tuya_climate_set_temp$.invokeExact(nn(o), celsius);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_climate_get_temp$ = down("tuya_climate_get_temp", false, FunctionDescriptor.of(JAVA_DOUBLE, ADDRESS));

    /** climate get temp (seatuya_class(3)) */
    public static double tuya_climate_get_temp(MemorySegment o) {
        try {
            double r = (double) tuya_climate_get_temp$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_climate_set_mode$ = down("tuya_climate_set_mode", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** climate set mode (seatuya_class(3)) */
    public static int tuya_climate_set_mode(MemorySegment o, String mode) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _mode = str(ar, mode);
            int r = (int) tuya_climate_set_mode$.invokeExact(nn(o), _mode);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_climate_set_preset$ = down("tuya_climate_set_preset", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** climate set preset (seatuya_class(3)) */
    public static int tuya_climate_set_preset(MemorySegment o, String preset) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _preset = str(ar, preset);
            int r = (int) tuya_climate_set_preset$.invokeExact(nn(o), _preset);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_bulb_on$ = down("tuya_bulb_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** bulb on (seatuya_class(3)) */
    public static int tuya_bulb_on(MemorySegment o) {
        try {
            int r = (int) tuya_bulb_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_bulb_off$ = down("tuya_bulb_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** bulb off (seatuya_class(3)) */
    public static int tuya_bulb_off(MemorySegment o) {
        try {
            int r = (int) tuya_bulb_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_bulb_set_brightness$ = down("tuya_bulb_set_brightness", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** bulb set brightness (seatuya_class(3)) */
    public static int tuya_bulb_set_brightness(MemorySegment o, int pct) {
        try {
            int r = (int) tuya_bulb_set_brightness$.invokeExact(nn(o), pct);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_bulb_set_color_temp$ = down("tuya_bulb_set_color_temp", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** bulb set color temp (seatuya_class(3)) */
    public static int tuya_bulb_set_color_temp(MemorySegment o, int pct) {
        try {
            int r = (int) tuya_bulb_set_color_temp$.invokeExact(nn(o), pct);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_outlet_on$ = down("tuya_outlet_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** outlet on (seatuya_class(3)) */
    public static int tuya_outlet_on(MemorySegment o) {
        try {
            int r = (int) tuya_outlet_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_outlet_off$ = down("tuya_outlet_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** outlet off (seatuya_class(3)) */
    public static int tuya_outlet_off(MemorySegment o) {
        try {
            int r = (int) tuya_outlet_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_outlet_power_w$ = down("tuya_outlet_power_w", false, FunctionDescriptor.of(JAVA_DOUBLE, ADDRESS));

    /** outlet power w (seatuya_class(3)) */
    public static double tuya_outlet_power_w(MemorySegment o) {
        try {
            double r = (double) tuya_outlet_power_w$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_outlet_energy_kwh$ = down("tuya_outlet_energy_kwh", false, FunctionDescriptor.of(JAVA_DOUBLE, ADDRESS));

    /** outlet energy kwh (seatuya_class(3)) */
    public static double tuya_outlet_energy_kwh(MemorySegment o) {
        try {
            double r = (double) tuya_outlet_energy_kwh$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cover_open$ = down("tuya_cover_open", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** cover open (seatuya_class(3)) */
    public static int tuya_cover_open(MemorySegment o) {
        try {
            int r = (int) tuya_cover_open$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cover_close$ = down("tuya_cover_close", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** cover close (seatuya_class(3)) */
    public static int tuya_cover_close(MemorySegment o) {
        try {
            int r = (int) tuya_cover_close$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cover_stop$ = down("tuya_cover_stop", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** cover stop (seatuya_class(3)) */
    public static int tuya_cover_stop(MemorySegment o) {
        try {
            int r = (int) tuya_cover_stop$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cover_set_position$ = down("tuya_cover_set_position", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** cover set position (seatuya_class(3)) */
    public static int tuya_cover_set_position(MemorySegment o, int pct) {
        try {
            int r = (int) tuya_cover_set_position$.invokeExact(nn(o), pct);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cover_get_position$ = down("tuya_cover_get_position", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** cover get position (seatuya_class(3)) */
    public static int tuya_cover_get_position(MemorySegment o) {
        try {
            int r = (int) tuya_cover_get_position$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_fan_on$ = down("tuya_fan_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** fan on (seatuya_class(3)) */
    public static int tuya_fan_on(MemorySegment o) {
        try {
            int r = (int) tuya_fan_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_fan_off$ = down("tuya_fan_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** fan off (seatuya_class(3)) */
    public static int tuya_fan_off(MemorySegment o) {
        try {
            int r = (int) tuya_fan_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_fan_set_speed$ = down("tuya_fan_set_speed", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** fan set speed (seatuya_class(3)) */
    public static int tuya_fan_set_speed(MemorySegment o, int pct) {
        try {
            int r = (int) tuya_fan_set_speed$.invokeExact(nn(o), pct);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_fan_set_preset$ = down("tuya_fan_set_preset", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** fan set preset (seatuya_class(3)) */
    public static int tuya_fan_set_preset(MemorySegment o, String preset) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _preset = str(ar, preset);
            int r = (int) tuya_fan_set_preset$.invokeExact(nn(o), _preset);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_humidifier_on$ = down("tuya_humidifier_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** humidifier on (seatuya_class(3)) */
    public static int tuya_humidifier_on(MemorySegment o) {
        try {
            int r = (int) tuya_humidifier_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_humidifier_off$ = down("tuya_humidifier_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** humidifier off (seatuya_class(3)) */
    public static int tuya_humidifier_off(MemorySegment o) {
        try {
            int r = (int) tuya_humidifier_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_humidifier_set_target$ = down("tuya_humidifier_set_target", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** humidifier set target (seatuya_class(3)) */
    public static int tuya_humidifier_set_target(MemorySegment o, int rh) {
        try {
            int r = (int) tuya_humidifier_set_target$.invokeExact(nn(o), rh);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_humidifier_set_mode$ = down("tuya_humidifier_set_mode", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** humidifier set mode (seatuya_class(3)) */
    public static int tuya_humidifier_set_mode(MemorySegment o, String mode) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _mode = str(ar, mode);
            int r = (int) tuya_humidifier_set_mode$.invokeExact(nn(o), _mode);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_vacuum_start$ = down("tuya_vacuum_start", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** vacuum start (seatuya_class(3)) */
    public static int tuya_vacuum_start(MemorySegment o) {
        try {
            int r = (int) tuya_vacuum_start$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_vacuum_stop$ = down("tuya_vacuum_stop", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** vacuum stop (seatuya_class(3)) */
    public static int tuya_vacuum_stop(MemorySegment o) {
        try {
            int r = (int) tuya_vacuum_stop$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_vacuum_return_to_base$ = down("tuya_vacuum_return_to_base", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** vacuum return to base (seatuya_class(3)) */
    public static int tuya_vacuum_return_to_base(MemorySegment o) {
        try {
            int r = (int) tuya_vacuum_return_to_base$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_lock_unlock$ = down("tuya_lock_unlock", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** lock unlock (seatuya_class(3)) */
    public static int tuya_lock_unlock(MemorySegment o) {
        try {
            int r = (int) tuya_lock_unlock$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_lock_is_locked$ = down("tuya_lock_is_locked", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** lock is locked (seatuya_class(3)) */
    public static int tuya_lock_is_locked(MemorySegment o) {
        try {
            int r = (int) tuya_lock_is_locked$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_water_heater_on$ = down("tuya_water_heater_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** water heater on (seatuya_class(3)) */
    public static int tuya_water_heater_on(MemorySegment o) {
        try {
            int r = (int) tuya_water_heater_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_water_heater_off$ = down("tuya_water_heater_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** water heater off (seatuya_class(3)) */
    public static int tuya_water_heater_off(MemorySegment o) {
        try {
            int r = (int) tuya_water_heater_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_water_heater_set_temp$ = down("tuya_water_heater_set_temp", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_DOUBLE));

    /** water heater set temp (seatuya_class(3)) */
    public static int tuya_water_heater_set_temp(MemorySegment o, double celsius) {
        try {
            int r = (int) tuya_water_heater_set_temp$.invokeExact(nn(o), celsius);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_water_heater_get_temp$ = down("tuya_water_heater_get_temp", false, FunctionDescriptor.of(JAVA_DOUBLE, ADDRESS));

    /** water heater get temp (seatuya_class(3)) */
    public static double tuya_water_heater_get_temp(MemorySegment o) {
        try {
            double r = (double) tuya_water_heater_get_temp$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_valve_open$ = down("tuya_valve_open", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** valve open (seatuya_class(3)) */
    public static int tuya_valve_open(MemorySegment o) {
        try {
            int r = (int) tuya_valve_open$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_valve_close$ = down("tuya_valve_close", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** valve close (seatuya_class(3)) */
    public static int tuya_valve_close(MemorySegment o) {
        try {
            int r = (int) tuya_valve_close$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_siren_on$ = down("tuya_siren_on", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** siren on (seatuya_class(3)) */
    public static int tuya_siren_on(MemorySegment o) {
        try {
            int r = (int) tuya_siren_on$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_siren_off$ = down("tuya_siren_off", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** siren off (seatuya_class(3)) */
    public static int tuya_siren_off(MemorySegment o) {
        try {
            int r = (int) tuya_siren_off$.invokeExact(nn(o));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_siren_set_volume$ = down("tuya_siren_set_volume", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** siren set volume (seatuya_class(3)) */
    public static int tuya_siren_set_volume(MemorySegment o, int pct) {
        try {
            int r = (int) tuya_siren_set_volume$.invokeExact(nn(o), pct);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_siren_set_tone$ = down("tuya_siren_set_tone", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** siren set tone (seatuya_class(3)) */
    public static int tuya_siren_set_tone(MemorySegment o, String tone) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _tone = str(ar, tone);
            int r = (int) tuya_siren_set_tone$.invokeExact(nn(o), _tone);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- The Tuya cloud ----

    private static final MethodHandle tuya_cloud_new$ = down("tuya_cloud_new", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a client of the Tuya cloud's OpenAPI, a handle into *out */
    public static int tuya_cloud_new(String region, String key, String secret, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _region = str(ar, region);
            MemorySegment _key = str(ar, key);
            MemorySegment _secret = str(ar, secret);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_cloud_new$.invokeExact(_region, _key, _secret, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_free$ = down("tuya_cloud_free", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** free the handle */
    public static void tuya_cloud_free(MemorySegment c) {
        try {
            tuya_cloud_free$.invokeExact(nn(c));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_use_https$ = down("tuya_cloud_use_https", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** use the HTTPS transport of libseatuya_cloud */
    public static int tuya_cloud_use_https(MemorySegment c) {
        try {
            int r = (int) tuya_cloud_use_https$.invokeExact(nn(c));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_call$ = down("tuya_cloud_call", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a signed call of the OpenAPI, the result as JSON into *out */
    public static int tuya_cloud_call(MemorySegment c, String method, String path, String body, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _method = str(ar, method);
            MemorySegment _path = str(ar, path);
            MemorySegment _body = str(ar, body);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_cloud_call$.invokeExact(nn(c), _method, _path, _body, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_device_info$ = down("tuya_cloud_device_info", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a fact of a device (local_key, name, ...) into *out */
    public static int tuya_cloud_device_info(MemorySegment c, String device_id, String key, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _key = str(ar, key);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_cloud_device_info$.invokeExact(nn(c), _device_id, _key, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_devices$ = down("tuya_cloud_devices", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the devices of the account of a device: how many, or a negative code */
    public static int tuya_cloud_devices(MemorySegment c, String device_id) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            int r = (int) tuya_cloud_devices$.invokeExact(nn(c), _device_id);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_device_at$ = down("tuya_cloud_device_at", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS, ADDRESS));

    /** a fact of the I-th device listed by tuya_cloud_devices into *out */
    public static int tuya_cloud_device_at(MemorySegment c, int i, String key, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _key = str(ar, key);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_cloud_device_at$.invokeExact(nn(c), i, _key, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_thing_model$ = down("tuya_cloud_thing_model", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** a device's thing model, as JSON text into *out */
    public static int tuya_cloud_thing_model(MemorySegment c, String device_id, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_cloud_thing_model$.invokeExact(nn(c), _device_id, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_thing2dev$ = down("tuya_thing2dev", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a thing model to the text of a .device file into *out */
    public static int tuya_thing2dev(MemorySegment c, String model_json, String product_id, String product_name, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _model_json = str(ar, model_json);
            MemorySegment _product_id = str(ar, product_id);
            MemorySegment _product_name = str(ar, product_name);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_thing2dev$.invokeExact(nn(c), _model_json, _product_id, _product_name, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_cloud_error$ = down("tuya_cloud_error", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** why the last call failed: the code, and the words into *out */
    public static int tuya_cloud_error(MemorySegment c, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_cloud_error$.invokeExact(nn(c), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_make$ = down("tuya_report_make", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));

    /** make the report of a device product, the text of its .device into *out */
    public static int tuya_report_make(MemorySegment c, String device_id, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_report_make$.invokeExact(nn(c), _device_id, _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_install$ = down("tuya_report_install", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** write the report made where tuya_model_load finds it, the path into *out */
    public static int tuya_report_install(MemorySegment c, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_report_install$.invokeExact(nn(c), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_state$ = down("tuya_report_state", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
    public static int tuya_report_state(MemorySegment c, String product_id) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _product_id = str(ar, product_id);
            int r = (int) tuya_report_state$.invokeExact(nn(c), _product_id);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_answer$ = down("tuya_report_answer", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** record the user's answer (1 yes, 0 no) for the report last made */
    public static int tuya_report_answer(MemorySegment c, int yes) {
        try {
            int r = (int) tuya_report_answer$.invokeExact(nn(c), yes);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_send$ = down("tuya_report_send", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** send the kept report of a product after a yes */
    public static int tuya_report_send(MemorySegment c, String product_id) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _product_id = str(ar, product_id);
            int r = (int) tuya_report_send$.invokeExact(nn(c), _product_id);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_set_url$ = down("tuya_report_set_url", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
    public static int tuya_report_set_url(MemorySegment c, String url) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _url = str(ar, url);
            int r = (int) tuya_report_set_url$.invokeExact(nn(c), _url);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_report_url$ = down("tuya_report_url", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));

    /** the address reports go to, into *out (empty when there is none) */
    public static int tuya_report_url(MemorySegment c, MemorySegment[] out) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_report_url$.invokeExact(nn(c), _out);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }
}
