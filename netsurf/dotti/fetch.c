/*
 * http and https for NetSurf in DottiOS: the program around it makes the connections, so certificates are checked by the phone.
 * Part of the DottiOS port of NetSurf, licensed like NetSurf: GNU GPL, version 2.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <pthread.h>
#include <sys/select.h>
#include <libwapcaplet/libwapcaplet.h>
#include "utils/nsurl.h"
#include "utils/utils.h"
#include "utils/corestrings.h"
#include "utils/useragent.h"
#include "netsurf/inttypes.h"
#include "content/fetch.h"
#include "content/fetchers.h"
#include "content/urldb.h"
#include "ns.h"

struct msg { struct msg *next; int id, kind; long n; char d[]; };
static struct msg *first, *last; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
struct ctx { struct ctx *next; int id; struct fetch *parent; nsurl *url; char *body, *type, *headers; bool started, aborted, busy, over, only2xx; int code; };
static struct ctx *all; static int ids;

void ns_fetched(int id, int kind, const void *data, long n)
{
	struct msg *m = malloc(sizeof *m + n + 1); if (!m) return;
	m->next = NULL; m->id = id; m->kind = kind; m->n = n; if (n) memcpy(m->d, data, n); m->d[n] = 0;
	pthread_mutex_lock(&mu); if (last) last->next = m; else first = m; last = m; pthread_mutex_unlock(&mu); nsx_wake();
}
static bool f_init(lwc_string *s) { return true; } static void f_fin(lwc_string *s) { } static bool f_ok(const nsurl *u) { return nsurl_has_component(u, NSURL_HOST); }
static void add(char **s, const char *a, const char *b) { size_t n = *s ? strlen(*s) : 0; char *r = realloc(*s, n + strlen(a) + strlen(b) + 2); if (!r) return; sprintf(r + n, "%s%s\n", a, b); *s = r; }

static void *f_setup(struct fetch *parent, nsurl *url, bool only2xx, bool downgrade, const char *post, const struct fetch_multipart_data *mp, const char **headers)
{
	struct ctx *c = calloc(1, sizeof *c); if (!c) return NULL;
	c->parent = parent; c->url = nsurl_ref(url); c->id = ++ids; c->only2xx = only2xx;
	add(&c->headers, "User-Agent: ", user_agent_string());
	for (int i = 0; headers[i]; i++) add(&c->headers, headers[i], "");
	char *ck = urldb_get_cookie(url, true); if (ck) { add(&c->headers, "Cookie: ", ck); free(ck); }
	if (post) { c->body = strdup(post); c->type = strdup("application/x-www-form-urlencoded"); }
	else if (mp) {
		static const char B[] = "----DottiOSform7d1"; size_t cap = 256, n = 0; for (const struct fetch_multipart_data *p = mp; p; p = p->next) cap += strlen(p->name) + (p->value ? strlen(p->value) : 0) + 200;
		c->body = malloc(cap); if (c->body) { for (; mp; mp = mp->next) n += sprintf(c->body + n, "--%s\r\nContent-Disposition: form-data; name=\"%s\"%s\r\n\r\n%s\r\n", B, mp->name, mp->file ? "; filename=\"\"" : "", mp->file || !mp->value ? "" : mp->value); sprintf(c->body + n, "--%s--\r\n", B); }
		char t[100]; sprintf(t, "multipart/form-data; boundary=%s", B); c->type = strdup(t);
	}
	c->next = all; all = c; return c;
}
static bool f_start(void *v) { struct ctx *c = v; c->started = true; nsx_fetch(c->id, nsurl_access(c->url), c->body, c->type, c->headers); return true; }
static void f_abort(void *v) { struct ctx *c = v; c->aborted = true; nsx_cancel(c->id); }
static void f_free(void *v) { struct ctx *c = v, **p; for (p = &all; *p && *p != c; p = &(*p)->next); if (*p) *p = c->next; nsurl_unref(c->url); free(c->body); free(c->type); free(c->headers); free(c); }
static void pass(struct ctx *c, fetch_msg *m) { c->busy = true; fetch_send_callback(m, c->parent); c->busy = false; }
static void end(struct ctx *c) { c->over = true; fetch_remove_from_queues(c->parent); fetch_free(c->parent); }

static void head(struct ctx *c, char *s)		/* "200\nName: value\n..." */
{
	char *loc = NULL, *l, *save; fetch_msg m; bool auth = false;
	l = strtok_r(s, "\n", &save); c->code = l ? atoi(l) : 0; fetch_set_http_code(c->parent, c->code);
	while (!c->aborted && (l = strtok_r(NULL, "\n", &save))) {
		if (!strncasecmp(l, "location:", 9)) { loc = l + 9; while (*loc == ' ') loc++; }
		if (!strncasecmp(l, "set-cookie:", 11)) { char *k = l + 11; while (*k == ' ') k++; fetch_set_cookie(c->parent, k); }
		m.type = FETCH_HEADER; m.data.header_or_data.buf = (const uint8_t *) l; m.data.header_or_data.len = strlen(l); pass(c, &m);
	}
	if (c->aborted) return;
	if (c->code == 304 && !c->body) { m.type = FETCH_NOTMODIFIED; pass(c, &m); c->over = true; }
	else if (loc && c->code >= 300 && c->code < 400) { m.type = FETCH_REDIRECT; m.data.redirect = loc; pass(c, &m); c->over = true; }
	else if (c->only2xx && (c->code < 200 || c->code > 299)) { m.type = FETCH_ERROR; m.data.error = "The server refused this"; pass(c, &m); c->over = true; }
	(void) auth;
}
static void f_poll(lwc_string *scheme)
{
	static int in; if (in) return; in = 1;
	for (struct ctx *c = all, *n; c; c = n) { n = c->next; if (c->aborted && !c->busy) { end(c); n = all; } }
	for (int left = 400; left > 0; left--) {
		pthread_mutex_lock(&mu); struct msg *m = first; if (m) { first = m->next; if (!first) last = NULL; } pthread_mutex_unlock(&mu); if (!m) break;
		struct ctx *c = all; while (c && c->id != m->id) c = c->next;
		if (c && !c->aborted) {
			fetch_msg f;
			if (m->kind == 1) head(c, m->d);
			else if (m->kind == 2) { f.type = FETCH_DATA; f.data.header_or_data.buf = (const uint8_t *) m->d; f.data.header_or_data.len = m->n; pass(c, &f); }
			else if (m->kind == 3) { f.type = FETCH_FINISHED; pass(c, &f); c->over = true; }
			else { f.type = FETCH_ERROR; f.data.error = m->d; pass(c, &f); c->over = true; }
			if (c->over || c->aborted) { nsx_cancel(c->id); end(c); }
		}
		free(m);
	}
	in = 0;
}
static int f_fds(lwc_string *s, fd_set *a, fd_set *b, fd_set *c) { return -1; }
int dfetch_init(void)
{
	static const struct fetcher_operation_table ops = { .initialise = f_init, .acceptable = f_ok, .setup = f_setup, .start = f_start, .abort = f_abort, .free = f_free, .poll = f_poll, .fdset = f_fds, .finalise = f_fin };
	return fetcher_add(lwc_string_ref(corestring_lwc_http), &ops) == NSERROR_OK && fetcher_add(lwc_string_ref(corestring_lwc_https), &ops) == NSERROR_OK;
}
