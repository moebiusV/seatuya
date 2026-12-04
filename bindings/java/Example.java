// Example.java -- the Java binding, read-only: connect, read the data
// points, close.  Set TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and
// TUYA_VERSION, or TUYA_CONF_NAME for a device in seatuya.conf.
//
//   javac -d out org/seatuya/*.java Example.java
//   java --enable-native-access=ALL-UNNAMED -cp out Example
import java.util.Map;
import java.util.Objects;

import org.seatuya.Device;
import org.seatuya.SeatuyaFFI;

public class Example {
    static String env(String k, String dflt) {
        return Objects.requireNonNullElse(System.getenv(k), dflt);
    }

    public static void main(String[] args) {
        System.out.println("seatuya " + SeatuyaFFI.tuya_version());
        String name = System.getenv("TUYA_CONF_NAME");
        try (Device d = name != null ? Device.fromConfig(name)
                : new Device(env("TUYA_DEVICE_ID", "0123456789abcdef01234567"),
                    env("TUYA_IP", "192.168.1.50"),
                    env("TUYA_LOCAL_KEY", "0123456789abcdef"),
                    env("TUYA_VERSION", "3.4"))) {
            System.out.println("protocol " + d.protocol() + ", established " + d.isEstablished());
            for (Map.Entry<Integer, Object> e : d.refresh().entrySet())
                System.out.println("  dp " + e.getKey() + ": " + e.getValue());
        }
    }
}
