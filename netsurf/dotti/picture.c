/*
 * PNG, JPEG and WebP for NetSurf in DottiOS: the program around it decodes them.
 * Part of the DottiOS port of NetSurf, licensed like NetSurf: GNU GPL, version 2.
 */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "utils/utils.h"
#include "utils/messages.h"
#include "netsurf/bitmap.h"
#include "netsurf/content.h"
#include "content/llcache.h"
#include "content/content_protected.h"
#include "content/content_factory.h"
#include "desktop/gui_internal.h"
#include "desktop/bitmap.h"
#include "image/image_cache.h"
#include "ns.h"

static struct bitmap *make(struct content *c)
{
	size_t n; const uint8_t *d = content__get_source_data(c, &n); int w = 0, h = 0; unsigned *p = d && n ? nsx_picture(d, n, &w, &h) : NULL;
	if (!p) return NULL;
	struct bitmap *b = guit->bitmap->create(w, h, BITMAP_NONE);
	if (b) {
		unsigned char *o = guit->bitmap->get_buffer(b); size_t st = guit->bitmap->get_rowstride(b);
		for (int y = 0; y < h; y++) memcpy(o + y * st, p + (size_t) y * w, w * 4);
		bool op = bitmap_test_opaque(b); guit->bitmap->set_opaque(b, op);
		bitmap_format_to_client(b, &(bitmap_fmt_t) { .layout = bitmap_fmt.layout, .pma = op ? bitmap_fmt.pma : false });
		guit->bitmap->modified(b);
	}
	free(p); return b;
}
static nserror create(const content_handler *h, lwc_string *t, const struct http_parameter *p, llcache_handle *l, const char *cs, bool q, struct content **c)
{
	struct content *n = calloc(1, sizeof *n); if (!n) return NSERROR_NOMEM;
	nserror e = content__init(n, h, t, p, l, cs, q); if (e != NSERROR_OK) { free(n); return e; }
	*c = n; return NSERROR_OK;
}
static bool convert(struct content *c)
{
	struct bitmap *b = make(c); if (!b) { content_broadcast_error(c, NSERROR_UNKNOWN, NULL); return false; }
	c->width = guit->bitmap->get_width(b); c->height = guit->bitmap->get_height(b); c->size += (size_t) c->width * c->height * 4;
	image_cache_add(c, b, make); content_set_ready(c); content_set_done(c); content_set_status(c, ""); return true;
}
static nserror clone(const struct content *o, struct content **n)
{
	struct content *c = calloc(1, sizeof *c); if (!c) return NSERROR_NOMEM;
	nserror e = content__clone(o, c); if (e != NSERROR_OK) { content_destroy(c); return e; }
	if ((o->status == CONTENT_STATUS_READY || o->status == CONTENT_STATUS_DONE) && !convert(c)) { content_destroy(c); return NSERROR_CLONE_FAILED; }
	*n = c; return NSERROR_OK;
}
static const content_handler H = { .create = create, .data_complete = convert, .clone = clone, .destroy = image_cache_destroy, .redraw = image_cache_redraw, .get_internal = image_cache_get_internal, .type = image_cache_content_type, .is_opaque = image_cache_is_opaque, .no_share = false };
int dpicture_init(void)
{
	static const char *T[] = { "image/png", "image/x-png", "image/jpeg", "image/jpg", "image/pjpeg", "image/webp" };
	for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (content_factory_register_handler(T[i], &H) != NSERROR_OK) return 0;
	return 1;
}
