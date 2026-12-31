#pragma once
#include <stdint.h>
#include <stdlib.h>
typedef struct { int32_t left,top,right,bottom; } ARect; typedef struct { int32_t width,height,stride,format; void *bits; } ANativeWindow_Buffer; typedef struct { int w,h; } ANativeWindow;
extern ANativeWindow tw; extern unsigned tpx[720*1700];
static inline ANativeWindow *ANativeWindow_fromSurface(void *e,void *s){ return &tw; } static inline void ANativeWindow_release(ANativeWindow *w){} static inline int ANativeWindow_getWidth(ANativeWindow *w){ return w->w; } static inline int ANativeWindow_getHeight(ANativeWindow *w){ return w->h; } static inline int ANativeWindow_getFormat(ANativeWindow *w){ return 1; }
static inline int ANativeWindow_setBuffersGeometry(ANativeWindow *w,int a,int b,int f){ w->w=a; w->h=b; return 0; } static inline int ANativeWindow_lock(ANativeWindow *w,ANativeWindow_Buffer *b,ARect *d){ b->width=b->stride=w->w; b->height=w->h; b->bits=tpx; return 0; } static inline int ANativeWindow_unlockAndPost(ANativeWindow *w){ return 0; }
