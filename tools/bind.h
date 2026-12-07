/*
 * bind.h -- what genapi's binding writers share (genapi -b LANG=FILE).
 * Each writer makes one language's raw layer from the description: every
 * call, enum and constant, with the arguments' roles (seatuya.api(5))
 * applied and every string's owner respected.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#ifndef SEATUYA_TOOLS_BIND_H
#define SEATUYA_TOOLS_BIND_H

#include <stddef.h>

#include "api.h"
#include "out.h"

/* a writer: the binding for A into O; 0, or -1 with the reason in ERR */
typedef int (*bind_fn)(struct out *o, const struct api *a, char *err, size_t errlen);

int bind_python(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_cpp(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_rust(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_rust_checked(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_ruby(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_js(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_java(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_csharp(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_go(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_php(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_swift(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_swiftshim(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_lua(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_perl(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_r(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_rc(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_dart(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_ada(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_adabody(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_haskell(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_ocaml(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_ocamlc(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_tcl(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_guile(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_fortran(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_d(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_cl(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_erlnif(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_erlang(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_erlhrl(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_crystal(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_pascal(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_vala(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_racket(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_racket_checked(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_gocb(struct out *o, const struct api *a, char *err, size_t errlen);
int bind_ts(struct out *o, const struct api *a, char *err, size_t errlen);

/* the writer for LANG, or NULL */
bind_fn bind_find(const char *lang);
/* the languages there are writers for, comma-separated */
const char *bind_languages(void);

/* an argument's role: "in" when it gives none */
const char *bind_role(const struct api_arg *arg);
/* 1 when ARG's role is ROLE */
int bind_is(const struct api_arg *arg, const char *role);
/* the value of an enum's I-th member, counting on from the last given */
long bind_enum_value(const struct api_item *e, size_t i);
/* how many leading characters every member of E shares, up to and
   including an underscore ("TUYA_PROTO_V31", "TUYA_PROTO_V35": 11) */
size_t bind_enum_prefix(const struct api_item *e);
/* 1 when some call returns a string the caller frees with
   tuya_free_string: only then do the bindings get their helper for such
   strings, which calls it */
int bind_has_caller(const struct api *a);
/* 1 when some call has an argument of role ROLE ("frame") */
int bind_has_role(const struct api *a, const char *role);
/* 1 when some call has an argument of the C type TYPE ("bool") */
int bind_has_type(const struct api *a, const char *type);
/* NAME without a leading "tuya_", in CamelCase: "tuya_socket_state" is
   "SocketState"; into O */
void bind_camel(struct out *o, const char *name);
/* the line, for a file's head, that says it is made by genapi */
const char *bind_made(void);

#endif /* SEATUYA_TOOLS_BIND_H */
