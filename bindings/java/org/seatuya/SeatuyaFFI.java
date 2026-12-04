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
            return SymbolLookup.libraryLookup("libseatuya.so.0", Arena.global());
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

    private static final MethodHandle tuya_free_string$ = down("tuya_free_string", false,
        FunctionDescriptor.ofVoid(ADDRESS));

    /** a string the caller frees: copied, then freed */
    private static String take(MemorySegment p) throws Throwable {
        if (ptr(p) == null)
            return null;
        String s = p.reinterpret(Long.MAX_VALUE).getString(0);
        tuya_free_string$.invokeExact(p);
        return s;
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
        ERR_AGAIN(-13);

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

    public static final int TUYA_RECOMMENDED_BUFSIZE = 1024;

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

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Lifecycle ----

    private static final MethodHandle tuya_create$ = down("tuya_create", false, FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** a handle for a device, connected and its session negotiated
     * @deprecated use tuya_open. */
    @Deprecated
    public static MemorySegment tuya_create(String device_id, String address, String local_key, String version) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _address = str(ar, address);
            MemorySegment _local_key = str(ar, local_key);
            MemorySegment _version = str(ar, version);
            MemorySegment r = (MemorySegment) tuya_create$.invokeExact(_device_id, _address, _local_key, _version);
            return ptr(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_alloc$ = down("tuya_alloc", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** a handle for a device that speaks VERSION, not connected
     * @deprecated use tuya_new. */
    @Deprecated
    public static MemorySegment tuya_alloc(String version) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _version = str(ar, version);
            MemorySegment r = (MemorySegment) tuya_alloc$.invokeExact(_version);
            return ptr(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_destroy$ = down("tuya_destroy", false, FunctionDescriptor.ofVoid(ADDRESS));

    /** disconnect and free the handle
     * @deprecated use tuya_free. */
    @Deprecated
    public static void tuya_destroy(MemorySegment dev) {
        try {
            tuya_destroy$.invokeExact(nn(dev));
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Credentials ----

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

    private static final MethodHandle tuya_get_device_id$ = down("tuya_get_device_id", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the device id set
     * @deprecated use tuya_device_id. */
    @Deprecated
    public static String tuya_get_device_id(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_get_device_id$.invokeExact(nn(dev));
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_local_key$ = down("tuya_get_local_key", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the local key set
     * @deprecated use tuya_local_key. */
    @Deprecated
    public static String tuya_get_local_key(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_get_local_key$.invokeExact(nn(dev));
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_ip$ = down("tuya_get_ip", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the address connected to
     * @deprecated use tuya_host. */
    @Deprecated
    public static String tuya_get_ip(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_get_ip$.invokeExact(nn(dev));
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Connection ----

    private static final MethodHandle tuya_connect$ = down("tuya_connect", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS, ADDRESS));

    /** connect to the device at HOSTNAME, port 6668
     * @deprecated use tuya_connect_port. */
    @Deprecated
    public static boolean tuya_connect(MemorySegment dev, String hostname) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _hostname = str(ar, hostname);
            boolean r = (boolean) tuya_connect$.invokeExact(nn(dev), _hostname);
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

    private static final MethodHandle tuya_is_connected$ = down("tuya_is_connected", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS));

    /** whether it is connected
     * @deprecated use tuya_fd, -1 when not connected. */
    @Deprecated
    public static boolean tuya_is_connected(MemorySegment dev) {
        try {
            boolean r = (boolean) tuya_is_connected$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_reconnect$ = down("tuya_reconnect", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS));

    /** connect again, and negotiate the session again in 3.4 and 3.5
     * @deprecated use tuya_reconnect_rc. */
    @Deprecated
    public static boolean tuya_reconnect(MemorySegment dev) {
        try {
            boolean r = (boolean) tuya_reconnect$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_retry_limit$ = down("tuya_set_retry_limit", false, FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT));

    /** how many times a round trip retries
     * @deprecated use tuya_set_retry. */
    @Deprecated
    public static void tuya_set_retry_limit(MemorySegment dev, int limit) {
        try {
            tuya_set_retry_limit$.invokeExact(nn(dev), limit);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_retry_delay$ = down("tuya_set_retry_delay", false, FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT));

    /** the milliseconds between retries
     * @deprecated use tuya_set_retry. */
    @Deprecated
    public static void tuya_set_retry_delay(MemorySegment dev, int delay_ms) {
        try {
            tuya_set_retry_delay$.invokeExact(nn(dev), delay_ms);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_retry_limit$ = down("tuya_get_retry_limit", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** how many times a round trip retries
     * @deprecated use tuya_retry_limit. */
    @Deprecated
    public static int tuya_get_retry_limit(MemorySegment dev) {
        try {
            int r = (int) tuya_get_retry_limit$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_retry_delay$ = down("tuya_get_retry_delay", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the milliseconds between retries
     * @deprecated use tuya_retry_delay. */
    @Deprecated
    public static int tuya_get_retry_delay(MemorySegment dev) {
        try {
            int r = (int) tuya_get_retry_delay$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Session negotiation (required for protocol 3.4+) ----

    private static final MethodHandle tuya_negotiate_session$ = down("tuya_negotiate_session", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS, ADDRESS));

    /** negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
     * @deprecated tuya_connect_port negotiates. */
    @Deprecated
    public static boolean tuya_negotiate_session(MemorySegment dev, String local_key) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _local_key = str(ar, local_key);
            boolean r = (boolean) tuya_negotiate_session$.invokeExact(nn(dev), _local_key);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_negotiate_session_start$ = down("tuya_negotiate_session_start", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS, ADDRESS));

    /** send the first message of the negotiation
     * @deprecated tuya_connect_port negotiates. */
    @Deprecated
    public static boolean tuya_negotiate_session_start(MemorySegment dev, String local_key) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _local_key = str(ar, local_key);
            boolean r = (boolean) tuya_negotiate_session_start$.invokeExact(nn(dev), _local_key);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_negotiate_session_finalize$ = down("tuya_negotiate_session_finalize", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS, ADDRESS, JAVA_INT, ADDRESS));

    /** finish the negotiation with the device's answer
     * @deprecated tuya_connect_port negotiates. */
    @Deprecated
    public static boolean tuya_negotiate_session_finalize(MemorySegment dev, byte[] buf, String local_key) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = bytes(ar, buf);
            MemorySegment _local_key = str(ar, local_key);
            boolean r = (boolean) tuya_negotiate_session_finalize$.invokeExact(nn(dev), _buf, (buf == null ? 0 : buf.length), _local_key);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- State queries ----

    private static final MethodHandle tuya_get_protocol$ = down("tuya_get_protocol", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the protocol version
     * @deprecated use tuya_protocol. */
    @Deprecated
    public static int tuya_get_protocol(MemorySegment dev) {
        try {
            int r = (int) tuya_get_protocol$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_session_state$ = down("tuya_get_session_state", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the state of the session
     * @deprecated use tuya_session. */
    @Deprecated
    public static int tuya_get_session_state(MemorySegment dev) {
        try {
            int r = (int) tuya_get_session_state$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_socket_state$ = down("tuya_get_socket_state", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the state of the connection
     * @deprecated use tuya_socket. */
    @Deprecated
    public static int tuya_get_socket_state(MemorySegment dev) {
        try {
            int r = (int) tuya_get_socket_state$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_get_last_error$ = down("tuya_get_last_error", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** the last error of the connection, an errno value
     * @deprecated use tuya_errno. */
    @Deprecated
    public static int tuya_get_last_error(MemorySegment dev) {
        try {
            int r = (int) tuya_get_last_error$.invokeExact(nn(dev));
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

    // ---- Async mode ----

    private static final MethodHandle tuya_set_async_mode$ = down("tuya_set_async_mode", false, FunctionDescriptor.ofVoid(ADDRESS, JAVA_BOOLEAN));

    /** make receives return at once when nothing is waiting
     * @deprecated use tuya_set_nonblocking. */
    @Deprecated
    public static void tuya_set_async_mode(MemorySegment dev, boolean async) {
        try {
            tuya_set_async_mode$.invokeExact(nn(dev), async);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_is_socket_readable$ = down("tuya_is_socket_readable", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS));

    /** whether something is waiting to be read
     * @deprecated use tuya_readable. */
    @Deprecated
    public static boolean tuya_is_socket_readable(MemorySegment dev) {
        try {
            boolean r = (boolean) tuya_is_socket_readable$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_is_socket_writable$ = down("tuya_is_socket_writable", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS));

    /** whether the connection can be written
     * @deprecated use tuya_writable. */
    @Deprecated
    public static boolean tuya_is_socket_writable(MemorySegment dev) {
        try {
            boolean r = (boolean) tuya_is_socket_writable$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_session_ready$ = down("tuya_set_session_ready", false, FunctionDescriptor.of(JAVA_BOOLEAN, ADDRESS));

    /** mark the session ready (async use, 3.4 and 3.5)
     * @deprecated tuya_connect_port makes the session ready. */
    @Deprecated
    public static boolean tuya_set_session_ready(MemorySegment dev) {
        try {
            boolean r = (boolean) tuya_set_session_ready$.invokeExact(nn(dev));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Message building and decoding ----

    private static final MethodHandle tuya_build_message$ = down("tuya_build_message", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS, ADDRESS));

    /** a frame for CMD carrying PAYLOAD, into BUF
     * @deprecated use tuya_frame_build. */
    @Deprecated
    public static int tuya_build_message(MemorySegment dev, byte[] buf, int cmd, String payload, String key) {
        try (Arena ar = Arena.ofConfined()) {
            if (buf.length < 1024)
                throw new IllegalArgumentException("buf: fewer than 1024 bytes");
            MemorySegment _buf = ar.allocate(1024);
            MemorySegment _payload = str(ar, payload);
            MemorySegment _key = str(ar, key);
            int r = (int) tuya_build_message$.invokeExact(nn(dev), _buf, cmd, _payload, _key);
            MemorySegment.copy(_buf, JAVA_BYTE, 0, buf, 0, (int) Math.min(buf.length, _buf.byteSize()));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_decode_message$ = down("tuya_decode_message", false, FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, JAVA_INT, ADDRESS));

    /** the payload of the frames in BUF
     * @deprecated use tuya_frame_decode. */
    @Deprecated
    public static String tuya_decode_message(MemorySegment dev, byte[] buf, String key) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = bytes(ar, buf);
            MemorySegment _key = str(ar, key);
            MemorySegment r = (MemorySegment) tuya_decode_message$.invokeExact(nn(dev), _buf, (buf == null ? 0 : buf.length), _key);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_generate_payload$ = down("tuya_generate_payload", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT, ADDRESS, ADDRESS));

    /** the JSON payload of CMD for a device
     * @deprecated use tuya_frame_build with a NULL payload. */
    @Deprecated
    public static String tuya_generate_payload(MemorySegment dev, int cmd, String device_id, String datapoints) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _datapoints = str(ar, datapoints);
            MemorySegment r = (MemorySegment) tuya_generate_payload$.invokeExact(nn(dev), cmd, _device_id, _datapoints);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Raw send/receive ----

    private static final MethodHandle tuya_send$ = down("tuya_send", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** send bytes as they are
     * @deprecated use tuya_send_raw. */
    @Deprecated
    public static int tuya_send(MemorySegment dev, byte[] buf) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = bytes(ar, buf);
            int r = (int) tuya_send$.invokeExact(nn(dev), _buf, (buf == null ? 0 : buf.length));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_receive$ = down("tuya_receive", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT));

    /** receive bytes as they come
     * @deprecated use tuya_recv_frame. */
    @Deprecated
    public static int tuya_receive(MemorySegment dev, byte[] buf, int minsize) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = ar.allocate(Math.max(buf.length, 1));
            int r = (int) tuya_receive$.invokeExact(nn(dev), _buf, buf.length, minsize);
            MemorySegment.copy(_buf, JAVA_BYTE, 0, buf, 0, (int) Math.min(buf.length, _buf.byteSize()));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- High-level round-trip operations ----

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

    private static final MethodHandle tuya_set_value_bool$ = down("tuya_set_value_bool", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT, JAVA_BOOLEAN));

    /** set data point DP to a boolean
     * @deprecated use tuya_set_bool. */
    @Deprecated
    public static String tuya_set_value_bool(MemorySegment dev, int dp, boolean value) {
        try {
            MemorySegment r = (MemorySegment) tuya_set_value_bool$.invokeExact(nn(dev), dp, value);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_value_int$ = down("tuya_set_value_int", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT, JAVA_INT));

    /** set data point DP to an integer
     * @deprecated use tuya_set_int. */
    @Deprecated
    public static String tuya_set_value_int(MemorySegment dev, int dp, int value) {
        try {
            MemorySegment r = (MemorySegment) tuya_set_value_int$.invokeExact(nn(dev), dp, value);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_value_string$ = down("tuya_set_value_string", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT, ADDRESS));

    /** set data point DP to a string
     * @deprecated use tuya_set_str. */
    @Deprecated
    public static String tuya_set_value_string(MemorySegment dev, int dp, String value) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _value = str(ar, value);
            MemorySegment r = (MemorySegment) tuya_set_value_string$.invokeExact(nn(dev), dp, _value);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_set_value_float$ = down("tuya_set_value_float", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT, JAVA_DOUBLE));

    /** set data point DP to a number
     * @deprecated use tuya_set_double. */
    @Deprecated
    public static String tuya_set_value_float(MemorySegment dev, int dp, double value) {
        try {
            MemorySegment r = (MemorySegment) tuya_set_value_float$.invokeExact(nn(dev), dp, value);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_turn_on$ = down("tuya_turn_on", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT));

    /** set the switch data point to true
     * @deprecated use tuya_set_bool. */
    @Deprecated
    public static String tuya_turn_on(MemorySegment dev, int switch_dp) {
        try {
            MemorySegment r = (MemorySegment) tuya_turn_on$.invokeExact(nn(dev), switch_dp);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_turn_off$ = down("tuya_turn_off", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT));

    /** set the switch data point to false
     * @deprecated use tuya_set_bool. */
    @Deprecated
    public static String tuya_turn_off(MemorySegment dev, int switch_dp) {
        try {
            MemorySegment r = (MemorySegment) tuya_turn_off$.invokeExact(nn(dev), switch_dp);
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_status$ = down("tuya_status", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the device's data points
     * @deprecated use tuya_refresh and the tuya_dp_* accessors. */
    @Deprecated
    public static String tuya_status(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_status$.invokeExact(nn(dev));
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_heartbeat$ = down("tuya_heartbeat", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** send a heartbeat
     * @deprecated use tuya_ping. */
    @Deprecated
    public static String tuya_heartbeat(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_heartbeat$.invokeExact(nn(dev));
            return take(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Memory management ----

    /** free a string the library returned to the caller (this layer frees the strings it returns already) */
    public static void tuya_free_string(MemorySegment str) {
        try {
            tuya_free_string$.invokeExact(str == null ? MemorySegment.NULL : str);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Configuration files ----

    private static final MethodHandle tuya_conf_load$ = down("tuya_conf_load", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** read seatuya.conf at PATH */
    public static MemorySegment tuya_conf_load(String path) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _path = str(ar, path);
            MemorySegment r = (MemorySegment) tuya_conf_load$.invokeExact(_path);
            return ptr(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_load_tinytuya$ = down("tuya_conf_load_tinytuya", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** read tinytuya.json at PATH */
    public static MemorySegment tuya_conf_load_tinytuya(String path) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _path = str(ar, path);
            MemorySegment r = (MemorySegment) tuya_conf_load_tinytuya$.invokeExact(_path);
            return ptr(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_error$ = down("tuya_conf_error", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** why the file was not read, or NULL */
    public static String tuya_conf_error(MemorySegment conf) {
        try {
            MemorySegment r = (MemorySegment) tuya_conf_error$.invokeExact(nn(conf));
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_conf_get$ = down("tuya_conf_get", false, FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS));

    /** the value of KEY in [TABLE] */
    public static String tuya_conf_get(MemorySegment conf, String table, String key) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _table = str(ar, table);
            MemorySegment _key = str(ar, key);
            MemorySegment r = (MemorySegment) tuya_conf_get$.invokeExact(nn(conf), _table, _key);
            return string(r);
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

    // ---- Constants ----

    // ---- The 0.2.0 interface: rules ----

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

    private static final MethodHandle tuya_protocol_name$ = down("tuya_protocol_name", false, FunctionDescriptor.of(ADDRESS, JAVA_INT));

    /** the name of a protocol version, "3.3" */
    public static String tuya_protocol_name(int p) {
        try {
            MemorySegment r = (MemorySegment) tuya_protocol_name$.invokeExact(p);
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    // ---- Handles ----

    private static final MethodHandle tuya_new$ = down("tuya_new", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** a new handle, not connected, into *out */
    public static int tuya_new(MemorySegment[] out, int proto) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            int r = (int) tuya_new$.invokeExact(_out, proto);
            if (out != null && out.length > 0)
                out[0] = ptr(_out.get(ADDRESS, 0));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_open$ = down("tuya_open", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_INT));

    /** a new handle into *out, its credentials set, connected and negotiated */
    public static int tuya_open(MemorySegment[] out, String device_id, String host, String local_key, int proto) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _out = ar.allocate(ADDRESS);
            MemorySegment _device_id = str(ar, device_id);
            MemorySegment _host = str(ar, host);
            MemorySegment _local_key = str(ar, local_key);
            int r = (int) tuya_open$.invokeExact(_out, _device_id, _host, _local_key, proto);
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

    private static final MethodHandle tuya_set_protocol$ = down("tuya_set_protocol", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT));

    /** change the protocol of a handle that is not connected */
    public static int tuya_set_protocol(MemorySegment dev, int proto) {
        try {
            int r = (int) tuya_set_protocol$.invokeExact(nn(dev), proto);
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_device_id$ = down("tuya_device_id", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the device id */
    public static String tuya_device_id(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_device_id$.invokeExact(nn(dev));
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_local_key$ = down("tuya_local_key", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the local key */
    public static String tuya_local_key(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_local_key$.invokeExact(nn(dev));
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_host$ = down("tuya_host", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the host it connects to */
    public static String tuya_host(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_host$.invokeExact(nn(dev));
            return string(r);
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

    // ---- Connection ----

    private static final MethodHandle tuya_connect_port$ = down("tuya_connect_port", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** connect to a host and port and negotiate the session */
    public static int tuya_connect_port(MemorySegment dev, String host, int port) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _host = str(ar, host);
            int r = (int) tuya_connect_port$.invokeExact(nn(dev), _host, port);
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

    private static final MethodHandle tuya_reconnect_rc$ = down("tuya_reconnect_rc", false, FunctionDescriptor.of(JAVA_INT, ADDRESS));

    /** reconnect to the same host, with a status code */
    public static int tuya_reconnect_rc(MemorySegment dev) {
        try {
            int r = (int) tuya_reconnect_rc$.invokeExact(nn(dev));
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

    // ---- Poll set (device22) ----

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

    private static final MethodHandle tuya_dp_str_at$ = down("tuya_dp_str_at", false, FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT));

    /** the value at position i as text */
    public static String tuya_dp_str_at(MemorySegment dev, int i) {
        try {
            MemorySegment r = (MemorySegment) tuya_dp_str_at$.invokeExact(nn(dev), i);
            return string(r);
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_status_json$ = down("tuya_status_json", false, FunctionDescriptor.of(ADDRESS, ADDRESS));

    /** the data points as the device sent them, JSON */
    public static String tuya_status_json(MemorySegment dev) {
        try {
            MemorySegment r = (MemorySegment) tuya_status_json$.invokeExact(nn(dev));
            return string(r);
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

    private static final MethodHandle tuya_write_double$ = down("tuya_write_double", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, JAVA_DOUBLE));

    /** add a number with a fraction to the batch */
    public static int tuya_write_double(MemorySegment dev, int dp, double value) {
        try {
            int r = (int) tuya_write_double$.invokeExact(nn(dev), (short) dp, value);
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

    private static final MethodHandle tuya_set_double$ = down("tuya_set_double", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_SHORT, JAVA_DOUBLE));

    /** write one number with a fraction */
    public static int tuya_set_double(MemorySegment dev, int dp, double value) {
        try {
            int r = (int) tuya_set_double$.invokeExact(nn(dev), (short) dp, value);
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

    private static final MethodHandle tuya_send_raw$ = down("tuya_send_raw", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** send bytes as they are */
    public static int tuya_send_raw(MemorySegment dev, byte[] buf) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = bytes(ar, buf);
            int r = (int) tuya_send_raw$.invokeExact(nn(dev), _buf, (buf == null ? 0 : buf.length));
            return r;
        } catch (Throwable t) {
            throw rethrow(t);
        }
    }

    private static final MethodHandle tuya_recv_raw$ = down("tuya_recv_raw", false, FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT));

    /** receive what bytes there are */
    public static int tuya_recv_raw(MemorySegment dev, byte[] buf) {
        try (Arena ar = Arena.ofConfined()) {
            MemorySegment _buf = ar.allocate(Math.max(buf.length, 1));
            int r = (int) tuya_recv_raw$.invokeExact(nn(dev), _buf, buf.length);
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
}
