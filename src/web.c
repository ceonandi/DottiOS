/* Browser build: the page supplies time, touch, sound, storage, microphone and file pickers. */
#define KNAME "dotkern 0.3, test build"
#ifndef APPCOUNT
#define APPCOUNT NAPP
#endif
#include "gfx.c"
#include "lang.c"
#include "core.c"
#include "icons.c"
#include "fs.c"
static int dim(int y,int m); static int hasev(int day);
#include "look.c"
#include "apps.c"
#include "settings.c"
#ifdef STAGEB
#include "apps2b.c"
#else
#include "apps2.c"
#endif
#include "shell.c"
#include "setup.c"
static u32 out_[SMAX];
/* The canvas wants red first and a solid alpha byte */
u32 *os_rgba(void){ for(int i=0;i<nR;i++) for(int y=dR[i].y0;y<dR[i].y1;y++){ u32 *a=scr.px+y*scr.w+dR[i].x0,*b=out_+y*scr.w+dR[i].x0; for(int n=dR[i].x1-dR[i].x0;n-->0;a++) *b++=0xff000000u|((*a&255)<<16)|(*a&0xff00)|((*a>>16)&255); } return out_; }
/* the areas that changed: x0,y0,x1,y1 each */
int os_nrect(void){ return nR; } int *os_rects(void){ return &dR[0].x0; }
u8 *os_big(void){ return (u8*)picb; } int os_bigsize(void){ return sizeof picb; }
u8 *os_buf(void){ return qbuf; }
int os_bufsize(void){ return sizeof qbuf; }
/* write anything still waiting, called when the page is hidden */
void os_flush(void){ if(app==A_PAINT&&apSt==2) paint_keep(); restart(); }
void os_setcaps(int c){ if(c!=caps){ caps=c; layout_fix(); dirty=1; } }

int os_lang(void){ return sv.lang; }
