/* NetSurf inside DottiSearch. NetSurf runs on its own thread; everything here may be called from any thread. */
#ifndef DOTTI_NS_H
#define DOTTI_NS_H
#define NS_TABS 8
enum { NS_OPEN=1, NS_CLOSE, NS_SELECT, NS_SIZE, NS_TAP, NS_SCROLL, NS_KEY, NS_BACK, NS_FWD, NS_RELOAD, NS_STOP, NS_ZOOM, NS_FIND, NS_HOLD };
typedef struct {
	int tab, gen, loading, back, fwd, w, h, sx, sy, dw, dh, caret, zoom, found, secure, needjs, err;	/* tab: which one the picture belongs to */
	char url[1024], title[200], link[1024];
} NsState;
int  ns_start(const char *fonts);						/* folder with the font files */
void ns_do(int op, int tab, int a, int b, const char *s);
int  ns_state(NsState *o);							/* returns the number of the newest picture */
int  ns_event(int *kind, int *a, char *s, int max);				/* 1 a new tab a opened, 2 download done: name, 3 download failed, 4 a page was opened: url\ntitle */
int  ns_copy(unsigned *out, int stride, int w, int h, int dx, int dy);		/* the picture as 0xRRGGBB, moved by dx, dy */
void ns_downloads(const char *dir);						/* where downloads go, "" for nowhere */
/* connections: the program around NetSurf makes them */
extern void nsx_fetch(int id, const char *url, const char *body, const char *type, const char *headers);
extern void nsx_cancel(int id);
void ns_fetched(int id, int kind, const void *data, long n);			/* 1 status line and headers, 2 data, 3 complete, 4 failed: reason */
extern unsigned *nsx_picture(const void *data, long n, int *w, int *h);		/* malloc'd bytes r g b a, not premultiplied */
extern void nsx_wake(void);
#endif
