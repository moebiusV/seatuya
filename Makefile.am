# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
SUBDIRS = include src tests examples bindings
ACLOCAL_AMFLAGS = -I m4

EXTRA_DIST = README.md COPYING AUTHORS NEWS ChangeLog INSTALL POLICIES VERSIONING.md doc/tinytuya-mapping.md \
	tools/install-binding-toolchains.sh \
	README.distributions \
	seatuya.lsp \
	tuya-devices.lsp \
	find-lib.lsp \
	libtls.lsp \
	crypto.lsp \
	grammars/seatuya.conf.hbnf grammars/tinytuya.json.hbnf grammars/seatuya.api.hbnf \
	grammars/toml.hbnf grammars/toml-tokens.hbnf \
	grammars/json.hbnf grammars/json-tokens.hbnf \
	grammars/common.hbnf grammars/ascii.hbnf \
	tools/regen-parsers.sh \
	api/seatuya.api tests/api.sh \
	tests/api/bad-arg-no-name.api \
	tests/api/bad-arg-no-name.out \
	tests/api/bad-kind-late.api \
	tests/api/bad-kind-late.out \
	tests/api/bad-kind.api \
	tests/api/bad-kind.out \
	tests/api/bad-missing.api \
	tests/api/bad-missing.out \
	tests/api/bad-new-no-free.api \
	tests/api/bad-new-no-free.out \
	tests/api/bad-free-stray.api \
	tests/api/bad-free-stray.out \
	tests/api/bad-status-type.api \
	tests/api/bad-status-type.out \
	tests/api/bad-role-optional.api \
	tests/api/bad-role-optional.out \
	tests/api/ok-status.api \
	tests/api/ok-status.out \
	tests/api/bad-no-includes.api \
	tests/api/bad-no-includes.out \
	tests/api/bad-not-of-kind.api \
	tests/api/bad-not-of-kind.out \
	tests/api/bad-sign.api \
	tests/api/bad-sign.out \
	tests/api/bad-syntax.api \
	tests/api/bad-syntax.out \
	tests/api/bad-table.api \
	tests/api/bad-table.out \
	tests/api/bad-twice.api \
	tests/api/bad-twice.out \
	tests/api/ok-call.api \
	tests/api/ok-callback.api \
	tests/api/ok-callback.out \
	tests/api/ok-deprecated.api \
	tests/api/ok-deprecated.out \
	tests/api/bad-role.api \
	tests/api/bad-role.out \
	tests/api/bad-role-unsized.api \
	tests/api/bad-role-unsized.out \
	tests/api/bad-role-stray.api \
	tests/api/bad-role-stray.out \
	tests/api/bad-role-pointer.api \
	tests/api/bad-role-pointer.out \
	tests/api/ok-roles.api \
	tests/api/ok-roles.out \
	tests/api/ok-call.out \
	tests/api/ok-minimal.api \
	tests/api/ok-minimal.out \
	dist/rpm/seatuya.spec \
	dist/debian/control \
	dist/debian/rules \
	dist/debian/changelog \
	dist/debian/copyright \
	dist/debian/source/format \
	dist/debian/libseatuya0.install \
	dist/debian/libseatuya-dev.install \
	dist/arch/PKGBUILD \
	dist/void/template \
	dist/homebrew/seatuya.rb \
	dist/dragonfly/Makefile \
	dist/dragonfly/distinfo \
	dist/dragonfly/pkg-descr \
	dist/dragonfly/pkg-plist \
	dist/alpine/APKBUILD \
	dist/freebsd/Makefile \
	dist/freebsd/pkg-descr \
	dist/freebsd/pkg-plist \
	dist/freebsd/distinfo \
	dist/openbsd/Makefile \
	dist/openbsd/pkg/DESCR \
	dist/openbsd/pkg/PLIST \
	dist/netbsd/Makefile \
	dist/netbsd/DESCR \
	dist/netbsd/PLIST \
	dist/netbsd/distinfo \
	dist/gentoo/seatuya-0.2.0.ebuild \
	dist/gentoo/metadata.xml \
	dist/nixos/default.nix \
	dist/slackware/seatuya.SlackBuild \
	dist/slackware/slack-desc \
	dist/slackware/seatuya.info

dist_man_MANS = seatuya.3 seatuya_class.3 tuya_cloud.3 tuya-cloud.json.5 seatuya.conf.5 tinytuya.json.5 seatuya.api.5
# the programs are built in the tree and not installed, so their pages are
# shipped and not installed either
EXTRA_DIST += seatuya-wizard.1 tuyascan.1 genapi.1

# tools/genapi writes include/seatuya.h from api/seatuya.api, the one description of the API
# (seatuya.api(5)), with the parser hbnf made from grammars/seatuya.api.hbnf (committed, so hbnf
# is not needed).  The header is committed too.  After changing the description:
#     make api
# make check fails (tests/api.sh) while the header differs from what the description makes.
# genapi is a tool of the build, not installed; it is built for make api and make check only.
EXTRA_PROGRAMS = tools/genapi
tools_genapi_SOURCES = tools/genapi.c tools/api.h tools/seatuya_api.c \
	tools/out.c tools/out.h tools/bind.c tools/bind.h tools/bind_python.c tools/bind_cpp.c tools/bind_rust.c \
	tools/bind_ruby.c tools/bind_js.c \
	tools/bind_java.c tools/bind_csharp.c tools/bind_go.c tools/bind_php.c tools/bind_swift.c tools/bind_lua.c tools/bind_perl.c tools/bind_r.c tools/bind_dart.c tools/bind_ada.c \
	tools/bind_haskell.c tools/bind_ocaml.c tools/bind_tcl.c tools/bind_guile.c tools/bind_fortran.c tools/bind_d.c tools/bind_cl.c tools/bind_erlang.c tools/bind_crystal.c tools/bind_pascal.c tools/bind_vala.c tools/bind_racket.c \
	src/tuya_unquote.c src/tuya_unquote.h
tools_genapi_CPPFLAGS = -D_DEFAULT_SOURCE -I$(top_srcdir)/tools -I$(top_srcdir)/src
tools_genapi_CFLAGS = -std=c17 -Wno-unused-parameter -Wno-missing-field-initializers -Wno-unused-function
check_PROGRAMS = tools/genapi
check_DATA = cloud2dev seatuya-report seatuya-collect tests/libfake_https.la tools/devfmt tests/test_entity tests/test_models_api tests/test_locale tests/test_cloud tests/test_report
TESTS = tests/report.sh tests/collect.sh tests/api.sh tests/device.sh tests/cloud2dev.sh tests/test_entity tests/test_models_api tests/test_locale tests/test_cloud tests/test_report
TEST_EXTENSIONS = .sh
SH_LOG_COMPILER = $(SHELL)
AM_TESTS_ENVIRONMENT = GENAPI=$(abs_top_builddir)/tools/genapi; export GENAPI; \
	SEATUYA_CLOUD_LIB=$(abs_top_builddir)/src/.libs/libseatuya_cloud.so; export SEATUYA_CLOUD_LIB; \
	LD_LIBRARY_PATH=$(abs_top_builddir)/src/.libs:$$LD_LIBRARY_PATH; export LD_LIBRARY_PATH; \
	CLOUD2DEV=$(abs_top_builddir)/cloud2dev; export CLOUD2DEV; REPORT_PROG=$(abs_top_builddir)/seatuya-report; export REPORT_PROG; COLLECT_PROG=$(abs_top_builddir)/seatuya-collect; export COLLECT_PROG; FAKE_HTTPS=$(abs_top_builddir)/tests/.libs/libfake_https.so; export FAKE_HTTPS; REPORT_SRC=$(abs_srcdir)/tests; export REPORT_SRC; CLOUD_DATA=$(abs_srcdir)/tests/cloud; export CLOUD_DATA; \
	DEVFMT=$(abs_top_builddir)/tools/devfmt; export DEVFMT; DEVDIR=$(abs_srcdir)/tests/device; export DEVDIR;
# cloud2dev(1): a device's thing model from the Tuya cloud, as a .device file.  It links the
# library's parts it needs by name (not exported from the shared library), and finds HTTPS the way
# any program does, by tuya_cloud_use_https.
bin_PROGRAMS = cloud2dev
cloud2dev_SOURCES = tools/cloud2dev.c src/tuya_unquote.c
cloud2dev_CPPFLAGS = -I$(top_srcdir)/include -I$(top_srcdir)/src -I$(top_srcdir)/src/core \
	-I$(top_srcdir)/src/model -I$(top_srcdir)/src/cloud
cloud2dev_CFLAGS = -std=c17 -D_DEFAULT_SOURCE
cloud2dev_LDADD = src/libmodel.la src/libmodel_dev.la src/libcloud_json.la src/libcore.la src/libseatuya.la
dist_man_MANS += cloud2dev.1

# seatuya-report(1): finds the user's devices whose product seatuya does not know, makes their
# models from the cloud, and sends a report only on the user's yes.  It uses only the public
# calls of libseatuya.  seatuya-collect(8) is the CGI receiver of those reports.
bin_PROGRAMS += seatuya-report
seatuya_report_SOURCES = tools/seatuya-report.c
seatuya_report_CPPFLAGS = -I$(top_srcdir)/include
seatuya_report_CFLAGS = -std=c17 -D_DEFAULT_SOURCE
seatuya_report_LDADD = src/libseatuya.la
sbin_PROGRAMS = seatuya-collect
seatuya_collect_SOURCES = src/tuya_unquote.c tools/seatuya-collect.c tools/collect.c tools/collect.h
seatuya_collect_CPPFLAGS = -I$(top_srcdir)/include -I$(top_srcdir)/src -I$(top_srcdir)/src/core \
	-I$(top_srcdir)/src/model -I$(top_srcdir)/src/cloud -I$(top_srcdir)/tools
seatuya_collect_CFLAGS = -std=c17 -D_DEFAULT_SOURCE
seatuya_collect_LDADD = src/libmodel.la src/libmodel_dev.la src/libcloud_json.la src/libcore.la src/libseatuya.la
nodist_seatuya_collect_SOURCES = collect_dir.c
BUILT_SOURCES = collect_dir.c
CLEANFILES_COLLECT = collect_dir.c
collect_dir.c: Makefile
	printf '%s\n' '/* made by make from Makefile: seatuya-collect(8)'"'"'s directory */' \
	    'extern const char tuya_collect_default_dir[];' \
	    'const char tuya_collect_default_dir[] = "$(localstatedir)/lib/seatuya-collect";' > $@.tmp
	mv $@.tmp $@
dist_man_MANS += seatuya-report.1 seatuya-collect.8 tuya_report.3 seatuya-report.journal.5

# the fake HTTPS transport the report test loads in place of libseatuya_cloud
check_LTLIBRARIES = tests/libfake_https.la
tests_libfake_https_la_SOURCES = tests/report/fake_https.c
tests_libfake_https_la_CPPFLAGS = -I$(top_srcdir)/include
tests_libfake_https_la_LDFLAGS = -module -avoid-install -shared -rpath /nowhere
tests_libfake_https_la_LIBADD = src/libseatuya.la
CLEANFILES = $(CLEANFILES_COLLECT) tools/genapi tools/devfmt tools/tuyalocal2dev tools/*.o

api: tools/genapi
	tools/genapi -o $(srcdir)/include/seatuya.h -s $(srcdir)/src/seatuya.sym \
	    -b python=$(srcdir)/bindings/python/seatuya_ffi.py \
	    -b cpp=$(srcdir)/bindings/cpp/seatuya_gen.hpp \
	    -b rust=$(srcdir)/bindings/rust/src/sys.rs \
	    -b rustchecked=$(srcdir)/bindings/rust/src/checked.rs \
	    -b ruby=$(srcdir)/bindings/ruby/seatuya_ffi.rb \
	    -b js=$(srcdir)/bindings/node/seatuya_ffi.js \
	    -b ts=$(srcdir)/bindings/node/seatuya_ffi.d.ts \
	    -b java=$(srcdir)/bindings/java/org/seatuya/SeatuyaFFI.java \
	    -b csharp=$(srcdir)/bindings/csharp/SeatuyaFFI.g.cs \
	    -b go=$(srcdir)/bindings/go/raw/raw.go \
	    -b gocb=$(srcdir)/bindings/go/raw/callbacks.go \
	    -b php=$(srcdir)/bindings/php/SeatuyaFFI.php \
	    -b swift=$(srcdir)/bindings/swift/Seatuya/SeatuyaFFI.swift \
	    -b swiftshim=$(srcdir)/bindings/swift/CSeatuya/shim.h \
	    -b lua=$(srcdir)/bindings/lua/seatuya_ffi.lua \
	    -b perl=$(srcdir)/bindings/perl/SeatuyaFFI.pm \
	    -b r=$(srcdir)/bindings/r/seatuya_ffi.R \
	    -b rc=$(srcdir)/bindings/r/seatuya_ffi.c \
	    -b dart=$(srcdir)/bindings/dart/lib/seatuya_ffi.dart \
	    -b ada=$(srcdir)/bindings/ada/seatuya_ffi.ads \
	    -b adabody=$(srcdir)/bindings/ada/seatuya_ffi.adb \
	    -b haskell=$(srcdir)/bindings/haskell/Seatuya/FFI.hs \
	    -b ocaml=$(srcdir)/bindings/ocaml/seatuya_ffi.ml \
	    -b ocamlc=$(srcdir)/bindings/ocaml/seatuya_ffi_stubs.c \
	    -b tcl=$(srcdir)/bindings/tcl/seatuya_ffi.c \
	    -b guile=$(srcdir)/bindings/guile/seatuya/ffi.scm \
	    -b fortran=$(srcdir)/bindings/fortran/seatuya_ffi.f90 \
	    -b d=$(srcdir)/bindings/d/seatuya/ffi.d \
	    -b cl=$(srcdir)/bindings/common-lisp/seatuya-ffi.lisp \
	    -b erlnif=$(srcdir)/bindings/erlang/c_src/seatuya_nif.c \
	    -b erlang=$(srcdir)/bindings/erlang/src/seatuya_nif.erl \
	    -b erlhrl=$(srcdir)/bindings/erlang/include/seatuya.hrl \
	    -b crystal=$(srcdir)/bindings/crystal/src/seatuya/lib.cr \
	    -b pascal=$(srcdir)/bindings/pascal/seatuya_ffi.pas \
	    -b vala=$(srcdir)/bindings/vala/seatuya-raw.vapi \
	    -b racketchecked=$(srcdir)/bindings/racket/seatuya/checked.rkt \
	    -b racket=$(srcdir)/bindings/racket/seatuya/ffi.rkt \
	    $(srcdir)/api/seatuya.api
	@echo "wrote include/seatuya.h, src/seatuya.sym and the bindings from api/seatuya.api"
.PHONY: api

# for the maintainer only: regenerate src/seatuya_conf.c and src/tinytuya_conf.c from grammars/
# (needs hbnf, which the build does not):
#     make regen-parsers HBNF=/path/to/hbnf HBNF_TEMPLATES=/path/to/hbnf/templates
HBNF = hbnf
HBNF_TEMPLATES =
regen-parsers:
	HBNF='$(HBNF)' HBNF_TEMPLATES='$(HBNF_TEMPLATES)' sh $(srcdir)/tools/regen-parsers.sh
.PHONY: regen-parsers

# libFuzzer targets for what comes off the network, under ASan and UBSan
# (POLICIES 6.7); needs clang.  make fuzz FUZZ_TIME=SECS for longer runs.
fuzz:
	cd tests && $(MAKE) $(AM_MAKEFLAGS) fuzz
.PHONY: fuzz

# The device database (POLICIES 4.8): db/ holds one seatuya-device(5) file per model.  devfmt(1) reads
# and writes that format, tuyalocal2dev(1) imports tuya-local's YAML into db/ (make import-tuya-local);
# both are tools of the build, not installed, made with the parser hbnf generated from
# grammars/seatuya-device.hbnf (src/model/device_parse.c) and from grammars/tuya-device.yaml.hbnf
# (tools/tuya_yaml.c).  Each hbnf parser exports parse_text, so each is renamed where it is compiled.
MODEL_CC = $(CC) $(CFLAGS) -std=c17 -I. -I$(srcdir)/src/core -I$(srcdir)/src/model -I$(srcdir)/include -I$(srcdir)/tools
MODEL_OBJ = tools/devmodel.o tools/devfile.o tools/catbuild.o tools/tool.o tools/sa.o tools/sha256.o
MODEL_HDR = src/model/catbuild.h include/seatuya_catalog.h src/model/devmodel.h src/model/devfile.h src/model/device_kw.h src/model/hbnf_tape.h \
	src/core/sa.h tools/tool.h
tools/devmodel.o: src/model/devmodel.c $(MODEL_HDR)
	$(MODEL_CC) -c $(srcdir)/src/model/devmodel.c -o $@
tools/devfile.o: src/model/devfile.c src/model/device_parse.c $(MODEL_HDR)
	$(MODEL_CC) -Dparse_text=tuya_device_parse_text -Wno-unused-variable -c $(srcdir)/src/model/devfile.c -o $@
tools/catbuild.o: src/model/catbuild.c src/model/catbuild.h $(MODEL_HDR)
	$(MODEL_CC) -c $(srcdir)/src/model/catbuild.c -o $@
tools/tool.o: tools/tool.c $(MODEL_HDR)
	$(MODEL_CC) -c $(srcdir)/tools/tool.c -o $@
tools/sa.o: src/core/sa.c src/core/sa.h
	$(MODEL_CC) -c $(srcdir)/src/core/sa.c -o $@
tools/sha256.o: src/core/vendor/sha256.c src/core/vendor/sha256.h
	$(MODEL_CC) -c $(srcdir)/src/core/vendor/sha256.c -o $@
tools/devfmt: tools/devfmt.c $(MODEL_OBJ)
	$(MODEL_CC) -o $@ $(srcdir)/tools/devfmt.c $(MODEL_OBJ) -lm
tools/tuyalocal2dev: tools/tuyalocal2dev.c tools/yamldoc.c tools/tuya_yaml.c $(MODEL_OBJ)
	$(MODEL_CC) -Dparse_text=yaml_parse_text -o $@ $(srcdir)/tools/tuyalocal2dev.c $(MODEL_OBJ) -lm

# tuya-local (MIT) is not kept in this tree: db/ is what was made from it, and db/LICENSE.tuya-local
# is its licence.  make update-db TUYA_LOCAL_REV=<release tag> fetches a release into vendor/tuya-local
# (git, the network; untracked), and make import-tuya-local brings db/ up to it: each model is written
# anew unless it was edited by hand since the last import (tuyalocal2dev(1) names those).
TUYA_LOCAL_URL = https://github.com/make-all/tuya-local
TUYA_LOCAL_REV =
update-db:
	@test -n "$(TUYA_LOCAL_REV)" || { echo "make update-db TUYA_LOCAL_REV=<release tag>"; exit 2; }
	$(RM) -r $(srcdir)/vendor/tuya-local.new
	git clone -q --depth 1 --branch '$(TUYA_LOCAL_REV)' '$(TUYA_LOCAL_URL)' $(srcdir)/vendor/tuya-local.new
	$(RM) -r $(srcdir)/vendor/tuya-local
	$(MKDIR_P) $(srcdir)/vendor/tuya-local
	mv $(srcdir)/vendor/tuya-local.new/custom_components $(srcdir)/vendor/tuya-local.new/LICENSE.md \
	    $(srcdir)/vendor/tuya-local.new/ACKNOWLEDGEMENTS.md $(srcdir)/vendor/tuya-local/
	printf '%s %s %s\n' '$(TUYA_LOCAL_REV)' "$$(git -C $(srcdir)/vendor/tuya-local.new rev-parse HEAD)" \
	    '$(TUYA_LOCAL_URL)' > $(srcdir)/vendor/tuya-local/VERSION
	$(RM) -r $(srcdir)/vendor/tuya-local.new
	@echo "now: make import-tuya-local"
.PHONY: update-db
TUYA_LOCAL_DEVICES = $(srcdir)/vendor/tuya-local/custom_components/tuya_local/devices
import-tuya-local: tools/tuyalocal2dev
	tools/tuyalocal2dev -r "$$(cut -d' ' -f1 $(srcdir)/vendor/tuya-local/VERSION)" $(TUYA_LOCAL_DEVICES) $(srcdir)/db
.PHONY: import-tuya-local

EXTRA_DIST += grammars/tuya-cloud.json.hbnf src/cloud/https/cloud_tcp.c src/cloud/https/cloud_https_libtls.c src/cloud/https/cloud_https_openssl.c src/cloud/https/cloud_https_none.c tests/model/test_locale.c tests/cloud2dev.sh tests/report.sh tests/collect.sh tests/report/run.sh tests/report/fake_https.c tests/collect/run.sh tests/fuzz/fuzz_collect.c tests/cloud/test_cloud.c tests/cloud/test_report.c tuya_report.3 seatuya-report.journal.5 PRIVACY src/cloud/report_url.c.in tests/cloud/isv300w.device tests/cloud/isv300w-thing-model.json tests/cloud/README tests/class/test_codec.c tests/class/test_bf.c tests/class/test_class.c quirks/README quirks/device_example_quirks.c tests/model/test_entity.c tests/model/test_model.c tests/model/test_models_api.c tests/entity/expected.txt \
	research/2026-12-03-entity src/model/catbuild.c src/model/catbuild.h src/model/catalog.c tools/gencat.c gencat.1 tests/test_catalog.c \
	src/model/devmodel.c src/model/devmodel.h src/model/devfile.c src/model/devfile.h \
	src/model/device_kw.h src/model/hbnf_tape.h src/model/device_parse.c \
	tools/tool.c tools/tool.h tools/devfmt.c tools/tuyalocal2dev.c tools/yamldoc.c tools/tuya_yaml.c \
	grammars/seatuya-device.hbnf grammars/tuya-device.yaml.hbnf grammars/yaml-tokens.hbnf \
	seatuya-device.5 tuya-device.yaml.5 tuyalocal2dev.1 devfmt.1 \
	tests/device.sh research/2026-12-03-db research/2026-12-03-hbnf-yaml
dist-hook:
	cp -R $(srcdir)/db $(distdir)/db
	cp -R $(srcdir)/tests/device $(distdir)/tests/

# The device catalogue: gencat turns db/ (and db/amend) into one C file per model under catalog.d/,
# compiled and archived; the linker pulls only the models a program references.  gencat runs on the
# build machine.  It is made again when a model is added or removed (the directories change); after
# editing a file in db/, delete catalog.d/.stamp.
if CATALOG
CATALOG_STAMP = catalog.d/.stamp
tools/gencat: tools/gencat.c $(MODEL_OBJ)
	$(MODEL_CC) -o $@ $(srcdir)/tools/gencat.c $(MODEL_OBJ) -lm
$(CATALOG_STAMP): tools/gencat $(srcdir)/db $(srcdir)/db/amend
	@mkdir -p catalog.d
	@cp $(srcdir)/quirks/device_*_quirks.c catalog.d/ 2>/dev/null || true
	@if test "$(CATALOG_MODE)" = grouped; then \
	    echo "generating the catalogue (by category)"; \
	    tools/gencat --by-category $(srcdir)/db catalog.d $(CATALOG_DEVICES); \
	else \
	    echo "generating the catalogue (one object per model)"; \
	    tools/gencat $(srcdir)/db catalog.d $(CATALOG_DEVICES); \
	fi
	@touch $@
catalog.o: src/model/catalog.c include/seatuya_catalog.h
	$(CC) $(CFLAGS) -std=c17 -I. -I$(srcdir)/include -c $(srcdir)/src/model/catalog.c -o $@
model_cat.o: src/model/model.c src/model/entity_internal.h include/seatuya_catalog.h
	$(CC) $(CFLAGS) -std=c17 -I. -I$(srcdir)/include -I$(srcdir)/src/core -I$(srcdir)/src/model -c $(srcdir)/src/model/model.c -o $@
libseatuya_catalog.a: $(CATALOG_STAMP) catalog.o model_cat.o
	@set -e; for c in catalog.d/*.c; do o="$${c%.c}.o"; \
	    { test "$$o" -nt "$$c" && test "$$o" -nt $(srcdir)/include/seatuya_catalog.h; } || \
	        $(CC) $(CFLAGS) -std=c17 -I. -I$(srcdir)/include -Wno-unused-variable -c "$$c" -o "$$o"; \
	done
	@$(RM) $@
	@find catalog.d -name '*.o' -print0 | xargs -0 $(AR) rc $@
	$(AR) rc $@ catalog.o model_cat.o
	$(RANLIB) $@
tests/test_catalog: tests/test_catalog.c libseatuya_catalog.a
	$(CC) $(CFLAGS) -std=c17 -I. -I$(srcdir)/include -o $@ $(srcdir)/tests/test_catalog.c libseatuya_catalog.a
tests/test_model: tests/model/test_model.c libseatuya_catalog.a $(MODEL_LIBS)
	$(MODEL_CC) -I$(srcdir)/src/core -o $@ $(srcdir)/tests/model/test_model.c libseatuya_catalog.a $(MODEL_LIBS) -lm
# The class layer (seatuya_class.h) is in libseatuya itself (src/class/): a program's view of a
# device by role, "turn on", "set the temperature".  Its calls that a binding can make are in
# api/seatuya.api (seatuya.h); the rest (those that pass a tuya_value_t or a catalogue pointer) are
# C only and exported by src/seatuya_c.sym.  CLASS_CC builds its tests.
CLASS_CC = $(CC) $(CFLAGS) -std=c17 -I. -I$(srcdir)/include -I$(srcdir)/src/core
tests/test_class: tests/class/test_class.c libseatuya_catalog.a $(MODEL_LIBS)
	$(CLASS_CC) -D_DEFAULT_SOURCE -I$(srcdir)/src/core -o $@ $(srcdir)/tests/class/test_class.c libseatuya_catalog.a $(MODEL_LIBS) -lm
tests/test_codec: tests/class/test_codec.c libseatuya_catalog.a $(MODEL_LIBS)
	$(CLASS_CC) -o $@ $(srcdir)/tests/class/test_codec.c libseatuya_catalog.a $(MODEL_LIBS) -lm
tests/test_bf: tests/class/test_bf.c libseatuya_catalog.a $(MODEL_LIBS)
	$(CLASS_CC) -o $@ $(srcdir)/tests/class/test_bf.c libseatuya_catalog.a $(MODEL_LIBS) -lm
check_DATA += libseatuya_catalog.a tests/test_catalog tests/test_model tests/test_codec tests/test_bf tests/test_class
TESTS += tests/test_catalog tests/test_model tests/test_codec tests/test_bf tests/test_class
all-local: libseatuya_catalog.a
install-exec-local:
	$(MKDIR_P) $(DESTDIR)$(libdir)
	$(INSTALL_DATA) libseatuya_catalog.a $(DESTDIR)$(libdir)/libseatuya_catalog.a
uninstall-local:
	$(RM) $(DESTDIR)$(libdir)/libseatuya_catalog.a
CLEANFILES += tools/gencat tests/test_catalog tests/test_model tests/test_codec tests/test_bf tests/test_class libseatuya_catalog.a catalog.o model_cat.o
endif

# catalog.d (when built) and the report and collect tests' directories
clean-local:
	$(RM) -r catalog.d test_report_prog.d test_collect.d

# the entity layer against tuya-local's own code: research/2026-12-03-entity's oracle ran
# tuya-local's device_config.py on made-up states; test_entity builds each model from db/ and
# compares every answer.  It links the library's own objects (the layers' internals are not exported).
MODEL_LIBS = src/.libs/libmodel.a src/.libs/libmodel_dev.a src/.libs/libcore.a
tests/test_entity: tests/model/test_entity.c $(MODEL_LIBS)
	$(MODEL_CC) -I$(srcdir)/src/core -o $@ $(srcdir)/tests/model/test_entity.c $(MODEL_LIBS) -lm
tests/test_models_api: tests/model/test_models_api.c $(MODEL_LIBS)
	$(MODEL_CC) -D_DEFAULT_SOURCE -I$(srcdir)/src/core -o $@ $(srcdir)/tests/model/test_models_api.c $(MODEL_LIBS) -lm
# numbers mean the same in every locale (a model's scale of 0.1 read under a German locale was 0);
# skipped where no decimal-comma locale is installed
tests/test_locale: tests/model/test_locale.c $(MODEL_LIBS)
	$(MODEL_CC) -D_DEFAULT_SOURCE -I$(srcdir)/src/core -o $@ $(srcdir)/tests/model/test_locale.c $(MODEL_LIBS) -lm
# the Tuya cloud client on a fake transport (the signature, the token, the calls, tuya_thing2dev)
tests/test_cloud: tests/cloud/test_cloud.c $(MODEL_LIBS) src/.libs/libcloud_json.a
	$(MODEL_CC) -D_DEFAULT_SOURCE -I$(srcdir)/src/core -I$(srcdir)/src/cloud -I$(srcdir)/src -o $@ $(srcdir)/tests/cloud/test_cloud.c $(srcdir)/src/tuya_unquote.c src/.libs/libmodel.a src/.libs/libcloud_json.a src/.libs/libmodel_dev.a src/.libs/libcore.a -lm $(LIBS)
tests/test_report: tests/cloud/test_report.c $(MODEL_LIBS) src/.libs/libcloud_json.a
	$(MODEL_CC) -D_DEFAULT_SOURCE -I$(srcdir)/src/core -I$(srcdir)/src/cloud -I$(srcdir)/src -o $@ $(srcdir)/tests/cloud/test_report.c $(srcdir)/src/tuya_unquote.c src/.libs/libmodel.a src/.libs/libcloud_json.a src/.libs/libmodel_dev.a src/.libs/libcore.a -lm $(LIBS)
CLEANFILES += tests/test_entity tests/test_models_api tests/test_locale tests/test_cloud tests/test_report

# the models, for the library to read at run time: $(datadir)/seatuya/devices (seatuya.h, "Models and
# entities"); the library itself holds none, and a program that wants them compiled in links
# libseatuya_catalog.a
install-data-local:
	$(MKDIR_P) $(DESTDIR)$(datadir)/seatuya/devices
	for f in $(srcdir)/db/*.device; do $(INSTALL_DATA) "$$f" $(DESTDIR)$(datadir)/seatuya/devices/; done
uninstall-hook:
	$(RM) -r $(DESTDIR)$(datadir)/seatuya/devices
