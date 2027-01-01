#include "version.h"
/* DottiOS graphics: every pixel on screen is drawn by this file, in software. */
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16;

typedef struct { u32 *px; int w, h; u32 gen; } Surf;   /* gen changes whenever the pixels do */

#include "font.h"
#ifndef FONTS1
#include "font2.h"
#endif

static Surf *T;                    /* current drawing target */
static float S = 2, OX, OY;        /* pixels per unit, and origin in units */
static float ALPHA = 1;
static u32 sgen;                   /* counts every change to a stored picture */
static float CX0, CY0, CX1, CY1;   /* clip rectangle in pixels */

void *memset(void *d, int c, __SIZE_TYPE__ n){ u8 *p=d; while(n--) *p++=(u8)c; return d; }
typedef u32 __attribute__((aligned(1),may_alias)) u32any;                /* four bytes at any address */
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n){
  u8 *a=d; const u8 *b=s;
  while(n>=4){ *(u32any*)a=*(const u32any*)b; a+=4; b+=4; n-=4; }
  while(n--) *a++=*b++;
  return d;
}
void *memmove(void *d, const void *s, __SIZE_TYPE__ n){
  u8 *a=d; const u8 *b=s;
  if(a<b) while(n--) *a++=*b++; else while(n--) a[n]=b[n];
  return d;
}

static inline float fmn(float a,float b){ return a<b?a:b; }
static inline float fmx(float a,float b){ return a>b?a:b; }
static inline float clampf(float v,float a,float b){ return v<a?a:v>b?b:v; }
static inline float fab(float a){ return a<0?-a:a; }
static inline int ifl(float v){ int i=(int)v; return i-(v<i); }
static inline float sq(float v){ return __builtin_sqrtf(v); }
static inline float lerp(float a,float b,float t){ return a+(b-a)*t; }
static inline float smooth(float t){ t=clampf(t,0,1); return t*t*(3-2*t); }
static float fsin(float x){
  x*=0.15915494f; x-=ifl(x+0.5f);
  float y=x*(8-16*fab(x));
  return y*(0.775f+0.225f*fab(y));
}
static float fcos(float x){ return fsin(x+1.5707963f); }
static float fexp_neg(float x){ float y=1+x/64; int i; for(i=0;i<6;i++) y*=y; return 1/y; } /* e^-x */

static inline void blend(u32 *d, u32 c, int a){
  if(a>=255){ *d=c&0xffffff; return; }
  if(a<=0) return;
  a+=a>>7;
  u32 q=*d, rb=q&0xff00ff, g=q&0xff00;
  rb+=(((c&0xff00ff)-rb)*a)>>8; g+=(((c&0xff00)-g)*a)>>8;
  *d=(rb&0xff00ff)|(g&0xff00);
}
static u32 mix(u32 a,u32 b,float t){ blend(&a,b,(int)(t*255)); return a; }

static void target(Surf *s){ T=s; CX0=CY0=0; CX1=s->w; CY1=s->h; }
typedef struct { float a,b,c,d; } Clip;
static Clip clip(float x,float y,float w,float h){
  Clip o={CX0,CY0,CX1,CY1};
  CX0=fmx(CX0,ifl((x+OX)*S+.5f)); CY0=fmx(CY0,ifl((y+OY)*S+.5f));
  CX1=fmn(CX1,ifl((x+w+OX)*S+.5f)); CY1=fmn(CY1,ifl((y+h+OY)*S+.5f));
  return o;
}
/* the upper edge of a scrolled list is soft: what slides under it fades out instead of being cut */
static struct { float a,b,c,d,k; u32 bg; } edgeF; static int edgeOn; static void soft_edge(float k);
static void unclip(Clip o){ if(edgeF.k>0&&CX0==edgeF.a&&CY0==edgeF.b&&CX1==edgeF.c&&CY1==edgeF.d){ float k=edgeF.k; edgeF.k=0; soft_edge(k); } CX0=o.a; CY0=o.b; CX1=o.c; CY1=o.d; }

static void span(u32 *row,int a,int b,u32 c,int al){
  if(al>=255) for(;a<b;a++) row[a]=c&0xffffff; else for(;a<b;a++) blend(row+a,c,al);
}

/* ---------- draw only what changed ----------
   While RECORD is on, drawing calls for the screen are written down instead of drawn. At the end of the
   frame every small tile gets a fingerprint of the calls that touch it. Tiles whose fingerprint did not
   change since the last frame are left alone, and the calls are replayed for the rest. */
enum { C_RECT, C_RING, C_LINE, C_SHADOW, C_BLIT, C_CHAR, C_POLY, C_SHAPE, C_FB, C_GLASS, C_WAVE };
static int GR; static u32 GC2;                                          /* GR: the next shape runs from its colour at the top to GC2 at the bottom */
typedef struct { int k; short x0,y0,x1,y1; u32 c; float a[7],S,ox,oy,al; int i,j; Surf s; } Cmd;
#ifdef BARE
#define NCMD 5000
#else
#define NCMD 9000
#endif
#define TCX 10
#define TCY 26
static Cmd cmds[NCMD]; static int ncmd,RECORD,recFull; static Surf *recT; static float farena[8192]; static int nfa;
static u32 th0[TCX*TCY],th1[TCX*TCY],recSeed; static int allDirty=1;
#include "gl.h"
/* Glass: the core only says where it lies. What is drawn before it is one layer, what is drawn after it another, and the graphics chip puts the glass in between.
   A layer above glass has to know how see-through each pixel is. The drawing code only knows solid colours, so such a layer is painted twice, on black and on white, and the difference gives it away. */
static int glassOn,lvR=-1,nlv=1,had=1; static u8 lvOf[NCMD]; static u32 gflat=0xffffff;
#ifdef PHONEAPP
static u32 *layp[GLAY]; static u32 *lt0,*lt1; void *h_map(long n); static float gset_[8]; static int gmode_; static int glOK; static float gperf;
static int glmem(void){ if(!lt0){ long n=720L*2400*4; for(int i=1;i<GLAY;i++) layp[i]=h_map(n); lt0=h_map(n); lt1=h_map(n); } return lt0&&lt1&&layp[GLAY-1]; }
#endif
typedef struct { int x0,y0,x1,y1; } IR; static IR dR[TCX*TCY]; static int nR;      /* what changed in the last frame, in pixels */
static void rec_overflow(void);
static Cmd *rec(int k,float x0,float y0,float x1,float y1){
  x0=fmx(x0,CX0); y0=fmx(y0,CY0); x1=fmn(x1,CX1); y1=fmn(y1,CY1); if(x0>=x1||y0>=y1||ALPHA<=0) return 0;
  Cmd *m=cmds+ncmd++; memset(m,0,sizeof *m); m->k=k; m->x0=(short)x0; m->y0=(short)y0; m->x1=(short)(x1+.999f); m->y1=(short)(y1+.999f); m->S=S; m->ox=OX; m->oy=OY; m->al=ALPHA; return m;
}
#define RECORDING (RECORD&&T==recT&&(ncmd<NCMD&&nfa<7600||(rec_overflow(),0)))

static float gspx,gspy,gsvx,gsvy,gsx,gsy; static int gsid=-1,gsn;               /* the pull of a finger on glass: a spring */
static int lum8(u32 c){ return ((c>>16&255)*3+(c>>8&255)*6+(c&255))/10; }
/* glass made of strokes, for the digits of the clock. seg: x0 y0 x1 y1 of each stroke, th: half its width */
static int glass_strokes(const float *seg,int n,float th,u32 fg,u32 solid){ if(!glassOn||!RECORD||T!=recT||recFull||ALPHA<=.02f||!RECORDING||n>64) return 0; float a=1e9f,b=1e9f,c=-1e9f,d=-1e9f; u32 h=2166136261u; for(int i=0;i<n*2;i++){ a=fmn(a,seg[i*2]); c=fmx(c,seg[i*2]); b=fmn(b,seg[i*2+1]); d=fmx(d,seg[i*2+1]); }
  a-=th; b-=th; c+=th; d+=th; float q=14*S; Cmd *m=rec(C_GLASS,ifl((a+OX)*S)-q,ifl((b+OY)*S)-q,ifl((c+OX)*S)+q,ifl((d+OY)*S)+q); if(!m) return 1; m->a[0]=a; m->a[1]=b; m->a[2]=c-a; m->a[3]=d-b; m->a[4]=th; m->i=lum8(fg)>128; m->c=solid; m->j=n; m->s.w=nfa; for(int i=0;i<n*4;i++){ farena[nfa++]=seg[i]; h=(h^*(const u32*)(seg+i))*16777619u; } m->s.gen=h; return 1; }
/* returns 0 when there is no glass: the caller paints its solid shape. fg: the colour of the words that will be on it */
static int glass(float x,float y,float w,float h,float r,u32 fg,u32 solid){
  if(!glassOn||!RECORD||T!=recT||recFull||ALPHA<=.02f) return 0; int id=gsn++; if(gsid==-2&&gsx>=x+OX&&gsx<x+w+OX&&gsy>=y+OY&&gsy<y+h+OY&&w<340) gsid=id;
  if(gsid==id){ float a=gspx,b=gspy; if(a<0){ x+=a; w-=a; h+=a*.12f; y-=a*.06f; } else { w+=a; h-=a*.12f; y+=a*.06f; } if(b<0){ y+=b; h-=b; w+=b*.12f; x-=b*.06f; } else { h+=b; w-=b*.12f; x+=b*.06f; } }
  if(r>w/2) r=w/2; if(r>h/2) r=h/2; if(!RECORDING) return 0; float q=14*S; Cmd *m=rec(C_GLASS,ifl((x+OX)*S)-q,ifl((y+OY)*S)-q,ifl((x+w+OX)*S)+q,ifl((y+h+OY)*S)+q); if(m){ m->a[0]=x; m->a[1]=y; m->a[2]=w; m->a[3]=h; m->a[4]=r; m->i=lum8(fg)>128; m->c=solid; } return 1;
}
/* Rounded rectangle, smooth edges */
static float RK=1;                                     /* corner setting: 1 round .. 0 sharp. Circles, icons and small parts keep their shape */
static inline float rkd(float w,float h,float r){ return RK>=1||w<44||h<26||(w==h&&r*2>=w-.02f)?r:r*RK; }
static void rrect(float x,float y,float w,float h,float r,u32 c){
  r=rkd(w,h,r);
  if(RECORDING){ if(w<=0||h<=0) return; Cmd *m=rec(C_RECT,ifl((x+OX)*S-.5f),ifl((y+OY)*S-.5f),ifl((x+w+OX)*S+1.5f),ifl((y+h+OY)*S+1.5f)); if(m){ m->c=c; m->a[0]=x; m->a[1]=y; m->a[2]=w; m->a[3]=h; m->a[4]=r; if(GR){ m->j=1; m->s.w=(int)GC2; } } return; }
  float x0=(x+OX)*S,y0=(y+OY)*S,x1=x0+w*S,y1=y0+h*S; r*=S;
  if(w<=0||h<=0) return;
  r=fmn(r,fmn(x1-x0,y1-y0)*.5f);
  float cx=(x0+x1)*.5f,cy=(y0+y1)*.5f,hw=(x1-x0)*.5f-r,hh=(y1-y0)*.5f-r;
  int iy0=(int)fmx(CY0,ifl(y0-.5f)),iy1=(int)fmn(CY1,ifl(y1+1.5f));
  int ix0=(int)fmx(CX0,ifl(x0-.5f)),ix1=(int)fmn(CX1,ifl(x1+1.5f));
  u32 c0=c; int al=(int)(ALPHA*255+.5f); if(al<=0) return;
  for(int iy=iy0;iy<iy1;iy++){
    u32 *row=T->px+iy*T->w; if(GR) c=mix(c0,GC2,clampf((iy+.5f-y0)/(y1-y0),0,1));
    float qy=fab(iy+.5f-cy)-hh, in=1e9f; /* solid from cx-in to cx+in */
    if(qy<=0) in=hw+r-.5f;
    else { float k=(r-.5f)*(r-.5f)-qy*qy; if(k>0&&r>.5f) in=hw+sq(k); else in=-1; }
    int s0=ix1,s1=ix1;
    if(in>=0){ s0=ifl(cx-in-.5f)+1; s1=ifl(cx+in-.5f)+1; if(s0<ix0)s0=ix0; if(s1>ix1)s1=ix1; if(s1<=s0){s0=s1=ix1;} }
    for(int ix=ix0;ix<ix1;ix++){
      if(ix==s0){ span(row,s0,s1,c,al); ix=s1; if(ix>=ix1) break; }
      float qx=fab(ix+.5f-cx)-hw,d;
      if(qx>0&&qy>0) d=sq(qx*qx+qy*qy)-r; else d=fmx(qx,qy)-r;
      float cv=.5f-d; if(cv>0) blend(row+ix,c,cv>=1?al:(int)(cv*al));
    }
  }
}
static void rect(float x,float y,float w,float h,u32 c){ rrect(x,y,w,h,0,c); }
static void disc(float x,float y,float r,u32 c){ rrect(x-r,y-r,r*2,r*2,r,c); }

static void ring(float x,float y,float r,float th,u32 c){
  if(RECORDING){ float q=r+th*.5f+2/S; Cmd *m=rec(C_RING,ifl((x-q+OX)*S),ifl((y-q+OY)*S),ifl((x+q+OX)*S+1),ifl((y+q+OY)*S+1)); if(m){ m->c=c; m->a[0]=x; m->a[1]=y; m->a[2]=r; m->a[3]=th; } return; }
  float px=(x+OX)*S,py=(y+OY)*S; r*=S; th*=S*.5f;
  int iy0=(int)fmx(CY0,ifl(py-r-th-1)),iy1=(int)fmn(CY1,ifl(py+r+th+2));
  int ix0=(int)fmx(CX0,ifl(px-r-th-1)),ix1=(int)fmn(CX1,ifl(px+r+th+2)); int al=(int)(ALPHA*255);
  for(int iy=iy0;iy<iy1;iy++) for(int ix=ix0;ix<ix1;ix++){
    float dx=ix+.5f-px,dy=iy+.5f-py,cv=th+.5f-fab(sq(dx*dx+dy*dy)-r);
    if(cv>0) blend(T->px+iy*T->w+ix,c,cv>=1?al:(int)(cv*al));
  }
}

/* Thick line with round ends */
static void line(float ax,float ay,float bx,float by,float th,u32 c){
  if(RECORDING){ float q=th*.5f+2/S; Cmd *m=rec(C_LINE,ifl((fmn(ax,bx)-q+OX)*S),ifl((fmn(ay,by)-q+OY)*S),ifl((fmx(ax,bx)+q+OX)*S+1),ifl((fmx(ay,by)+q+OY)*S+1)); if(m){ m->c=c; m->a[0]=ax; m->a[1]=ay; m->a[2]=bx; m->a[3]=by; m->a[4]=th; } return; }
  ax=(ax+OX)*S; ay=(ay+OY)*S; bx=(bx+OX)*S; by=(by+OY)*S; th*=S*.5f;
  int iy0=(int)fmx(CY0,ifl(fmn(ay,by)-th-1)),iy1=(int)fmn(CY1,ifl(fmx(ay,by)+th+2));
  int ix0=(int)fmx(CX0,ifl(fmn(ax,bx)-th-1)),ix1=(int)fmn(CX1,ifl(fmx(ax,bx)+th+2));
  float vx=bx-ax,vy=by-ay,L=vx*vx+vy*vy; if(L<1e-6f) L=1e-6f; int al=(int)(ALPHA*255);
  for(int iy=iy0;iy<iy1;iy++) for(int ix=ix0;ix<ix1;ix++){
    float px=ix+.5f-ax,py=iy+.5f-ay,t=clampf((px*vx+py*vy)/L,0,1);
    float dx=px-vx*t,dy=py-vy*t,cv=th+.5f-sq(dx*dx+dy*dy);
    if(cv>0) blend(T->px+iy*T->w+ix,c,cv>=1?al:(int)(cv*al));
  }
}

static void shadow(float x,float y,float w,float h,float r,float bl,float a){
  r=rkd(w,h,r);
  if(RECORDING){ Cmd *m=rec(C_SHADOW,ifl((x-bl+OX)*S),ifl((y-bl+OY)*S),ifl((x+w+bl+OX)*S+1),ifl((y+h+bl+OY)*S+1)); if(m){ m->a[0]=x; m->a[1]=y; m->a[2]=w; m->a[3]=h; m->a[4]=r; m->a[5]=bl; m->a[6]=a; } return; }
  float x0=(x+OX)*S,y0=(y+OY)*S,x1=x0+w*S,y1=y0+h*S; r*=S; bl*=S;
  float cx=(x0+x1)*.5f,cy=(y0+y1)*.5f,hw=(x1-x0)*.5f-r,hh=(y1-y0)*.5f-r;
  int iy0=(int)fmx(CY0,ifl(y0-bl)),iy1=(int)fmn(CY1,ifl(y1+bl)),ix0=(int)fmx(CX0,ifl(x0-bl)),ix1=(int)fmn(CX1,ifl(x1+bl));
  for(int iy=iy0;iy<iy1;iy++) for(int ix=ix0;ix<ix1;ix++){
    float qx=fab(ix+.5f-cx)-hw,qy=fab(iy+.5f-cy)-hh,d;
    if(qx>0&&qy>0) d=sq(qx*qx+qy*qy)-r; else d=fmx(qx,qy)-r;
    if(d<-bl) { continue; }
    float t=1-(d+bl)/(2*bl); if(t>0) blend(T->px+iy*T->w+ix,0,(int)(t*t*a*ALPHA*255));
  }
}

/* Draw one surface into a rounded rectangle of any size (used for app zoom and Paint) */
int blitStride;                       /* row length of the source when drawing part of a picture */
static void blit(Surf *s,float x,float y,float w,float h,float r){
  r=rkd(w,h,r);
  if(RECORDING){ Cmd *m=rec(C_BLIT,ifl((x+OX)*S),ifl((y+OY)*S),ifl((x+w+OX)*S+1),ifl((y+h+OY)*S+1)); if(m){ m->a[0]=x; m->a[1]=y; m->a[2]=w; m->a[3]=h; m->a[4]=r; m->i=blitStride; m->s=*s; } return; }
  int st=blitStride?blitStride:s->w;
  float x0=(x+OX)*S,y0=(y+OY)*S,x1=x0+w*S,y1=y0+h*S; r*=S; if(w<1||h<1) return;
  float cx=(x0+x1)*.5f,cy=(y0+y1)*.5f,hw=(x1-x0)*.5f-r,hh=(y1-y0)*.5f-r;
  int iy0=(int)fmx(CY0,ifl(y0)),iy1=(int)fmn(CY1,ifl(y1+1)),ix0=(int)fmx(CX0,ifl(x0)),ix1=(int)fmn(CX1,ifl(x1+1));
  int al=(int)(ALPHA*255); float kx=s->w/(x1-x0),ky=s->h/(y1-y0);
  int one=fab(kx-1)<.0005f&&fab(ky-1)<.0005f&&fab(x0-ifl(x0+.5f))<.01f&&fab(y0-ifl(y0+.5f))<.01f;
  if(one&&r<=0&&al>=255){ int bx=ifl(x0+.5f),by=ifl(y0+.5f); if(ix1>bx+s->w) ix1=bx+s->w; if(iy1>by+s->h) iy1=by+s->h; for(int iy=iy0;iy<iy1&&ix1>ix0;iy++) memcpy(T->px+iy*T->w+ix0,s->px+(iy-by)*st+ix0-bx,(ix1-ix0)*4); return; }
  for(int iy=iy0;iy<iy1;iy++){
    float sy=(iy+.5f-y0)*ky-.5f; int ty=ifl(sy); int fy=(int)((sy-ty)*256);
    int ya=ty<0?0:ty>=s->h?s->h-1:ty,yb=ty+1<0?0:ty+1>=s->h?s->h-1:ty+1;
    u32 *ra=s->px+ya*st,*rb=s->px+yb*st,*row=T->px+iy*T->w; float qy=fab(iy+.5f-cy)-hh;
    int sfx=(int)(((ix0+.5f-x0)*kx-.5f)*65536),dfx=(int)(kx*65536);
    for(int ix=ix0;ix<ix1;ix++,sfx+=dfx){
      int a=al;
      float qx=fab(ix+.5f-cx)-hw,d;
      if(qx>0&&qy>0){ d=sq(qx*qx+qy*qy)-r; } else d=fmx(qx,qy)-r;
      if(d>=.5f) continue; if(d>-.5f&&r>0) a=(int)((.5f-d)*al);
      int tx=sfx>>16,fx=(sfx>>8)&255; int xa=tx<0?0:tx>=s->w?s->w-1:tx,xb=tx+1<0?0:tx+1>=s->w?s->w-1:tx+1;
      u32 c;
      if(one) c=ra[xa];
      else {
        u32 p=ra[xa],q=ra[xb],m=rb[xa],n=rb[xb];
        u32 t1=(p&0xff00ff)+((((q&0xff00ff)-(p&0xff00ff))*fx)>>8),t2=(p&0xff00)+((((q&0xff00)-(p&0xff00))*fx)>>8);
        u32 b1=(m&0xff00ff)+((((n&0xff00ff)-(m&0xff00ff))*fx)>>8),b2=(m&0xff00)+((((n&0xff00)-(m&0xff00))*fx)>>8);
        t1&=0xff00ff; b1&=0xff00ff; t2&=0xff00; b2&=0xff00;
        c=((t1+(((b1-t1)*fy)>>8))&0xff00ff)|((t2+(((b2-t2)*fy)>>8))&0xff00);
      }
      blend(row+ix,c,a);
    }
  }
}

/* ---------- text: outlines are filled once per size, then cached ---------- */
#define ACCW 520
#define ACCH 420
static float acc[ACCW*ACCH+8];
static int aw,ah;
static void edge(float px,float py,float qx,float qy){
  if(py==qy) return;
  float dir=1; if(py>qy){ float t=px;px=qx;qx=t; t=py;py=qy;qy=t; dir=-1; }
  float k=(qx-px)/(qy-py),x=px; if(py<0){ x-=py*k; py=0; }
  int ye=ifl(qy)+1; if(ye>ah) ye=ah;
  for(int y=ifl(py);y<ye;y++){
    float *a=acc+y*aw, dy=fmn(y+1,qy)-fmx(y,py); if(dy<=0) continue;
    float xn=x+k*dy,d=dy*dir,x0=fmn(x,xn),x1=fmx(x,xn),x0f=ifl(x0); int i0=(int)x0f,i1=ifl(x1); if(i1<x1) i1++;
    if(i0<0||i1>=aw-1){ x=xn; continue; }
    if(i1<=i0+1){ float m=.5f*(x+xn)-x0f; a[i0]+=d-d*m; a[i0+1]+=d*m; }
    else {
      float s=1/(x1-x0),f=x0-x0f,a0=.5f*s*(1-f)*(1-f),g=x1-i1+1,am=.5f*s*g*g; a[i0]+=d*a0;
      if(i1==i0+2) a[i0+1]+=d*(1-a0-am);
      else { float a1=s*(1.5f-f); a[i0+1]+=d*(a1-a0); for(int i=i0+2;i<i1-1;i++) a[i]+=d*s; a[i1-1]+=d*(1-(a1+(i1-i0-3)*s)-am); }
      a[i1]+=d*am;
    }
    x=xn;
  }
}
typedef struct { u32 key; int off; short w,h,x,y; } Glyph;
#define GN 2048
static Glyph gc[GN]; static u8 garena[5<<20]; static int gtop,gcount;
static int gid(int cp){
  if(cp>=32&&cp<127) return cp-32;
  for(int i=95;i<NGLYPH;i++) if(CHARSET[i]==cp) return i;
  return '?'-32;
}
#ifdef FONTS1
#define NFONT 2
#define X6(k)
#else
#define NFONT 5
#define X6(k) ,F_r1##k,F_r2##k,F_l1##k,F_l2##k,F_c1##k,F_c2##k
#endif
static const short *fops[]={F_med_ops,F_bold_ops,F_mono_ops X6(_ops)}; static const unsigned short *fst[]={F_med_start,F_bold_start,F_mono_start X6(_start)};
static const short *fadv[]={F_med_adv,F_bold_adv,F_mono_adv X6(_adv)};
static u8 fmap[3]={0,1,2};                             /* which outlines the normal, bold and typewriter styles use */
static void setfont(int f){ static const u8 M[5][2]={{0,1},{2,2},{3,4},{5,6},{7,8}}; if(f<0||f>=NFONT) f=0; fmap[0]=M[f][0]; fmap[1]=M[f][1]; }

static Glyph *glyph(int f,int g,float px){
  int q=(int)(px*4+.5f); u32 key=1u|(f<<1)|(g<<5)|((u32)q<<13); u32 h=(key*2654435761u)>>21;
  while(gc[h].key){ if(gc[h].key==key) return gc+h; h=(h+1)&(GN-1); }
  float k=px/1000; const short *o=fops[f]+fst[f][g],*e=fops[f]+fst[f][g+1];
  float mx=1e9f,my=1e9f,Mx=-1e9f,My=-1e9f;
  for(const short *p=o;p<e;){ int op=*p++; int n=op==2?2:op==3?0:1; while(n--){ float x=*p++*k,y=-*p++*k; mx=fmn(mx,x);Mx=fmx(Mx,x);my=fmn(my,y);My=fmx(My,y);} }
  int bx=0,by=0; aw=ah=0;
  if(o<e){ bx=ifl(mx)-1; by=ifl(my)-1; aw=ifl(Mx)-bx+4; ah=ifl(My)-by+3; }
  if(aw>ACCW||ah>ACCH) aw=ah=0;
  if(gtop+aw*ah>(int)sizeof garena||gcount>GN*3/4){ memset(gc,0,sizeof gc); gtop=gcount=0; h=(key*2654435761u)>>21; }
  if(aw*ah){
    memset(acc,0,sizeof(float)*(aw*ah+4));
    float sx=0,sy=0,cx=0,cy=0;
    for(const short *p=o;p<e;){ int op=*p++;
      if(op==0){ sx=cx=p[0]*k-bx; sy=cy=-p[1]*k-by; p+=2; }
      else if(op==1){ float x=p[0]*k-bx,y=-p[1]*k-by; p+=2; edge(cx,cy,x,y); cx=x;cy=y; }
      else if(op==2){ float ax=p[0]*k-bx,ay=-p[1]*k-by,x=p[2]*k-bx,y=-p[3]*k-by; p+=4;
        int n=2+(int)(sq(fab(cx-2*ax+x)+fab(cy-2*ay+y))*1.3f); float lx=cx,ly=cy;
        for(int i=1;i<=n;i++){ float t=(float)i/n,u=1-t,X=u*u*cx+2*u*t*ax+t*t*x,Y=u*u*cy+2*u*t*ay+t*t*y; edge(lx,ly,X,Y); lx=X;ly=Y; } cx=x;cy=y; }
      else { edge(cx,cy,sx,sy); cx=sx;cy=sy; }
    }
    for(int y=0;y<ah;y++){ float s=0; for(int x=0;x<aw;x++){ s+=acc[y*aw+x]; float v=fab(s)*255+.5f; garena[gtop+y*aw+x]=v>255?255:(u8)v; } }
  }
  Glyph *G=gc+h; G->key=key; G->off=gtop; G->w=aw; G->h=ah; G->x=bx; G->y=by; gtop+=aw*ah; gcount++;
  return G;
}
static int utf8(const char **s){
  const u8 *p=(const u8*)*s; int c=*p++;
  if(c>=0xf0&&p[0]&&p[1]&&p[2]){ c=((c&7)<<18)|((p[0]&63)<<12)|((p[1]&63)<<6)|(p[2]&63); p+=3; } else
  if(c>=0xe0&&p[0]&&p[1]){ c=((c&15)<<12)|((p[0]&63)<<6)|(p[1]&63); p+=2; }
  else if(c>=0xc0&&p[0]){ c=((c&31)<<6)|(p[0]&63); p++; }
  *s=(const char*)p; return c;
}
#ifdef PHONEAPP
/* letters and emoji that DottiOS's own fonts do not have are drawn by Android: 64 x 64 pixels, 48 to the em, baseline at 48 */
int h_glyph(int cp,unsigned *out);
#define FBN 420
#define BGN 14
static struct { int cp; short adv,col; } fbt[FBN]; static u32 fbpx[FBN][64*64]; static int fbn;
static int infont(int cp){ if(cp<127) return 1; for(int i=95;i<NGLYPH;i++) if(CHARSET[i]==cp) return 1; return 0; }
static int nowidth(int cp){ return cp==0xfe0f||cp==0x200d||(cp>=0x1f3fb&&cp<=0x1f3ff)||cp==0x200b||cp==0x200e||cp==0x200f||(cp>=0x2066&&cp<=0x2069); }
static u32 bgpx[BGN][128*128]; static int bgc[BGN],bgn,bga;
static const u32 *fbbig(int cp){ for(int i=0;i<bgn;i++) if(bgc[i]==cp) return bgpx[i]; int i=bga++%BGN; if(bgn<BGN) bgn=i+1; bgc[i]=cp; h_glyph(cp|0x40000000,bgpx[i]); return bgpx[i]; }
/* several characters that make one picture (flags, families, a heart on fire) get a number of their own from 0x200000 */
static char eseq[256][44]; static int sqn; void h_java(int op,int a,int b,const char *s);
static int regi(const u8 *n){ return n[0]==0xf0&&n[1]==0x9f&&n[2]==0x87&&n[3]>=0xa6&&n[3]<=0xbf; }
static int gcp(const char **s){ const char *a=*s; int c=utf8(s); if((u8)**s<0xe2) return c; const u8 *n=(const u8*)*s; int dyn=0; if(c>=0x1f1e6&&c<=0x1f1ff){ if(!regi(n)) return c; *s+=4; dyn=1; }
  else for(;;n=(const u8*)*s){ if(n[0]==0xef&&n[1]==0xb8&&n[2]==0x8f) *s+=3; else if(n[0]==0xe2&&n[1]==0x80&&n[2]==0x8d&&n[3]>=0xe2&&c>0x2000){ *s+=3; utf8(s); dyn=1; } else if(n[0]==0xf0&&n[1]==0x9f&&n[2]==0x8f&&n[3]>=0xbb&&n[3]<=0xbf&&c>0x2000){ *s+=4; dyn=1; } else if(n[0]==0xe2&&n[1]==0x83&&n[2]==0xa3&&c<128){ *s+=3; dyn=1; } else break; }
  if(!dyn) return c; int L=(int)(*s-a); if(L>43) return c; for(int i=0;i<sqn;i++){ int j=0; while(j<L&&eseq[i][j]==a[j]) j++; if(j==L&&!eseq[i][L]) return 0x200000+i; } if(sqn==256) return c; for(int j=0;j<L;j++) eseq[sqn][j]=a[j]; eseq[sqn][L]=0; h_java(280,sqn,0,eseq[sqn]); return 0x200000+sqn++; }
static int fbi(int cp){ for(int i=0;i<fbn;i++) if(fbt[i].cp==cp) return i; if(fbn==FBN) fbn=0; int i=fbn++,r=h_glyph(cp,fbpx[i]); fbt[i].cp=cp; fbt[i].adv=(short)(r&0xffff); fbt[i].col=(short)(r>>16); return i; }
static void fbput(float x,float y,float z,u32 c,int i){
  const u32 *PX=fbpx[i]; int NN=64; float ks=1; if(z*S>66&&fbt[i].col){ PX=fbbig(fbt[i].cp); NN=128; ks=2; }
  float k=z*S/48,X0=(x+OX)*S-4*k,Y0=(y+OY)*S-48*k; int x0=(int)fmx(ifl(X0),CX0),x1=(int)fmn(ifl(X0+64*k)+1,CX1),y0=(int)fmx(ifl(Y0),CY0),y1=(int)fmn(ifl(Y0+64*k)+1,CY1); int al=(int)(ALPHA*255); float q=ks/k; int box=q>1.5f?(int)(q+.5f):1;
  for(int iy=y0;iy<y1;iy++) for(int ix=x0;ix<x1;ix++){ float sx=(ix+.5f-X0)*q-.5f,sy=(iy+.5f-Y0)*q-.5f; float a=0,r=0,g=0,b=0,w=0;
    if(box>1){ int X=ifl(sx-box*.5f+.5f),Y=ifl(sy-box*.5f+.5f); for(int v=0;v<box;v++) for(int u=0;u<box;u++){ w++; int px=X+u,py=Y+v; if(px<0||py<0||px>=NN||py>=NN) continue; u32 p=PX[py*NN+px]; float A=p>>24; a+=A; r+=(p>>16&255)*A; g+=(p>>8&255)*A; b+=(p&255)*A; } }
    else { int X=ifl(sx),Y=ifl(sy); float fx=sx-X,fy=sy-Y; for(int v=0;v<2;v++) for(int u=0;u<2;u++){ float m=(u?fx:1-fx)*(v?fy:1-fy); w+=m; int px=X+u,py=Y+v; if(px<0||py<0||px>=NN||py>=NN) continue; u32 p=PX[py*NN+px]; float A=(p>>24)*m; a+=A; r+=(p>>16&255)*A; g+=(p>>8&255)*A; b+=(p&255)*A; } }
    if(a<1) continue; u32 col=c; if(fbt[i].col) col=((u32)(r/a)<<16)|((u32)(g/a)<<8)|(u32)(b/a); int m=(int)(a/w); blend(T->px+iy*T->w+ix,col,al>=255?m:(m*al)>>8); }
}
#endif
#ifndef PHONEAPP
#define gcp utf8
#endif
static float cw(int cp,float z,int f){
#ifdef PHONEAPP
  if(cp>126&&!infont(cp)) return nowidth(cp)?0:fbt[fbi(cp)].adv*z/48;
#endif
  return fadv[fmap[f]][gid(cp)]*z*.001f; }
static const char *tr(const char *s);                 /* translation, lang.c */
static float FS=1;                                     /* text size setting, applied to small text only */
static inline float fz(float z){ return z<=20?z*FS:z; }
static float utextw(float z,int f,const char *s){ float w=0; z=fz(z); while(*s) w+=cw(gcp(&s),z,f); return w; }
static float textw(float z,int f,const char *s){ return utextw(z,f,tr(s)); }
static void gput(float x,float y,float z,int f,u32 c,int g){
  Glyph *G=glyph(f,g,z*S); int al=(int)(ALPHA*255);
  int px=ifl((x+OX)*S+.5f)+G->x,py=ifl((y+OY)*S+.5f)+G->y;
  int x0=(int)fmx(px,CX0),x1=(int)fmn(px+G->w,CX1),y0=(int)fmx(py,CY0),y1=(int)fmn(py+G->h,CY1);
  for(int iy=y0;iy<y1;iy++){ u8 *m=garena+G->off+(iy-py)*G->w-px; u32 *row=T->px+iy*T->w;
    for(int ix=x0;ix<x1;ix++) if(m[ix]) blend(row+ix,c,al>=255?m[ix]:(m[ix]*al)>>8); }
}
static float gchar(float x,float y,float z,int f,u32 c,int cp){
#ifdef PHONEAPP
  if(cp>126&&!infont(cp)){ if(nowidth(cp)) return 0; int i=fbi(cp); float ad=fbt[i].adv*z/48; if(RECORDING){ float k=z*S/48,X=(x+OX)*S-4*k,Y=(y+OY)*S-48*k; Cmd *m=rec(C_FB,ifl(X),ifl(Y),ifl(X+64*k)+1,ifl(Y+64*k)+1); if(m){ m->c=c; m->a[0]=x; m->a[1]=y; m->a[2]=z; m->i=i; m->j=cp; } } else fbput(x,y,z,c,i); return ad; }
#endif
  f=fmap[f]; int g=gid(cp); float ad=fadv[f][g]*z*.001f; if(RECORDING){ float Y=(y+OY)*S; if(Y<CY0-z*S||Y>CY1+z*S*1.6f) return ad; Glyph *G=glyph(f,g,z*S); if(!G->w) return ad; int px=ifl((x+OX)*S+.5f)+G->x,py=ifl((y+OY)*S+.5f)+G->y; Cmd *m=rec(C_CHAR,px,py,px+G->w,py+G->h); if(m){ m->c=c; m->a[0]=x; m->a[1]=y; m->a[2]=z; m->i=f; m->j=g; } return ad; }
  gput(x,y,z,f,c,g); return ad;
}
/* al: 0 left, 1 centre, 2 right. y is the baseline. utext draws a person's own words, text translates. */
#ifdef PHONEAPP
static int a11y,aPane; static float aPaneY;      /* aPane: a half of split screen is being drawn, aPaneY pixels further down */
static struct { float x,y,w,h; short s; } atx[400]; static int natx; static char abuf[24000]; static int nabuf; static struct { float x,y,w,h; } atp[260]; static int natp;
/* a page now covers everything drawn before it: the screen reader forgets that */
static void a_cover(float much){ if(much>.9f) natx=natp=nabuf=0; }
static void a_word(float x,float y,float w,float z,const char *s){ int n=0; while(s[n]) n++; if(!n||natx>=400||nabuf+n+1>=(int)sizeof abuf) return; float X=(x+OX)*S,Y=(y-z+OY)*S,X2=X+w*S,Y2=Y+z*1.3f*S; if(X2<=CX0||X>=CX1||Y2<=CY0||Y>=CY1) return; atx[natx].x=X; atx[natx].y=Y+(aPane?aPaneY:0); atx[natx].w=X2-X; atx[natx].h=Y2-Y; atx[natx++].s=(short)nabuf; memcpy(abuf+nabuf,s,n+1); nabuf+=n+1; }
#endif
/* a picture without words: its name for a screen reader */
static void say_(float x,float y,float w,float h,const char *s){
#ifdef PHONEAPP
  if(a11y&&(RECORD&&T==recT||aPane)&&ALPHA>.5f) a_word(x,y+h*.8f,w,h*.6f,s);
#endif
}
static float utext(float x,float y,float z,int f,u32 c,int al,const char *s){
#ifdef PHONEAPP
  if(a11y&&(RECORD&&T==recT||aPane)&&ALPHA>.5f){ float w=utextw(z,f,s); a_word(al==0?x:al==1?x-w*.5f:x-w,y,w,z,s); }
#endif
  if(al) x-=utextw(z,f,s)*(al==1?.5f:1);
  z=fz(z); while(*s) x+=gchar(x,y,z,f,c,gcp(&s));
  return x;
}
static float text(float x,float y,float z,int f,u32 c,int al,const char *s){ return utext(x,y,z,f,c,al,tr(s)); }
/* fit into maxw: shrink a little, then cut with an ellipsis */
static float ufit(float x,float y,float z,int f,u32 c,int al,float maxw,const char *s){
  float w=utextw(z,f,s),k=1; if(w>maxw){ k=fmx(maxw/w,FS>1&&z<=20?.8f/FS:.8f); if(w*k<=maxw+.5f) { float o=FS; if(z<=20) FS*=k; else z*=k; float e=utext(x,y,z,f,c,al,s); FS=o; return e; } }
  else return utext(x,y,z,f,c,al,s);
  float o=FS; if(z<=20) FS*=k; else z*=k; float Z=fz(z),ew=cw(0x2026,Z,f); w=ew; const char *q=s; while(*q){ const char *p=q; float a=cw(gcp(&p),Z,f); if(w+a>maxw) break; w+=a; q=p; }
  if(al) x-=w*(al==1?.5f:1); while(s<q) x+=gchar(x,y,Z,f,c,gcp(&s)); x+=gchar(x,y,Z,f,c,0x2026); FS=o; return x;
}
#ifdef DTEST
void h_java(int op,int a,int b,const char *s); static int LANG;
#endif
static void soft_edge(float k){ float a=ALPHA,x=CX0/S-OX,y=CY0/S-OY,w=(CX1-CX0)/S; for(int i=0;i<12;i++){ float q=1-i/12.f; ALPHA=a*k*q*q*(3-2*q); rect(x,y+i*1.5f,w,1.5f,edgeF.bg); } ALPHA=a; }
/* a whole paragraph, or an open note, for the screen reader */
static void a_para(float x,float y,float w,float h,const char *s){ int n=0; while(s[n]&&n<600) n++; while(n&&s[n]&&((u8)s[n]&0xc0)==0x80) n--; if(!n||natx>=400||nabuf+n+1>=(int)sizeof abuf) return; float X=(x+OX)*S,Y=(y+OY)*S,X2=X+w*S,Y2=fmn(Y+h*S,CY1); Y=fmx(Y,CY0); if(X2<=CX0||X>=CX1||Y2-Y<6) return; atx[natx].x=X; atx[natx].y=Y+(aPane?aPaneY:0); atx[natx].w=X2-X; atx[natx].h=Y2-Y; atx[natx++].s=(short)nabuf; for(int i=0;i<n;i++) abuf[nabuf++]=(u8)s[i]<32?' ':s[i]; abuf[nabuf++]=0; }
/* a button that is only a sign gets a name for the screen reader. Called before its tap() */
static void a_label(float x,float y,float w,float h,const char *name){ if(a11y&&(RECORD&&T==recT||aPane)&&ALPHA>.5f) a_word(x+w*.3f,y+h*.6f,w*.4f,h*.2f,tr(name)); }
static float tfit(float x,float y,float z,int f,u32 c,int al,float maxw,const char *s){
#ifdef DTEST
  if(RECORD&&utextw(z,f,tr(s))*(FS>1&&z<=20?.8f/FS:.8f)>maxw+.5f) h_java(997,LANG,(int)maxw,tr(s));         /* the test lists every text that had to be cut */
#endif
  return ufit(x,y,z,f,c,al,maxw,tr(s)); }

/* Filled polygon, points in units */
static void poly(const float *p,int n,u32 c){
  float mx=1e9f,my=1e9f,Mx=-1e9f,My=-1e9f; for(int i=0;i<n;i++){ float x=(p[i*2]+OX)*S,y=(p[i*2+1]+OY)*S; mx=fmn(mx,x);Mx=fmx(Mx,x);my=fmn(my,y);My=fmx(My,y); }
  if(RECORDING){ Cmd *m=rec(C_POLY,ifl(mx)-1,ifl(my)-1,ifl(Mx)+3,ifl(My)+3); if(m){ m->c=c; m->i=nfa; m->j=n; u32 h=2166136261u; for(int i=0;i<n*2;i++){ farena[nfa++]=p[i]; h=(h^*(const u32*)(p+i))*16777619u; } m->s.gen=h; } return; }
  int bx=ifl(mx)-1,by=ifl(my)-1; aw=ifl(Mx)-bx+4; ah=ifl(My)-by+3; if(aw>ACCW||ah>ACCH||aw*ah<=0) return; memset(acc,0,sizeof(float)*(aw*ah+4));
  for(int i=0;i<n;i++){ int j=(i+1)%n; edge((p[i*2]+OX)*S-bx,(p[i*2+1]+OY)*S-by,(p[j*2]+OX)*S-bx,(p[j*2+1]+OY)*S-by); }
  int al=(int)(ALPHA*255); for(int y=0;y<ah;y++){ float t=0; int iy=by+y; for(int x=0;x<aw;x++){ t+=acc[y*aw+x]; int ix=bx+x; if(ix<CX0||ix>=CX1||iy<CY0||iy>=CY1) continue; float v=fab(t); if(v>.004f) blend(T->px+iy*T->w+ix,c,v>=1?al:(int)(v*al)); } }
}
static u32 hsv(float h,float s,float v){ h-=ifl(h); h*=6; float r=clampf(fab(h-3)-1,0,1),g=clampf(2-fab(h-2),0,1),b=clampf(2-fab(h-4),0,1); return ((u32)((1+(r-1)*s)*v*255+.5f)<<16)|((u32)((1+(g-1)*s)*v*255+.5f)<<8)|(u32)((1+(b-1)*s)*v*255+.5f); }
static void tohsv(u32 c,float *h,float *s,float *v){ float r=(c>>16&255)/255.f,g=(c>>8&255)/255.f,b=(c&255)/255.f,M=fmx(r,fmx(g,b)),m=fmn(r,fmn(g,b)),d=M-m; *v=M; *s=M>0?d/M:0; if(d<=0){ return; } float x=M==r?(g-b)/d:M==g?2+(b-r)/d:4+(r-g)/d; x/=6; *h=x-ifl(x); }
static float lum(u32 c){ float r=(c>>16&255)/255.f,g=(c>>8&255)/255.f,b=(c&255)/255.f; return .2126f*r*r+.7152f*g*g+.0722f*b*b; }
static float contrast(u32 a,u32 b){ float x=lum(a)+.05f,y=lum(b)+.05f; return x>y?x/y:y/x; }

static void shape(int k,float cx,float cy,float r,u32 c);
static void wave(int id,float x,float y,float w,float h);
static void replay(Surf *t,float x0,float y0,float x1,float y1){
  Surf *ot=T; float s=S,ox=OX,oy=OY,al=ALPHA; int st=blitStride,r=RECORD; Clip o={CX0,CY0,CX1,CY1}; RECORD=0; T=t; float rk0=RK; RK=1;
  /* anything under the last opaque block that covers this whole area cannot be seen */
  int i0=0; if(lvR<=0) for(int i=ncmd-1;i>0;i--){ Cmd *m=cmds+i; if((lvR<0||!lvOf[i])&&m->k==C_RECT&&m->al>=1&&m->a[4]*m->S<1&&m->x0<=x0&&m->y0<=y0&&m->x1>=x1&&m->y1>=y1&&(m->a[0]+m->ox)*m->S<=x0+.01f&&(m->a[1]+m->oy)*m->S<=y0+.01f&&(m->a[0]+m->a[2]+m->ox)*m->S>=x1-.01f&&(m->a[1]+m->a[3]+m->oy)*m->S>=y1-.01f){ i0=i; break; } }
  for(int i=i0;i<ncmd;i++){ Cmd *m=cmds+i; if(m->x0>=x1||m->x1<=x0||m->y0>=y1||m->y1<=y0||(lvR>=0&&(lvOf[i]!=lvR||m->k==C_GLASS))) continue; S=m->S; OX=m->ox; OY=m->oy; ALPHA=m->al; CX0=fmx(x0,m->x0); CY0=fmx(y0,m->y0); CX1=fmn(x1,m->x1); CY1=fmn(y1,m->y1); float *a=m->a;
    switch(m->k){ case C_GLASS: if(m->j){ const float *q=farena+m->s.w; for(int k=0;k<m->j;k++) line(q[k*4],q[k*4+1],q[k*4+2],q[k*4+3],a[4]*2,m->c); } else rrect(a[0],a[1],a[2],a[3],a[4],m->c); break; case C_RECT: GR=m->j; GC2=(u32)m->s.w; rrect(a[0],a[1],a[2],a[3],a[4],m->c); GR=0; break; case C_WAVE: wave(m->i,a[0],a[1],a[2],a[3]); break; case C_RING: ring(a[0],a[1],a[2],a[3],m->c); break; case C_LINE: line(a[0],a[1],a[2],a[3],a[4],m->c); break; case C_SHADOW: shadow(a[0],a[1],a[2],a[3],a[4],a[5],a[6]); break;
      case C_BLIT: blitStride=m->i; blit(&m->s,a[0],a[1],a[2],a[3],a[4]); blitStride=0; break; case C_CHAR: gput(a[0],a[1],a[2],m->i,m->c,m->j); break; 
#ifdef PHONEAPP
      case C_FB: fbput(a[0],a[1],a[2],m->c,m->i); break;
#endif
      case C_POLY: poly(farena+m->i,m->j,m->c); break; case C_SHAPE: GR=m->j; GC2=(u32)m->s.w; shape(m->i,a[0],a[1],a[2],m->c); GR=0; break; } }
  T=ot; S=s; OX=ox; OY=oy; ALPHA=al; blitStride=st; RECORD=r; RK=rk0; CX0=o.a; CY0=o.b; CX1=o.c; CY1=o.d;
}
/* too much on screen to write down: draw this frame the plain way */
static void rec_overflow(void){ RECORD=0; replay(recT,0,0,recT->w,recT->h); ncmd=nfa=0; recFull=1; }
static void rec_begin(Surf *t,u32 seed){ gsn=0; recT=t; RECORD=1; ncmd=nfa=recFull=0; if(seed!=recSeed){ recSeed=seed; allDirty=1; } }
static int tilex(int i){ return recT->w*i/TCX; } static int tiley(int i){ return recT->h*i/TCY; }
/* work out what changed and draw it. fills dR; returns how many areas */
#define GCX 40
#define GCY 90
static u8 gnA[GCX*GCY],glA[GCX*GCY];                                  /* highest layer so far in each small square: of drawings, and of glass */
static void levels(void){ nlv=1; if(!glassOn||recFull) return; static int gi[128]; int gn=0; int any=0; for(int i=0;i<ncmd;i++) any|=cmds[i].k==C_GLASS; if(!any){ memset(lvOf,0,ncmd); return; } memset(gnA,0,sizeof gnA); memset(glA,0,sizeof glA); float qx=(float)GCX/recT->w,qy=(float)GCY/recT->h;
  for(int i=0;i<ncmd;i++){ Cmd *m=cmds+i; float x0=m->x0,y0=m->y0,x1=m->x1,y1=m->y1; int gl=m->k==C_GLASS; if(gl){ x0=fmx(x0,(m->a[0]+m->ox)*m->S); y0=fmx(y0,(m->a[1]+m->oy)*m->S); x1=fmn(x1,(m->a[0]+m->a[2]+m->ox)*m->S); y1=fmn(y1,(m->a[1]+m->a[3]+m->oy)*m->S); }
    int a=(int)(x0*qx),b=(int)(y0*qy),c=(int)((x1-1)*qx),d=(int)((y1-1)*qy),l=0; if(a<0)a=0; if(b<0)b=0; if(c>GCX-1)c=GCX-1; if(d>GCY-1)d=GCY-1;
    if(!gl&&a==0&&b==0&&c==GCX-1&&d==GCY-1&&nlv==1){ lvOf[i]=0; continue; }
    for(int y=b;y<=d;y++) for(int x=a;x<=c;x++){ int q=y*GCX+x,u=gl?fmx(gnA[q]+1,glA[q]):gnA[q]>glA[q]?gnA[q]:glA[q]; if(u>l) l=u; }
    if(gl){ for(int k=0;k<gn;k++){ Cmd *q=cmds+gi[k]; float ox=fmn(x1,(q->a[0]+q->a[2]+q->ox)*q->S)-fmx(x0,(q->a[0]+q->ox)*q->S),oy=fmn(y1,(q->a[1]+q->a[3]+q->oy)*q->S)-fmx(y0,(q->a[1]+q->oy)*q->S); if(ox>8&&oy>8&&lvOf[gi[k]]+1>l) l=lvOf[gi[k]]+1; } if(gn<128) gi[gn++]=i; }        /* glass lying on glass, not beside it */
    if(gl&&l>=GLAY){ if(m->j) m->j=0; m->k=C_RECT; gl=0; l=GLAY-1; } lvOf[i]=(u8)l; if(l>=nlv) nlv=l+1; for(int y=b;y<=d;y++) for(int x=a;x<=c;x++){ u8 *q=(gl?glA:gnA)+y*GCX+x; if(l>*q) *q=(u8)l; } } }
#ifdef PHONEAPP
/* paints one area of the layers above the first */
static void layers(int k0,int k1,int x0,int y0,int x1,int y1){ int w=recT->w; Surf a={lt0,w,recT->h},b={lt1,w,recT->h};
  for(int k=k0;k<k1;k++){ u32 *o=layp[k]; int any=0; for(int i=0;i<ncmd&&!any;i++) any=lvOf[i]==k&&cmds[i].k!=C_GLASS&&cmds[i].x0<x1&&cmds[i].x1>x0&&cmds[i].y0<y1&&cmds[i].y1>y0;
    for(int y=y0;y<y1;y++){ if(!any){ for(int x=x0;x<x1;x++) o[y*w+x]=0; continue; } for(int x=x0;x<x1;x++){ lt0[y*w+x]=0; lt1[y*w+x]=0xffffff; } } if(!any) continue;
    lvR=k; replay(&a,x0,y0,x1,y1); replay(&b,x0,y0,x1,y1); lvR=-1;
    for(int y=y0;y<y1;y++) for(int x=x0;x<x1;x++){ u32 p=lt0[y*w+x],q=lt1[y*w+x]; int d=(int)(q>>8&255)-(int)(p>>8&255),e=(int)(q&255)-(int)(p&255); if(e<d) d=e; int al=255-(d<0?0:d); int m=p>>16&255; if((int)(p>>8&255)>m) m=p>>8&255; if((int)(p&255)>m) m=p&255; if(al<m) al=m; o[y*w+x]=(u32)al<<24|(p&0xffffff); } }
}
#endif
static int rec_end(void){
  levels();
  RECORD=0; nR=0; if(recFull){ had=1; dR[nR++]=(IR){0,0,recT->w,recT->h}; allDirty=1; return 1; }
  for(int i=0;i<TCX*TCY;i++) th1[i]=2166136261u; float tw=TCX/(float)recT->w,tht=TCY/(float)recT->h;
  for(int i=0;i<ncmd;i++){ Cmd *m=cmds+i; const u32 *w=(const u32*)m; u32 h=2166136261u^(glassOn?lvOf[i]*0x9e3779b9u:0); for(unsigned q=0;q<sizeof(Cmd)/4;q++){ if(m->k==C_POLY&&q==(unsigned)((u8*)&m->i-(u8*)m)/4) continue; if(m->k==C_GLASS&&q==(unsigned)((u8*)&m->s.w-(u8*)m)/4) continue; h=(h^w[q])*16777619u; h^=h>>15; }
    int a=(int)(m->x0*tw),b=(int)((m->x1-1)*tw)+1,c=(int)(m->y0*tht),d=(int)((m->y1-1)*tht)+1; if(a>0&&tilex(a)>m->x0) a--; if(c>0&&tiley(c)>m->y0) c--; if(b>=TCX) b=TCX-1; if(d>=TCY) d=TCY-1;
    for(int y=c;y<=d;y++) if(tiley(y)<m->y1&&tiley(y+1)>m->y0) for(int x=a;x<=b;x++) if(tilex(x)<m->x1&&tilex(x+1)>m->x0){ u32 *t=th1+y*TCX+x; *t=(*t^h)*16777619u; *t^=*t>>13; } }
  static u8 dt_[TCX*TCY]; for(int i=0;i<TCX*TCY;i++){ dt_[i]=allDirty||th0[i]!=th1[i]; th0[i]=th1[i]; } allDirty=0;
  for(int y=0;y<TCY;y++) for(int x=0;x<TCX;x++) if(dt_[y*TCX+x]){ int e=x; while(e<TCX&&dt_[y*TCX+e]) e++; int f=y+1; for(;f<TCY;f++){ int ok=1; for(int q=x;q<e;q++) ok&=dt_[f*TCX+q]; if(!ok) break; } for(int j=y;j<f;j++) for(int q=x;q<e;q++) dt_[j*TCX+q]=0; dR[nR++]=(IR){tilex(x),tiley(y),tilex(e),tiley(f)}; }
#ifdef PHONEAPP
  int h0=glassOn?had:1; had=glassOn?nlv:1; if(h0>nlv) h0=nlv;
  if(glassOn&&nlv>1){ if(nlv>h0) layers(h0,nlv,0,0,recT->w,recT->h);              /* a layer that was not there in the last frame holds something old */
    for(int i=0;i<nR;i++){ lvR=0; replay(recT,dR[i].x0,dR[i].y0,dR[i].x1,dR[i].y1); lvR=-1; layers(1,h0,dR[i].x0,dR[i].y0,dR[i].x1,dR[i].y1); } return nR; }
#endif
  for(int i=0;i<nR;i++) replay(recT,dR[i].x0,dR[i].y0,dR[i].x1,dR[i].y1); return nR;
}
