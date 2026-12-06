// Example.scala -- the Scala binding, read-only: the device [sousvide] of
// seatuya.conf, its data points, and nothing written.
//
//   scalac -cp JAVA-CLASSES -d out Seatuya.scala Example.scala
//   java --enable-native-access=ALL-UNNAMED -cp JAVA-CLASSES:out:scala-library.jar seatuya.Example
//
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package seatuya

import scala.util.{Failure, Success, Try}

object Example {
  def main(args: Array[String]): Unit = {
    println("seatuya " + Seatuya.version)
    Try(Device.using(Device.fromConfig("sousvide")) { d =>
      println("device " + d.deviceId + " at " + d.host + ", protocol " + d.protocol)
      d.refresh().foreach { case (dp, v) => println("dp " + dp + " = " + v) }
    }) match {
      case Success(_) =>
      case Failure(e) =>
        System.err.println("example: " + e.getMessage)
        sys.exit(1)
    }
  }
}
