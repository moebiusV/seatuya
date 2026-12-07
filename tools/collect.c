/*
 * collect.c -- the core of seatuya-collect(8): a report of a model checked
 * by the same parser and builder seatuya uses, and stored under its
 * SHA-256, never over another; each report stored, or sent again, is a
 * line appended to a journal (POLICIES: the events are kept).  POSIX.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "collect.h"
#include "catbuild.h"
#include "cloud_internal.h"
#include "devfile.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* well-formed UTF-8 (RFC 3629: no overlong form, no surrogate, nothing past U+10FFFF), no NUL */
static int
utf8_ok(const unsigned char *s, size_t n)
{
	for (size_t i = 0; i < n;) {
		unsigned c = s[i];
		size_t k;
		unsigned min, cp;
		if (c == 0)
			return 0;
		if (c < 0x80) {
			i++;
			continue;
		} else if ((c & 0xE0) == 0xC0) {
			k = 1; min = 0x80; cp = c & 0x1F;
		} else if ((c & 0xF0) == 0xE0) {
			k = 2; min = 0x800; cp = c & 0x0F;
		} else if ((c & 0xF8) == 0xF0) {
			k = 3; min = 0x10000; cp = c & 0x07;
		} else
			return 0;
		if (n - i <= k)
			return 0;
		for (size_t j = 1; j <= k; j++) {
			if ((s[i + j] & 0xC0) != 0x80)
				return 0;
			cp = cp << 6 | (s[i + j] & 0x3F);
		}
		if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
			return 0;
		i += k + 1;
	}
	return 1;
}

static int
valid_product(const char *s)
{
	if (!s || !*s || strlen(s) > 64)
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '_' && *s != '-')
			return 0;
	return 1;
}

int
tuya_collect_check(const char *body, size_t n, tuya_sa_t *stem, tuya_sa_t *product, tuya_sa_t *err)
{
	tuya_dfile_t df = { 0 };
	tuya_sa_t want = { 0 };
	int rc = -1;

	if (n == 0 || n > TUYA_COLLECT_MAX) {
		tuya_sa_printf(err, "a report is 1 to %d bytes", TUYA_COLLECT_MAX);
		return -1;
	}
	if (!utf8_ok((const unsigned char *)body, n)) {
		tuya_sa_cats(err, "a report is UTF-8 text, without NUL");
		return -1;
	}
	if (tuya_dfile_parse(&df, "report", body, n, err) != 0)
		goto out;
	if (df.nmodels != 1 || df.namends != 0) {
		tuya_sa_cats(err, "a report holds one model and nothing else");
		goto out;
	}
	const tuya_dmodel_t *m = &df.models[0];
	if (!m->origin || strcmp(m->origin, "cloud") != 0) {
		tuya_sa_cats(err, "a report's model is of origin cloud");
		goto out;
	}
	if (m->nprods != 1 || !valid_product(m->prods[0].id)) {
		tuya_sa_cats(err, "a report's model lists one product, its id letters, digits, _ and -");
		goto out;
	}
	tuya_sa_cats(&want, "cloud_");
	for (const char *p = m->prods[0].id; *p; p++)
		tuya_sa_catc(&want, isalnum((unsigned char)*p) ? (char)tolower((unsigned char)*p) : '_');
	if (strcmp(m->stem, want.s) != 0) {
		tuya_sa_printf(err, "a report's model is named %s, for its product", want.s);
		goto out;
	}
	tuya_catrows_t rows;
	int b = tuya_catrows_build(&rows, m, NULL, 0, err);
	tuya_catrows_free(&rows);
	if (b != 0) {
		if (b == -1)
			tuya_sa_cats(err, "a report's model has no entity");
		goto out;
	}
	stem->len = 0;
	tuya_sa_cats(stem, m->stem);
	product->len = 0;
	tuya_sa_cats(product, m->prods[0].id);
	rc = 0;
out:
	tuya_dfile_free(&df);
	tuya_sa_free(&want);
	return rc;
}

static int
write_all(int fd, const char *p, size_t n)
{
	while (n) {
		ssize_t w = write(fd, p, n);
		if (w < 0 && errno == EINTR)
			continue;
		if (w <= 0)
			return -1;
		p += w;
		n -= (size_t)w;
	}
	return 0;
}

static int
sync_dir(const char *path)
{
	int fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;
	int rc = fsync(fd);
	close(fd);
	return rc;
}

/* a line appended to the journal, under a lock: two requests at once write two whole lines */
static int
journal(const char *dir, const char *line, tuya_sa_t *err)
{
	tuya_sa_t path = { 0 };
	struct flock lk;
	int fd, rc = -1;
	tuya_sa_printf(&path, "%s/collect.journal", dir);
	fd = open(path.s, O_WRONLY | O_APPEND | O_CREAT, 0640);
	if (fd < 0) {
		tuya_sa_printf(err, "%s: %s", path.s, strerror(errno));
		goto out;
	}
	memset(&lk, 0, sizeof lk);
	lk.l_type = F_WRLCK;
	lk.l_whence = SEEK_SET;
	while (fcntl(fd, F_SETLKW, &lk) != 0)
		if (errno != EINTR) {
			tuya_sa_printf(err, "%s: cannot lock it: %s", path.s, strerror(errno));
			close(fd);
			goto out;
		}
	if (write_all(fd, line, strlen(line)) != 0 || fsync(fd) != 0)
		tuya_sa_printf(err, "%s: %s", path.s, strerror(errno));
	else
		rc = 0;
	close(fd);   /* the lock goes with it */
out:
	tuya_sa_free(&path);
	return rc;
}

static int
make_dir(const char *path, tuya_sa_t *err)
{
	if (mkdir(path, 0750) != 0 && errno != EEXIST) {
		tuya_sa_printf(err, "%s: %s", path, strerror(errno));
		return -1;
	}
	return 0;
}

int
tuya_collect_store(const char *dir, const char *body, size_t n, const char *stem,
    const char *product, long long now_ms, char sha[65], tuya_sa_t *err)
{
	tuya_sa_t reports = { 0 }, tmp = { 0 }, final = { 0 }, line = { 0 };
	char t[64];
	int fd = -1, rc = -1, stored;

	tuya_sha256_hex(body, n, sha);
	tuya_sa_printf(&reports, "%s/reports", dir);
	tuya_sa_printf(&tmp, "%s/tmp", dir);
	if (make_dir(dir, err) || make_dir(reports.s, err) || make_dir(tmp.s, err))
		goto out;
	tuya_sa_cats(&tmp, "/report.XXXXXX");
	tuya_sa_printf(&final, "%s/%s.device", reports.s, sha);
	if ((fd = mkstemp(tmp.s)) < 0) {
		tuya_sa_printf(err, "%s: %s", tmp.s, strerror(errno));
		goto out;
	}
	if (fchmod(fd, 0640) != 0 || write_all(fd, body, n) != 0 || fsync(fd) != 0) {
		tuya_sa_printf(err, "%s: %s", tmp.s, strerror(errno));
		close(fd);
		unlink(tmp.s);
		goto out;
	}
	close(fd);
	/* link, not rename: it fails when the name is taken, so no report is ever replaced */
	if (link(tmp.s, final.s) == 0) {
		stored = 1;
		sync_dir(reports.s);
	} else if (errno == EEXIST) {
		stored = 0;
	} else {
		tuya_sa_printf(err, "%s: %s", final.s, strerror(errno));
		unlink(tmp.s);
		goto out;
	}
	unlink(tmp.s);

	tuya_iso_time(now_ms, t);
	tuya_sa_printf(&line, "{\"t\":\"%s\",\"by\":\"seatuya-collect %s\",\"event\":\"%s\","
	    "\"sha256\":\"%s\",\"before\":\"%s\",\"after\":\"stored\",\"bytes\":%zu,"
	    "\"stem\":\"%s\",\"product\":\"%s\"}\n", t, PACKAGE_VERSION,
	    stored ? "stored" : "sent again", sha, stored ? "absent" : "stored", n, stem, product);
	if (journal(dir, line.s, err) != 0)
		goto out;
	rc = stored;
out:
	tuya_sa_free(&reports);
	tuya_sa_free(&tmp);
	tuya_sa_free(&final);
	tuya_sa_free(&line);
	return rc;
}
