/*
 * devfmt -- read seatuya-device(5) files and print them in their one
 * canonical form (devfmt(1)).
 *
 *   devfmt FILE ...       print each file's models and amends, canonically
 *   devfmt -w FILE ...    rewrite each file in place (temporary name, rename);
 *                         a checksum is kept as it was, so that a file edited
 *                         by hand still shows it
 *   devfmt -k FILE ...    rewrite each file in place with each model's checksum
 *                         made anew from its text, as an importer writes it
 *   devfmt -c FILE ...    check: exit 1 if a file is not in canonical form
 *   devfmt -s FILE ...    say "unchanged" or "edited" for each model, by its
 *                         checksum: whether it was changed by hand since it
 *                         was written
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "tool.h"
#include "devfile.h"

#include <stdio.h>
#include <string.h>

static void
usage(void)
{
	fputs("usage: devfmt [-w | -k | -c | -s] FILE ...\n", stderr);
}

/* the canonical text of a whole file: its models, then its amends */
static void
canon(const tuya_dfile_t *f, int checksum, tuya_sa_t *out)
{
	tuya_sa_t one = { 0 };
	out->len = 0;
	tuya_sa_cats(out, "");
	for (size_t i = 0; i < f->nmodels; i++) {
		tuya_dmodel_write(&f->models[i], checksum, &one);
		if (i)
			tuya_sa_catc(out, '\n');
		tuya_sa_catb(out, one.s, one.len);
	}
	for (size_t i = 0; i < f->namends; i++) {
		if (out->len)
			tuya_sa_catc(out, '\n');
		tuya_damend_write(&f->amends[i], out);
	}
	tuya_sa_free(&one);
}

int
main(int argc, char **argv)
{
	int mode = 0, rc = 0, i = 1;
	if (argc > 1 && argv[1][0] == '-' && argv[1][1] && !argv[1][2]
	    && strchr("wkcs", argv[1][1])) {
		mode = argv[1][1];
		i = 2;
	}
	if (i >= argc) {
		usage();
		return 2;
	}
	for (; i < argc; i++) {
		tuya_dfile_t f = { 0 };
		tuya_sa_t err = { 0 }, text = { 0 }, out = { 0 }, sum = { 0 };
		if (tuya_read_file(argv[i], &text) != 0
		    || tuya_dfile_parse(&f, argv[i], text.s, text.len, &err) != 0) {
			fprintf(stderr, "devfmt: %s\n", err.len ? err.s : argv[i]);
			rc = 1;
			goto next;
		}
		if (mode == 's') {
			/* a file of one model: its checksum covers the whole text */
			for (size_t m = 0; m < f.nmodels; m++) {
				const char *st = "no checksum";
				if (f.models[m].checksum) {
					tuya_text_checksum(text.s, text.len, &sum);
					st = strcmp(sum.s, f.models[m].checksum) == 0 ? "unchanged" : "edited";
					if (f.nmodels > 1)
						st = "several models: no checksum applies";
				}
				printf("%s: %s: %s\n", argv[i], f.models[m].stem, st);
			}
			goto next;
		}
		canon(&f, mode == 'k' ? DW_COMPUTE : DW_KEEP, &out);
		if (mode == 'w' || mode == 'k') {
			if (out.len != text.len || memcmp(out.s, text.s, out.len) != 0)
				write_file(argv[i], &out);
		} else if (mode == 'c') {
			if (out.len != text.len || memcmp(out.s, text.s, out.len) != 0) {
				printf("%s: not in canonical form\n", argv[i]);
				rc = 1;
			}
		} else {
			fwrite(out.s, 1, out.len, stdout);
		}
	next:
		tuya_dfile_free(&f);
		tuya_sa_free(&err);
		tuya_sa_free(&text);
		tuya_sa_free(&out);
		tuya_sa_free(&sum);
	}
	return rc;
}
