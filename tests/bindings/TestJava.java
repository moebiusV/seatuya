// TestJava.java -- the Java binding (bindings/java) against tests/fakedev:
// the scenario every binding's test follows.  Compiled with the binding
// and run by tests/bindings.sh, with SEATUYA_LIB, FAKEDEV and TMPDIR_BIND
// set.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.lang.foreign.MemorySegment;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

import org.seatuya.Config;
import org.seatuya.Device;
import org.seatuya.SeatuyaException;
import org.seatuya.SeatuyaFFI;

public class TestJava {
    static final String KEY = "0123456789abcdef";
    static final String DEV = "bfa1b2c3d4e5f60718293a";
    static final String TMP = Objects.requireNonNullElse(System.getenv("TMPDIR_BIND"), ".");
    static int failed;

    static void check(String name, Object got, Object want) {
        if (Objects.deepEquals(got, want)) {
            System.out.println("PASS: " + name);
        } else {
            System.out.println("FAIL: " + name + ": got " + got + ", want " + want);
            failed++;
        }
    }

    static Process fake(String version, String log) throws Exception {
        Process p = new ProcessBuilder(System.getenv("FAKEDEV"), "-v", version, "-k", KEY, "-i", DEV,
            "-l", log, "-t", "60", "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}")
            .redirectError(ProcessBuilder.Redirect.INHERIT).start();
        new BufferedReader(new InputStreamReader(p.getInputStream())).readLine();  // "ready"
        return p;
    }

    static void stop(Process p) throws Exception {
        p.destroy();
        p.waitFor();
    }

    static List<String> controls(String log) throws Exception {
        List<String> r = new ArrayList<>();
        for (String l : Files.readAllLines(Path.of(log)))
            if (l.contains(" CONTROL "))
                r.add(l.substring(l.indexOf(' ') + 1).trim());
        return r;
    }

    static Integer code(Runnable r) {
        try {
            r.run();
            return null;
        } catch (SeatuyaException e) {
            return e.code;
        }
    }

    static Map<Integer, Object> map(Object... kv) {
        Map<Integer, Object> m = new LinkedHashMap<>();
        for (int i = 0; i < kv.length; i += 2)
            m.put((Integer) kv[i], kv[i + 1]);
        return m;
    }

    public static void main(String[] args) throws Exception {
        check("version", SeatuyaFFI.tuya_version(), "0.2.0");
        check("enum", List.of(SeatuyaFFI.Err.ERR_TIMEOUT.value, SeatuyaFFI.Protocol.V35.value), List.of(-6, 3));
        check("a bad version throws", code(() -> new Device(DEV, "127.0.0.1", KEY, "9.9")), SeatuyaFFI.TUYA_ERR_INVAL);
        check("errstr", SeatuyaFFI.tuya_errstr(SeatuyaFFI.TUYA_ERR_TIMEOUT), "timed out");

        for (String v : List.of("3.3", "3.5")) {
            String log = TMP + "/fake-java-" + v + ".log";
            check(v + " refused", code(() -> new Device(DEV, "127.0.0.1", KEY, v)), SeatuyaFFI.TUYA_ERR_CONNECT);

            Process f = fake(v, log);
            try (Device d = new Device(DEV, "127.0.0.1", KEY, v)) {
                check(v + " established", d.isEstablished(), true);
                check(v + " deviceId", d.deviceId(), DEV);
                check(v + " refresh", d.refresh(), map(1, false, 2, -5, 3, "hello", 4, 2.5));
                check(v + " get(3)", d.get(3), "hello");
                d.set(1, true);
                d.write(map(2, 450, 3, "world"));
                check(v + " after the writes", d.refresh(), map(1, true, 2, 450, 3, "world", 4, 2.5));
                List<List<Boolean>> seen = new ArrayList<>();
                d.trace((sent, frame) -> seen.add(List.of(sent, frame.length > 20)));
                d.ping();
                d.trace(null);
                check(v + " trace: the heartbeat out, its answer in", seen,
                    List.of(List.of(true, true), List.of(false, true)));
                d.sendRaw(d.frameBuild(SeatuyaFFI.TUYA_CMD_DP_QUERY, null));
                d.frameDecode(d.recvFrame(30));
                check(v + " frames by hand", d.get(3), "world");
            }

            // the deprecated calls of the raw layer, on the same fake
            @SuppressWarnings("deprecation")
            MemorySegment dev = SeatuyaFFI.tuya_create(DEV, "127.0.0.1", KEY, v);
            check(v + " v1 create", dev != null, true);
            @SuppressWarnings("deprecation")
            String st = SeatuyaFFI.tuya_status(dev);
            check(v + " v1 status", st != null && st.contains("\"world\""), true);
            @SuppressWarnings("deprecation")
            String off = SeatuyaFFI.tuya_turn_off(dev, 1);
            @SuppressWarnings("deprecation")
            String seven = SeatuyaFFI.tuya_set_value_int(dev, 2, 7);
            check(v + " v1 answers", off != null && seven != null, true);
            v1destroy(dev);
            stop(f);
            check(v + " the device received", controls(log),
                List.of("CONTROL 1=true", "CONTROL 2=450 3=\"world\"", "CONTROL 1=false", "CONTROL 2=7"));
        }

        // the handshake a step at a time, through the raw layer
        {
            Process f = fake("3.5", TMP + "/fake-java-hs.log");
            MemorySegment[] out = new MemorySegment[1];
            check("hs new", SeatuyaFFI.tuya_new(out, SeatuyaFFI.TUYA_PROTO_V35), 0);
            MemorySegment h = out[0];
            SeatuyaFFI.tuya_set_credentials(h, DEV, KEY);
            check("hs connect_tcp", SeatuyaFFI.tuya_connect_tcp(h, "127.0.0.1", 0), 0);
            check("hs session_begin", SeatuyaFFI.tuya_session_begin(h), 0);
            byte[] buf = new byte[4096];
            int n = SeatuyaFFI.tuya_recv_frame(h, buf, 0);
            check("hs answer", n > 0, true);
            check("hs session_end", SeatuyaFFI.tuya_session_end(h, java.util.Arrays.copyOf(buf, n)), 0);
            check("hs established", SeatuyaFFI.tuya_session(h), SeatuyaFFI.TUYA_SESSION_ESTABLISHED);
            SeatuyaFFI.tuya_free(h);
            stop(f);
        }

        // seatuya.conf
        {
            String conf = TMP + "/seatuya-java.conf";
            Files.writeString(Path.of(conf), "[kitchen]\ndevice_id = \"" + DEV + "\"\nlocal_key = \"" + KEY
                + "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n");
            Process f = fake("3.3", TMP + "/fake-java-conf.log");
            try (Device d = Device.fromConfig("kitchen", conf)) {
                check("conf: fromConfig", d.refresh().get(3), "hello");
            }
            stop(f);
            boolean threw = false;
            try (Config c = new Config(TMP + "/absent.conf")) {
                c.get("x", "y");
            } catch (RuntimeException e) {
                threw = true;
            }
            check("conf: absent", threw, true);
        }

        System.out.println(failed + " failed");
        System.exit(failed == 0 ? 0 : 1);
    }

    @SuppressWarnings("deprecation")
    static void v1destroy(MemorySegment dev) {
        SeatuyaFFI.tuya_destroy(dev);
    }
}
