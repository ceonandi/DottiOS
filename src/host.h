/* The line between DottiOS (android.c) and Android (host.c). DottiOS itself uses no C library. */
typedef struct { int parent,name,org,time; unsigned char type; long long size; } Ent;      /* type 1 folder, 2 file, 3 DottiOS's own bin. name and org are offsets into the names */
typedef struct { int n,over; Ent *e; char *names; } Scan;
/* host.c, used by android.c */
int  h_open(const char *p,int flags); long h_read(int f,void *b,long n); long h_write(int f,const void *b,long n); void h_close(int f); int h_fsync(int f);
int  h_rename(const char *a,const char *b); int h_unlink(const char *p,int dir); int h_mkdir(const char *p); int h_there(const char *p);
void *h_map(long n); void h_unmap(void *p,long n); unsigned h_us(void);
void h_save(int slot,const void *p,int n); int h_load(int slot,void *p,int max); void h_space(const char *p,float *total,float *freeKB);
void h_java(int op,int a,int b,const char *s); int h_decode(const char *path,int slot,int max,unsigned *out,int *w,int *h); const char *h_cache(void);
void h_sound(int k,float f,int ms); void h_voice(const void *mulaw,int n);
/* android.c, used by host.c */
void os_init(int w,int h,unsigned seed); void os_resize(int w,int h); void os_touch(int t,float x,float y); void os_key(int c); void os_button(int k); void os_battery(float l,int c); void os_setcaps(int c); void os_flush(void);
unsigned *os_xbuf(int slot); int os_xmax(void); void os_xpic(int node,int slot,int w,int h); void os_xdone(int d,int ok,int len,int big); void os_xsay(int k,int n); void os_mtag(const char *t,const char *a);
unsigned char *os_buf(void); int os_bufsize(void); unsigned char *os_big(void); int os_bigsize(void); void os_rec(int n); void os_micfail(void); void os_import(int kind,int w,int h,int n); void os_xspace(void);
int a_frame(unsigned ms,int local); int a_idle(int used); int a_nrect(int **r); unsigned *a_pixels(int *w,int *h); int a_video(void); void a_redraw(void); int a_thumb(void); void a_caps(int c); void a_name(const char *k);
void a_root(int v,const char *path); void a_gone(int v); int a_gen(void); int a_merge(int v,Scan *s,int gen,int last); void a_media(int st,int pos,int dur); void a_scanning(int on);
#include "gl.h"
void a_gl(int on); void a_glms(float ms,int q); void a_gframe(GFrame *f);
void h_glretry(void);
int h_grab(unsigned *o,int w,int h);
