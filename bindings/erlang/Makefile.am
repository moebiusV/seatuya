# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
## Process this file with automake to produce Makefile.in.

seatuya_bindingsdir = $(datadir)/seatuya/bindings/erlang
seatuya_csrcdir = $(seatuya_bindingsdir)/c_src
seatuya_srcdir = $(seatuya_bindingsdir)/src
seatuya_includedir = $(seatuya_bindingsdir)/include

dist_seatuya_bindings_DATA = rebar.config example.erl README.md
dist_seatuya_csrc_DATA = c_src/seatuya_nif.c c_src/nif.mk
dist_seatuya_src_DATA = src/seatuya_nif.erl src/seatuya.erl src/seatuya.app.src
dist_seatuya_include_DATA = include/seatuya.hrl
