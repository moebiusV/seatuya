/*
 * bind_cpp.c -- genapi's writer of the generated part of the C++ binding,
 * bindings/cpp/seatuya_gen.hpp.  C++ calls the C header as it is (it is
 * extern "C"), so that is the raw layer; what C++ wants besides are the
 * description's enums as scoped enum classes and its constants as
 * constexpr, each tied to the C name so that the two cannot disagree.
 * The RAII layer, bindings/cpp/seatuya.hpp, is written by hand over both.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <string.h>

#include "bind.h"

int
bind_cpp(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	(void)err;
	(void)errlen;
	putv(o,
	    "// seatuya_gen.hpp -- the generated part of seatuya's C++ binding.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "//\n"
	    "// The C API's enums as enum classes and its constants as constexpr, in\n"
	    "// namespace seatuya; the calls are seatuya.h's.  seatuya.hpp is the\n"
	    "// RAII layer over both.\n"
	    "#ifndef SEATUYA_GEN_HPP\n"
	    "#define SEATUYA_GEN_HPP\n"
	    "\n"
	    "#include <seatuya/seatuya.h>\n"
	    "\n"
	    "namespace seatuya {\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n// enum ", it->name, "\nenum class ", NULL);
			bind_camel(o, it->name);
			puts_(o, " : int {\n");
			for (j = 0; j < it->nvalues; j++)
				putv(o, "\t", it->values[j].name + cut, " = ",
				    it->values[j].name, j + 1 < it->nvalues ? ",\n" : "\n", NULL);
			puts_(o, "};\n");
		} else if (it->kind == API_CONST) {
			puts_(o, "\ninline constexpr int ");
			/* TUYA_DEFAULT_PORT: DEFAULT_PORT */
			puts_(o, strncmp(it->name, "TUYA_", 5) == 0 ? it->name + 5 : it->name);
			putv(o, " = ", it->name, ";\n", NULL);
		}
	}
	puts_(o, "\n}  // namespace seatuya\n\n#endif  // SEATUYA_GEN_HPP\n");
	return 0;
}
