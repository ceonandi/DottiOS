#ifndef DOTTI_FONT_H
#define DOTTI_FONT_H
#include <stdint.h>
struct plot_font_style; struct dglyph { short x, y, w, h, adv; unsigned char *bits; };
const struct dglyph *dfont_glyph(const struct plot_font_style *f, uint32_t c); int dfont_init(const char *dir); extern struct gui_layout_table *dfont_layout;
#endif
