/* The phone's own Android apps, inside DottiOS. App numbers from XB up are Android apps; the numbers stay the same for good,
   so home, folders and backups can point at them. The names of the packages are kept as a hash in the saved data. */
#define XB 40
#define XN 200
#ifndef PHONEAPP
static const char *xown(int a){ (void)a; return 0; } static const char *xname(int a){ (void)a; return ""; } static int xhas(int a){ (void)a; return 0; } static int xhid(int a){ (void)a; return 0; } static int cntof(int a){ return a<MAXAPP?sv.cnt[a]:0; } static char *nmbuf(int a){ return sv.x.nm[a]; }
#else
#define XI 96
typedef struct { u32 h[XN]; u8 fl[XN]; u16 cnt[XN]; char own[XN][24]; u32 lockd; u8 kb,noSug,fix,ext,pad[4]; int wid[8]; u8 ww[8],wh[8]; } XR;      /* fl 1 hidden 2 locked */
_Static_assert(sizeof(XR)<=sizeof sv.x.rsv,"room"); static XR *xr(void){ return (XR*)sv.x.rsv; }
static struct { char nm[40]; u8 on,got,cat; Surf s; } xa[XN]; static u32 xpx[XN][XI*XI]; static int xfed,xdef=-1;
static u32 xhash(const char *s){ u32 h=2166136261u; while(*s) h=(h^(u8)*s++)*16777619u; return h|1; }
static const char *xown(int a){ if(a<XB||a>=XB+XN) return 0; const char *p=xr()->own[a-XB]; while(*p==' ') p++; return *p?p:0; }
static const char *xname(int a){ const char *p=xown(a); return p?p:a>=XB&&a<XB+XN?xa[a-XB].nm:""; }
static int xhas(int a){ return a>=XB&&a<XB+XN&&(xfed?xa[a-XB].on:xr()->h[a-XB]!=0); } static int xhid(int a){ return xr()->fl[a-XB]&1; }
static int cntof(int a){ return a<MAXAPP?sv.cnt[a]:a>=XB&&a<XB+XN?xr()->cnt[a-XB]:0; } static char *nmbuf(int a){ return a>=XB?xr()->own[a-XB]:sv.x.nm[a]; }
static int locked(int a){ return a>=XB?xr()->fl[a-XB]>>1&1:a>=0&&a<32?xr()->lockd>>a&1:0; }
/* notifications of all apps, as Android hands them over */
typedef struct { int id,app,t; u8 fl; char ap[32],a[80],b[200]; float dx; int gone; } Xn; static Xn xn[40]; static int nxn; static int xst[12]; static char xsay[80];      /* fl 1 can be cleared, 2 can be answered. xst: what Android says about the phone */
enum { XS_WIFI, XS_BT, XS_DATA, XS_VOL, XS_SAVER, XS_DND, XS_NLS, XS_CAL, XS_CON, XS_BRI };                     /* XS_BRI: percent, and 1000 more when Android lets DottiOS set it for every app */
static int xbadge(int id){ int n=0; for(int i=0;i<nxn;i++) if(xn[i].app==id&&xn[i].fl&1) n++; if(id==30) n=xst[10]; return n; }
/* a call that is going on: 1 it rings, 2 calling, 3 talking, 4 on hold */
static int callSt; static u32 callAt;
/* events from the phone's calendars */
typedef struct { int day,min; u32 col; char id[24],t[60]; } Xe; static Xe xe[300]; static int nxe;
static int xevday(int d){ for(int i=0;i<nxe;i++) if(xe[i].day==d) return 1; return 0; }
/* widgets of Android apps: Android draws them, DottiOS shows the picture */
#define XWMAX (712*640)
static u32 xwpx[8][XWMAX]; static Surf xws[8];
static void xwdraw(int k,float x,float y,float w,float h);
#endif
