// Seatuya.scala -- the Scala binding of libseatuya, over the Java binding
// (bindings/java), which Scala uses as it is.  Written for Scala 2.11 and
// later.
//
//   import seatuya._
//   Device.using(Device(deviceId, "192.168.1.50", localKey, version = "3.5")) { d =>
//     d.refresh()                       // SortedMap(1 -> Bool(true), 2 -> Whole(450), ...)
//     d.set(1, true)                    // one data point
//     d.write(1 -> true, 2 -> 500)      // several, in one frame
//   }
//   Device.using(Device.fromConfig("sousvide"))(_.get(102))   // Option[Value]
//
// A device wraps the Java Device, an AutoCloseable: Device.using closes it,
// and the garbage collector one that was forgotten.  A failed call throws
// org.seatuya.SeatuyaException; the extractor Failed names it,
// `case Failed(Reason.Timeout) => ...`.  A value is a Value (Bool, Whole,
// Real or Text; an object or array comes as its text), and the implicit
// conversions let a Boolean, Int, Long, Double or String stand for one.
// The raw layer stays open: d.handle for any function of
// org.seatuya.SeatuyaFFI.  Run with --enable-native-access=ALL-UNNAMED and
// the Java binding's classes on the classpath.
//
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package seatuya

import java.util.NoSuchElementException
import java.util.function.BiConsumer

import org.seatuya.{Config => JConfig, Device => JDevice, SeatuyaException, SeatuyaFFI}

import scala.collection.JavaConverters._
import scala.collection.immutable.SortedMap
import scala.language.implicitConversions

/** a data point's value */
sealed trait Value

object Value {
  final case class Bool(value: Boolean) extends Value
  final case class Whole(value: Long) extends Value
  final case class Real(value: Double) extends Value
  final case class Text(value: String) extends Value

  implicit def fromBoolean(b: Boolean): Value = Bool(b)
  implicit def fromInt(i: Int): Value = Whole(i.toLong)
  implicit def fromLong(l: Long): Value = Whole(l)
  implicit def fromDouble(d: Double): Value = Real(d)
  implicit def fromString(s: String): Value = Text(s)

  private[seatuya] def of(o: AnyRef): Option[Value] = o match {
    case b: java.lang.Boolean => Some(Bool(b.booleanValue))
    case i: java.lang.Integer => Some(Whole(i.longValue))
    case l: java.lang.Long => Some(Whole(l.longValue))
    case d: java.lang.Double => Some(Real(d.doubleValue))
    case s: String => Some(Text(s))
    case _ => None
  }

  /** the Java layer writes an Integer as an integer, and any other number as a number */
  private[seatuya] def toJava(v: Value): AnyRef = v match {
    case Bool(b) => java.lang.Boolean.valueOf(b)
    case Whole(l) if l >= Int.MinValue && l <= Int.MaxValue => java.lang.Integer.valueOf(l.toInt)
    case Whole(l) => java.lang.Double.valueOf(l.toDouble)
    case Real(d) => java.lang.Double.valueOf(d)
    case Text(s) => s
  }
}

/** why a call failed: the TUYA_ERR_* status */
sealed abstract class Reason(val code: Int)

object Reason {
  case object Inval extends Reason(-1)
  case object NoMem extends Reason(-2)
  case object State extends Reason(-3)
  case object Resolve extends Reason(-4)
  case object Connect extends Reason(-5)
  case object Timeout extends Reason(-6)
  case object Io extends Reason(-7)
  case object Protocol extends Reason(-8)
  case object Crypto extends Reason(-9)
  case object Session extends Reason(-10)
  case object Device extends Reason(-11)
  case object NoSpace extends Reason(-12)
  case object Again extends Reason(-13)
  final case class Unknown(override val code: Int) extends Reason(code)

  private val known = Seq(Inval, NoMem, State, Resolve, Connect, Timeout, Io, Protocol, Crypto,
    Session, Device, NoSpace, Again)

  def of(code: Int): Reason = known.find(_.code == code).getOrElse(Unknown(code))
}

/** matches a failed call: `case Failed(Reason.Timeout) => ...` */
object Failed {
  def unapply(t: Throwable): Option[Reason] = t match {
    case e: SeatuyaException => Some(Reason.of(e.code))
    case _ => None
  }
}

object Seatuya {
  /** the library's version, "0.2.0" */
  def version: String = SeatuyaFFI.tuya_version()

  /** a TUYA_ERR_* status in words: "timed out" */
  def errstr(code: Int): String = SeatuyaFFI.tuya_errstr(code)
}

/** one device */
final class Device private (private val d: JDevice) extends AutoCloseable {
  /** the raw handle, for org.seatuya.SeatuyaFFI's calls: the layers stay open */
  def handle: java.lang.foreign.MemorySegment = d.handle()

  def deviceId: String = d.deviceId()
  def host: String = d.host()
  /** the protocol's name, "3.5" */
  def protocol: String = d.protocol()
  /** the session's state, a TUYA_SESSION_* value */
  def session: Int = d.session().value
  def isConnected: Boolean = d.isConnected
  def isEstablished: Boolean = d.isEstablished
  def reconnect(): Unit = d.reconnect()
  def disconnect(): Unit = d.disconnect()

  private def values(m: java.util.Map[Integer, AnyRef]): SortedMap[Int, Value] =
    SortedMap(m.asScala.toSeq.flatMap { case (k, v) => Value.of(v).map(k.intValue -> _) }: _*)

  /** the data points the last exchange left */
  def dps(): SortedMap[Int, Value] = values(d.dps().asInstanceOf[java.util.Map[Integer, AnyRef]])

  /** asks the device for its data points */
  def refresh(): SortedMap[Int, Value] = values(d.refresh().asInstanceOf[java.util.Map[Integer, AnyRef]])

  /** one data point's value, if the device has it */
  def get(dp: Int): Option[Value] =
    try Value.of(d.get(dp)) catch { case _: NoSuchElementException => None }

  /** writes one data point */
  def set(dp: Int, value: Value): Unit = writeAll(Map(dp -> value))

  /** writes data points in one frame, in the order of their numbers */
  def write(values: (Int, Value)*): Unit = writeAll(values.toMap)

  def writeAll(values: Map[Int, Value]): Unit = {
    val m = new java.util.TreeMap[Integer, AnyRef]()
    values.foreach { case (k, v) => m.put(Integer.valueOf(k), Value.toJava(v)) }
    d.write(m)
  }

  /** sends a heartbeat and waits for its answer */
  def ping(): Unit = d.ping()

  /** the last answer as the device sent it */
  def statusJson: Option[String] = Option(d.statusJson())

  // frames and bytes (the lower layers)

  /** an encrypted frame for cmd (a TUYA_CMD_* value), with payload (None: the command's own) */
  def frameBuild(cmd: Int, payload: Option[String] = None): Array[Byte] =
    d.frameBuild(cmd, payload.orNull)

  /** decrypts a received frame and keeps its data points */
  def frameDecode(frame: Array[Byte]): Unit = d.frameDecode(frame)

  /** sends bytes as they are; how many were sent */
  def sendRaw(bytes: Array[Byte]): Int = d.sendRaw(bytes)

  /** receives one whole frame, of minSize bytes at least */
  def recvFrame(minSize: Int = 0): Array[Byte] = d.recvFrame(minSize)

  /** f(sent, frame) for every frame sent or received; an error in f goes no further */
  def trace(f: (Boolean, Array[Byte]) => Unit): Unit =
    d.trace(new BiConsumer[java.lang.Boolean, Array[Byte]] {
      def accept(sent: java.lang.Boolean, frame: Array[Byte]): Unit = f(sent.booleanValue, frame)
    })

  /** stops the trace */
  def untrace(): Unit = d.trace(null)

  /** frees the device; it may be called more than once */
  override def close(): Unit = d.close()
}

object Device {
  /** a device, connected to host (port 0: the protocol's), unless connect is false;
    * timeoutMs -1 keeps the library's */
  def apply(deviceId: String, host: String, localKey: String, version: String = "3.3",
      port: Int = 0, timeoutMs: Int = -1, connect: Boolean = true): Device =
    new Device(new JDevice(deviceId, host, localKey, version, port, timeoutMs, connect))

  /** the device [name] of seatuya.conf at path (None: the usual place) */
  def fromConfig(name: String, path: Option[String] = None): Device =
    new Device(JDevice.fromConfig(name, path.orNull))

  /** f with the device, closed however f ends */
  def using[A](d: => Device)(f: Device => A): A = {
    val dev = d
    try f(dev) finally dev.close()
  }
}

/** seatuya.conf (seatuya.conf(5)), or a tinytuya.json */
final class Config private (private val c: JConfig) extends AutoCloseable {
  /** key in [table] (None for table: tinytuya.json's top level), if there is one */
  def get(table: Option[String], key: String): Option[String] = Option(c.get(table.orNull, key))
  def get(table: String, key: String): Option[String] = get(Some(table), key)

  /** frees it; it may be called more than once */
  override def close(): Unit = c.close()
}

object Config {
  /** the file at path (None: the usual place); throws when it cannot be read */
  def apply(path: Option[String] = None, tinytuya: Boolean = false): Config =
    new Config(new JConfig(path.orNull, tinytuya))

  /** f with the configuration, closed however f ends */
  def using[A](c: => Config)(f: Config => A): A = {
    val conf = c
    try f(conf) finally conf.close()
  }
}
