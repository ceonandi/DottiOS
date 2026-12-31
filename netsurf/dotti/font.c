/*
 * Fonts for NetSurf in DottiOS. This file is part of the DottiOS port of NetSurf and is licensed like NetSurf: GNU GPL, version 2.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utils/utils.h"
#include "utils/utf8.h"
#include "utils/errors.h"
#include "netsurf/layout.h"
#include "netsurf/plot_style.h"
#include "netsurf/browser.h"
#include "font.h"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../stb_truetype.h"

#define NF 11
static stbtt_fontinfo F[NF]; static int have[NF]; static char home[400];
static const char *name[NF] = { "sans.ttf", "sans-b.ttf", "sans-i.ttf", "sans-bi.ttf", "serif.ttf", "serif-b.ttf", "mono.ttf", "mono-b.ttf",
	/* the phone's own fonts for other scripts */
	"/system/fonts/NotoSansCJK-Regular.ttc", "/system/fonts/NotoSansSymbols-Regular-Subsetted.ttf", "/system/fonts/DroidSansFallback.ttf" };

static int load(int i)
{
	char p[500]; FILE *f; long n; unsigned char *b; int o;
	if (have[i]) return have[i] > 0;
	have[i] = -1;
	snprintf(p, sizeof p, "%s%s%s", i < 8 ? home : "", i < 8 ? "/" : "", name[i]);
	f = fopen(p, "rb"); if (!f) return 0;
	fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
	b = malloc(n); if (!b || fread(b, 1, n, f) != (size_t) n) { fclose(f); free(b); return 0; }
	fclose(f);
	o = stbtt_GetFontOffsetForIndex(b, 0);
	if (o >= 0 && stbtt_InitFont(F + i, b, o)) have[i] = 1;
	return have[i] > 0;
}
int dfont_init(const char *dir) { snprintf(home, sizeof home, "%s", dir); return load(0); }

struct slot { uint32_t c; int key; struct dglyph g; };
#define NS (1 << 14)
static struct slot *S[2]; static int used;		/* two generations, so that a full cache never throws away what is on the screen */

const struct dglyph *dfont_glyph(const plot_font_style_t *st, uint32_t c)
{
	int bold = st->weight >= 600, it = (st->flags & FONTF_ITALIC) || (st->flags & FONTF_OBLIQUE), f, q, px;
	switch (st->family) {
	case PLOT_FONT_FAMILY_SERIF: f = 4 + bold; break;
	case PLOT_FONT_FAMILY_MONOSPACE: f = 6 + bold; break;
	default: f = bold + 2 * it;
	}
	px = (int) ((long long) st->size * browser_get_dpi() * 4 / 72 / PLOT_STYLE_SCALE); if (px < 16) px = 16; if (px > 1600) px = 1600;	/* quarter pixels */
	if (c == 0xa0) c = 32;
	int key = f * 4096 + px; uint32_t h = (c * 2654435761u ^ (uint32_t) key * 40503u) & (NS - 1);
	for (int g = 0; g < 2; g++) if (S[g]) for (uint32_t i = h, n = 0; n < 32 && S[g][i].key; i = (i + 1) & (NS - 1), n++) if (S[g][i].c == c && S[g][i].key == key + 1) return &S[g][i].g;
	if (!S[0] || used > NS / 2) { if (S[1]) { for (int i = 0; i < NS; i++) free(S[1][i].g.bits); free(S[1]); } S[1] = S[0]; S[0] = calloc(NS, sizeof(struct slot)); used = 0; if (!S[0]) return NULL; }
	uint32_t i = h; for (int n = 0; S[0][i].key && n < 31; n++) i = (i + 1) & (NS - 1);
	if (S[0][i].key) free(S[0][i].g.bits); else used++;
	struct slot *s = S[0] + i; memset(s, 0, sizeof *s); s->c = c; s->key = key + 1;
	if (!load(f)) f = 0;
	q = stbtt_FindGlyphIndex(F + f, c);
	if (!q && f && load(0) && (q = stbtt_FindGlyphIndex(F, c))) f = 0;
	if (!q && c > 0x2ff) for (int k = 8; k < NF && !q; k++) if (load(k) && (q = stbtt_FindGlyphIndex(F + k, c))) f = k;
	if (c == 0xad || (c >= 0x200b && c <= 0x200f) || c == 0xfe0f || c == 0x2060) return &s->g;
	float sc = stbtt_ScaleForMappingEmToPixels(F + f, px / 4.f); int adv, lsb, x0, y0, x1, y1;
	stbtt_GetGlyphHMetrics(F + f, q, &adv, &lsb); s->g.adv = (short) (adv * sc + .5f);
	stbtt_GetGlyphBitmapBox(F + f, q, sc, sc, &x0, &y0, &x1, &y1);
	if (x1 > x0 && y1 > y0 && x1 - x0 < 800 && y1 - y0 < 800) { s->g.bits = malloc((x1 - x0) * (y1 - y0)); if (s->g.bits) { s->g.x = x0; s->g.y = y0; s->g.w = x1 - x0; s->g.h = y1 - y0; stbtt_MakeGlyphBitmap(F + f, s->g.bits, x1 - x0, y1 - y0, x1 - x0, sc, sc, q); } }
	return &s->g;
}

static int adv(const plot_font_style_t *f, const char *s, size_t n, size_t *at, uint32_t *c) { *c = utf8_to_ucs4(s + *at, n - *at); *at = utf8_next(s, n, *at); const struct dglyph *g = dfont_glyph(f, *c); return g ? g->adv : 0; }
static nserror width(const plot_font_style_t *f, const char *s, size_t n, int *w) { size_t a = 0; uint32_t c; *w = 0; while (a < n) *w += adv(f, s, n, &a, &c); return NSERROR_OK; }
static nserror position(const plot_font_style_t *f, const char *s, size_t n, int x, size_t *off, int *ax)
{
	size_t a = 0, b = 0; uint32_t c; int w = 0, p = 0;
	while (a < n) { b = a; p = w; w += adv(f, s, n, &a, &c); if (w > x) { if (x - p < w - x) { *off = b; *ax = p; } else { *off = a; *ax = w; } return NSERROR_OK; } }
	*off = n; *ax = w; return NSERROR_OK;
}
static nserror split(const plot_font_style_t *f, const char *s, size_t n, int x, size_t *off, int *ax)
{
	size_t a = 0, sp = 0; uint32_t c; int w = 0, sw = 0;
	while (a < n) { size_t b = a; int p = w; w += adv(f, s, n, &a, &c); if (c == ' ') { sp = b; sw = p; } if (w > x && sp) { *off = sp; *ax = sw; return NSERROR_OK; } }
	*off = n; *ax = w; return NSERROR_OK;
}
static struct gui_layout_table table = { .width = width, .position = position, .split = split }; struct gui_layout_table *dfont_layout = &table;
