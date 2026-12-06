// TestScala.scala -- the Scala binding (bindings/scala) against
// tests/fakedev: the scenario every binding's test follows.  Compiled by
// tests/bindings.sh with the Java binding and this one (warnings are
// errors) and run with SEATUYA_LIB, FAKEDEV and TMPDIR_BIND set.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
import java.io.{BufferedReader, InputStreamReader}
import java.nio.charset.StandardCharsets
import java.nio.file.{Files, Paths}

import org.seatuya.SeatuyaFFI
import seatuya._
import seatuya.Value._

import scala.collection.JavaConverters._
import scala.util.{Failure, Success, Try}

object TestScala {
  val Key = "0123456789abcdef"
  val Dev = "bfa1b2c3d4e5f60718293a"
  var failed = 0
  val tmp: String = Option(System.getenv("TMPDIR_BIND")).filter(_.nonEmpty).getOrElse(".")

  def check(name: String, got: Any, want: Any): Unit =
    if (got == want) println("PASS: " + name)
    else { println("FAIL: " + name + ": got [" + got + "], want [" + want + "]"); failed += 1 }

  def text(v: Value): String = v match {
    case Bool(b) => b.toString
    case Whole(l) => l.toString
    case Real(d) => d.toString
    case Text(s) => s
  }

  // data points as "1=false 2=-5 3=hello 4=2.5"
  def show(m: Map[Int, Value]): String =
    m.toSeq.sortBy(_._1).map { case (k, v) => k + "=" + text(v) }.mkString(" ")

  // a fakedev, started and ready: its process
  def fake(v: String, log: String): Process = {
    val cmd = Seq(System.getenv("FAKEDEV"), "-v", v, "-k", Key, "-i", Dev, "-l", log, "-t", "60",
      "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}")
    val p = new ProcessBuilder(cmd.asJava).start()
    new BufferedReader(new InputStreamReader(p.getInputStream)).readLine() // "ready"
    p
  }

  def stop(p: Process): Unit = { p.destroy(); p.waitFor(); () }

  def controls(log: String): String =
    new String(Files.readAllBytes(Paths.get(log)), StandardCharsets.UTF_8).split("\n").toSeq
      .flatMap { l => val i = l.indexOf(" CONTROL "); if (i >= 0) Some(l.substring(i + 1).trim) else None }
      .mkString("|")

  // opening Dev in v: the reason it failed, or None
  def openReason(v: String): Option[Reason] =
    Try(Device.using(Device(Dev, "127.0.0.1", Key, version = v, timeoutMs = 500))(_ => ())) match {
      case Failure(Failed(r)) => Some(r)
      case _ => None
    }

  def main(args: Array[String]): Unit = {
    check("version", Seatuya.version, "0.2.0")
    check("enum", "" + SeatuyaFFI.TUYA_ERR_TIMEOUT + SeatuyaFFI.TUYA_PROTO_V35, "-63")
    check("errstr", Seatuya.errstr(SeatuyaFFI.TUYA_ERR_TIMEOUT), "timed out")
    check("a bad version", openReason("9.9"), Some(Reason.Inval))

    for (v <- Seq("3.3", "3.5")) {
      val log = tmp + "/fake-scala-" + v + ".log"
      check(v + " refused", openReason(v), Some(Reason.Connect))
      val f = fake(v, log)
      val d = Device(Dev, "127.0.0.1", Key, version = v)
      val seen = scala.collection.mutable.ArrayBuffer[String]()
      check(v + " established", d.isEstablished, true)
      check(v + " device_id", d.deviceId, Dev)
      check(v + " protocol", d.protocol, v)
      check(v + " refresh", show(d.refresh()), "1=false 2=-5 3=hello 4=2.5")
      check(v + " get 3", d.get(3), Some(Text("hello")))
      check(v + " absent", d.get(99), None)
      d.set(1, true)
      d.write(3 -> "world", 2 -> 450)
      check(v + " after the writes", show(d.refresh()), "1=true 2=450 3=world 4=2.5")
      d.trace((sent, frame) => seen += (if (sent) "out" else "in") + (if (frame.length > 20) " frame" else ""))
      d.ping()
      d.untrace()
      check(v + " trace: the heartbeat out, its answer in", seen.mkString(","), "out frame,in frame")
      d.sendRaw(d.frameBuild(SeatuyaFFI.TUYA_CMD_DP_QUERY))
      d.frameDecode(d.recvFrame(30))
      check(v + " frames by hand", d.get(3), Some(Text("world")))
      check(v + " status_json", d.statusJson.exists(_.contains("\"world\"")), true)
      // the last two writes the device is to receive
      d.set(1, false)
      d.set(2, 7)
      d.close()
      d.close()
      check(v + " closed", Try(d.ping()) match { case Failure(Failed(r)) => Some(r); case _ => None },
        Some(Reason.State))
      stop(f)
      check(v + " the device received", controls(log),
        "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7")
    }

    // the handshake a step at a time, through the raw layer
    {
      val f = fake("3.5", tmp + "/fake-scala-hs.log")
      val out = new Array[java.lang.foreign.MemorySegment](1)
      check("hs new", SeatuyaFFI.tuya_new(out, "3.5"), 0)
      val h = out(0)
      val buf = new Array[Byte](4096)
      check("hs credentials", SeatuyaFFI.tuya_set_credentials(h, Dev, Key), 0)
      check("hs connect_tcp", SeatuyaFFI.tuya_connect_tcp(h, "127.0.0.1", 0), 0)
      check("hs session_begin", SeatuyaFFI.tuya_session_begin(h), 0)
      val n = SeatuyaFFI.tuya_recv_frame(h, buf, 0)
      check("hs answer", n > 0, true)
      check("hs session_end", SeatuyaFFI.tuya_session_end(h, java.util.Arrays.copyOf(buf, math.max(n, 0))), 0)
      check("hs established", SeatuyaFFI.tuya_session(h), SeatuyaFFI.TUYA_SESSION_ESTABLISHED)
      SeatuyaFFI.tuya_free(h)
      stop(f)
    }

    // seatuya.conf
    {
      val conf = tmp + "/seatuya-scala.conf"
      Files.write(Paths.get(conf), ("[kitchen]\ndevice_id = \"" + Dev + "\"\nlocal_key = \"" + Key +
        "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n").getBytes(StandardCharsets.UTF_8))
      val f = fake("3.3", tmp + "/fake-scala-conf.log")
      Device.using(Device.fromConfig("kitchen", Some(conf))) { d =>
        check("conf: from_config", d.refresh().get(3), Some(Text("hello")))
      }
      stop(f)
      val c = Config(Some(conf))
      check("conf: get", c.get("kitchen", "version"), Some("3.3"))
      check("conf: absent key", c.get("kitchen", "nothing"), None)
      c.close()
      c.close()
      check("conf: closed", Try(c.get("kitchen", "version")).isFailure, true)
      check("conf: absent file", Try(Config(Some(tmp + "/absent.conf"))).isFailure, true)
    }

    println(failed + " failed")
    sys.exit(if (failed == 0) 0 else 1)
  }
}
