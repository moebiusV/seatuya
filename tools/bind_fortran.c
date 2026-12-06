/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_fortran.c -- genapi's writer of the raw layer of the Fortran
 * binding, bindings/fortran/seatuya_ffi.f90 (writer "fortran"): the module
 * seatuya_ffi, Fortran 2008 over iso_c_binding, no C.  For each call a
 * private bind(C) interface and a public wrapper under the C name with
 * Fortran's types: a string argument is character(len=*), "" passed as
 * NULL; a string result is an allocatable character, "" for NULL; an out
 * argument is an intent(out) dummy; bytes are an integer(c_int8_t) array
 * whose size is passed for the length, a buffer the call fills is such an
 * array given whole (its size the capacity), an array a default integer
 * array; a uint16_t is a default integer from 0 to 65535 (Fortran has no
 * unsigned type); a bool is a logical.  Handles are type(c_ptr), freed by
 * their free call; a callback is a type(c_funptr) from c_funloc of a
 * bind(C) procedure with the callback's abstract interface.  Constants
 * and enum members are integer parameters.  Fortran ignores case, so two
 * names that differ only in case fail generation.  The idiomatic layer is
 * seatuya.f90, by hand.  Copyright (c) 2026 David Walther.  ISC licence:
 * see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "fortran: %s: no conversion for \"%s\"", name, type);
	return -1;
}

static const struct api_item *
callback_of(const struct api *a, const char *t)
{
	for (size_t i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the typedef T names with STARS stars after it ("const " allowed), or NULL */
static const struct api_item *
handle_of(const struct api *a, const char *t, const char *stars)
{
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;

	for (size_t i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t n;
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(s, it->name, n) == 0 && s[n] == ' ' && strcmp(s + n + 1, stars) == 0)
			return it;
	}
	return NULL;
}

static int
is_enum(const char *t)
{
	return strncmp(t, "enum ", 5) == 0 && !strchr(t, '*');
}

/* the C type T by value, as iso_c_binding names it; NULL for none */
static const char *
ckind(const char *t)
{
	if (strcmp(t, "int") == 0 || is_enum(t))
		return "integer(c_int)";
	if (strcmp(t, "int32_t") == 0)
		return "integer(c_int32_t)";
	if (strcmp(t, "uint16_t") == 0)
		return "integer(c_int16_t)";
	if (strcmp(t, "intptr_t") == 0)
		return "integer(c_intptr_t)";
	if (strcmp(t, "double") == 0)
		return "real(c_double)";
	if (strcmp(t, "bool") == 0)
		return "logical(c_bool)";
	return NULL;
}

/* one argument's declaration in the bind(C) interface */
static int
raw_decl(struct out *o, const struct api *a, const struct api_arg *ar)
{
	const char *ty = ar->type, *k;

	puts_(o, "      ");
	if (bind_is(ar, "out")) {
		if (handle_of(a, ty, "**") || strcmp(ty, "const char **") == 0)
			puts_(o, "type(c_ptr), intent(out)");
		else if (strncmp(ty, "enum ", 5) == 0)
			puts_(o, "integer(c_int), intent(out)");
		else
			return -1;
		putv(o, " :: ", ar->name, "\n", NULL);
	} else if (bind_is(ar, "bytes"))
		putv(o, "integer(c_int8_t), intent(in) :: ", ar->name, "(*)\n", NULL);
	else if (bind_is(ar, "buffer"))
		putv(o, "integer(c_int8_t), intent(inout) :: ", ar->name, "(*)\n", NULL);
	else if (bind_is(ar, "array"))
		putv(o, "integer(c_int16_t), intent(in) :: ", ar->name, "(*)\n", NULL);
	else if (callback_of(a, ty))
		putv(o, "type(c_funptr), value :: ", ar->name, "\n", NULL);
	else if (strchr(ty, '*'))
		putv(o, "type(c_ptr), value :: ", ar->name, "\n", NULL);
	else if ((k = ckind(ty)))
		putv(o, k, ", value :: ", ar->name, "\n", NULL);
	else
		return -1;
	return 0;
}

/* the result's kind in the bind(C) interface; NULL for void */
static const char *
raw_result(const struct api *a, const char *t)
{
	(void)a;
	if (strcmp(t, "void") == 0)
		return NULL;
	if (strchr(t, '*'))
		return "type(c_ptr)";
	return ckind(t);
}

/* an argument the wrapper does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "len") || bind_is(ar, "count") || bind_is(ar, "cap");
}

/* "a, b, c" broken over lines when long, after PREFIX (already written) */
static void
arglist(struct out *o, const char **names, size_t n, size_t col)
{
	for (size_t i = 0; i < n; i++) {
		size_t w = strlen(names[i]) + 2;
		if (i && col + w > 88) {
			puts_(o, ", &\n          ");
			col = 10;
		} else if (i) {
			puts_(o, ", ");
			col += 2;
		}
		puts_(o, names[i]);
		col += w - 2;
	}
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen,
     int iface)
{
	size_t i, n = 0;
	const char *t = it->returns, *rk = raw_result(a, t);
	const char *names[16];
	char buf[16][96];
	int sub = rk == NULL;

	if (it->result == API_RESULT_CALLER)
		return fail(err, errlen, it->name, "a string the caller frees");
	if (it->nargs > 16)
		return fail(err, errlen, it->name, "more than 16 arguments");
	if (!sub && strchr(t, '*') && strcmp(t, "const char *") != 0 && !handle_of(a, t, "*"))
		return fail(err, errlen, it->name, t);

	if (iface) {
		/* the bind(C) interface */
		for (i = 0; i < it->nargs; i++)
			names[i] = it->args[i].name;
		putv(o, "    ", sub ? "subroutine" : "function", " c_", it->name, "(", NULL);
		arglist(o, names, it->nargs, 20 + strlen(it->name));
		putv(o, ") &\n        bind(C, name=\"", it->name, "\")", NULL);
		if (!sub)
			puts_(o, " result(r)");
		puts_(o, "\n      import\n");
		for (i = 0; i < it->nargs; i++)
			if (raw_decl(o, a, &it->args[i]) != 0)
				return fail(err, errlen, it->name, it->args[i].type);
		if (!sub)
			putv(o, "      ", rk, " :: r\n", NULL);
		putv(o, "    end ", sub ? "subroutine" : "function", " c_", it->name, "\n", NULL);
		return 0;
	}

	/* the wrapper */
	for (i = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			names[n++] = it->args[i].name;
	putv(o, "\n  !> ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "  !! Deprecated: ", it->deprecated, ".\n", NULL);
	putv(o, "  ", sub ? "subroutine " : "function ", it->name, "(", NULL);
	arglist(o, names, n, 14 + strlen(it->name));
	puts_(o, ")");
	if (!sub)
		puts_(o, " result(res)");
	puts_(o, "\n");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *ty = ar->type, *nm = ar->name;
		if (skipped(ar))
			continue;
		if (bind_is(ar, "out")) {
			if (strcmp(ty, "const char **") == 0)
				putv(o, "    character(len=:), allocatable, intent(out) :: ", nm, "\n", NULL);
			else if (handle_of(a, ty, "**"))
				putv(o, "    type(c_ptr), intent(out) :: ", nm, "\n", NULL);
			else
				putv(o, "    integer, intent(out) :: ", nm, "\n", NULL);
		} else if (bind_is(ar, "bytes"))
			putv(o, "    integer(c_int8_t), intent(in) :: ", nm, "(:)\n", NULL);
		else if (bind_is(ar, "buffer"))
			putv(o, "    integer(c_int8_t), intent(inout) :: ", nm, "(:)\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "    integer, intent(in) :: ", nm, "(:)\n", NULL);
		else if (callback_of(a, ty))
			putv(o, "    type(c_funptr), intent(in) :: ", nm, "\n", NULL);
		else if (strcmp(ty, "const char *") == 0)
			putv(o, "    character(len=*), intent(in) :: ", nm, "\n", NULL);
		else if (strchr(ty, '*'))
			putv(o, "    type(c_ptr), intent(in) :: ", nm, "\n", NULL);
		else if (strcmp(ty, "double") == 0)
			putv(o, "    real(c_double), intent(in) :: ", nm, "\n", NULL);
		else if (strcmp(ty, "bool") == 0)
			putv(o, "    logical, intent(in) :: ", nm, "\n", NULL);
		else if (ckind(ty))
			putv(o, "    integer, intent(in) :: ", nm, "\n", NULL);
		else
			return fail(err, errlen, it->name, ty);
	}
	if (!sub) {
		if (strcmp(t, "const char *") == 0)
			puts_(o, "    character(len=:), allocatable :: res\n");
		else if (strchr(t, '*'))
			puts_(o, "    type(c_ptr) :: res\n");
		else if (strcmp(t, "bool") == 0)
			puts_(o, "    logical :: res\n");
		else if (strcmp(t, "intptr_t") == 0)
			puts_(o, "    integer(c_intptr_t) :: res\n");
		else
			puts_(o, "    integer :: res\n");
	}
	/* locals */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name;
		if (bind_is(ar, "out") && strcmp(ar->type, "const char **") == 0)
			putv(o, "    type(c_ptr) :: o_", nm, "\n", NULL);
		else if (bind_is(ar, "out") && !handle_of(a, ar->type, "**"))
			putv(o, "    integer(c_int) :: o_", nm, "\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "    integer(c_int16_t) :: a_", nm, "(max(1, size(", nm, ")))\n"
			    "    integer :: i_\n", NULL);
		else if (strcmp(ar->type, "const char *") == 0 && !ar->role)
			putv(o, "    character(kind=c_char), allocatable, target :: s_", nm, "(:)\n", NULL);
	}
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name;
		if (bind_is(ar, "array"))
			putv(o, "    a_", nm, "(1:size(", nm, ")) = [(u16(", nm, "(i_)), i_ = 1, size(", nm, "))]\n",
			    NULL);
		else if (strcmp(ar->type, "const char *") == 0 && !ar->role)
			putv(o, "    call to_c(", nm, ", s_", nm, ")\n", NULL);
	}

	/* the actual arguments */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name, *ty = ar->type;
		if (bind_is(ar, "out"))
			snprintf(buf[i], sizeof buf[i],
			    handle_of(a, ty, "**") && strcmp(ty, "const char **") != 0 ? "%s" : "o_%s", nm);
		else if (bind_is(ar, "len") || bind_is(ar, "cap"))
			snprintf(buf[i], sizeof buf[i], "int(size(%s), c_int)", it->args[i - 1].name);
		else if (bind_is(ar, "count"))
			snprintf(buf[i], sizeof buf[i], "int(size(%s), c_int)", it->args[i - 1].name);
		else if (bind_is(ar, "array"))
			snprintf(buf[i], sizeof buf[i], "a_%s", nm);
		else if (strcmp(ty, "const char *") == 0)
			snprintf(buf[i], sizeof buf[i], "cptr(%s, s_%s)", nm, nm);
		else if (strcmp(ty, "uint16_t") == 0)
			snprintf(buf[i], sizeof buf[i], "u16(%s)", nm);
		else if (strcmp(ty, "bool") == 0)
			snprintf(buf[i], sizeof buf[i], "logical(%s, c_bool)", nm);
		else if (strcmp(ty, "int") == 0 || is_enum(ty))
			snprintf(buf[i], sizeof buf[i], "int(%s, c_int)", nm);
		else if (strcmp(ty, "int32_t") == 0)
			snprintf(buf[i], sizeof buf[i], "int(%s, c_int32_t)", nm);
		else
			snprintf(buf[i], sizeof buf[i], "%s", nm);
		names[i] = buf[i];
	}
	if (sub)
		putv(o, "    call c_", it->name, "(", NULL);
	else if (strcmp(t, "const char *") == 0)
		putv(o, "    res = fstr(c_", it->name, "(", NULL);
	else if (strcmp(t, "uint16_t") == 0)
		putv(o, "    res = from_u16(c_", it->name, "(", NULL);
	else if (strcmp(t, "bool") == 0)
		putv(o, "    res = logical(c_", it->name, "(", NULL);
	else if (strchr(t, '*') || strcmp(t, "intptr_t") == 0)
		putv(o, "    res = c_", it->name, "(", NULL);
	else
		putv(o, "    res = int(c_", it->name, "(", NULL);
	arglist(o, names, it->nargs, 16 + strlen(it->name));
	if (sub || strchr(t, '*') || strcmp(t, "intptr_t") == 0)
		puts_(o, strcmp(t, "const char *") == 0 ? "))\n" : ")\n");
	else
		puts_(o, "))\n");
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") && strcmp(it->args[i].type, "const char **") == 0)
			putv(o, "    ", it->args[i].name, " = fstr(o_", it->args[i].name, ")\n", NULL);
		else if (bind_is(&it->args[i], "out") && !handle_of(a, it->args[i].type, "**"))
			putv(o, "    ", it->args[i].name, " = int(o_", it->args[i].name, ")\n", NULL);
	putv(o, "  end ", sub ? "subroutine " : "function ", it->name, "\n", NULL);
	return 0;
}

/* every name lower-cased, with no two the same */
static int
distinct(const struct api *a, char *err, size_t errlen)
{
	const char *seen[1024];
	size_t n = 0, i, j, k;

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		const char *names[128];
		size_t nn = 0;
		if (it->kind == API_CALL || it->kind == API_CONST)
			names[nn++] = it->name;
		else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues && nn < 128; j++)
				names[nn++] = it->values[j].name;
		for (j = 0; j < nn; j++) {
			for (k = 0; k < n; k++)
				if (strcasecmp(seen[k], names[j]) == 0) {
					snprintf(err, errlen, "fortran: %s and %s differ only in case",
					    seen[k], names[j]);
					return -1;
				}
			if (n < sizeof seen / sizeof *seen)
				seen[n++] = names[j];
		}
	}
	return 0;
}

int
bind_fortran(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	if (distinct(a, err, errlen) != 0)
		return -1;
	putv(o,
	    "! seatuya_ffi.f90 -- the raw layer of seatuya's Fortran binding: the\n"
	    "! module seatuya_ffi, over iso_c_binding.\n"
	    "! ", bind_made(), "\n"
	    "! Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "!\n"
	    "! Every call of libseatuya (seatuya(3)) under its C name, with Fortran's\n"
	    "! types: a string is character(len=*), \"\" passed as NULL, and a string\n"
	    "! result an allocatable character, \"\" for NULL; an out argument is an\n"
	    "! intent(out) dummy; bytes are an integer(c_int8_t) array, and a buffer\n"
	    "! the call fills is such an array given whole; a data point's number is\n"
	    "! a default integer from 0 to 65535.  Handles are type(c_ptr), freed by\n"
	    "! their free call alone.  A callback is c_funloc of a bind(C) procedure\n"
	    "! with the callback's abstract interface.  Fortran 2008; link with\n"
	    "! -lseatuya.  The idiomatic layer is the module seatuya.\n"
	    "module seatuya_ffi\n"
	    "  use, intrinsic :: iso_c_binding\n"
	    "  implicit none\n"
	    "  private\n"
	    "  public :: c_ptr, c_null_ptr, c_funptr, c_null_funptr, c_associated, c_funloc, c_loc\n"
	    "  public :: c_int, c_int8_t, c_int16_t, c_int32_t, c_intptr_t, c_double, c_bool\n",
	    NULL);

	/* the constants */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\n  integer, parameter, public :: ", it->name, " = ", it->value, "\n", NULL);
		else if (it->kind == API_ENUM) {
			putv(o, "\n  ! enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  integer, parameter, public :: ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
		}
	}

	/* the callbacks' abstract interfaces */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		const char *names[16];
		if (cb->kind != API_CALLBACK)
			continue;
		if (strcmp(cb->returns, "void") != 0 || cb->nargs > 16)
			return fail(err, errlen, cb->name, cb->returns);
		for (j = 0; j < cb->nargs; j++)
			names[j] = cb->args[j].name;
		putv(o, "\n  !> ", cb->summary ? cb->summary : cb->name, "\n"
		    "  abstract interface\n    subroutine ", cb->name, "(", NULL);
		arglist(o, names, cb->nargs, 16 + strlen(cb->name));
		puts_(o, ") bind(C)\n      import\n");
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			const char *k = ckind(ca->type);
			if (strchr(ca->type, '*'))
				putv(o, "      type(c_ptr), value :: ", ca->name, "\n", NULL);
			else if (k)
				putv(o, "      ", k, ", value :: ", ca->name, "\n", NULL);
			else
				return fail(err, errlen, cb->name, ca->type);
		}
		putv(o, "    end subroutine ", cb->name, "\n  end interface\n"
		    "  public :: ", cb->name, "\n", NULL);
	}

	/* the calls' public names */
	puts_(o, "\n");
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL)
			putv(o, "  public :: ", a->items[i].name, "\n", NULL);

	/* the bind(C) interfaces */
	puts_(o,
	    "\n"
	    "  interface\n"
	    "    function c_strlen(s) bind(C, name=\"strlen\") result(r)\n"
	    "      import\n"
	    "      type(c_ptr), value :: s\n"
	    "      integer(c_size_t) :: r\n"
	    "    end function c_strlen\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CALL && call(o, a, it, err, errlen, 1) != 0)
			return -1;
	}
	puts_(o,
	    "  end interface\n"
	    "\n"
	    "contains\n"
	    "\n"
	    "  ! S as a C string in BUF\n"
	    "  subroutine to_c(s, buf)\n"
	    "    character(len=*), intent(in) :: s\n"
	    "    character(kind=c_char), allocatable, intent(out) :: buf(:)\n"
	    "    integer :: i\n"
	    "    allocate(buf(len(s) + 1))\n"
	    "    do i = 1, len(s)\n"
	    "      buf(i) = s(i:i)\n"
	    "    end do\n"
	    "    buf(len(s) + 1) = c_null_char\n"
	    "  end subroutine to_c\n"
	    "\n"
	    "  ! BUF, made from S by to_c, for C: NULL when S is empty\n"
	    "  function cptr(s, buf) result(p)\n"
	    "    character(len=*), intent(in) :: s\n"
	    "    character(kind=c_char), intent(in), target :: buf(:)\n"
	    "    type(c_ptr) :: p\n"
	    "    p = c_null_ptr\n"
	    "    if (len(s) > 0) p = c_loc(buf)\n"
	    "  end function cptr\n"
	    "\n"
	    "  ! the C string at P, copied; \"\" for NULL\n"
	    "  function fstr(p) result(s)\n"
	    "    type(c_ptr), intent(in) :: p\n"
	    "    character(len=:), allocatable :: s\n"
	    "    character(kind=c_char), pointer :: c(:)\n"
	    "    integer :: i, n\n"
	    "    if (.not. c_associated(p)) then\n"
	    "      s = \"\"\n"
	    "      return\n"
	    "    end if\n"
	    "    n = int(c_strlen(p))\n"
	    "    call c_f_pointer(p, c, [n])\n"
	    "    allocate(character(len=n) :: s)\n"
	    "    do i = 1, n\n"
	    "      s(i:i) = c(i)\n"
	    "    end do\n"
	    "  end function fstr\n"
	    "\n"
	    "  ! a number from 0 to 65535 as a uint16_t\n"
	    "  elemental function u16(x) result(r)\n"
	    "    integer, intent(in) :: x\n"
	    "    integer(c_int16_t) :: r\n"
	    "    if (x > 32767) then\n"
	    "      r = int(x - 65536, c_int16_t)\n"
	    "    else\n"
	    "      r = int(x, c_int16_t)\n"
	    "    end if\n"
	    "  end function u16\n"
	    "\n"
	    "  ! a uint16_t as a number from 0 to 65535\n"
	    "  elemental function from_u16(x) result(r)\n"
	    "    integer(c_int16_t), intent(in) :: x\n"
	    "    integer :: r\n"
	    "    r = int(x)\n"
	    "    if (r < 0) r = r + 65536\n"
	    "  end function from_u16\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n  ! ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen, 0) != 0)
			return -1;
	}
	puts_(o, "\nend module seatuya_ffi\n");
	return 0;
}
