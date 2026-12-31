/*
 * The DottiOS front end for NetSurf, based on NetSurf's framebuffer front end.
 * Part of the DottiOS port of NetSurf, licensed like NetSurf: GNU GPL, version 2.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <libnsfb.h>
#include <libnsfb_plot.h>
#include "utils/utils.h"
#include "utils/log.h"
#include "utils/messages.h"
#include "utils/nsoption.h"
#include "utils/nsurl.h"
#include "utils/filepath.h"
#include "netsurf/netsurf.h"
#include "netsurf/browser.h"
#include "netsurf/window.h"
#include "netsurf/misc.h"
#include "netsurf/fetch.h"
#include "netsurf/bitmap.h"
#include "netsurf/content.h"
#include "netsurf/plotters.h"
#include "netsurf/browser_window.h"
#include "netsurf/keypress.h"
#include "netsurf/mouse.h"
#include "netsurf/download.h"
#include "netsurf/search.h"
#include "netsurf/cookie_db.h"
#include "netsurf/url_db.h"
#include "desktop/browser_history.h"
#include "desktop/download.h"
#include "desktop/search.h"
#include "desktop/system_colour.h"
#include "framebuffer/framebuffer.h"
#include "framebuffer/schedule.h"
#include "framebuffer/bitmap.h"
#include "font.h"
#include "ns.h"
#include "res.h"

int dfetch_init(void); int dpicture_init(void);

struct gui_window { struct browser_window *bw; int sx, sy, loading, dirty, cx, cy, ch, zoom, found, err, needjs; char url[1024], title[200], status[120]; };
static struct gui_window *T[NS_TABS]; static int cur = -1, vw = 720, vh = 1200, quitting;
static nsfb_t *fb; static NsState st; static unsigned *pic, *pub; static int pw, ph;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t cv; static pthread_t th; static int up;
struct cmd { struct cmd *next; int op, tab, a, b; char s[]; }; static struct cmd *c1, *c2;
static struct { int k, a; char s[1300]; } ev[16]; static int nev; static char ddir[400];

static void event(int k, int a, const char *s) { pthread_mutex_lock(&mu); if (nev < 16) { ev[nev].k = k; ev[nev].a = a; snprintf(ev[nev++].s, 1300, "%s", s ? s : ""); } pthread_mutex_unlock(&mu); nsx_wake(); }
static int idx(struct gui_window *g) { for (int i = 0; i < NS_TABS; i++) if (T[i] == g) return i; return -1; }

/* ---- what NetSurf asks of a window ---- */
static int wanted = -1;		/* the tab a new window should become */
static struct gui_window *w_create(struct browser_window *bw, struct gui_window *ex, gui_window_create_flags fl)
{
	int i = wanted; if (i < 0) for (i = 0; i < NS_TABS && T[i]; i++); if (i >= NS_TABS) return NULL;
	struct gui_window *g = calloc(1, sizeof *g); if (!g) return NULL; g->bw = bw; g->dirty = 1; g->zoom = 100; T[i] = g; if (wanted < 0) event(1, i, 0); return g;
}
static void w_destroy(struct gui_window *g) { int i = idx(g); if (i >= 0) T[i] = NULL; free(g); }
static nserror w_inval(struct gui_window *g, const struct rect *r) { g->dirty = 1; return NSERROR_OK; }
static bool w_getscroll(struct gui_window *g, int *x, int *y) { *x = g->sx; *y = g->sy; return true; }
static void clampscroll(struct gui_window *g) { int w = 0, h = 0; browser_window_get_extents(g->bw, true, &w, &h); if (g->sx > w - vw) g->sx = w - vw; if (g->sy > h - vh) g->sy = h - vh; if (g->sx < 0) g->sx = 0; if (g->sy < 0) g->sy = 0; }
static nserror w_setscroll(struct gui_window *g, const struct rect *r)
{
	if (r->x1 > r->x0 || r->y1 > r->y0) { if (r->y0 < g->sy) g->sy = r->y0 - 20; else if (r->y1 > g->sy + vh) g->sy = r->y1 - vh + 20; if (r->x0 < g->sx) g->sx = r->x0; else if (r->x1 > g->sx + vw) g->sx = r->x1 - vw; } else { g->sx = r->x0; g->sy = r->y0; }
	clampscroll(g); g->dirty = 1; return NSERROR_OK;
}
static nserror w_dims(struct gui_window *g, int *w, int *h) { *w = vw; *h = vh; return NSERROR_OK; }
/* a page with scripts and next to no words of its own usually needs JavaScript */
static int needsjs(struct gui_window *g)
{
	struct hlcache_handle *c = browser_window_get_content(g->bw); size_t n = 0, i = 0; const char *s = c ? (const char *) content_get_source_data(c, &n) : 0; int scripts = 0, words = 0;
	if (!s || strncmp(g->url, "http", 4) || content_get_type(c) != CONTENT_HTML) return 0;
	while (i < n) {
		if (s[i] == '<') {
			const char *skip = 0; if (i + 7 < n && !strncasecmp(s + i, "<script", 7)) { scripts++; skip = "</script"; } else if (i + 6 < n && !strncasecmp(s + i, "<style", 6)) skip = "</style"; else if (i + 9 < n && !strncasecmp(s + i, "<noscript", 9)) skip = "</noscript"; else if (i + 6 < n && !strncasecmp(s + i, "<title", 6)) skip = "</title";
			if (skip) { size_t l = strlen(skip); i++; while (i + l < n && strncasecmp(s + i, skip, l)) i++; }
			while (i < n && s[i] != '>') i++; i++;
		} else { if ((unsigned char) s[i] > 32 && (i == 0 || (unsigned char) s[i - 1] <= 32 || s[i - 1] == '>')) words++; i++; }
	}
	return scripts >= 2 && words < 90;
}
static nserror w_event(struct gui_window *g, enum gui_window_event e)
{
	switch (e) {
	case GW_EVENT_REMOVE_CARET: g->ch = 0; break;
	case GW_EVENT_START_THROBBER: g->loading = 1; g->err = g->needjs = 0; break;
	case GW_EVENT_STOP_THROBBER: g->loading = 0; g->needjs = needsjs(g); { char b[1300]; if (!strncmp(g->url, "http", 4)) { snprintf(b, sizeof b, "%s\n%s", g->url, g->title); event(4, idx(g), b); } } break;
	case GW_EVENT_NEW_CONTENT: g->ch = 0; g->sx = g->sy = 0; g->found = 0; break;
	default: break;
	}
	g->dirty = 1; return NSERROR_OK;
}
static void w_title(struct gui_window *g, const char *t) { snprintf(g->title, sizeof g->title, "%s", t); g->dirty = 1; }
static nserror w_url(struct gui_window *g, nsurl *u) { snprintf(g->url, sizeof g->url, "%s", nsurl_access(u)); g->dirty = 1; return NSERROR_OK; }
static void w_caret(struct gui_window *g, int x, int y, int h, const struct rect *c) { g->cx = x; g->cy = y; g->ch = h; if (y < g->sy) { g->sy = y - 40; } else if (y + h > g->sy + vh) g->sy = y + h - vh + 40; clampscroll(g); g->dirty = 1; }
static struct gui_window_table window = { .create = w_create, .destroy = w_destroy, .invalidate = w_inval, .get_scroll = w_getscroll, .set_scroll = w_setscroll, .get_dimensions = w_dims, .event = w_event, .set_title = w_title, .set_url = w_url, .place_caret = w_caret };

static struct gui_misc_table misc = { .schedule = framebuffer_schedule };

/* ---- built-in style sheets ---- */
static nserror res(const char *p, const uint8_t **d, size_t *n)
{
	static const struct { const char *n; const unsigned char *d; size_t l; } R[] = { { "default.css", r_default, sizeof r_default }, { "quirks.css", r_quirks, sizeof r_quirks }, { "internal.css", r_internal, sizeof r_internal }, { "adblock.css", r_adblock, sizeof r_adblock } };
	for (int i = 0; i < 4; i++) if (!strcmp(p, R[i].n)) { *d = R[i].d; *n = R[i].l; return NSERROR_OK; }
	return NSERROR_NOT_FOUND;
}
static nserror res_done(const uint8_t *d) { return NSERROR_OK; }
static const char *ftype(const char *p) { const char *e = strrchr(p, '.'); if (!e) return "text/plain"; if (!strcasecmp(e, ".html") || !strcasecmp(e, ".htm") || !strcasecmp(e, ".xhtml")) return "text/html"; if (!strcasecmp(e, ".css")) return "text/css"; if (!strcasecmp(e, ".png")) return "image/png"; if (!strcasecmp(e, ".jpg") || !strcasecmp(e, ".jpeg")) return "image/jpeg"; if (!strcasecmp(e, ".gif")) return "image/gif"; if (!strcasecmp(e, ".webp")) return "image/webp"; return "text/plain"; }
static struct gui_fetch_table fetch = { .filetype = ftype, .get_resource_data = res, .release_resource_data = res_done };

/* ---- finding text ---- */
static void s_status(bool f, void *p) { if (cur >= 0 && T[cur]) T[cur]->found = f ? 1 : -1; }
static struct gui_search_table search = { .status = s_status };

/* ---- downloads: written next to their final name, renamed when complete ---- */
struct gui_download_window { FILE *f; char part[900], name[300]; unsigned long long n; download_context *c; };
static struct gui_download_window *d_create(download_context *c, struct gui_window *g)
{
	struct gui_download_window *d = calloc(1, sizeof *d); if (!d) return NULL; d->c = c; const char *q = download_context_get_filename(c); char dir[400]; pthread_mutex_lock(&mu); snprintf(dir, sizeof dir, "%s", ddir); pthread_mutex_unlock(&mu);
	int k = 0; for (; q && *q && k < 120; q++) d->name[k++] = strchr("/\\:*?\"<>|\n\t", *q) || (unsigned char) *q < 32 ? '-' : *q; while (k && ((unsigned char) d->name[k - 1] & 0xc0) == 0x80 && k >= 118) d->name[--k] = 0; if (!k || d->name[0] == '.') snprintf(d->name, sizeof d->name, "download"); 
	if (g) g->loading = 0;
	if (dir[0]) { char b[300]; snprintf(b, sizeof b, "%s", d->name); char *e = strrchr(b, '.'); char ext[60] = ""; if (e && e != b && strlen(e) < 50) { strcpy(ext, e); *e = 0; }
		for (int i = 1; i < 500; i++) { char p[900]; if (i > 1) snprintf(d->name, sizeof d->name, "%s %d%s", b, i, ext); snprintf(p, sizeof p, "%s/%s", dir, d->name); snprintf(d->part, sizeof d->part, "%s.part", p); if (access(p, F_OK) && access(d->part, F_OK)) { d->f = fopen(d->part, "wb"); break; } } }
	if (!d->f) { event(3, 0, d->name); free(d); return NULL; }
	return d;
}
static nserror d_data(struct gui_download_window *d, const char *b, unsigned n) { d->n += n; return fwrite(b, 1, n, d->f) == n ? NSERROR_OK : NSERROR_SAVE_FAILED; }
static void d_error(struct gui_download_window *d, const char *m) { fclose(d->f); unlink(d->part); event(3, 0, d->name); download_context_destroy(d->c); free(d); }
static void d_done(struct gui_download_window *d) { int bad = fflush(d->f) || fsync(fileno(d->f)); bad |= fclose(d->f); char p[900]; snprintf(p, sizeof p, "%.*s", (int) strlen(d->part) - 5, d->part); if (bad || !access(p, F_OK) || rename(d->part, p)) { unlink(d->part); event(3, 0, d->name); } else event(2, 0, d->name); download_context_destroy(d->c); free(d); }
static struct gui_download_table download = { .create = d_create, .data = d_data, .error = d_error, .done = d_done };

/* ---- drawing ---- */
static void draw(struct gui_window *g)
{
	unsigned char *px; int stride; struct rect clip = { 0, 0, vw, vh }; struct redraw_context ctx = { .interactive = true, .background_images = true, .plot = &fb_plotters };
	if (pw != vw || ph != vh) { nsfb_set_geometry(fb, vw, vh, NSFB_FMT_XRGB8888); pw = vw; ph = vh; }
	clampscroll(g); g->dirty = 0; nsfb_get_buffer(fb, &px, &stride);
	for (int y = 0; y < vh; y++) memset(px + y * stride, 255, vw * 4);
	nsfb_bbox_t bb = { 0, 0, vw, vh }; nsfb_plot_set_clip(fb, &bb);
	if (browser_window_redraw_ready(g->bw)) browser_window_redraw(g->bw, -g->sx, -g->sy, &clip, &ctx);
	nsfb_plot_set_clip(fb, &bb);
	if (g->ch) { nsfb_bbox_t r = { g->cx - g->sx, g->cy - g->sy, g->cx - g->sx + 3, g->cy - g->sy + g->ch }; nsfb_plot_rectangle_fill(fb, &r, 0xff2d47e5); }
	int w = 0, h = 0; browser_window_get_extents(g->bw, true, &w, &h);
	pthread_mutex_lock(&mu);
	if (st.w != vw || st.h != vh || !pub) { free(pub); pub = malloc((size_t) vw * vh * 4); }
	if (pub) for (int y = 0; y < vh; y++) { unsigned *o = pub + (size_t) y * vw, *s = (unsigned *) (px + y * stride); for (int x = 0; x < vw; x++) o[x] = s[x] & 0xffffff; }
	st.tab = cur; st.gen++; st.loading = g->loading; st.back = browser_window_back_available(g->bw); st.fwd = browser_window_forward_available(g->bw); st.w = vw; st.h = vh; st.sx = g->sx; st.sy = g->sy; st.dw = w; st.dh = h; st.caret = g->ch > 0; st.zoom = g->zoom; st.found = g->found;
	int ps = browser_window_get_page_info_state(g->bw); st.secure = ps == PAGE_STATE_SECURE || ps == PAGE_STATE_SECURE_ISSUES; snprintf(st.url, sizeof st.url, "%s", g->url); snprintf(st.title, sizeof st.title, "%s", g->title);
	st.needjs = g->needjs && !g->loading;
	pthread_mutex_unlock(&mu); nsx_wake();
}

static void run(struct cmd *c)
{
	int i = c->tab; struct gui_window *g = i >= 0 && i < NS_TABS ? T[i] : NULL; nsurl *u;
	switch (c->op) {
	case NS_OPEN:
		if (i < 0 || i >= NS_TABS || nsurl_create(c->s, &u) != NSERROR_OK) { event(5, i, c->s); break; } cur = i;
		if (g) browser_window_navigate(g->bw, u, NULL, BW_NAVIGATE_HISTORY, NULL, NULL, NULL);
		else { struct browser_window *bw; wanted = i; browser_window_create(BW_CREATE_HISTORY, u, NULL, NULL, &bw); wanted = -1; }
		nsurl_unref(u); break;
	case NS_CLOSE: if (g) browser_window_destroy(g->bw); if (cur == i) { cur = -1; } break;
	case NS_SELECT: cur = i; if (g) g->dirty = 1; break;
	case NS_SIZE: if (c->a > 60 && c->b > 60 && (c->a != vw || c->b != vh)) { int wc = c->a != vw; vw = c->a; vh = c->b; for (int k = 0; k < NS_TABS; k++) if (T[k]) { if (wc) browser_window_schedule_reformat(T[k]->bw); else if (T[k]->ch && T[k]->cy + T[k]->ch > T[k]->sy + vh) T[k]->sy = T[k]->cy + T[k]->ch - vh + 40; T[k]->dirty = 1; } } break;
	case NS_TAP: if (g) { browser_window_mouse_click(g->bw, BROWSER_MOUSE_PRESS_1, c->a + g->sx, c->b + g->sy); if (T[i] == g) browser_window_mouse_click(g->bw, BROWSER_MOUSE_CLICK_1, c->a + g->sx, c->b + g->sy); if (T[i] == g) g->dirty = 1; } break;
	case NS_HOLD: if (g) { struct browser_window_features f; memset(&f, 0, sizeof f); browser_window_get_features(g->bw, c->a + g->sx, c->b + g->sy, &f); if (f.link) event(6, i, nsurl_access(f.link)); } break;
	case NS_SCROLL: if (g) { int ox = g->sx, oy = g->sy; g->sx = c->a; g->sy = c->b; clampscroll(g); if (g->sx != ox || g->sy != oy) g->dirty = 1; } break;
	case NS_KEY: if (g) { browser_window_key_press(g->bw, c->a); if (T[i] == g) g->dirty = 1; } break;
	case NS_BACK: if (g && browser_window_back_available(g->bw)) browser_window_history_back(g->bw, false); break;
	case NS_FWD: if (g && browser_window_forward_available(g->bw)) browser_window_history_forward(g->bw, false); break;
	case NS_RELOAD: if (g) browser_window_reload(g->bw, true); break;
	case NS_STOP: if (g) { browser_window_stop(g->bw); g->loading = 0; g->dirty = 1; } break;
	case NS_ZOOM: if (g && c->a >= 40 && c->a <= 400) { int o = g->zoom; g->zoom = c->a; browser_window_set_scale(g->bw, c->a / 100.f, true); g->sy = (int) ((long long) g->sy * c->a / o); g->dirty = 1; } break;
	case NS_FIND: if (g) { if (c->s[0]) browser_window_search(g->bw, NULL, SEARCH_FLAG_FORWARDS * (c->a >= 0) | SEARCH_FLAG_BACKWARDS * (c->a < 0) | SEARCH_FLAG_SHOWALL, c->s); else browser_window_search_clear(g->bw); g->dirty = 1; } break;
	}
}

static nserror defaults(struct nsoption_s *o)
{
	nsoption_setnull_charp(cookie_file, strdup("")); nsoption_set_bool(core_select_menu, true); nsoption_set_int(memory_cache_size, 48 << 20); nsoption_set_bool(enable_javascript, false); nsoption_set_int(font_size, 120); nsoption_set_int(font_min_size, 80); nsoption_set_bool(animate_images, false); nsoption_set_uint(disc_cache_size, 0); nsoption_set_bool(send_referer, true);
	return NSERROR_OK;
}
static void *loop(void *v)
{
	struct netsurf_table t = { .misc = &misc, .window = &window, .fetch = &fetch, .bitmap = framebuffer_bitmap_table, .layout = dfont_layout, .download = &download, .search = &search };
	nserror e = netsurf_register(&t); if (e != NSERROR_OK) { fprintf(stderr, "register %d\n", e); return 0; }
	nsoption_init(defaults, &nsoptions, &nsoptions_default); messages_add_from_inline(r_messages, sizeof r_messages); browser_set_dpi(192);
	fb = nsfb_new(NSFB_SURFACE_RAM); nsfb_set_geometry(fb, vw, vh, NSFB_FMT_XRGB8888); nsfb_init(fb); pw = vw; ph = vh; framebuffer_set_surface(fb);
	e = netsurf_init(NULL); if (e != NSERROR_OK) { fprintf(stderr, "init %d\n", e); return 0; }
	dfetch_init(); dpicture_init();
	while (!quitting) {
		int w = schedule_run(); if (cur >= 0 && T[cur] && T[cur]->dirty) draw(T[cur]);
		pthread_mutex_lock(&mu); struct cmd *c = c1;
		if (!c) { if (w < 0 || w > 1000) w = 1000; if (w) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); ts.tv_nsec += w * 1000000l; ts.tv_sec += ts.tv_nsec / 1000000000; ts.tv_nsec %= 1000000000; pthread_cond_timedwait(&cv, &mu, &ts); } c = c1; }
		c1 = c2 = NULL; pthread_mutex_unlock(&mu);
		while (c) { struct cmd *n = c->next; if (!(c->op == NS_SCROLL && n && n->op == NS_SCROLL)) run(c); free(c); c = n; }
	}
	return 0;
}
int ns_start(const char *fonts)
{
	if (up) return 1; if (!dfont_init(fonts)) return 0;
	pthread_condattr_t a; pthread_condattr_init(&a); pthread_condattr_setclock(&a, CLOCK_MONOTONIC); pthread_cond_init(&cv, &a);
	pthread_attr_t p; pthread_attr_init(&p); pthread_attr_setstacksize(&p, 8 << 20); up = !pthread_create(&th, &p, loop, 0); return up;
}
void ns_do(int op, int tab, int a, int b, const char *s)
{
	size_t n = s ? strlen(s) : 0; struct cmd *c = malloc(sizeof *c + n + 1); if (!c) return; c->next = 0; c->op = op; c->tab = tab; c->a = a; c->b = b; if (n) memcpy(c->s, s, n); c->s[n] = 0;
	pthread_mutex_lock(&mu); if (c2) c2->next = c; else c1 = c; c2 = c; if (up) pthread_cond_signal(&cv); pthread_mutex_unlock(&mu);
}
int ns_state(NsState *o) { pthread_mutex_lock(&mu); *o = st; pthread_mutex_unlock(&mu); return o->gen; }
int ns_event(int *k, int *a, char *s, int max) { int r = 0; pthread_mutex_lock(&mu); if (nev) { r = 1; *k = ev[0].k; *a = ev[0].a; snprintf(s, max, "%s", ev[0].s); memmove(ev, ev + 1, sizeof *ev * --nev); } pthread_mutex_unlock(&mu); return r; }
int ns_copy(unsigned *o, int stride, int w, int h, int dx, int dy)
{
	pthread_mutex_lock(&mu); for (int y = 0; y < h; y++) { int q = y + dy; for (int x = 0; x < w; x++) { int p = x + dx; o[y * stride + x] = pub && q >= 0 && q < st.h && p >= 0 && p < st.w ? pub[(size_t) q * st.w + p] : 0xffffff; } } pthread_mutex_unlock(&mu); return 1;
}
void ns_downloads(const char *d) { pthread_mutex_lock(&mu); snprintf(ddir, sizeof ddir, "%s", d); pthread_mutex_unlock(&mu); }
