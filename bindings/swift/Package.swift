// swift-tools-version:5.9
// Package.swift -- seatuya's Swift binding: the library Seatuya, over the C
// module CSeatuya (libseatuya's installed header, through a module map).
// Build: swift build (with -Xcc -I and -Xlinker -L when libseatuya is not
// in the usual places).  Copyright (c) 2026 David Walther.  ISC licence:
// see COPYING.
import PackageDescription

let package = Package(
    name: "Seatuya",
    products: [
        .library(name: "Seatuya", targets: ["Seatuya"]),
    ],
    targets: [
        .systemLibrary(name: "CSeatuya", path: "CSeatuya"),
        .target(name: "Seatuya", dependencies: ["CSeatuya"], path: "Seatuya"),
    ]
)
