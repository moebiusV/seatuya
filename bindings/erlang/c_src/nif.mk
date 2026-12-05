# nif.mk -- builds priv/seatuya_nif.so from the generated seatuya_nif.c.
# Run by rebar3 (rebar.config), or by hand: make -C c_src -f nif.mk
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

ERTS_INCLUDE = $(shell erl -noshell -eval 'io:format("~s/erts-~s/include", [code:root_dir(), erlang:system_info(version)])' -s init stop)
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra
LDLIBS = -lseatuya

../priv/seatuya_nif.so: seatuya_nif.c
	mkdir -p ../priv
	$(CC) -std=c17 $(CFLAGS) -fPIC -shared -I$(ERTS_INCLUDE) $(CPPFLAGS) seatuya_nif.c -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f ../priv/seatuya_nif.so
