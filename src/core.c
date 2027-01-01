/* DottiOS core: input, theme, saved data, widgets and the on-screen keyboard. */

/* ---- what the hardware layer must provide (kernel.c on a PC, linux.c on a phone, web.c in a browser) ---- */
void hal_sound(int kind, float freq, int ms);          /* 0 tick, 1 tone, 2 kick, 3 snare, 4 hat */
void hal_save(int slot, const void *p, int n);         /* slot 0 settings and app data, slot 1 files */
int  hal_load(int slot, void *p, int max);             /* returns bytes read */
u32  hal_us(void);                                     /* microseconds, for the task manager */
int  hal_power(int what);                              /* 0 off, 1 restart; returns 0 if it cannot */
void hal_vib(int ms);
int  hal_caps(void);
void hal_rec(int on);                                  /* microphone; samples come back through os_rec */
void hal_play(const void *mulaw, int n);               /* 16 kHz mu-law; 0 stops */
void hal_export(const char *name, const void *p, int n);
void hal_import(int kind);                             /* 0 any file, 1 pictures, 2 a backup */
void hal_torch(int on);                                /* the camera's light */
void hal_light(int percent);                           /* screen backlight; -1 screen off */
enum { CAP_MIC=1, CAP_EXPORT=2, CAP_IMPORT=4, CAP_VIB=8, CAP_POWER=16, CAP_LIGHT=32, CAP_TZ=64, CAP_BACKUP=128, CAP_TORCH=256, CAP_REAL=512, CAP_DIRS=1024, CAP_SHARE=2048, CAP_SD=4096, CAP_NET=8192, CAP_FRAME=16384, CAP_WEB=32768, CAP_ASK=65536, CAP_MEDIA=131072,
  CAP_PHONE=262144, CAP_LOCKED=524288, CAP_PART=1048576 };       /* the Android app; it may not see any files yet; it may see photos and videos only */
static int caps;

#define W 360.f
static float H = 780;
static u32 now, dt; static int lt;          /* ms since boot, ms since last frame, local seconds since 1970 */
static float fdt;                           /* seconds since last frame, capped */
static int anim, dirty = 1;                 /* anim: something is moving, draw again next frame */

/* ---------- small string helpers ---------- */
static int slen(const char *s){ int n=0; while(s[n]) n++; return n; }
static char *cat(char *d,const char *s){ d+=slen(d); while((*d=*s)){ d++; s++; } return d; }
static void cati(char *d,int v){ char b[12]; int i=11; b[i]=0; int n=v<0; u32 u=n?-(u32)v:(u32)v; do b[--i]='0'+u%10; while(u/=10); if(n) b[--i]='-'; cat(d,b+i); }
static void cat2(char *d,int v){ char b[3]={(char)('0'+v/10%10),(char)('0'+v%10),0}; cat(d,b); }

static const char *DAYS[3][7]={{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},{"vasárnap","hétfő","kedd","szerda","csütörtök","péntek","szombat"},{"Sonntag","Montag","Dienstag","Mittwoch","Donnerstag","Freitag","Samstag"}};
static const char *MON[3][12]={{"January","February","March","April","May","June","July","August","September","October","November","December"},{"január","február","március","április","május","június","július","augusztus","szeptember","október","november","december"},{"Januar","Februar","März","April","Mai","Juni","Juli","August","September","Oktober","November","Dezember"}};
static const char *DAY1[3]={"MTWTFSS","HKSCPSV","MDMDFSS"};
static void cap1(char *s){ u8 *p=(u8*)s; if(*p>='a'&&*p<='z') *p-=32; else if(*p==0xc3&&p[1]>=0xa0) p[1]-=32; }
typedef struct { int y,m,d,wd; } Date;
static Date civil(int days){
  Date r; r.wd=((days+4)%7+7)%7; days+=719468; int era=days/146097,doe=days-era*146097,yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
  int doy=doe-(365*yoe+yoe/4-yoe/100),mp=(5*doy+2)/153; r.d=doy-(153*mp+2)/5+1; r.m=mp<10?mp+3:mp-9; r.y=yoe+era*400+(r.m<=2); return r;
}
static int todays(int y,int m,int d){ y-=m<=2; int era=y/400,yoe=y-era*400,doy=(153*(m+(m>2?-3:9))+2)/5+d-1; return era*146097+yoe*365+yoe/4-yoe/100+doy-719468; }
/* kind 0: weekday, 1: 30 December, 2: Wednesday, 30 December, 3: month name */
static void dstr(char *b,Date d,int kind){
  b[0]=0; const char *w=DAYS[LANG][d.wd],*m=MON[LANG][d.m-1];
  if(kind==0) cat(b,w); else if(kind==3) cat(b,m);
  else if(LANG==1){ cat(b,m); cat(b," "); cati(b,d.d); cat(b,"."); if(kind==2){ cat(b,", "); cat(b,w); } }
  else { if(kind==2){ cat(b,w); cat(b,", "); } cati(b,d.d); cat(b,LANG==2?". ":" "); cat(b,m); }
  cap1(b);
}
static u32 rs=12345; static u32 rnd(void){ rs^=rs<<13; rs^=rs>>17; rs^=rs<<5; return rs; }

/* ---------- everything that survives a restart ---------- */
#define NOTES 30
#define NLEN 2000
#define EVS 60
#define MAXAPP 32
typedef struct { u8 type,id,w,h; signed char page,x,y; u8 pad; } HI;   /* home item. type 1 app, 2 folder, 3 widget. page -1 = tray */
typedef struct { char name[20]; u8 n,app[12]; u8 pad[3]; } Fold;
typedef struct { u8 on,shape,sym,pad; u32 bg,fg; } Icn;
typedef struct { u8 fold,pin,lock,np; char pic[3][60]; int id; } Nm;                      /* a note's folder, pin, lock and pictures */
typedef struct { char t[48],u[160]; int at; } Bmk; typedef struct { char n[24]; int x,y; } Pin;
typedef struct { char city[28]; int lat,lon,at; short t,feel,hum,wind; u8 code,day; short hi[7],lo[7]; u8 wc[7],pop[7]; short ht[24]; u8 hc_[24]; int has; } Wx;
typedef struct { char name[24]; u8 mode,pack,shape,snd,font,rnd,astyle,isz; int accent,wallH,wallL,clk,clkcol; u32 cbg,ctx,cib,cic; char picH[40],picL[40]; Icn ic[MAXAPP]; } Theme;
typedef struct {
  u32 magic; int ver,size;
  int setup,lang; char name[28]; u32 pinh,pins; int pinlen,autolock,locknt;
  int mode,dark,accent; u32 recent[6]; int wallH,wallL; char picH[40],picL[40];
  int clk,clkcol,fsz,cols,anim,sound,warm,quiet,h24,tz,labels; float bright;
  int pack,shape; Icn ic[MAXAPP];
  int nhome; HI home[72]; Fold fold[10];
  int best,mbest[3],gbest,bpm; u8 beats[8];
  int nn; char note[NOTES][NLEN];
  int ne; struct { int day; char t[56]; } ev[EVS];
  int nal; struct { u8 on,h,m,days; char t[20]; } al[12];
  int ntd; struct { char t[72]; u8 done,star,told,pad; int due; } td[60];
  int nct; struct { char name[32],phone[24],mail[40],note[56]; u8 fav,pad[3]; } ct[80];
  int nch; struct { char e[40],r[24]; } ch[30];
  u16 cnt[MAXAPP]; int nap; u32 pcol; int pmix; float psize;               /* app launches, screen-off time, Paint */
  int nhb; struct { char n[32]; int last; u32 d[3]; } hb[8]; int dbest,pbest,seen;     /* habits, two best scores, newest set of apps already announced */
  u8 fut[4096-MAXAPP*2-16-400];                                                          /* room to grow without breaking old saves */
  struct {                                                                                /* added in 0.3. Older saves simply end before this and get zeros */
    int v; u8 plain,isz,rnd,nav,astyle,font,snd,lkpos,lkdate,p_[7];                       /* 0 is always the 0.2 look; plain: names without Dotti */
    u32 cbg,ctx,cib,cic;                                                                  /* own colours, 0x1000000 set when used */
    char nm[MAXAPP][24],ipic[MAXAPP][40]; char lkmsg[44]; u8 sc[4],qsl[8];
    int nth; Theme th[6];
    u8 adv,sortf,noNt[4],noMic,noLoc,noFil[4],dndOn,dndA,dndB,nlOn,nlA,nlB,nlS,hc,rm,srch,askd,p2_[1];      /* files, permissions, do not disturb, night light, accessibility */
    u8 defs[8]; u32 gone,hide; char clips[8][200]; int nclip; char nfold[6][20]; Nm nm2[NOTES]; char home_[80]; int nbm,nhist; Bmk bm[24]; Bmk hist[40]; Pin pins[16]; int npin,mapx,mapy,mapz; Wx wx; short bat[144]; int batT; u8 bri2[4]; int upd;
    u8 rsv[8192-1280];
    struct { u8 gl,gset[6],grm,dk,dkn,dkr,dka,dkl,clkg,clkw,clkf,fpoff,emoff,lklay,hpg,glq,ghid[8],p[5]; short clkh,clkx,clky,ckW; u32 gic; u32 emr[32],emf[32]; char emw[4][8]; struct { u8 on,gl,gset[6],grm,dk,dkn,dkr,dka,dkl,clkg,clkf; short clkh,clky; } thx[6]; u8 gico; u8 ccn,cct[24],ccs[24],lw[4],clkfn,grp,pv,nopill; /* 0.7: control centre, lock screen */ u8 more[1280-32-12-256-32-6*20-1-57]; } y;      /* 0.6: glass, dock, clock, fingerprint, emoji. 0 is what 0.5 looked like, except for the glass */
   /*                                                                        room for later versions */
  } x;
} Save;
#define MAGIC 0x32544f44
static Save sv; static u32 saveAt;
static void changed(void){ saveAt=now+700; if(!saveAt) saveAt=1; dirty=1; }
/* the 0.1 layout, so notes and settings from that version carry over */
typedef struct { u32 magic; int size; int wall,dark,sound,warm,h24,tz,best,bpm; float bright; u8 beats[8]; int nn; char note[12][1000]; int ne; struct { int day; char t[56]; } ev[30]; } Save1;

static void hset(int i,int t,int id,int pg,int x,int y,int w,int h){ sv.home[i]=(HI){(u8)t,(u8)id,(u8)w,(u8)h,(signed char)pg,(signed char)x,(signed char)y,0}; }
enum { WG_DATE, WG_DIAL, WG_MONTH, WG_NOTE, WG_TODO, WG_PHOTO, WG_CLOCK, NWG };
static int NAPPS;                                                         /* apps in this build */
static int fput(int k,int f,const char *nm,const u8 *t,int n){ cat(sv.fold[f].name,nm); int m=0; for(int i=0;i<n;i++) if(t[i]!=12||(caps&CAP_MIC)) sv.fold[f].app[m++]=t[i]; sv.fold[f].n=m; (void)k; return m; }
static void home_defaults(void){
  int n=0,ph=!!(caps&CAP_PHONE); memset(sv.home,0,sizeof sv.home); memset(sv.fold,0,sizeof sv.fold); sv.cols=4; hset(n++,3,WG_DIAL,0,0,0,2,2);
  if(NAPPS<=8){ hset(n++,3,WG_DATE,0,0,2,4,2); for(int i=0;i<8;i++) hset(n++,1,i,-1,i&3,i>>2,1,1); hset(n++,3,WG_MONTH,1,0,0,4,3); sv.nhome=n; return; }
  sv.x.y.dk=1; static const u8 D[2][4]={{0,1,4,7},{29,30,31,7}},A[8]={9,5,0,4,26,27,8,28},B[16]={1,11,23,24,10,18,19,6,3,22,0,0,0,0,0,0}; for(int i=0;i<4;i++) hset(n++,1,D[ph][i],-1,i,0,1,1);
  hset(n++,3,WG_TODO,0,2,0,2,2); for(int i=0;i<8;i++) if(ph||(A[i]!=0&&A[i]!=4)) hset(n++,1,A[i],0,i&3,2+(i>>2),1,1); for(int i=0;i<10;i++) if(ph||B[i]!=1) hset(n++,1,B[i],1,i&3,i>>2,1,1);
  static const u8 T[]={13,14,15,12},G[]={2,16,17,20,21}; fput(0,0,"Tools",T,4); hset(n++,2,0,1,2,2,1,1); fput(0,1,"Games",G,5); hset(n++,2,1,1,3,2,1,1);
  hset(n++,3,WG_MONTH,2,0,0,4,3); hset(n++,3,WG_NOTE,2,0,3,4,1); sv.nhome=n;
}
static void look_defaults(void){ sv.mode=0; sv.dark=0; sv.accent=-1; memset(sv.recent,0,sizeof sv.recent); sv.wallH=sv.wallL=0; sv.picH[0]=sv.picL[0]=0; sv.clk=1; sv.clkcol=0; sv.fsz=1; sv.anim=2; sv.labels=1; sv.pack=0; sv.shape=0; memset(sv.ic,0,sizeof sv.ic); int n=sv.x.nth,p=sv.x.plain,v=sv.x.v; memset(&sv.x,0,(u8*)sv.x.nm-(u8*)&sv.x); memset(sv.x.ipic,0,(u8*)&sv.x.nth-(u8*)sv.x.ipic); sv.x.nth=n; sv.x.plain=p; sv.x.v=v; }
static const char *SEED[2]={"Welcome to DottiOS\nThis is a real note. Tap here and change it.\n\nHold a vowel on the keyboard for accents: á é ő ű.","Getting around\nSwipe up from the bottom edge to go home, or swipe up and hold for recent apps.\nSwipe down from the top edge for quick settings.\nSwipe down on the home screen to search.\nHold an icon to move it."};
/* the two starter notes follow the language until they are edited */
static void seed_notes(void){ for(int i=0;i<sv.nn&&i<4;i++) for(int k=0;k<2;k++){ int o=LANG,m=0; for(LANG=0;LANG<3;LANG++) m|=seq(sv.note[i],tr(SEED[k])); LANG=o; if(m){ memset(sv.note[i],0,NLEN); cat(sv.note[i],tr(SEED[k])); } } }
static void defaults(void){
  memset(&sv,0,sizeof sv); sv.magic=MAGIC; sv.ver=2; sv.size=sizeof sv; sv.sound=1; sv.h24=1; sv.bright=1; sv.bpm=108; sv.nn=2; sv.locknt=1; sv.seen=2; sv.x.v=4;
  cat(sv.note[0],SEED[0]); cat(sv.note[1],SEED[1]);
  static const u8 b[8]={0x10,0x08,0x44,0x02,0x21,0x11,0x44,0xaa}; memcpy(sv.beats,b,8);
  look_defaults(); home_defaults();
}
static int migrate1(const Save1 *o,int n){
  if(n!=(int)sizeof(Save1)||o->magic!=0x49544f44||o->size!=(int)sizeof(Save1)) return 0;
  sv.wallH=sv.wallL=o->wall&3; sv.mode=o->dark?1:0; sv.sound=o->sound; sv.warm=o->warm; sv.h24=o->h24; sv.tz=o->tz; sv.best=o->best; sv.bpm=o->bpm; sv.bright=o->bright; memcpy(sv.beats,o->beats,8);
  sv.nn=0; for(int i=0;i<o->nn&&i<12;i++){ memset(sv.note[i],0,NLEN); memcpy(sv.note[i],o->note[i],999); sv.nn++; }
  sv.ne=0; for(int i=0;i<o->ne&&i<30;i++){ sv.ev[i].day=o->ev[i].day; memcpy(sv.ev[i].t,o->ev[i].t,56); sv.ne++; }
  return 1;
}

/* ---------- theme ---------- */
typedef struct { u32 bg,on,acc,accd; const char *name; } Wall;
#define NWALL 8
static const Wall WALL[NWALL]={
  {0x3b5bff,0xffffff,0x2f6bff,0x6ea0ff,"Aurora"},
  {0x141c52,0xffffff,0x3a63f0,0x8fb6ff,"Night swim"},
  {0xffb23d,0x2b1a04,0xd9540b,0xffb454,"Citrus"},
  {0x24262c,0xffffff,0x4a4f5c,0xe6e8ee,"Graphite"},
  {0x7a3cc9,0xffffff,0xa03cc9,0xe0a3ff,"Orchid"},
  {0xf3cdb4,0x3a1d14,0xb3472f,0xffab8f,"Dunes"},
  {0x0f6b4a,0xffffff,0x15803d,0x7fe3a8,"Fern"},
  {0xc9ecff,0x0f2b3d,0x1a6fd0,0x8fd0f5,"Sky"}};
static u32 cBg,cCard,cFg,cSub,cAcc,cOn,cSoft; static int darkUI; static float AK=1; static int glassCan(void){
#ifdef PHONEAPP
  return glOK;
#else
  return 0;
#endif
}
          /* AK: animation speed factor */
static u32 accent_raw(void){ return sv.accent>=0?(u32)sv.accent:sv.dark?WALL[sv.wallH<0?0:sv.wallH&7].accd:WALL[sv.wallH<0?0:sv.wallH&7].acc; }
static int autodark(void){ int h=lt/3600%24; return h>=19||h<7; }
static void theme(void){
  static const float F[4]={.9f,1,1.1f,1.22f},A[4]={60,1.7f,1,.6f}; FS=F[sv.fsz&3]; AK=sv.x.rm?60:A[sv.anim&3]; LANG=sv.lang; sv.dark=sv.mode==2?autodark():sv.mode;
  if(sv.dark){ cBg=0x08090b; cCard=0x1b1d22; cFg=0xf5f6f8; cSub=0x9da2ad; cSoft=0x2e3139; }
  else { cBg=0xf2f3f7; cCard=0xffffff; cFg=0x0d0f14; cSub=0x666b77; cSoft=0xe3e5ec; }
  int dk_=sv.dark; if(sv.x.cbg){ cBg=sv.x.cbg&0xffffff; dk_=contrast(cBg,0xffffff)>contrast(cBg,0x161a19); cCard=mix(cBg,0xffffff,sv.dark?.10f:.62f); cSoft=mix(cBg,sv.dark?0xffffff:0,sv.dark?.20f:.09f); cFg=sv.dark?0xf7f8f8:0x161a19; cSub=mix(cFg,cBg,.36f); }
  if(sv.x.ctx){ cFg=sv.x.ctx&0xffffff; for(int i=0;i<14&&(contrast(cFg,cBg)<4.5f||contrast(cFg,cCard)<4.5f);i++) cFg=mix(cFg,sv.dark?0xffffff:0,.14f); cSub=mix(cFg,cBg,.34f); }   /* text always stays readable */
  if(glassCan()&&sv.x.y.gl<2&&!sv.x.y.grm) cSub=mix(cSub,cFg,sv.dark?.5f:.38f);                       /* small print stays readable on glass */
  if(sv.x.hc){ cBg=sv.dark?0:0xffffff; cCard=sv.dark?0x161616:0xf4f4f4; cFg=sv.dark?0xffffff:0; cSub=sv.dark?0xe0e0e0:0x2b2b2b; cSoft=sv.dark?0x3c3c3c:0xcfcfcf; }
  static const float RD[3]={1,.5f,.12f}; RK=RD[sv.x.rnd%3]; setfont(sv.x.font); darkUI=dk_;
  cAcc=accent_raw(); for(int i=0;i<16&&contrast(cAcc,cBg)<(sv.x.hc?7:sv.dark?3.6f:2.9f);i++) cAcc=mix(cAcc,sv.dark?0xffffff:0x000000,.12f);
  cOn=contrast(cAcc,0xffffff)>2.9f?0xffffff:0x141414; dirty=1;
}

/* ---------- touch ---------- */
enum { O_NONE, O_HOMEBAR, O_QS, O_SCROLL, O_PAGE, O_LOCK, O_KB, O_SLIDER, O_PAINT, O_SWIPE, O_DRAG, O_DRAWER, O_CARD, O_SEL, O_NAV, O_EDGE };
static struct { int down,moved,tap,press,rel,own; float x,y,sx,sy,px,py,vx,vy; u32 t0; } In;
static int ion=1;                           /* input is live for the thing being drawn */
static int kbUp(void); static float kbTop(void);

static int inside(float px,float py,float x,float y,float w,float h){
  float lx=px-OX,ly=py-OY,qx=px*S,qy=py*S;
  return lx>=x&&lx<x+w&&ly>=y&&ly<y+h&&qx>=CX0&&qx<CX1&&qy>=CY0&&qy<CY1;
}
static int tap(float x,float y,float w,float h){
#ifdef PHONEAPP
  if(a11y&&(ion&&RECORD||aPane)&&natp<260&&ALPHA>.5f){ float X=(x+OX)*S,Y=(y+OY)*S,X2=fmn(X+w*S,CX1),Y2=fmn(Y+h*S,CY1); X=fmx(X,CX0); Y=fmx(Y,CY0); if(X2-X>8&&Y2-Y>8){ atp[natp].x=X; atp[natp].y=Y+(aPane?aPaneY:0); atp[natp].w=X2-X; atp[natp++].h=Y2-Y; } }
#endif

  if(!ion||!In.tap||!inside(In.sx,In.sy,x,y,w,h)) return 0;
  In.tap=0; dirty=1; return 1;
}
static int held(float x,float y,float w,float h){ return ion&&In.down&&!In.moved&&!In.own&&inside(In.sx,In.sy,x,y,w,h); }
static int press(float x,float y,float w,float h){ if(!ion||!In.press||In.own||!inside(In.sx,In.sy,x,y,w,h)) return 0; In.press=0; return 1; }
/* sound sets: what a tap and a message sound like */
#define NSND 5
static const char *SNDN[NSND]={"Dotti","Bubble","Wood","Glass","No taps"};
static void click(void){ if(!sv.sound) return; int s=sv.x.snd; if(s==1) hal_sound(5,380+(int)(now%5)*30,45); else if(s==2) hal_sound(6,420,30); else if(s==3) hal_sound(7,1760,60); else if(s!=4) hal_sound(0,0,0); }
static void tone(int k,float f,int ms){ if(sv.sound) hal_sound(k,f,ms); }
static void chime(void){ if(!sv.sound) return; int s=sv.x.snd; if(s==1) hal_sound(5,520,160); else if(s==2) hal_sound(6,620,120); else if(s==3) hal_sound(7,1318,420); else hal_sound(1,880,90); }

typedef struct { float y,v; } Scr; static Scr *scOwn;
static void scroll(Scr *s,float x,float y,float w,float h,float content){
  float mx=fmx(0,content-h);
  if(ion&&In.press&&!In.own&&fab(s->v)>200&&inside(In.sx,In.sy,x,y,w,h)){ s->v=0; In.press=0; In.own=O_SCROLL; scOwn=s; In.py=In.y; }      /* a finger stops a list that is still running, and that touch presses nothing */
  if(ion&&In.down&&!In.own&&In.moved&&fab(In.y-In.sy)>fab(In.x-In.sx)&&inside(In.sx,In.sy,x,y,w,h)){ In.own=O_SCROLL; scOwn=s; In.py=In.y; }
  if(In.own==O_SCROLL&&scOwn==s&&ion){
    float d=In.py-In.y; if(s->y<0||s->y>mx) d*=.4f; s->y+=d; s->v=0; if(In.rel) s->v=-In.vy;
  } else {
    if(fab(s->v)>4){ s->y+=s->v*fdt; s->v*=fexp_neg(3.5f*fdt); anim=1; } else s->v=0;
    float t=clampf(s->y,0,mx); if(t!=s->y){ s->v*=.7f; s->y+=(t-s->y)*(1-fexp_neg(14*fdt)); if(fab(t-s->y)<.3f) s->y=t; anim=1; }
  }
  if(edgeOn){ edgeF.a=CX0; edgeF.b=CY0; edgeF.c=CX1; edgeF.d=CY1; edgeF.k=clampf(s->y/14,0,1); edgeF.bg=cBg; }
}
/* move *v towards t smoothly; returns 1 while moving */
static int ease(float *v,float t,float k){ if(*v==t) return 0; k*=AK; *v+=(t-*v)*(1-fexp_neg(k*fdt)); if(fab(t-*v)<.002f) *v=t; anim=1; return 1; }

/* ---------- shared controls ---------- */
static void plus(float x,float y,float r,float th,u32 c);
static void title(const char *s){ tfit(24,98,34,1,cFg,0,312,s); }
/* a panel: glass when it is on, a solid shape when not */
static void pane_x(float x,float y,float w,float h,float r,u32 fg,u32 solid){ if(!glass(x,y,w,h,r,fg,solid)) rrect(x,y,w,h,r,solid); }
#define panel(x,y,w,h,r,c) pane_x(x,y,w,h,r,cFg,c)
/* a round knob that swells into clear glass under the finger */
static void knob(float x,float y,float r,u32 c,int live){ if(!live||!glass(x-r*1.5f,y-r*1.1f,r*3,r*2.2f,r*1.1f,0,c)) disc(x,y,r,c); }
static void spring(float *v,float *vel,float t,float k,float c){ if(AK>20){ *v=t; *vel=0; return; } float h=fdt/3; for(int i=0;i<3;i++){ *vel+=((t-*v)*k-*vel*c)*h; *v+=*vel*h; } if(fab(t-*v)<.002f&&fab(*vel)<.02f){ *v=t; *vel=0; } else anim=1; }
/* switches, knobs and tabs glide to their new place. They are told apart by where they are */
static int glApp; static float glide(float x,float y,int kind,float t){ static struct { int k; u32 at; float v,vel; } g[48]; if(!RECORD) return t; int key=(int)((((u32)(int)((x+OX)*2)*4099u+(u32)(int)((y+OY)*2)*3u+(u32)kind*131u)*(u32)(glApp+3))|1u),o=0; for(int i=0;i<48;i++){ if(g[i].k==key){ if(now-g[i].at>400){ g[i].v=t; g[i].vel=0; } g[i].at=now; spring(&g[i].v,&g[i].vel,t,420,34); return g[i].v; } if(g[i].at<g[o].at) o=i; } g[o].k=key; g[o].at=now; g[o].v=t; g[o].vel=0; return t; }
static int button(float x,float y,float w,float h,const char *s,int main){
  int p=held(x,y,w,h); u32 c=main?cAcc:cSoft; if(p) c=mix(c,main?0:cFg,.15f);
  rrect(x,y,w,h,h/2,c); tfit(x+w/2,y+h/2+5.5f,16,1,main?cOn:cFg,1,w-20,s);
  if(tap(x,y,w,h)){ click(); return 1; } return 0;
}
static void toggle(float x,float y,int on){ float p=clampf(glide(x,y,1,on),-.06f,1.06f),q=clampf(p,0,1); int h=held(x-10,y-10,72,50); rrect(x,y,52,28,14,mix(mix(cSoft,cSub,.35f),cAcc,q)); float w=h?34:30,kx=x+2+p*(48-w); if(!h||!glass(kx-4,y-3,w+8,34,17,0,0xffffff)) rrect(kx,y+2,w,24,12,0xffffff); }
static int hold(float x,float y,float w,float h,int ms){ if(!held(x,y,w,h)) return 0; anim=1; return (int)(now-In.t0)>=ms; }
static int fabtn(void){ float x=300,y=H-86; int p=held(x-32,y-32,64,64); if(!glassOn) shadow(x-28,y-22,56,56,28,14,.22f); float r=p?30:28; if(glass(x-r,y-r,r*2,r*2,r,cFg,cAcc)) plus(x,y,9,3,cAcc); else { disc(x,y,r,cAcc); plus(x,y,9,3,cOn); } return tap(x-32,y-32,64,64); }
static int seg(float y,int n,const char **l,int v){ float w=312.f/n; int r=-1; rrect(24,y,312,44,22,cSoft); { float gx_=glide(24,y,2,(float)v); rrect(24+gx_*w+3,y+3,w-6,38,19,sv.dark?mix(cSoft,cFg,.22f):0xffffff); } for(int i=0;i<n;i++){ tfit(24+(i+.5f)*w,y+27,14,1,i==v?cFg:cSub,1,w-14,l[i]); if(tap(24+i*w,y,w,46)){ r=i; click(); } } return r; }
static int segs(float y,int n,const char **l,int v){ return seg(y,n,l,v<n?v:0); }
/* list rows that follow each other share one card. A row does not know what comes after it, so the last frame tells: nx[k] is set when row k had a follower */
static u8 rjN[96]; static int rjK; static float rjE=-1e9f; static float rjO;
static void rowcard(float *y,float h,int on){ int join=fab(*y-rjE)<.6f&&rjO==OX&&rjK>0; if(join) *y-=8; int k=rjK; if(k<95) rjK++; if(join&&k>0&&!rjN[k-1]){ rjN[k-1]=1; dirty=1; } static u8 seen[96]; (void)seen; int nx=rjN[k]; float yy=*y; u32 c=on?mix(cCard,cFg,.07f):cCard; rrect(20,yy,320,h,26,c); if(join) rect(20,yy-.3f,320,26.3f,c); if(nx) rect(20,yy+h-26,320,26.3f,c); if(join){ float a=ALPHA; ALPHA=a*.5f; rect(40,yy-.3f,300,.6f,mix(cCard,cSub,.45f)); ALPHA=a; } rjE=yy+h+8; rjO=OX; if(k>0&&!join&&rjN[k-1]){ rjN[k-1]=0; dirty=1; } }
/* the last row of a frame has nobody after it. If the frame before said otherwise, one more frame makes its corners round */
static void rows_end(void){ if(rjK>0&&rjK<96&&rjN[rjK-1]){ rjN[rjK-1]=0; dirty=1; } } static void rows_begin(void){ rjK=0; rjE=-1e9f; }
static float slider(float y,float v,int id){ static int own; { int lv=ion&&In.own==O_SLIDER&&own==id; float kx=42+276*v; rrect(24,y+19,312,8,4,cSoft); rrect(24,y+19,fmx(8,kx-24),8,4,cAcc); if(!lv||!glass(kx-25,y+6,50,34,17,0,0xffffff)){ if(!lv) shadow(kx-18,y+11,36,24,12,7,.20f); rrect(kx-18,y+11,36,24,12,0xffffff); } } /* the knob is taken at once; anywhere else on the line a sideways move or a tap counts, so that a page can still be scrolled from here */
  if(fab(In.sx-OX-42-276*v)<30&&press(24,y-6,312,58)){ In.own=O_SLIDER; own=id; } else if(ion&&In.down&&!In.own&&In.moved&&inside(In.sx,In.sy,24,y-6,312,58)&&fab(In.x-In.sx)>=fab(In.y-In.sy)){ In.own=O_SLIDER; own=id; }
  if(tap(24,y-6,312,58)){ click(); return clampf((In.x-OX-42)/276,0,1); } if(ion&&In.own==O_SLIDER&&own==id) return clampf((In.x-OX-42)/276,0,1); return -1; }
static void check(float x,float y,float r,u32 c){ line(x-r*.5f,y,x-r*.12f,y+r*.38f,r*.26f,c); line(x-r*.12f,y+r*.38f,x+r*.52f,y-r*.38f,r*.26f,c); }
static void cross(float x,float y,float r,float th,u32 c){ line(x-r,y-r,x+r,y+r,th,c); line(x-r,y+r,x+r,y-r,th,c); }
static void plus(float x,float y,float r,float th,u32 c){ if(r>=6) a_label(x-9,y-9,18,18,"Add"); line(x-r,y,x+r,y,th,c); line(x,y-r,x,y+r,th,c); }
static void chev(float x,float y,float r,int dir,u32 c){ line(x-dir*r*.4f,y-r,x+dir*r*.6f,y,2.3f,c); line(x+dir*r*.6f,y,x-dir*r*.4f,y+r,2.3f,c); }

/* ---------- editable text ---------- */
static char *fBuf; static int fCap,fCar,fLines;    /* the field that has focus */
static u32 fT0;
static int selA,selB;
static void focus(char *b,int cap,int lines){ selA=selB=-1; fBuf=b; fCap=cap; fLines=lines; fCar=b?slen(b):0; fT0=now; dirty=1; }
static void clip_put(const char *t); static char clipb[4096]; static int selA=-1,selB=-1;   /* clipboard and selection inside fBuf */
static void blur(void){ if(fBuf){ fBuf=0; selA=selB=-1; dirty=1; } }
static void selcut(int keep){ if(!fBuf||selA<0||selB<=selA) return; int k=selB-selA,n=slen(fBuf); if(k>4095) k=4095; memcpy(clipb,fBuf+selA,k); clipb[k]=0; clip_put(clipb); if(!keep){ memmove(fBuf+selA,fBuf+selB,n-selB+1); fCar=selA; selA=selB=-1; changed(); } dirty=1; }
static int chkOn,chkHit=-1; static int ischk(const char *s){ return s[0]=='['&&(s[1]==' '||s[1]=='x')&&s[2]==']'&&s[3]==' '; }
static int edits,fDoneKey;
#ifdef PHONEAPP
static int kbEmo; static void emkey(int c);
#endif
static void typecp(int cp){
#ifdef PHONEAPP
  if(kbEmo==2&&fBuf){ emkey(cp); return; }
#endif
  if(!fBuf) return; if(selA>=0&&selB>selA){ int n=slen(fBuf); memmove(fBuf+selA,fBuf+selB,n-selB+1); fCar=selA; selA=selB=-1; changed(); if(cp==8) return; } selA=selB=-1; edits++;
  int n=slen(fBuf); fT0=now; dirty=1; if(fCar>n) fCar=n;
  if(chkOn&&fCar>=4&&ischk(fBuf+fCar-4)&&(fCar==4||fBuf[fCar-5]=='\n')&&(cp==8||cp=='\n')){ memmove(fBuf+fCar-4,fBuf+fCar,n-fCar+1); fCar-=4; changed(); return; }
  if(chkOn&&cp=='\n'&&n+5<fCap){ int a=fCar; while(a>0&&fBuf[a-1]!='\n') a--; if(ischk(fBuf+a)){ memmove(fBuf+fCar+5,fBuf+fCar,n-fCar+1); memcpy(fBuf+fCar,"\n[ ] ",5); fCar+=5; changed(); return; } }
  if(cp==8){ if(fCar>0){ int k=1; while(fCar-k>0&&((u8)fBuf[fCar-k]&0xc0)==0x80) k++; if((u8)fBuf[fCar-k]>=0xe2){ const char *q=fBuf+(fCar>60?fCar-60:0),*b=q; while(((u8)*q&0xc0)==0x80) q++; while(q<fBuf+fCar){ b=q; gcp(&q); } k=(int)(fBuf+fCar-b); } memmove(fBuf+fCar-k,fBuf+fCar,n-fCar+1); fCar-=k; changed(); } return; }
  if(cp=='\n'&&fLines==1){ blur(); fDoneKey=1; return; }
  char u[4]; int k=1; if(cp<128) u[0]=cp; else if(cp<0x800){ u[0]=0xc0|(cp>>6); u[1]=0x80|(cp&63); k=2; } else if(cp<0x10000){ u[0]=0xe0|(cp>>12); u[1]=0x80|((cp>>6)&63); u[2]=0x80|(cp&63); k=3; } else { u[0]=0xf0|(cp>>18); u[1]=0x80|((cp>>12)&63); u[2]=0x80|((cp>>6)&63); u[3]=0x80|(cp&63); k=4; }
  if(n+k>=fCap) return;
  memmove(fBuf+fCar+k,fBuf+fCar,n-fCar+1); memcpy(fBuf+fCar,u,k); fCar+=k; changed();
}
/* a line that starts with [ ] or [x] is a checklist line in Notes */
/* Word-wrapped text. First line can be a bigger title. Returns height. hit: byte index nearest to (tx,ty). */
static float flow(const char *s,float x,float y,float w,float z,float lh,int ttl,u32 c,int caret,float tx,float ty,int *hit,float *caretY);
static int two(const char *s,float z,float w){ return utextw(z,0,s)*.86f>w; }
/* how many lines flow() makes of a text */
static int lines(const char *s,float z,float w){ z=fz(z); int n=1; float px=0; const char *p=s; while(*p){ if(*p=='\n'){ n++; px=0; p++; continue; } if(*p!=' '&&(p==s||p[-1]==' '||p[-1]=='\n')){ const char *q=p; float ww=0; while(*q&&*q!=' '&&*q!='\n') ww+=cw(gcp(&q),z,0); if(px>0&&px+ww>w){ px=0; n++; } } int cp=gcp(&p); float a=cw(cp,z,0); if(cp>32&&px+a>w){ px=0; n++; } px+=a; } return n; }
static float flow(const char *s,float x,float y,float w,float z,float lh,int ttl,u32 c,int caret,float tx,float ty,int *hit,float *caretY){
  const char *p=s; float px=0,py=0; int first=ttl; z=fz(z); if(z>1) lh*=FS>1?FS:1; float bd=1e9f; float zz=first?z*1.45f:z,ll=first?lh*1.3f:lh; int f=first==1?1:0; if(ttl==2){ f=2; zz=z; ll=lh; first=0; }
  u32 c0=c; if(hit) chkHit=-1;
  for(;;){
    int i=(int)(p-s);
    if(chkOn&&(p==s||p[-1]=='\n')){ c=c0; if(ischk(p)){ float r=fmn(9.5f,ll*.36f),cy=y+py+ll*.5f; if(p[1]=='x'){ disc(x+r,cy,r,cAcc); check(x+r,cy,r*1.05f,cOn); c=mix(cBg,cFg,.45f); } else ring(x+r,cy,r-1,2,cSub); if(hit&&ty>=y+py&&ty<y+py+ll&&tx<x+26&&tx>x-24) chkHit=i; if(caret>=i&&caret<i+4) caret=i+4; p+=4; i+=4; px=28; } }
    if(*p&&*p!=' '&&*p!='\n'&&(p==s||p[-1]==' '||p[-1]=='\n')){ const char *q=p; float ww=0; while(*q&&*q!=' '&&*q!='\n') ww+=cw(gcp(&q),zz,f); if(px>0&&px+ww>w){ px=0; py+=ll; } }
    const char *nx=p; int cp=*p?gcp(&nx):0; float a=cp>=32?cw(cp,zz,f):0;
    if(cp>32&&px+a>w){ px=0; py+=ll; }
    if(i==caret){ if(((now-fT0)/530)%2==0) rrect(x+px-1,y+py+ll*.12f,2.2f,ll*.78f,1,cAcc); if(caretY) *caretY=py; }
    if(hit){ float dy=ty-(y+py+ll*.5f),d=fab(tx-(x+px))+fab(dy)*(fab(dy)<ll*.5f?.01f:30); if(d<bd){ bd=d; *hit=i; } }
    if(!cp) break;
    if(s==fBuf&&i>=selA&&i<selB&&cp!='\n') rect(x+px,y+py+ll*.08f,a+.6f,ll*.88f,mix(cBg,cAcc,.35f));
    if(cp=='\n'){ px=0; py+=ll; if(first){ first=0; zz=z; ll=lh; f=0; } }
    else { if(cp>32) gchar(x+px,y+py+ll*.74f,zz,f,c,cp); px+=a; }
    p=nx;
  }
  if(a11y&&(RECORD&&T==recT||aPane)&&ALPHA>.5f) a_para(x,y,w,py+ll,s);
  return py+ll;
}

/* An editable text area: tap to place the cursor, hold to select, then cut, copy or paste.
   The area scrolls inside (y0..bot). Returns the text height. */
static float kbA; static float mnX,mnY; static int mnOn; static u32 selT; static void autoshift(void);
static void clip_menu(void);
static float editarea(char *t,int cap,float x,float y,float w,float z,float lh,int ttl,Scr *sc,float y0,float bot,float ch){
  static const char *ML[4]={"Cut","Copy","Paste","All"}; int first=0,n=4;
  if(mnOn&&fBuf==t){ float mw=n*62; for(int i=0;i<n;i++) if(tap(mnX+i*62,mnY,62,40)){ click(); mnOn=0; if(i<2) selcut(i==1); else if(i==2){ if(sv.x.nclip>1){ clip_menu(); mnOn=0; return ch; } const char *p=clipb; while(*p) typecp(utf8(&p)); } else { selA=0; selB=slen(t); mnOn=1; } fT0=now; } (void)mw; if(In.tap) mnOn=0; }
  Clip c=clip(0,y0,W,bot-y0); scroll(sc,0,y0,W,bot-y0,ch+60); float o=OY; OY-=sc->y; int hit=0; float cy=-1; int tp=ion&&In.tap&&inside(In.sx,In.sy,0,y0+sc->y,W,bot-y0);
  int lp=ion&&In.down&&!In.moved&&!In.own&&inside(In.sx,In.sy,0,y0+sc->y,W,bot-y0)&&(int)(now-In.t0)>420&&!In.rel; if(ion&&In.down&&!In.own&&!In.moved&&inside(In.sx,In.sy,0,y0+sc->y,W,bot-y0)) anim=1;
  int drag=ion&&In.own==O_SEL;
  float h=flow(t,x,y,w,z,lh,ttl,cFg,fBuf==t?fCar:-1,drag?In.x-OX:In.sx-OX,(drag?In.y:In.sy)-OY,&hit,&cy);
  OY=o; unclip(c); (void)first;
  if(lp){ if(fBuf!=t) focus(t,cap,0); int a=hit,b=hit,L=slen(t); while(a>0&&t[a-1]!=' '&&t[a-1]!='\n') a--; while(b<L&&t[b]!=' '&&t[b]!='\n') b++; selA=a; selB=b; fCar=b; In.own=O_SEL; hal_vib(12); mnOn=1; mnX=clampf(In.sx-124,8,W-256); mnY=fmx(y0,In.sy-86); selT=now; dirty=1; }
  if(drag){ if(In.moved){ if(hit>=selA&&hit>fCar-1){ if(hit>selA) selB=fCar=hit; } else if(hit<selB){ if(hit<selA) selA=hit; else selB=fCar=hit; } } anim=1; }
  if(tp&&chkOn&&chkHit>=0){ In.tap=0; t[chkHit+1]=t[chkHit+1]=='x'?' ':'x'; changed(); click(); tp=0; }
  if(tp){ In.tap=0; if(fBuf!=t) focus(t,cap,0); selA=selB=-1; fCar=hit; fT0=now; mnOn=0; autoshift(); }
  static int lc=-1; if(fBuf==t){ anim=1; if(fCar!=lc||kbA<1){ float v=cy+lh+9; if(v>sc->y+bot-y0-24) sc->y=v-(bot-y0)+24; if(cy<sc->y) sc->y=cy; lc=fCar; } }
  if(mnOn&&fBuf==t){ shadow(mnX,mnY,248,40,20,12,.3f); rrect(mnX,mnY,248,40,20,cFg); for(int i=0;i<4;i++) tfit(mnX+31+i*62,mnY+25.5f,14,1,cBg,1,56,ML[i]); }
  return h;
}

/* ---------- on-screen keyboard ---------- */
#define KBH 252.f
static int kShift=1,kSym,kKey=-1; static u32 kRep;
static int kbUp(void){ return fBuf!=0; }
#ifdef PHONEAPP
void h_java(int op,int a,int b,const char *s); static int kbSys; static float kbIme=280; static char sugg[3][40]; static u32 sugT; static char *kbFor; static int kbN0; static void kstrip(float y0); static void kemoji(float y0); static void emstrip(float y0);
static float kbTop(void){ return H-(kbSys?kbIme:KBH+42)*kbA; }
#else
static float kbTop(void){ return H-KBH*kbA; }
#endif
static const char *K0[2][3]={{"qwertyuiop","asdfghjkl","zxcvbnm"},{"1234567890","@#&_-+()/","*\"':;!?$%="}};
static const char *alts(int c){
  switch(c){ case'a':return LANG==2?"äáàâa":LANG?"áäaà":"áàäâa"; case'e':return"éèêëe"; case'i':return"íîïi"; case'o':return LANG==2?"öóôo":"óöőôo"; case'u':return LANG==2?"üúùu":"úüűùu";
    case's':return LANG==2?"ßśšs":"sßśš"; case'c':return"çćčc"; case'n':return"ñńn"; case'z':return"žżźz"; case'.':return"…·."; case'-':return"–—-"; case'"':return"„”“\""; case'\'':return"’‘'"; case'$':return"€$"; } return 0; }
static const char *K0n(int r){ static const char *z[3]={"qwertzuiop","asdfghjkl","yxcvbnm"}; return !kSym&&LANG?z[r]:K0[kSym][r]; }
static int upper(int c){
  if(c>='a'&&c<='z') return c-32;
  if(c>=0xe0&&c<=0xfe&&c!=0xf7) return c-32; if(c==0x151||c==0x171||c==0x107||c==0x10d||c==0x15b||c==0x161||c==0x144||c==0x119||c==0x105||c==0x153) return c-1; if(c==0x17e||c==0x17a||c==0x17c||c==0x142) return c-1; return c;
}
static void autoshift(void){ kShift=fBuf&&(fCar==0||fBuf[fCar-1]=='\n'||(fCar>1&&fBuf[fCar-1]==' '&&(fBuf[fCar-2]=='.'||fBuf[fCar-2]=='!'||fBuf[fCar-2]=='?'))); }
static void keyfire(int c){ click(); if(c==1){ kShift=!kShift; return; } if(c==2){ kSym=!kSym; return; } if(c==3){ blur(); return; } typecp(kShift?upper(c):c); autoshift(); }
static void keyboard(void){
  int show=fBuf!=0; ease(&kbA,show,18);
#ifdef PHONEAPP
  if(!show&&kbFor){ kbFor=0; kbEmo=0; if(kbSys) h_java(231,0,0,""); }
  if(show&&(fBuf!=kbFor||(kbSys&&edits==-1))){ kbFor=fBuf; sugg[0][0]=sugg[1][0]=sugg[2][0]=0; if(kbSys){ if(edits==-1) edits=0; h_java(230,fCar,fLines,fBuf); } }
  if(kbSys) return;
#endif
  if(kbA<=0) return;
  float y0=kbTop(); static int last; if(show&&!last){ kSym=0; autoshift(); } last=show;
  panel(-20,y0,W+40,KBH+110,28,sv.dark?0x24262c:0xd6d9e1);
  if(ion&&In.press&&!In.own&&In.sy>=y0){ In.own=O_KB; In.press=0; kKey=-1; }
#ifdef PHONEAPP
  if(kbEmo==1&&show){ kemoji(y0); return; } if(kbEmo==2&&show) emstrip(y0); else kstrip(y0); y0+=42;
#endif
  int live=ion&&In.own==O_KB&&show, hot=0; float hx=0,hy=0; const char *al=0;
  struct { float x,y,w; int c; const char *l; } k[36]; int n=0; char lab[36][4];
  for(int r=0;r<3;r++){ const char *s=K0n(r); int m=slen(s); float kw=m>7&&r==2?243.f/m:35.2f,x=r==2?(W-m*kw)/2:(W-m*35.2f)/2; for(int i=0;i<m;i++){ k[n].x=x+i*kw; k[n].y=y0+8+r*50; k[n].w=kw; k[n].c=s[i]; int cp=kShift&&!kSym?upper(s[i]):s[i]; lab[n][0]=cp; lab[n][1]=0; k[n].l=lab[n]; n++; } }
  #define KEY(X,R,WW,C,L) k[n].x=X; k[n].y=y0+8+(R)*50; k[n].w=WW; k[n].c=C; k[n].l=L; n++;
  KEY(4,2,52,1,"") KEY(304,2,52,8,"") KEY(4,3,58,2,kSym?"abc":"123") KEY(62,3,36,',',",") KEY(98,3,150,' ',"") KEY(248,3,36,'.',".") KEY(284,3,72,fLines==1?3:'\n',"")
  int cur=-1;
  for(int i=0;i<n;i++){
    float x=k[i].x,y=k[i].y,w=k[i].w; int over=live&&In.x>=x&&In.x<x+w&&In.y>=y-2&&In.y<y+48; if(over) cur=i;
    int sp=k[i].c<32||k[i].c==2; u32 kc=sp?mix(cBg,cFg,.16f):cCard; if(k[i].c==3||k[i].c=='\n') kc=cAcc; if(over||(k[i].c==1&&kShift)) kc=mix(kc,cFg,.22f);
    rrect(x+2.6f,y+4.2f,w-5.2f,42.4f,9,sv.dark?0x0c0d10:0x9ba0ac); rrect(x+2.6f,y+3,w-5.2f,42.4f,9,kc); float cx=x+w/2,cy=y+24.5f;
    if(k[i].c==1){ line(cx-7,cy+1,cx,cy-7,2.4f,cFg); line(cx,cy-7,cx+7,cy+1,2.4f,cFg); line(cx,cy-5,cx,cy+8,2.4f,cFg); }
    else if(k[i].c==8){ line(cx-11,cy,cx-5,cy-7,2,cFg); line(cx-11,cy,cx-5,cy+7,2,cFg); line(cx-5,cy-7,cx+10,cy-7,2,cFg); line(cx-5,cy+7,cx+10,cy+7,2,cFg); line(cx+10,cy-7,cx+10,cy+7,2,cFg); cross(cx+2.5f,cy,2.8f,2,cFg); }
    else if(k[i].c=='\n'){ line(cx+9,cy-7,cx+9,cy+2,2.4f,cOn); line(cx+9,cy+2,cx-8,cy+2,2.4f,cOn); line(cx-8,cy+2,cx-3,cy-3,2.4f,cOn); line(cx-8,cy+2,cx-3,cy+7,2.4f,cOn); }
    else if(k[i].c==3) check(cx,cy,13,cOn);
    else if(k[i].c==' ') rrect(cx-22,cy+6,44,3,1.5f,mix(cCard,cFg,.35f));
    else { float o=FS; FS=1; utext(cx,cy+7,sp?15:20,0,cFg,1,k[i].l); FS=o; }
  }
  if(live){
        static u32 kt; static int kc; if(kKey<0){ kKey=cur; kt=now; kc=cur>=0?k[cur].c:0; kRep=0; }
    const char *a=kSym||kKey<0?0:alts(kc); int pop=a&&now-kt>300;
    if(cur!=kKey&&!pop){ kKey=cur; kt=now; kc=cur>=0?k[cur].c:0; }
    if(kKey>=0){ hx=k[kKey].x+k[kKey].w/2; hy=k[kKey].y; hot=1; }
    if(In.down&&!In.rel) anim=1;
    if(pop&&hot){ al=a; int m=0; const char *q=a; while(*q){ utf8(&q); m++; } float px=clampf(hx-20,6,W-6-m*42); int sel=(int)clampf((In.x-px)/42,0,m-1);
      shadow(px,hy-58,m*42,52,16,12,.3f); rrect(px,hy-58,m*42,52,16,cCard); q=a; int pick=0;
      for(int i=0;i<m;i++){ int cp=utf8(&q); if(kShift) cp=upper(cp); if(i==sel){ rrect(px+i*42+3,hy-55,36,46,13,cAcc); pick=cp; } float gw=cw(cp,23,0); gchar(px+i*42+21-gw/2,hy-24,23,0,i==sel?cOn:cFg,cp); }
      if(In.rel){ click(); typecp(pick); autoshift(); }
    } else {
      if(kc==8&&In.down&&!In.rel&&now-kt>380&&now-kRep>55){ kRep=now; typecp(8); }
      if(hot&&kc>32&&kc<127&&In.down&&!In.rel){ shadow(hx-22,hy-54,44,50,14,10,.25f); rrect(hx-22,hy-54,44,50,14,cCard); int cp=kShift&&!kSym?upper(kc):kc; gchar(hx-cw(cp,27,0)/2,hy-20,27,0,cFg,cp); }
      if(In.rel&&kKey>=0&&!kRep) keyfire(kc);
    }
    if(In.rel) kKey=-1;
  }
  (void)al;
}
