# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
## Process this file with automake to produce Makefile.in.

seatuya_bindingsdir = $(datadir)/seatuya/bindings/swift

dist_seatuya_bindings_DATA = \
	Package.swift \
	example.swift \
	README.md

seatuya_bindings_srcdir = $(seatuya_bindingsdir)/Seatuya

dist_seatuya_bindings_src_DATA = \
	Seatuya/SeatuyaFFI.swift \
	Seatuya/Device.swift

seatuya_bindings_cdir = $(seatuya_bindingsdir)/CSeatuya

dist_seatuya_bindings_c_DATA = \
	CSeatuya/module.modulemap \
	CSeatuya/shim.h
