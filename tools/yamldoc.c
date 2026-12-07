/*
 * yamldoc.c -- tuya-local's YAML device files as a table of nodes, for
 * tuyalocal2dev (gencat read them until db/ replaced them).  Included by
 * it, like the parser it uses.
 *
 * The YAML is read by the parser hbnf generated from
 * grammars/tuya-device.yaml.hbnf (tools/tuya_yaml.c, committed: building
 * needs no hbnf).  It writes a flat tape of events; this file turns the
 * tape into a table of nodes, decodes each scalar as libyaml would (line
 * folding, escapes, block scalars) and types the plain ones by YAML 1.1's
 * rules as tuya-local's PyYAML does, with false read as 0.  Every scalar
 * keeps the text it was written with.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "tuya_yaml.c" /* the generated parser: parse_text, the tape, T_* */
#include "tool.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- */
/* the document: nodes built from the tape                          */
/* ---------------------------------------------------------------- */

enum kind { K_NULL, K_STR, K_INT, K_FLOAT, K_TRUE, K_BIG, K_MAP, K_SEQ };

typedef struct {
	enum kind kind;
	size_t off, len;   /* K_STR, K_BIG: the text, in text.s */
	long long i;       /* K_INT */
	double f;          /* K_FLOAT */
	size_t kid, nkid;  /* K_MAP (keys and values in turn), K_SEQ: in kids */
} node_t;

/* one document at a time */
typedef struct {
	node_t *node;
	size_t nnode, capnode;
	size_t *kids;
	size_t nkids, capkids;
	tuya_sa_t text;      /* the decoded text of every scalar */
	const char *in; /* the input the tape points into */
	size_t root;
} doc_t;

static const size_t NONE = (size_t)-1;

static size_t
new_node(doc_t *d, enum kind k)
{
	if (d->nnode == d->capnode) {
		d->capnode = d->capnode ? d->capnode * 2 : 1024;
		d->node = realloc(d->node, d->capnode * sizeof *d->node);
		if (!d->node)
			die("out of memory");
	}
	memset(&d->node[d->nnode], 0, sizeof d->node[0]);
	d->node[d->nnode].kind = k;
	return d->nnode++;
}

static void
add_kids(doc_t *d, const size_t *k, size_t n)
{
	while (d->nkids + n > d->capkids) {
		d->capkids = d->capkids ? d->capkids * 2 : 1024;
		d->kids = realloc(d->kids, d->capkids * sizeof *d->kids);
		if (!d->kids)
			die("out of memory");
	}
	memcpy(d->kids + d->nkids, k, n * sizeof *k);
	d->nkids += n;
}

static const char *
str_of(const doc_t *d, size_t n)
{
	return d->text.s + d->node[n].off;
}

/* ---- scalars: decode as libyaml does ---- */

static int
is_blank(char c)
{
	return c == ' ' || c == '\t';
}

/* drop the blanks that end OUT, back to KEEP (the end of the last character
   that is not a blank, or that came from an escape) */
static void
trim_to(tuya_sa_t *out, size_t keep)
{
	if (out->len > keep) {
		out->len = keep;
		out->s[keep] = '\0';
	}
}

static void
put_utf8(tuya_sa_t *out, unsigned long c)
{
	char b[4];
	if (c < 0x80) {
		tuya_sa_catc(out, (char)c);
	} else if (c < 0x800) {
		b[0] = (char)(0xC0 | c >> 6);
		b[1] = (char)(0x80 | (c & 0x3F));
		tuya_sa_catb(out, b, 2);
	} else if (c < 0x10000) {
		b[0] = (char)(0xE0 | c >> 12);
		b[1] = (char)(0x80 | (c >> 6 & 0x3F));
		b[2] = (char)(0x80 | (c & 0x3F));
		tuya_sa_catb(out, b, 3);
	} else {
		b[0] = (char)(0xF0 | c >> 18);
		b[1] = (char)(0x80 | (c >> 12 & 0x3F));
		b[2] = (char)(0x80 | (c >> 6 & 0x3F));
		b[3] = (char)(0x80 | (c & 0x3F));
		tuya_sa_catb(out, b, 4);
	}
}

enum style { S_PLAIN, S_SQ, S_DQ };

/*
 * A flow scalar (plain, or the inside of quotes) folded: a line break and
 * the blanks round it become one space, or as many newlines as there are
 * empty lines after it; in double quotes, an escaped line break joins the
 * lines with nothing.  Escapes in double quotes, '' in single.
 */
/* past the line break at S[*I] and the empty lines after it, and the
   blanks that begin the next line; the number of empty lines */
static size_t
past_break(const char *s, size_t n, size_t *i)
{
	size_t empties = 0;
	if (s[*i] == '\r' && *i + 1 < n && s[*i + 1] == '\n')
		(*i)++;
	(*i)++;
	for (;;) {
		while (*i < n && is_blank(s[*i]))
			(*i)++;
		if (*i < n && (s[*i] == '\r' || s[*i] == '\n')) {
			if (s[*i] == '\r' && *i + 1 < n && s[*i + 1] == '\n')
				(*i)++;
			(*i)++;
			empties++;
			continue;
		}
		return empties;
	}
}

static void
newlines(tuya_sa_t *out, size_t k)
{
	while (k--)
		tuya_sa_catc(out, '\n');
}

static void
fold_flow(tuya_sa_t *out, const char *s, size_t n, enum style st, const char *where)
{
	size_t i = 0, keep = out->len, k;
	while (i < n) {
		char c = s[i];
		if (c == '\r' || c == '\n') {
			trim_to(out, keep);
			k = past_break(s, n, &i);
			if (k)
				newlines(out, k);
			else
				tuya_sa_catc(out, ' ');
			keep = out->len;
			continue;
		}
		if (st == S_SQ && c == '\'' && i + 1 < n && s[i + 1] == '\'') {
			tuya_sa_catc(out, '\'');
			i += 2;
			keep = out->len;
			continue;
		}
		if (st == S_DQ && c == '\\' && i + 1 < n) {
			char e = s[i + 1];
			unsigned long u = 0;
			int hex = 0;
			if (e == '\r' || e == '\n') {
				/* an escaped line break joins the lines with nothing */
				i++;
				newlines(out, past_break(s, n, &i));
				keep = out->len;
				continue;
			}
			i += 2;
			switch (e) {
			case '0': tuya_sa_catc(out, '\0'); break;
			case 'a': tuya_sa_catc(out, '\a'); break;
			case 'b': tuya_sa_catc(out, '\b'); break;
			case 't': case '\t': tuya_sa_catc(out, '\t'); break;
			case 'n': tuya_sa_catc(out, '\n'); break;
			case 'v': tuya_sa_catc(out, '\v'); break;
			case 'f': tuya_sa_catc(out, '\f'); break;
			case 'r': tuya_sa_catc(out, '\r'); break;
			case 'e': tuya_sa_catc(out, '\x1b'); break;
			case ' ': tuya_sa_catc(out, ' '); break;
			case '"': tuya_sa_catc(out, '"'); break;
			case '/': tuya_sa_catc(out, '/'); break;
			case '\\': tuya_sa_catc(out, '\\'); break;
			case 'N': put_utf8(out, 0x85); break;
			case '_': put_utf8(out, 0xA0); break;
			case 'L': put_utf8(out, 0x2028); break;
			case 'P': put_utf8(out, 0x2029); break;
			case 'x': hex = 2; break;
			case 'u': hex = 4; break;
			case 'U': hex = 8; break;
			default:
				die("%s: unknown escape \\%c", where, e);
			}
			for (int h = 0; h < hex; h++, i++) {
				if (i >= n || !isxdigit((unsigned char)s[i]))
					die("%s: short \\%c escape", where, e);
				u = u * 16 + (unsigned long)(isdigit((unsigned char)s[i]) ? s[i] - '0'
				    : tolower((unsigned char)s[i]) - 'a' + 10);
			}
			if (hex)
				put_utf8(out, u);
			keep = out->len;
			continue;
		}
		tuya_sa_catc(out, c);
		i++;
		if (!is_blank(c))
			keep = out->len;
	}
	if (st == S_PLAIN)
		trim_to(out, keep);
}

/*
 * A block scalar, from its indicator ("|" or ">") to the end of its last
 * line of text (the tape's span).  Literal keeps the line breaks; folded
 * turns one between two lines of text into a space, except next to a line
 * indented more.  Clipped ("|", ">") ends with one newline, stripped ("-")
 * with none; kept ("+") and an explicit indentation are not in the corpus
 * and are refused.
 */
static void
block_scalar(tuya_sa_t *out, const char *s, size_t n, const char *where)
{
	int folded = s[0] == '>', strip = 0;
	size_t i = 1;
	while (i < n && s[i] != '\n' && s[i] != '\r' && !is_blank(s[i]) && s[i] != '#') {
		if (s[i] == '-')
			strip = 1;
		else
			die("%s: block scalar header \"%c\" is not supported", where, s[i]);
		i++;
	}
	while (i < n && s[i] != '\n')
		i++;
	i++;   /* past the header's line break */

	/* the indentation: the first line with text */
	size_t indent = 0, start = i;
	for (size_t j = i; j < n;) {
		size_t k = j, sp = 0;
		while (k < n && s[k] == ' ')
			k++, sp++;
		if (k < n && s[k] != '\n' && s[k] != '\r') {
			indent = sp;
			break;
		}
		while (k < n && s[k] != '\n')
			k++;
		j = k + 1;
	}

	size_t empties = 0;
	int have_text = 0, prev_more = 0;
	for (size_t j = start; j < n + 1;) {
		size_t e = j;
		while (e < n && s[e] != '\n')
			e++;
		size_t le = e;
		if (le > j && s[le - 1] == '\r')
			le--;
		size_t k = j, sp = 0;
		while (k < le && s[k] == ' ' && sp < indent)
			k++, sp++;
		int empty = 1;
		for (size_t q = j; q < le; q++)
			if (s[q] != ' ')
				empty = 0;
		if (empty && le - j <= indent) {
			empties++;
		} else {
			int more = k < le && is_blank(s[k]);
			if (!have_text) {
				for (size_t q = 0; q < empties; q++)
					tuya_sa_catc(out, '\n');
			} else if (!folded || more || prev_more) {
				for (size_t q = 0; q < empties + 1; q++)
					tuya_sa_catc(out, '\n');
			} else if (empties == 0) {
				tuya_sa_catc(out, ' ');
			} else {
				for (size_t q = 0; q < empties; q++)
					tuya_sa_catc(out, '\n');
			}
			tuya_sa_catb(out, s + k, le - k);
			have_text = 1;
			prev_more = more;
			empties = 0;
		}
		if (e >= n)
			break;
		j = e + 1;
	}
	if (have_text && !strip)
		tuya_sa_catc(out, '\n');
}

/* ---- typing plain scalars: YAML 1.1, as tuya-local's PyYAML ---- */

static int
match_any(const char *s, const char *const *list)
{
	for (; *list; list++)
		if (strcmp(s, *list) == 0)
			return 1;
	return 0;
}

static const char *const NULLS[] = { "", "~", "null", "Null", "NULL", 0 };
static const char *const TRUES[] = { "true", "True", "TRUE", "yes", "Yes", "YES",
	"on", "On", "ON", 0 };
static const char *const FALSES[] = { "false", "False", "FALSE", "no", "No", "NO",
	"off", "Off", "OFF", 0 };

/* digits of BASE from S; 1 when the value overflows an unsigned 64-bit */
static int
digits_u64(const char *s, int base, unsigned long long *v)
{
	unsigned long long x = 0;
	int over = 0;
	for (; *s; s++) {
		int d = isdigit((unsigned char)*s) ? *s - '0' : tolower((unsigned char)*s) - 'a' + 10;
		if (x > (ULLONG_MAX - (unsigned)d) / (unsigned)base)
			over = 1;
		x = x * (unsigned)base + (unsigned)d;
	}
	*v = x;
	return over;
}

static int
all_of(const char *s, const char *set)
{
	if (!*s)
		return 0;
	for (; *s; s++)
		if (!strchr(set, *s))
			return 0;
	return 1;
}

/* the float pattern of yaml.lsp: [-+]?(\.[0-9]+|[0-9]+(\.[0-9]*)?)([eE][-+]?[0-9]+)? */
static int
is_float(const char *s)
{
	if (*s == '+' || *s == '-')
		s++;
	if (*s == '.') {
		s++;
		if (!isdigit((unsigned char)*s))
			return 0;
		while (isdigit((unsigned char)*s))
			s++;
	} else {
		if (!isdigit((unsigned char)*s))
			return 0;
		while (isdigit((unsigned char)*s))
			s++;
		if (*s == '.') {
			s++;
			while (isdigit((unsigned char)*s))
				s++;
		}
	}
	if (*s == 'e' || *s == 'E') {
		s++;
		if (*s == '+' || *s == '-')
			s++;
		if (!isdigit((unsigned char)*s))
			return 0;
		while (isdigit((unsigned char)*s))
			s++;
	}
	return *s == '\0';
}

/* an integer too big for 64 bits: K_BIG, its text kept, the sign in i */
static void
make_big(doc_t *d, size_t n, int neg)
{
	d->node[n].kind = K_BIG;
	d->node[n].i = neg ? -1 : 1;
}

static void
type_plain(doc_t *d, size_t n)
{
	char *s = strdup(str_of(d, n));
	if (!s)
		die("out of memory");
	node_t *x = &d->node[n];
	const char *body = s + (s[0] == '+' || s[0] == '-');
	int neg = s[0] == '-';
	unsigned long long u;

	if (strlen(s) != x->len) {
		/* a NUL inside: a string */
	} else if (match_any(s, NULLS)) {
		x->kind = K_NULL;
	} else if (match_any(s, TRUES)) {
		x->kind = K_TRUE;
	} else if (match_any(s, FALSES)) {
		x->kind = K_INT;   /* false is 0: the wire's false */
		x->i = 0;
	} else if (isdigit((unsigned char)body[0]) && all_of(body, "0123456789_")) {
		char *w = s;   /* YAML 1.1: 1_000 */
		for (char *r = s; *r; r++)
			if (*r != '_')
				*w++ = *r;
		*w = '\0';
		body = s + (s[0] == '+' || s[0] == '-');
		if (digits_u64(body, 10, &u) || u > (unsigned long long)LLONG_MAX + (unsigned)neg) {
			make_big(d, n, neg);
		} else {
			x = &d->node[n];
			x->kind = K_INT;
			x->i = neg ? (long long)(0 - u) : (long long)u;
		}
	} else if (body[0] == '0' && body[1] == 'x' && all_of(body + 2, "0123456789abcdefABCDEF")) {
		if (digits_u64(body + 2, 16, &u) || u > LLONG_MAX)
			die("%s: hexadecimal beyond 63 bits", s);
		x->kind = K_INT;
		x->i = neg ? -(long long)u : (long long)u;
	} else if (body[0] == '0' && body[1] == 'o' && all_of(body + 2, "01234567")) {
		if (digits_u64(body + 2, 8, &u) || u > LLONG_MAX)
			die("%s: octal beyond 63 bits", s);
		x->kind = K_INT;
		x->i = neg ? -(long long)u : (long long)u;
	} else if (is_float(s)) {
		x->kind = K_FLOAT;
		x->f = strtod(s, NULL);
	} else if (strcmp(body, ".inf") == 0 || strcmp(body, ".Inf") == 0 || strcmp(body, ".INF") == 0) {
		x->kind = K_FLOAT;
		x->f = neg ? -INFINITY : INFINITY;
	} else if (strcmp(s, ".nan") == 0 || strcmp(s, ".NaN") == 0 || strcmp(s, ".NAN") == 0) {
		x->kind = K_FLOAT;
		x->f = NAN;
	}
	free(s);
}

/* ---- the tape to nodes ---- */

static size_t
build(doc_t *d, size_t *t, const char *where)
{
	uint64_t w = tape[*t];
	unsigned tag = (unsigned)(w >> 56);
	uint64_t at = w & ((1ull << 40) - 1);

	if (tag == T_MAP || tag == T_SEQ) {
		size_t me = new_node(d, tag == T_MAP ? K_MAP : K_SEQ);
		size_t *k = NULL, nk = 0, ck = 0;
		(*t)++;
		while (*t < at) {
			size_t c = build(d, t, where);
			if (nk == ck) {
				ck = ck ? ck * 2 : 16;
				k = realloc(k, ck * sizeof *k);
				if (!k)
					die("out of memory");
			}
			k[nk++] = c;
		}
		if (tag == T_MAP && nk % 2)
			die("%s: a mapping with a key and no value", where);
		d->node[me].kid = d->nkids;
		d->node[me].nkid = nk;
		add_kids(d, k, nk);
		free(k);
		return me;
	}
	if (tag == T_NULL) {
		(*t)++;
		return new_node(d, K_NULL);
	}
	if (tag == T_PLAIN || tag == T_DQ || tag == T_SQ || tag == T_BLOCK) {
		size_t len = (size_t)(w >> 40 & 0xFFFF);
		(*t)++;
		if (len == TAPE_LONG)
			len = (size_t)tape[(*t)++];
		const char *s = d->in + at;
		size_t me = new_node(d, K_STR);
		size_t off = d->text.len;
		if (tag == T_PLAIN)
			fold_flow(&d->text, s, len, S_PLAIN, where);
		else if (tag == T_SQ)
			fold_flow(&d->text, s + 1, len - 2, S_SQ, where);
		else if (tag == T_DQ)
			fold_flow(&d->text, s + 1, len - 2, S_DQ, where);
		else
			block_scalar(&d->text, s, len, where);
		d->node[me].off = off;
		d->node[me].len = d->text.len - off;
		tuya_sa_catc(&d->text, '\0');
		if (tag == T_PLAIN)
			type_plain(d, me);
		return me;
	}
	die("%s: anchors, aliases and tags are not supported", where);
	return NONE;
}

static void
doc_free(doc_t *d)
{
	free(d->node);
	free(d->kids);
	free(d->text.s);
	memset(d, 0, sizeof *d);
}

/* 0 and the document's root, or -1 when the file does not parse */
static int
doc_load(doc_t *d, const char *path, tuya_sa_t *buf)
{
	char err[512];
	size_t line = 0, col = 0;
	yaml_t v = 0;

	doc_free(d);
	if (tuya_read_file(path, buf) != 0)
		return -1;
	tuya_sa_ready(buf, 17);
	memset(buf->s + buf->len, 0, 17);   /* the parser reads ahead */
	tape_n = 0;
	if (!parse_text(buf->s, &v, err, sizeof err, &line, &col)) {
		fprintf(stderr, "%s:%zu:%zu: %s\n", path, line, col, err);
		return -1;
	}
	d->in = buf->s;
	d->root = NONE;
	for (size_t t = 0; t < tape_n;) {
		uint64_t w = tape[t];
		if ((unsigned)(w >> 56) != T_DOC)
			die("%s: the tape does not begin with a document", path);
		size_t end = (size_t)(w & ((1ull << 40) - 1));
		t++;
		if (t < end && d->root == NONE)
			d->root = build(d, &t, path);
		t = end;   /* the first document only */
	}
	return d->root == NONE ? -1 : 0;
}

/* ---------------------------------------------------------------- */
/* reading values                                                   */
/* ---------------------------------------------------------------- */

/* the value of KEY in mapping M (the last, if repeated), or NONE */
static size_t
get(const doc_t *d, size_t m, const char *key)
{
	size_t r = NONE;
	if (m == NONE || d->node[m].kind != K_MAP)
		return NONE;
	for (size_t i = 0; i < d->node[m].nkid; i += 2) {
		size_t k = d->kids[d->node[m].kid + i];
		if (d->node[k].kind == K_STR && strcmp(str_of(d, k), key) == 0)
			r = d->kids[d->node[m].kid + i + 1];
	}
	return r;
}

/* is KEY there at all, even null */
static int
has(const doc_t *d, size_t m, const char *key)
{
	return get(d, m, key) != NONE;
}

/* present: not null, not an empty list (0 and "" are present) */
static int
truthy(const doc_t *d, size_t v)
{
	if (v == NONE)
		return 0;
	switch (d->node[v].kind) {
	case K_NULL: return 0;
	case K_MAP: case K_SEQ: return d->node[v].nkid > 0;
	default: return 1;
	}
}

static int
is_list(const doc_t *d, size_t v)
{
	return v != NONE && (d->node[v].kind == K_MAP || d->node[v].kind == K_SEQ);
}

static int
is_true(const doc_t *d, size_t v)
{
	return v != NONE && d->node[v].kind == K_TRUE;
}

/* a number, or true */
static int
int_like(const doc_t *d, size_t v)
{
	if (v == NONE)
		return 0;
	enum kind k = d->node[v].kind;
	return k == K_INT || k == K_FLOAT || k == K_BIG || k == K_TRUE;
}

/* a number written as a string: base 10, as far as it goes; 0 when none */
static long long
str_int(const char *s)
{
	while (isspace((unsigned char)*s))
		s++;
	errno = 0;
	long long n = strtoll(s, NULL, 10);
	return n;   /* strtoll saturates */
}

static const char *cur_file = "";

/* num-of: the 32-bit number a record holds; 0 for null and lists */
static long long
num_of(const doc_t *d, size_t v)
{
	long long n = 0;
	if (v == NONE)
		return 0;
	switch (d->node[v].kind) {
	case K_TRUE: return 1;
	case K_INT: n = d->node[v].i; break;
	case K_BIG: n = d->node[v].i < 0 ? LLONG_MIN : LLONG_MAX; break;
	case K_FLOAT: {
		double f = d->node[v].f;
		if (isnan(f))
			n = 0;
		else if (f >= 9223372036854775807.0)
			n = LLONG_MAX;
		else if (f <= -9223372036854775808.0)
			n = LLONG_MIN;
		else
			n = (long long)f;
		break;
	}
	case K_STR: n = str_int(str_of(d, v)); break;
	default: n = 0;
	}
	if (n > 2147483647)
		return 2147483647;
	if (n < -2147483648LL)
		return -2147483648LL;
	return n;
}

/* a scalar's text as written (a number keeps its digits: a product id
   0123 or a mask 00010000 is not a number), into OUT; 0 when none */
static int
text_of(const doc_t *d, size_t v, tuya_sa_t *out)
{
	out->len = 0;
	tuya_sa_ready(out, 0);
	out->s[0] = '\0';
	if (v == NONE)
		return 0;
	switch (d->node[v].kind) {
	case K_NULL:
		return 0;
	case K_MAP: case K_SEQ:
		die("%s: a %s where a single value was wanted", cur_file,
		    d->node[v].kind == K_MAP ? "mapping" : "list");
		return 0;
	default:
		tuya_sa_catb(out, str_of(d, v), d->node[v].len);
		return 1;
	}
}

/* the items of a list value, or none */
static size_t
list_n(const doc_t *d, size_t l)
{
	return is_list(d, l) ? d->node[l].nkid : 0;
}

static size_t
list_at(const doc_t *d, size_t l, size_t i)
{
	return d->kids[d->node[l].kid + i];
}

