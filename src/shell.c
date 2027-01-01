/* DottiOS shell: boot, lock screen and PIN, home, folders, widgets, search, recent apps,
   notifications, quick settings, power menu, gestures and the frame loop. */
#ifdef BARE
#define SMAX (480*1040)
#define NTH 8
#else
#define SMAX (720*1700)
#define NTH 12
#endif
static u32 fbuf_[SMAX],snap_[SMAX],wall_[2][SMAX];
static Surf scr={fbuf_,0,0},snap={snap_,0,0},wal[2]={{wall_[0],0,0},{wall_[1],0,0}};

#ifdef PHONEAPP
int h_grab(unsigned *o,int w,int h); int h_shot(const unsigned *px,int w,int h); void h_glretry(void);
#endif
/* a small, very soft copy of the wallpaper: what lies behind the control centre, folders and search */
static u32 walB_[96*240],walT_[96*240]; static Surf walB={walB_,0,0};
static void soft(void){ int w=90,h=(int)(90*H/W); if(h>238) h=238; walB.w=w; walB.h=h; Surf *s=&wal[0]; for(int y=0;y<h;y++) for(int x=0;x<w;x++){ int x0=x*s->w/w,y0=y*s->h/h,r=0,g=0,b=0; for(int k=0;k<9;k++){ int X=x0+(k%3)*s->w/w/3,Y=y0+(k/3)*s->h/h/3; if(X>=s->w)X=s->w-1; if(Y>=s->h)Y=s->h-1; u32 c=s->px[Y*s->w+X]; r+=c>>16&255; g+=c>>8&255; b+=c&255; } walB_[y*w+x]=(u32)(r/9)<<16|(u32)(g/9)<<8|(u32)(b/9); }
  for(int p=0;p<6;p++){ u32 *a=p&1?walT_:walB_,*o=p&1?walB_:walT_; int dx=p&1?0:1,n=p&1?h:w; for(int y=0;y<h;y++) for(int x=0;x<w;x++){ int r=0,g=0,b=0; for(int k=-7;k<8;k++){ int q=(dx?x:y)+k; if(q<0)q=0; if(q>=n)q=n-1; u32 c=dx?a[y*w+q]:a[q*w+x]; r+=c>>16&255; g+=c>>8&255; b+=c&255; } o[y*w+x]=(u32)(r/15)<<16|(u32)(g/15)<<8|(u32)(b/15); } } walB.gen=++sgen; }
static u32 wkey(int i){ u32 h=(u32)(i?sv.wallL:sv.wallH)*7919u+(u32)scr.w*31u+(u32)(H*S)+1; return wemo(i)||wpic(i)?0:h; }
static void wallpaper_cache(void){ static u32 key[2]; Surf *t=T; float ox=OX,oy=OY,a=ALPHA; Clip c={CX0,CY0,CX1,CY1}; int ch=0; for(int i=0;i<2;i++){ u32 k=wkey(i); if(k&&k==key[i]) continue; if(i&&k&&k==key[0]){ wal[1].w=wal[0].w; wal[1].h=wal[0].h; memcpy(wall_[1],wall_[0],(long)wal[0].w*wal[0].h*4); } else { target(&wal[i]); OX=OY=0; ALPHA=1; wall_any(i,W,H); } key[i]=k; wal[i].gen=++sgen; if(!i) ch=1; } if(ch) soft(); T=t; OX=ox;OY=oy;ALPHA=a; CX0=c.a;CY0=c.b;CX1=c.c;CY1=c.d; wallDirty=0; }

/* ---------- state ---------- */
static int spA=-1,spFo=1,spPick=-1,spRun,spEnd;                              /* split screen: the app on top, which half has the finger */
typedef struct { float x,y,w,h; } Box;
static u32 bt0;                                                     /* when this boot began */
static float lockA; static int unlocked;                            /* lockA: 0 locked, 1 open */
static int apSt; static Box R;                                /* 1 opening 2 open 3 closing 4 dragged 5 to recents */
static float page; static int pageT; static float qs; static int qsT; static float dw; static int dwT; static char qry[40]; static Scr dwS;
static float rc,rcX; static int rcT; static int run[NTH],nrun; static u32 used[NAPP]; static u32 thb[NTH][SMAX/4]; static Surf ths[NTH]; static int thApp[NTH];
static float pm; static int pmT,offSt; static float offA; static int shot; static float flash;
static float batt=-1; static int battCh;
static int lastSec=-1; static u32 lastTouch;
static int fo=-1; static float foA; static int foRen;                /* open folder */
static int edm;                                                      /* the home screen is being edited: everything wiggles */
static int renA=-1; static float renS; static struct { int on,idx,app; float x,y; u32 t; } mn;                  /* long-press menu */
static struct { int on,idx,pg; HI it; u32 eT; int lst; } hd;                  /* item being dragged */
static float sheet; static int sheetT;                               /* add-widget sheet */
static float pinA; static int pinSt,pinBad,pinN; static char pinB[8],pinN1[8]; static u32 pinWait; static float pinShake;  /* pinSt: 0 none 1 unlock 2 old 3 new 4 repeat */
static int setupOn; static void setup_draw(void); static int stp0(void);

/* ---------- notifications ---------- */
typedef struct { int app,arg,t; char a[96],b[80]; float dx; int gone; } Nt; static Nt nts[14]; static int nnt; static u32 bannerT; static float ban;
static void notify(int ap,const char *a,const char *b,int arg){ if(ap>=0&&ap<32&&sv.x.noNt[ap>>3]>>(ap&7)&1) return; for(int i=13;i>0;i--) nts[i]=nts[i-1]; memset(&nts[0],0,sizeof(Nt)); nts[0].app=ap; nts[0].arg=arg; nts[0].t=lt; int n=slen(a); if(n>95){ n=95; while(n>0&&((u8)a[n]&0xc0)==0x80) n--; } memcpy(nts[0].a,a,n); n=slen(b); if(n>79)n=79; memcpy(nts[0].b,b,n); if(nnt<14) nnt++; if(!quietNow()){ bannerT=now|1; chime(); hal_vib(30); } dirty=1; }
static void ntdel(int i){ for(;i<nnt-1;i++) nts[i]=nts[i+1]; nnt--; dirty=1; }
static void ago(char *b,int t){ int d=(lt-t)/60; b[0]=0; if(d<1) cat(b,tr("now")); else if(d<60){ cati(b,d); cat(b," "); cat(b,tr("min")); } else { cati(b,d/60); cat(b," "); cat(b,tr("h")); } }
static void open_app(int id,Box from); static Box icon_box(int id);
static void ntopen(int i){ Nt n=nts[i]; ntdel(i); qsT=0; if(n.app<0||!hasapp(n.app)) return; if(n.app==A_CAL){ cSel=lt/86400; cM=0; } open_app(n.app,(Box){20,60,320,64}); }
/* one card; returns 1 opened, 2 dismissed */
static int ntcard(int i,float x,float y,float w){ Nt *n=nts+i; static int drag=-1; if(ion&&In.down&&!In.own&&In.moved&&fab(In.x-In.sx)>fab(In.y-In.sy)&&inside(In.sx,In.sy,x,y,w,62)){ In.own=O_CARD; drag=i; }
  if(ion&&In.own==O_CARD&&drag==i){ n->dx=In.x-In.sx; if(In.rel){ drag=-1; if(fab(n->dx)>90||fab(In.vx)>500) n->gone=n->dx>0?1:-1; } } else { if(n->gone){ n->dx+=n->gone*1600*fdt; anim=1; if(fab(n->dx)>W) { ntdel(i); return 2; } } else ease(&n->dx,0,16); }
  float a=ALPHA; ALPHA*=1-fmn(1,fab(n->dx)/W); x+=n->dx; panel(x,y,w,62,24,held(x,y,w,62)?mix(cCard,cFg,.07f):cCard); if(n->app>=0) icon(n->app,x+34,y+31,18); else { disc(x+34,y+31,18,cAcc); disc(x+34,y+31,6,cOn); }
  char b[16]; ago(b,n->t); utext(x+w-18,y+27,12,0,cSub,2,b); float tw=utextw(12,0,b); ufit(x+62,y+28,15,1,cFg,0,w-90-tw,n->a); if(n->app>=0){ float e=ufit(x+62,y+47,13.5f,1,cSub,0,w*.42f,aname(n->app)); if(n->b[0]) ufit(e+7,y+47,13.5f,0,cSub,0,x+w-20-e-7,n->b); } else ufit(x+62,y+47,13.5f,0,cSub,0,w-82,n->b); ALPHA=a; return tap(x,y,w,62); }

/* ---------- running apps ---------- */
static void app_reset(int a);
static int th_find(int a){ for(int i=0;i<NTH;i++) if(thApp[i]==a+1) return i; return -1; }
static void half(Surf *s,Surf *d){ d->gen=++sgen; d->w=s->w/2; d->h=s->h/2; for(int y=0;y<d->h;y++){ u32 *a=s->px+y*2*s->w,*b=a+s->w,*o=d->px+y*d->w; for(int x=0;x<d->w;x++,a+=2,b+=2){ u32 rb=((a[0]&0xff00ff)+(a[1]&0xff00ff)+(b[0]&0xff00ff)+(b[1]&0xff00ff)+0x20002)>>2,g=((a[0]&0xff00)+(a[1]&0xff00)+(b[0]&0xff00)+(b[1]&0xff00)+0x200)>>2; o[x]=(rb&0xff00ff)|(g&0xff00); } } }
static void run_drop(int a){ for(int i=0;i<nrun;i++) if(run[i]==a){ for(;i<nrun-1;i++) run[i]=run[i+1]; nrun--; break; } int t=th_find(a); if(t>=0) thApp[t]=0; }
static void run_front(int a){ int t=th_find(a); if(sv.cnt[a]<60000) sv.cnt[a]++; changed(); for(int i=0;i<nrun;i++) if(run[i]==a){ for(;i>0;i--) run[i]=run[i-1]; run[0]=a; used[a]=lt; return; } if(nrun==NTH) run_drop(run[NTH-1]); for(int i=nrun;i>0;i--) run[i]=run[i-1]; run[0]=a; nrun++; used[a]=lt; if(t<0) for(int i=0;i<NTH;i++) if(!thApp[i]){ thApp[i]=a+1; ths[i]=(Surf){thb[i],0,0}; break; } }
static void th_save(int a){ int t=th_find(a); if(t>=0) half(&snap,&ths[t]); }

static float callW;                                                      /* how wide the green call pill is, 0 without a call */
static void call_back(void){ click();
#ifdef PHONEAPP
  h_java(295,0,0,"");
#endif
}
#ifdef PHONEAPP
#define CALLING (callSt==3)
#else
#define CALLING 0
#endif
static void statusbar(u32 c){
  char b[24]; float x=336,x0=38+utextw(14.5f,1,"00:00");
#ifdef PHONEAPP
  if(callSt){ char t[40]={0}; if(callSt==3) mmss(t,(int)(now-callAt)/1000); else cat(t,tr(callSt==1?"Incoming call":callSt==4?"On hold":"Calling")); float w=utextw(14.5f,1,t)+42; rrect(10,7,w,25,12.5f,0x1c9a50); sym(Y_CALL,26,19.5f,.44f,0xffffff,0xffffff,0x1c9a50); utext(41,24.5f,14.5f,1,0xffffff,0,t); x0=w+20; callW=w+18; if(tap(4,0,w+14,37)) call_back(); } else
#endif
  { callW=0; clockstr(b,lt%86400); utext(24,24,14.5f,1,c,0,b); }
  if(batt>=0){ rrect(x-25,13.5f,22,11.5f,4,c); rrect(x-2.2f,17,2.2f,4.6f,1,c); float a=ALPHA; ALPHA=a*.999f; u32 bg=mix(c,c==0xffffff?0x000000:0xffffff,.55f); float v=clampf(batt,0,1); if(v<.96f) rrect(x-23.4f+18.8f*v,15.1f,18.8f*(1-v),8.3f,2.6f,bg); ALPHA=a; if(battCh) disc(x-31,19.3f,2.6f,c); x-=battCh?40:32; b[0]=0; cati(b,(int)(v*100+.5f)); utext(x,24,12.5f,1,c,2,b); x-=utextw(12.5f,1,b)+10; }
  if(tmRun&&!(app==A_CLOCK&&apSt==2)){ mmss(b,(int)(tmEnd-now+999)/1000); utext(x,24,14.5f,1,c,2,b); x-=utextw(14.5f,1,b)+8; disc(x,19,3.4f,0xff6b4a); x-=14; }
  if(rcOn){ disc(x-4,19,4,(now/500)&1?0xe5472d:c); x-=16; anim=1; }
  if(quietNow()){ disc(x-6,19.3f,6.4f,c); line(x-9,19.3f,x-3,19.3f,2,c==0xffffff?0x222222:0xffffff); x-=20; }
  if(!sv.sound){ rrect(x-14,16,5,6.5f,1,c); line(x-9,19.2f,x-6,14.6f,2,c); line(x-6,14.6f,x-6,24,2,c); line(x-9,19.2f,x-6,24,2,c); line(x-2.5f,16.5f,x+2.5f,21.5f,1.6f,c); line(x+2.5f,16.5f,x-2.5f,21.5f,1.6f,c); x-=26; }
  if(nnt&&unlocked) for(int i=0;i<nnt&&i<3;i++) disc(x0+i*9,19.5f,2.8f,c);
}
static void close_app(void);
static void run_app(int live){
  if(app!=A_SET) lkOn=0;
  int o=ion; ion=o&&live; u32 t=hal_us(); rect(0,0,W,H,cBg); int a=app; edgeF.k=0; edgeOn=1; AFN[a](); edgeOn=0; edgeF.k=0; cpu[a]+=hal_us()-t; if(ion&&app<0){ ion=o; return; }
  if(kbA>0||fBuf) keyboard();
  if(live&&navB&&(ion||spA<0)){ navB=0; if(spA>=0) spEnd=spFo?2:1; else close_app(); }          /* in split screen "back" belongs to the half that was touched last, and closes only that one */
  if(!spRun) statusbar(app==A_TERM?0xd7efe4:app==A_VIDEO&&vOpen>0||app==A_GALLERY&&gSlide?0xffffff:cFg); ion=o;
}
/* ---------- split screen: two apps, each drawn in half the height. While you type, the app you type in gets all of it ---------- */
#ifdef LITE
static int splitok(int a){ return 0; } static void split_end(void){ spA=-1; } static void split_draw(void){}
#else
static int nextApp; static u32 pane_[2][SMAX/2+720*20]; static Surf pane[2]={{pane_[0],0,0},{pane_[1],0,0}}; static float spDy;
static int splitok(int a){ static const u8 OK[]={A_NOTES,A_FILES,A_GALLERY,A_CONTACTS,A_TODO,A_SET,A_EDIT,A_TERM,A_TASKS,A_HABIT,A_HELP,A_MUSIC,A_WX,A_MAPS,A_STORE,A_REC}; for(unsigned i=0;i<sizeof OK;i++) if(OK[i]==a) return hasapp(a); return 0; }
static void split_end(void){ int a=spA; spA=-1; app_left(a); fBuf=0; kbA=0; mnOn=0; dirty=1; }
static void split_draw(void){
  int live=ion; if(fBuf||kbA>.01f){ int sw=!spFo; if(sw){ int t=app; app=spA; spRun=0; run_app(1); app=app<0?-1:t; if(app<0) app=t; } else run_app(1); return; }
  float H0=H,hh=(H-14)/2; int ph=(int)(hh*S); hh=ph/S; if(ion&&In.press) spFo=In.sy>H0/2; int both=app;
  if(ion&&In.press&&!In.own&&fab(In.sy-H0/2)<14){ In.own=O_SWIPE; In.press=0; spDy=1; } if(In.own==O_SWIPE&&spDy>0){ if(In.rel){ spDy=0; if(!In.moved){ int t=app; app=spA; spA=t; click(); } else if(In.y<H0*.28f){ split_end(); return; } else if(In.y>H0*.72f){ int t=app; app=spA; spA=t; split_end(); return; } } anim=1; }
  for(int k=0;k<2;k++){ float y0=k?H0-hh:0; int id=k?both:spA; pane[k].w=scr.w; pane[k].h=ph; pane[k].gen=++sgen; Surf *t=T; Clip c={CX0,CY0,CX1,CY1}; int r_=RECORD; target(&pane[k]); RECORD=0; aPane=1; aPaneY=y0*S; typeof(In) sv_=In; In.sy-=y0; In.y-=y0; In.py-=y0; float sh=k?24:0; OY-=sh; H=hh+sh; app=id; ion=live&&spFo==k&&!spDy; spRun=k; run_app(1); spRun=0; aPane=0; int gone=app<0; H=H0; OY+=sh; typeof(In) nw=In; if(ion||spFo==k){ In=nw; In.sy+=y0; In.y+=y0; In.py+=y0; } else In=sv_; RECORD=r_; T=t; CX0=c.a; CY0=c.b; CX1=c.c; CY1=c.d; ion=live; (void)gone; app=both; if(nextApp>=0) break; }
  rect(0,0,W,H,mix(cBg,cFg,.16f)); blit(&pane[0],0,0,W,hh,0); blit(&pane[1],0,H0-hh,W,hh,0); rrect(150,H0/2-3,60,6,3,mix(cBg,cFg,.6f)); if(spEnd){ if(spEnd==2){ int t=app; app=spA; spA=t; } spEnd=0; split_end(); } }
#endif
static void take_snap(void){ snap.gen=++sgen; Surf *t=T; Clip c={CX0,CY0,CX1,CY1}; target(&snap); run_app(0); T=t; CX0=c.a;CY0=c.b;CX1=c.c;CY1=c.d; }
static void app_leave(void);
static void split_end(void); static int splitok(int a); static int nextApp;
#ifdef PHONEAPP
static int authId=-1; static void xaopen(int id,Box f){ dwT=0; dw=0; qry[0]=0; fo=-1; mn.on=0; rcT=0; xr()->cnt[id-XB]+=xr()->cnt[id-XB]<60000; changed(); blur(); click(); char b[120]={0}; cat(b,xname(id)); cat(b,"\n"); cati(b,(int)(f.x*S)); cat(b," "); cati(b,(int)(f.y*S)); cat(b," "); cati(b,(int)(f.w*S)); cat(b," "); cati(b,(int)(f.h*S)); h_java(212,id-XB,locked(id),b); }
#endif
static void open_app(int id,Box from){ if(!hasapp(id)) return;
#ifdef PHONEAPP
  if(a11y) h_java(298,id,0,""); if(id>=XB){ xaopen(id,from); return; } if(locked(id)&&authId!=id){ h_java(240,id,0,aname(id)); return; } authId=-1;
#endif
  if(spPick>=0){ int k=spPick; spPick=-1; if(k!=id&&splitok(id)){ if(app>=0) app_leave(); app=id; apSt=2; spA=k; spFo=1; run_front(k); run_front(id); dwT=0; dw=0; rcT=0; rc=0; fo=-1; mn.on=0; dirty=1; return; } notify(-1,tr("That app needs the whole screen"),tr("Pick another one for the second half"),0); return; } if(spA>=0) split_end(); if(app==id&&apSt){ if(apSt==3) apSt=1; return; } if(app>=0) app_leave(); if(id==A_SET) lkOn=0; app=id; R=from; apSt=1; run_front(id); take_snap(); click(); dwT=0; rcT=0; fo=-1; mn.on=0; edm=0; }
static void app_leave(void){ if(app<0) return; if(spA>=0) split_end(); if(apSt==2) take_snap(); th_save(app); app_left(app); fBuf=0; kbA=0; selA=selB=-1; mnOn=0; if(app==A_CAL) ev_done(); }
static void close_app(void){ if(app<0) return; if(apSt==2) R=(Box){0,0,W,H}; app_leave(); apSt=3; dirty=1; }
static void kill_app(int a){ if(app==a){ app_leave(); app=-1; apSt=0; } run_drop(a); app_reset(a); dirty=1; }

static int nextApp=-1; static void switch_app(int id){ nextApp=id; dirty=1; } static int isrun(int a){ for(int i=0;i<nrun;i++) if(run[i]==a) return 1; return 0; }

/* ---------- home layout ---------- */
static HI rt[72]; static int nrt,npage=1;
static int cols(void){ return sv.cols<3||sv.cols>5?4:sv.cols; }
static float gbot(void);
static int rows(void){ int r=(int)((gbot()-50+18)/100); return r<2?2:r>(sv.x.y.dk?8:5)?(sv.x.y.dk?8:5):r; }

/* the dock: 0 two rows as before, 1 one row, 2 none, 3 a floating bar */
static int dkrows(void){ int d=sv.x.y.dk; return d==0?2:d==2?0:1; } static int pcols(int pg){ int n=sv.x.y.dkn; return pg<0&&n>2&&n<7?n:cols(); }
static float dtop(void){ int d=sv.x.y.dk; return d==0?H-272:d==1?H-148:d==3?H-120:H; } static float dcellh(void){ return sv.x.y.dk==3?86:104; } static float gbot(void){ int d=sv.x.y.dk; return d==0?H-300:d==2?H-58:dtop()-28; } static int dnames(void){ return sv.labels&&!sv.x.y.dkl&&sv.x.y.dk!=3; }
static int rows(void); static float cellw(void){ return 328.f/cols(); } static float cellh(void){ return (gbot()-50)/rows(); }
static int occ(const HI *a,int n,int skip,int pg,int x,int y,int w,int h){ int R_=pg<0?dkrows():rows(); if(x<0||y<0||x+w>pcols(pg)||y+h>R_) return 1; for(int i=0;i<n;i++) if(i!=skip&&a[i].page==pg&&x<a[i].x+a[i].w&&a[i].x<x+w&&y<a[i].y+a[i].h&&a[i].y<y+h) return 1; return 0; }
static int freecell(const HI *a,int n,int from,int w,int h,int *p,int *x,int *y){ for(int g=from<0?0:from;g<8;g++) for(int j=0;j+h<=rows();j++) for(int i=0;i+w<=cols();i++) if(!occ(a,n,-1,g,i,j,w,h)){ *p=g; *x=i; *y=j; return 1; } return 0; }
/* the saved layout may not fit this screen or grid: place what fits first, then find room for the rest */
static void layout_fix(void){
  nrt=0; static HI late[72]; int nl=0; npage=1;
  for(int i=0;i<sv.nhome&&i<72;i++){ HI a=sv.home[i]; if(a.type==1&&!showapp(a.id)) continue; if(a.page<0&&!a.pad) a.pad=1+a.y*8+a.x; else if(a.page>=0&&a.pad&&a.w==1&&a.h==1){ int dx=(a.pad-1)&7,dy=(a.pad-1)>>3; if(!occ(rt,nrt,-1,-1,dx,dy,1,1)){ a.page=-1; a.x=dx; a.y=dy; } } if(a.w>cols()) a.w=cols(); if(a.type==3&&a.id>=NWG){ if(a.h>rows()) a.h=rows(); } else if(a.type==3){ int fits=a.h<=rows(); for(int k=0;k<4&&!fits;k++) if(WGS[a.id][k][0]&&WGS[a.id][k][1]<=rows()){ a.w=WGS[a.id][k][0]>cols()?cols():WGS[a.id][k][0]; a.h=WGS[a.id][k][1]; fits=1; } if(!fits) a.h=rows(); } if(occ(rt,nrt,-1,a.page,a.x,a.y,a.w,a.h)) late[nl++]=a; else rt[nrt++]=a; }
  for(int i=0;i<nl;i++){ int p,x,y; if(late[i].page<0){ int ok=0; int C_=pcols(-1); for(int k=0;k<dkrows()*C_&&!ok;k++) if(!occ(rt,nrt,-1,-1,k%C_,k/C_,1,1)){ late[i].x=k%C_; late[i].y=k/C_; ok=1; } if(ok){ rt[nrt++]=late[i]; continue; } } if(freecell(rt,nrt,late[i].page<0?0:late[i].page,late[i].w,late[i].h,&p,&x,&y)){ late[i].page=p; late[i].x=x; late[i].y=y; rt[nrt++]=late[i]; } }
  for(int i=0;i<nrt;i++) if(rt[i].page+1>npage) npage=rt[i].page+1; if(pageT>npage) pageT=npage; dirty=1;
}
static void layout_save(void){ memset(sv.home,0,sizeof sv.home); memcpy(sv.home,rt,nrt*sizeof(HI)); sv.nhome=nrt; layout_fix(); changed(); }
static int npages(void){ return npage; } static int pgcount(int p){ int n=0; for(int i=0;i<nrt;i++) n+=rt[i].page==p; return n; } static void pgswap(int a,int b){ for(int i=0;i<nrt;i++) if(rt[i].page==a) rt[i].page=b; else if(rt[i].page==b) rt[i].page=a; layout_save(); }
static Box cellbox(const HI *a){ float cw=cellw(); if(a->page<0){ float iw=(sv.x.y.dk==3?300.f:328.f),dw=iw/pcols(-1); return (Box){180-iw/2+a->x*dw,dtop()+1+a->y*dcellh(),a->w*dw,dcellh()}; } return (Box){16+a->x*cw+a->page*W,50+a->y*cellh(),a->w*cw,a->h*cellh()}; }
static float lsz(void){ return cols()==5?11:sv.x.plain?13:12.1f; }      /* names under icons: one size for all */
static float irad(void){ static const float Z[3]={1,.84f,1.15f}; return (cols()==5?25:29)*Z[sv.x.isz%3]; }
static void icenter(Box b,int tray,float *x,float *y){ *x=b.x+b.w/2; *y=tray?b.y+(sv.x.y.dk==3?42:dnames()?52:58):b.y+b.h/2-(sv.labels?10:0); }
static Box libB; static Fold libF; static int libO;
static Box icon_box(int id){
  if(pageT>=npage&&page>npage-.6f&&libB.w>0) return libB;
  for(int i=0;i<nrt;i++) if((rt[i].type==1&&rt[i].id==id)||(rt[i].type==2)){ if(rt[i].type==2){ int in=0; Fold *f=sv.fold+rt[i].id; for(int k=0;k<f->n;k++) in|=f->app[k]==id; if(!in) continue; } float x,y,r=irad(); Box b=cellbox(rt+i); if(rt[i].page>=0) b.x-=(float)pageT*W; if(rt[i].page>=0&&rt[i].page!=pageT) continue; icenter(b,rt[i].page<0,&x,&y); return (Box){x-r,y-r,r*2,r*2}; }
  return (Box){W/2-29,H-160,58,58};
}
static void foldicon(Fold *f,float x,float y,float r){ { const char *q=f->name; int c=*q?gcp(&q):0; if(c>0x2190&&(c<0x2e80||c>0x1f000)){ panel(x-r,y-r,r*2,r*2,sv.shape==7?r:r*.5f,mix(cCard,cFg,.10f)); float z=r*1.1f; gchar(x-cw(c,z,0)/2,y+z*.40f,z,0,cFg,c); return; } }      /* a folder whose name starts with an emoji wears it */
  panel(x-r,y-r,r*2,r*2,sv.shape==7?r:r*.5f,mix(cCard,cFg,.10f)); for(int k=0;k<4&&k<f->n;k++) icon(f->app[k],x+(k&1?1:-1)*r*.36f,y+(f->n<3?0:k&2?1:-1)*r*.36f,r*.29f); }
static void drawitem(HI *a,Box b,u32 on,int press_){
  if(a->type==3){ widget(a->id,b.x,b.y,b.w,b.h,on); return; } float x,y,r=irad(); icenter(b,a->page<0,&x,&y); if(press_) r*=.92f;
  if(a->type==1){ icon(a->id,x,y,r); badge(a->id,x,y,r); } else foldicon(sv.fold+a->id,x,y,r);
  if(!(a->page<0?dnames():sv.labels)) say_(x-r,y-r,r*2,r*2,a->type==1?aname(a->id):sv.fold[a->id].name[0]?sv.fold[a->id].name:tr("Folder"));
  if(a->page<0?dnames():sv.labels){ u32 c=a->page<0?cFg:on; float yy=a->page<0?y+fmx(48,irad()+17):y+irad()+17; const char *nm=a->type==1?aname(a->id):sv.fold[a->id].name[0]?tr(sv.fold[a->id].name):tr("Folder"); if(a->page>=0){ float A=ALPHA; ALPHA=A*.13f; for(int k=0;k<4;k++) ufit(x+(k&1?.7f:-.7f),yy+(k&2?1.3f:0),lsz(),0,on==0xffffff?0x000000:0xffffff,1,b.w-4,nm); ALPHA=A; } if(a->type==1) ufit(x,yy,lsz(),0,c,1,b.w-4,aname(a->id)); else tfit(x,yy,lsz(),0,c,1,b.w-4,sv.fold[a->id].name[0]?sv.fold[a->id].name:"Folder"); }
}
static void startdrag(int idx,HI it){ hd.on=1; hd.lst=0; hd.idx=idx; hd.it=it; hd.eT=now; hal_vib(18); mn.on=0; In.own=O_DRAG; dirty=1; }
static int infold(int id){ for(int i=0;i<nrt;i++) if(rt[i].type==2) for(int k=0;k<sv.fold[rt[i].id].n;k++) if(sv.fold[rt[i].id].app[k]==id) return 1; return 0; }
static void foldout(int fi,int k){ Fold *f=sv.fold+fi; for(;k<f->n-1;k++) f->app[k]=f->app[k+1]; f->n--; if(f->n<2) for(int i=0;i<nrt;i++) if(rt[i].type==2&&rt[i].id==fi){ if(f->n==1){ rt[i].type=1; rt[i].id=f->app[0]; } else { for(;i<nrt-1;i++) rt[i]=rt[i+1]; nrt--; } f->n=0; break; } }
/* which cell is under the finger */
static int undercell(int w,int h,int *pg,int *x,int *y){ float cw=cellw(); if(dkrows()&&In.y>dtop()-8&&w==1&&h==1){ int C_=pcols(-1); *pg=-1; *x=(int)clampf((In.x-16)*C_/328.f,0,C_-1); *y=(int)clampf((In.y-dtop())/dcellh(),0,dkrows()-1); return 1; } if(dkrows()&&In.y>dtop()-13) return 0; *pg=pageT; *x=(int)clampf((In.x-16)/cw-(w-1)*.5f,0,cols()-w); *y=(int)clampf((In.y-50)/cellh()-(h-1)*.5f,0,rows()-h); return 1; }
static void drop2(void){
  int pg,x,y,tgt=-1; hd.on=0; if(In.y<64&&!edm){ if(hd.it.type==2) sv.fold[hd.it.id].n=0; layout_save(); click(); return; }                     /* removed: still in the app list */
  if(undercell(hd.it.w,hd.it.h,&pg,&x,&y)){ if(hd.it.type==1) for(int i=0;i<nrt;i++) if(rt[i].type<3&&rt[i].page==pg&&rt[i].x==x&&rt[i].y==y) tgt=i;
    if(tgt>=0){ if(rt[tgt].type==2){ Fold *f=sv.fold+rt[tgt].id; if(f->n<12){ f->app[f->n++]=hd.it.id; layout_save(); click(); return; } } else for(int f=0;f<10;f++) if(!sv.fold[f].n){ memset(sv.fold+f,0,sizeof(Fold)); sv.fold[f].n=2; sv.fold[f].app[0]=rt[tgt].id; sv.fold[f].app[1]=hd.it.id; rt[tgt].type=2; rt[tgt].id=f; layout_save(); click(); return; } }
    float bd=1e9f; int bx=-1,by=0; int R_=pg<0?dkrows():rows(); for(int j=0;j<R_;j++) for(int i=0;i<pcols(pg);i++) if(!occ(rt,nrt,-1,pg,i,j,hd.it.w,hd.it.h)){ float d=(i-x)*(i-x)+(j-y)*(j-y); if(d<bd){ bd=d; bx=i; by=j; } }
    if(bx>=0){ hd.it.pad=0; hd.it.page=pg; hd.it.x=bx; hd.it.y=by; if(nrt<72) rt[nrt++]=hd.it; layout_save(); click(); return; } }
  int p,a,b; if(hd.it.page>=-1&&!occ(rt,nrt,-1,hd.it.page,hd.it.x,hd.it.y,hd.it.w,hd.it.h)) rt[nrt++]=hd.it; else if(freecell(rt,nrt,pageT,hd.it.w,hd.it.h,&p,&a,&b)&&nrt<72){ hd.it.page=p; hd.it.x=a; hd.it.y=b; rt[nrt++]=hd.it; } layout_save();
}
static void dropitem(void){ if(hd.lst&&!In.moved){ hd.on=0; layout_fix(); mn.on=1; mn.idx=-1; mn.app=hd.it.id; mn.x=In.sx; mn.y=In.sy; mn.t=now; click(); return; } drop2(); if(pageT>=npage) pageT=npage-1; }
/* lift an app from a list and carry it to the home screen */
static void pickup(int id){ if(sv.x.y.lklay){ click(); return; } HI it={1,(u8)id,1,1,-9,0,0,0}; for(int k=0;k<nrt;k++) if(rt[k].type==1&&rt[k].id==id){ it=rt[k]; for(;k<nrt-1;k++) rt[k]=rt[k+1]; nrt--; break; } if(pageT>=npage) pageT=npage-1; startdrag(-1,it); hd.lst=1; }
static void dragtick(void){
  if(!hd.on) return; anim=1; int ed=In.y<gbot()+15&&In.y>64?(In.x<20?-1:In.x>W-20?1:0):0; if(!ed) hd.eT=now; else if(now-hd.eT>480){ hd.eT=now; int m=npage; if(m>7) m=7; pageT=(int)clampf(pageT+ed,0,m); hal_vib(8); }
  if(In.rel) dropitem(); else if(!In.down) dropitem();
}
static void dragdraw(void){
  if(!hd.on) return; float a=ALPHA; int rem=In.y<64; if(!edm){ ALPHA=a*.94f; rrect(90,34,180,42,21,rem?0xe5404f:cBg); ALPHA=a; text(180,60.5f,15,1,rem?0xffffff:cFg,1,"Remove"); } else rem=0; int pg,x,y; if(!rem&&undercell(hd.it.w,hd.it.h,&pg,&x,&y)){ HI t=hd.it; t.page=pg; t.x=x; t.y=y; Box b=cellbox(&t); if(pg>=0) b.x-=page*W; ALPHA=a*.35f; rrect(b.x+5,b.y+4,b.w-10,b.h-8,24,pg<0?cSub:won(0)); ALPHA=a; }
  Box b=cellbox(&hd.it); b.x=In.x-b.w/2; b.y=In.y-b.h/2-(hd.it.type<3?24:0); HI t=hd.it; ALPHA=a*.93f; int l=sv.labels; if(t.type<3){ float r=irad()*1.12f; if(t.type==1) icon(t.id,In.x,In.y-24,r); else foldicon(sv.fold+t.id,In.x,In.y-24,r); } else drawitem(&t,b,won(0),0); sv.labels=l; ALPHA=a;
}

/* ---------- App Library: the page after the last home page. The more an app is used, the bigger its dot ---------- */
static const char *CATN[4]={"Everyday","Create","Games","System"}; static const signed char CATL[4][12]={{A_CLOCK,A_CALC,A_CAL,A_NOTES,A_TODO,A_CONTACTS,A_CONV,A_HABIT,A_PHONE,A_MSG,A_WX,A_MAPS},{A_PAINT,A_BEATS,A_GALLERY,A_REC,A_EDIT,A_MUSIC,A_VIDEO,A_CAM,-1,-1,-1,-1},{A_SNAKE,A_MINES,A_MERGE,A_STACK,A_PAIRS,-1,-1,-1,-1,-1,-1,-1},{A_SET,A_FILES,A_STORE,A_TASKS,A_TERM,A_HELP,-1,-1,-1,-1,-1,-1}};
static void bycount(int *L,int n){ for(int i=1;i<n;i++) for(int j=i;j>0&&cntof(L[j])>cntof(L[j-1]);j--){ int t=L[j]; L[j]=L[j-1]; L[j-1]=t; } }
static void library(void){
  static Scr s; Clip c=clip(0,34,W,H-34); float top=OY,a0=ALPHA; static float lh=692; scroll(&s,0,34,W,H-34,lh); OY-=s.y; text(24,92,31,1,cFg,0,"App Library"); panel(20,108,320,48,24,cCard); ring(45,130,7,2.6f,cSub); line(50,135.5f,54.5f,140,2.8f,cSub); tfit(68,138,16.5f,0,cSub,0,240,"Find apps, notes, files"); if(tap(20,108,320,48)){ dwT=1; qry[0]=0; dwS.y=0; focus(qry,38,1); click(); }
  int L[NAPP+XN],n=0; for(int i=0;i<NAPPS;i++) if(showapp(i)) L[n++]=i; for(int i=XB;i<XB+XN;i++) if(showapp(i)) L[n++]=i; bycount(L,n); panel(20,168,320,126,34,cCard); text(40,194,14.5f,1,cSub,0,"Suggestions");
  for(int i=0;i<4&&i<n;i++){ float x=62+i*78.7f,y=234; int h=held(x-39,204,78,88); if(sv.x.astyle||!(app==L[i]&&apSt)) icon(L[i],x,y,h?25:27); ufit(x,280,12.5f,0,cFg,1,76,aname(L[i])); if(hold(x-39,204,78,88,430)){ int id=L[i]; OY=top; unclip(c); pickup(id); return; } if(tap(x-39,204,78,88)){ libB=(Box){x-27,y-27-s.y,54,54}; OY=top; unclip(c); open_app(L[i],libB); return; } }
  static const float P[7][3]={{43,42,27},{111,42,27},{43,110,27},{96,95,12},{127,95,12},{96,126,12},{127,126,12}};
  for(int k=0;k<4;k++){ float x=20+(k&1)*166,y=306+(k>>1)*184; int m=0,C[12]; for(int i=0;i<12;i++) if(CATL[k][i]>=0&&showapp(CATL[k][i])) C[m++]=CATL[k][i]; bycount(C,m); int hd_=held(x,y,154,172); panel(x,y,154,152,38,hd_?mix(cCard,cFg,.05f):cCard); tfit(x+77,y+169,13.5f,0,cFg,1,150,CATN[k]);
    for(int i=0;i<m&&i<7;i++) if(sv.x.astyle||!(app==C[i]&&apSt)) icon(C[i],x+P[i][0],y+P[i][1],P[i][2]);
    for(int i=0;i<3&&i<m;i++){ float X=x+P[i][0],Y=y+P[i][1],r=P[i][2]; if(tap(X-r,Y-r,r*2,r*2)){ libB=(Box){X-r,Y-r-s.y,r*2,r*2}; OY=top; unclip(c); open_app(C[i],libB); return; } }
    if(tap(x,y,154,172)){ memset(&libF,0,sizeof libF); cat(libF.name,CATN[k]); for(int i=0;i<m;i++) libF.app[libF.n++]=C[i]; fo=100; foA=0; foRen=0; click(); } }
  lh=692;
#ifdef PHONEAPP
  { int m=0; for(int i=XB;i<XB+XN;i++) if(showapp(i)) L[m++]=i; for(int i=1;i<m;i++) for(int j=i;j>0&&cmpn(aname(L[j]),aname(L[j-1]))<0;j--){ int t=L[j]; L[j]=L[j-1]; L[j-1]=t; } float y=686; text(24,y+18,20,1,cFg,0,"Your apps"); y+=34;
    for(int i=0;i<m;i++){ float x=57+(i&3)*82,yy=y+30+(i>>2)*96; if(yy-s.y>H+60) continue; if(yy-s.y>-60){ int h=held(x-40,yy-32,80,92); icon(L[i],x,yy,h?25:27); badge(L[i],x,yy,27); ufit(x,yy+46,12.5f,0,cFg,1,78,aname(L[i])); } if(hold(x-40,yy-32,80,92,430)){ int id=L[i]; OY=top; unclip(c); pickup(id); return; } if(tap(x-40,yy-32,80,92)){ OY=top; unclip(c); open_app(L[i],libB); return; } } lh=720+((m+3)/4)*96+30; }
#endif
  ALPHA=a0; OY=top; unclip(c);
}

/* ---------- home ---------- */
static void lock_now(void);
static void wdel(int k){ (void)k;
#ifdef PHONEAPP
  h_java(252,k,xr()->wid[k],""); xr()->wid[k]=0; xws[k].w=0;
#endif
}
static void home_draw_(void); static void home_draw(void){ glassico=!lowHome; home_draw_(); glassico=0; }
static void home_draw_(void){
  u32 on=won(0); float o=OX,pg=lowHome?0:page; static float p0; static int was;
  if(edm&&!lowHome&&ion&&In.down&&!In.own&&In.moved&&!hd.on&&In.sy>50){ int on_it=0; for(int i=0;i<nrt;i++){ Box b=cellbox(rt+i); if(rt[i].page>=0){ if(rt[i].page!=pageT) continue; b.x-=pageT*W; } on_it|=inside(In.sx,In.sy,b.x,b.y,b.w,b.h); } if(on_it) goto edskip; }
  if(ion&&In.down&&!In.own&&In.moved&&!mn.on&&fab(In.x-In.sx)>fab(In.y-In.sy)) In.own=O_PAGE;
  if(ion&&In.down&&!In.own&&In.moved&&!mn.on&&fab(In.y-In.sy)>fab(In.x-In.sx)&&page<npage-.5f&&!edm){ In.own=O_DRAWER; dwS.y=0; } edskip:;
  if(!lowHome){ if(In.own==O_PAGE&&ion){ if(!was) p0=page; was=1; page=clampf(p0-(In.x-In.sx)/W,-.15f,npage+.15f); if(In.rel){ was=0; int q=(int)(p0+.5f); pageT=(int)clampf(In.vx<-250?q+1:In.vx>250?q-1:ifl(page+.5f),0,npage); } } else { was=0; ease(&page,pageT,16); } pg=page; }
  float lf=lowHome||hd.on?0:clampf(pg-(npage-1),0,1); if(lf>0){ float a=ALPHA; ALPHA=a*lf; blit(&walB,0,0,W,H,0); ALPHA=a*(sv.dark?.55f:.50f)*lf; rect(0,0,W,H,cBg); ALPHA=a; }
  int press_=-1; int st=app>=0&&apSt&&!lowHome&&!sv.x.astyle?app:-1;
  for(int pass=0;pass<2;pass++){
    if(pass){ if(lf>=1) break; OX=o-lf*W; int n=npage+1; float x=180-n*6.25f-4,dy=sv.x.y.dk==2?H-38:H<650?dtop()-12:dtop()-18; static u32 pT; if(fab(pg-pageT)>.01f||In.own==O_PAGE||hd.on||edm) pT=now; float pill=sv.x.y.nopill||lowHome?0:smooth(clampf(((int)(now-pT)-500)/300.f,0,1)); if(!pT) pill=!sv.x.y.nopill; if(now-pT<900) anim=1; float pa_=ALPHA; if(pill<1){ ALPHA=pa_*(1-pill); for(int i=0;i<n;i++){ float d=1-clampf(fab(pg-i),0,1); ALPHA=pa_*(1-pill)*(.45f+.55f*d); disc(x+10,dy+3,3.3f,on); x+=12.5f; } ALPHA=pa_; } if(pill>0){ ALPHA=pa_*pill; float pw=utextw(13,1,tr("Search"))+42,py=dy-17; panel(180-pw/2,py,pw,25,12.5f,cBg); ring(180-pw/2+17,py+11.5f,4.2f,1.7f,cFg); line(180-pw/2+20,py+14.5f,180-pw/2+23,py+17.5f,1.9f,cFg); text(180-pw/2+29,py+17,13,1,cFg,0,"Search"); ALPHA=pa_; if(pill>.9f&&!edm&&tap(180-pw/2-8,py-8,pw+16,40)){ dwT=1; qry[0]=0; dwS.y=0; focus(qry,38,1); click(); OX=o; return; } } if(dkrows()){ float r=sv.x.y.dkr?(sv.x.y.dkr-1)*.5f:sv.x.y.dk==3?43:40,al=ALPHA; ALPHA=al*(sv.x.y.dka?1-(sv.x.y.dka-1)/100.f:1); if(ALPHA>.02f) panel(16,dtop(),328,sv.x.y.dk==0?240:sv.x.y.dk==1?116:86,r,cBg); ALPHA=al; } }
    for(int i=0;i<nrt;i++){ HI *a=rt+i; if((a->page<0)!=pass) continue; Box b=cellbox(a); if(!pass){ OX=o-ifl(pg*W*S)/S; if(b.x+b.w<pg*W||b.x>pg*W+W) continue; }
      int h=held(b.x,b.y,b.w,b.h); if(h) press_=i; if(edm&&!lowHome&&!sv.x.rm){ b.x+=fsin(now*.014f+i*1.9f)*.9f; b.y+=fcos(now*.016f+i*2.3f)*.8f; anim=1; } if(a->type==1&&a->id==st) { if(pass?dnames():sv.labels){ float x,y; icenter(b,pass,&x,&y); ufit(x,pass?y+48:y+irad()+17,lsz(),0,pass?cFg:on,1,b.w-4,aname(a->id)); } } else drawitem(a,b,on,h);
      if(edm&&!lowHome&&ion){ float cx,cy,r=irad(); icenter(b,pass,&cx,&cy); float mx=a->type==3?b.x+12:cx-r+3,my=a->type==3?b.y+12:cy-r+3; if(a->type!=2){ disc(mx,my,11,0xe3e5ec); line(mx-4.6f,my,mx+4.6f,my,2.4f,0x14161b); if(tap(mx-18,my-18,36,36)){ if(a->type==3&&a->id>=NWG) wdel(a->id-NWG); for(int k=i;k<nrt-1;k++) rt[k]=rt[k+1]; nrt--; layout_save(); click(); OX=o; return; } } if(In.down&&In.moved&&!In.own&&!sv.x.y.lklay&&inside(In.sx,In.sy,b.x,b.y,b.w,b.h)){ HI it=*a; for(int k=i;k<nrt-1;k++) rt[k]=rt[k+1]; nrt--; OX=o; startdrag(i,it); return; } if(a->type==2&&tap(b.x,b.y,b.w,b.h)){ fo=a->id; foA=0; foRen=0; click(); OX=o; return; } continue; }
      if(h&&hold(b.x,b.y,b.w,b.h,430)&&!mn.on){ mn.on=1; mn.idx=i; mn.app=-1; mn.x=b.x+b.w/2-(pass?0:pg*W); mn.y=b.y; mn.t=now; hal_vib(18); }
      if(!mn.on&&tap(b.x,b.y,b.w,b.h)){ OX=o; float x,y,r=irad(); if(!pass) b.x-=pg*W; icenter(b,pass,&x,&y); Box f={x-r,y-r,r*2,r*2}; if(a->type==1) open_app(a->id,f); else if(a->type==2){ fo=a->id; foA=0; foRen=0; click(); } 
#ifdef PHONEAPP
        else if(a->id>=NWG){ h_java(251,a->id-NWG,((int)((In.sx-b.x-4)/(b.w-8)*1000)<<16)|(int)((In.sy-b.y-4)/(b.h-8)*1000),""); return; }
#endif
        else { int t=widget(a->id,-999,0,10,10,on); if(t==A_NOTES) nOpen=sv.nn?0:-1; if(t==A_CAL){ cSel=lt/86400; cM=0; } if(t>=0) open_app(t,(Box){b.x+6,b.y+5,b.w-12,b.h-10}); } return; } }
  }
  OX=o; if(lf>0){ int q=ion; ion=ion&&lf>.9f; OX=o+(1-lf)*W; library(); OX=o; ion=q; if(lf>.5f) return; } if(lowHome||!ion) return;
  if(sv.x.y.lklay&&In.moved){ if(mn.on&&In.down) mn.on=0; } else if(mn.on&&In.down&&In.moved&&In.own!=O_DRAG&&mn.idx<nrt&&mn.idx>=0&&(now-In.t0)>380){ HI it=rt[mn.idx]; for(int i=mn.idx;i<nrt-1;i++) rt[i]=rt[i+1]; nrt--; startdrag(mn.idx,it); }
  if(sv.x.y.p[0]&&press_<0&&!mn.on&&In.tap&&In.sy>50&&In.sy<gbot()){ static u32 t0; if(now-t0<380){ t0=0; lock_now(); return; } t0=now; }
  if(press_<0&&!mn.on&&In.down&&!In.moved&&!In.own&&In.sy>50&&In.sy<H-30){ anim=1; if(now-In.t0>480){ edm=1; hal_vib(18); In.own=O_CARD; } }
  if(edm){ if(button(16,10,92,34,"Add",0)){ sheetT=1; return; } if(button(W-108,10,92,34,"Done",1)){ edm=0; return; } if(In.tap&&press_<0&&In.sy>50){ In.tap=0; edm=0; dirty=1; } }
}
static void menu_draw(void){                                          /* long-press menu on a home item, or on an app in a list */
  if(!mn.on||(mn.app<0&&mn.idx>=nrt)) { mn.on=0; return; } static HI none; HI *a=mn.app>=0?&none:rt+mn.idx; int ty=mn.app>=0?1:a->type,id=mn.app>=0?mn.app:a->id; static const char *M1[]={"Rename","Edit icon","Edit home screen","Remove"},*M2[]={"Rename","Edit home screen","Remove"},*M3[]={"Resize","Edit home screen","Remove"}; const char **m=ty==1?M1:ty==2?M2:M3; int n=mn.app>=0?2:ty==1?4:3,rem=mn.app>=0?9:n-1;
#ifdef PHONEAPP
  static const char *M4[]={"Rename","Lock or unlock","App info","Uninstall","Edit home screen","Remove"}; static const char *M5[]={"Rename","Edit icon","Lock or unlock","Edit home screen","Remove"}; int xm=ty==1&&id>=XB; if(xm){ m=M4; n=mn.app>=0?4:6; rem=mn.app>=0?9:5; } else if(ty==1&&id!=A_SET){ m=M5; n=mn.app>=0?3:5; rem=mn.app>=0?9:4; }
#endif
  float w=226,h=n*52.f,x=clampf(mn.x-w/2,14,W-14-w),y=mn.y>H*.45f?mn.y-h-6:mn.y+(mn.app>=0?20:fmn(a->h*cellh(),200)+2); y=clampf(y,40,H-h-20);
  if(!glassOn) shadow(x,y,w,h,24,18,.35f); panel(x,y,w,h,24,cCard); for(int i=0;i<n;i++){ if(held(x,y+i*52,w,52)) rrect(x+5,y+5+i*52,w-10,42,18,cSoft); tfit(x+20,y+32+i*52,16.5f,0,i==rem?0xe5404f:cFg,0,w-36,m[i]); if(i<n-1){ float A=ALPHA; ALPHA=A*.5f; rect(x,y+51.7f+i*52,w,.6f,mix(cCard,cSub,.45f)); ALPHA=A; } if(tap(x,y+i*52,w,52)){ click(); mn.on=0; if(mn.app<0&&i==rem-1){ edm=1; return; } 
#ifdef PHONEAPP
        if(xm&&i>0&&i!=rem){ if(i==1) h_java(241,id,0,aname(id)); else h_java(i==2?214:213,id-XB,0,""); return; } if(ty==1&&!xm&&id!=A_SET&&i==2){ h_java(241,id,0,aname(id)); return; } if(ty==3&&i==rem&&a->id>=NWG){ int k=a->id-NWG; h_java(252,k,xr()->wid[k],""); xr()->wid[k]=0; xws[k].w=0; }
#endif
        if(i==rem){ if(ty==2) sv.fold[id].n=0; for(int k=mn.idx;k<nrt-1;k++) rt[k]=rt[k+1]; nrt--; layout_save(); } else if(ty==1&&i==0){ renA=id; renS=0; focus(nmbuf(id),24,1); autoshift(); } else if(ty==1){ sApp=id; sPar=P_ICONS; sPg=P_ICON; sS[P_ICON].y=0; open_app(A_SET,(Box){mn.x-29,mn.y,58,58}); } else if(ty==2){ fo=id; foA=0; foRen=1; focus(sv.fold[fo].name,19,1); }
        else if(a->id>=NWG){ int nh=a->h>=4?1:a->h+1; HI b=*a; b.h=nh; if(b.y+nh>rows()) b.y=rows()-nh; if(b.y>=0&&!occ(rt,nrt,mn.idx,b.page,b.x,b.y,b.w,nh)) *a=b; layout_save(); } else { int k=0,cur=0; while(k<4&&WGS[a->id][k][0]){ if(WGS[a->id][k][0]==a->w&&WGS[a->id][k][1]==a->h) cur=k; k++; } for(int t=1;t<=k;t++){ int q=(cur+t)%k,nw=WGS[a->id][q][0],nh=WGS[a->id][q][1]; if(nw>cols()) nw=cols(); if(nh>rows()) continue; HI b=*a; b.w=nw; b.h=nh; if(b.x+nw>cols()) b.x=cols()-nw; if(b.y+nh>rows()) b.y=rows()-nh; if(!occ(rt,nrt,mn.idx,b.page,b.x,b.y,nw,nh)||q==cur){ *a=b; break; } int p,xx,yy; HI keep=*a; a->page=99; if(freecell(rt,nrt,keep.page,nw,nh,&p,&xx,&yy)){ b.page=p; b.x=xx; b.y=yy; *a=b; pageT=p; break; } *a=keep; } layout_save(); } return; } }
  if(ion&&In.tap){ In.tap=0; mn.on=0; dirty=1; }
}
/* rename any app. The new name shows everywhere while you type */
static void ren_draw(void){
  ease(&renS,renA>=0,18); if(renA<0) return; float a=ALPHA; ALPHA=a*.45f*renS; rect(0,0,W,H,0); ALPHA=a*renS; float y=fmx(44,H*.12f); panel(8,y,344,214,34,cBg); icon(renA,64,y+44,22); tfit(100,y+38,19,1,cFg,0,220,"Rename app"); ufit(100,y+59,14,0,cSub,0,220,aname(renA)); namefield(y+80,renA);
  int own=ownname(renA)!=0; if(button(40,y+152,134,46,"Original name",0)&&own){ memset(nmbuf(renA),0,24); fCar=0; changed(); } int done=button(186,y+152,134,46,"Done",1); if(done||fBuf!=nmbuf(renA)){ if(!ownname(renA)) memset(nmbuf(renA),0,24); blur(); renA=-1; changed(); } ALPHA=a; if(kbA>0||fBuf) keyboard(); if(ion&&In.tap&&(In.sy<y||In.sy>y+214)){ In.tap=0; blur(); }
}
static void cc_back(float al);
static void fold_draw(void){
  if(fo<0){ return; } Fold *f=fo==100?&libF:sv.fold+fo; if(!f->n){ fo=-1; return; } ease(&foA,1,18); float a=ALPHA; cc_back(foA*.96f); ALPHA=a*foA; int rw=(f->n+2)/3; float h=86+rw*104,y=(H-h)/2-(kbA>0?90*kbA:0),k=.9f+.1f*foA; (void)k; panel(24,y,312,h,40,cBg);
  if(fBuf==f->name){ Clip c=clip(44,y,220,60); float e=utext(48,y+46,22,1,cFg,0,f->name); if(((now-fT0)/530)%2==0) rect(e+1,y+25,2,26,cAcc); unclip(c); anim=1; } else { ufit(48,y+46,22,1,cFg,0,250,f->name[0]?tr(f->name):tr("Folder")); if(fo<100&&tap(24,y,312,64)) focus(f->name,19,1); }
  for(int i=0;i<f->n;i++){ float x=24+52+(i%3)*104,yy=y+108+(i/3)*104; int h_=held(x-48,yy-40,96,98); icon(f->app[i],x,yy,h_?27:29.5f); if(!hasapp(f->app[i])){ disc(x+20,yy-20,9,0xe5472d); cross(x+20,yy-20,3.4f,2,0xffffff); } ufit(x,yy+48,sv.x.plain?13:12.5f,0,cFg,1,96,aname(f->app[i])); if(fo==100&&hold(x-48,yy-40,96,98,430)){ int id=f->app[i]; fo=-1; ALPHA=a; pickup(id); return; } if(hold(x-48,yy-40,96,98,430)){ HI it={1,f->app[i],1,1,-9,0,0,0}; int fi=fo; fo=-1; blur(); foldout(fi,i); startdrag(-1,it); ALPHA=a; return; } if(tap(x-48,yy-40,96,98)){ int id=f->app[i]; ALPHA=a; blur(); changed(); libB=(Box){x-29,yy-29,58,58}; open_app(id,libB); return; } }
  ALPHA=a; if(kbA>0||fBuf) keyboard(); if(ion&&In.tap){ In.tap=0; blur(); fo=-1; changed(); }
}
static void sheet_draw(void){                                         /* add widgets, change the wallpaper, open home settings */
  ease(&sheet,sheetT,17); if(sheet<=0) return; float a=ALPHA; ALPHA=a*.35f*sheet; rect(0,0,W,H,0); ALPHA=a; float h=caps&CAP_PHONE?404:352,y=H-h*sheet; panel(0,y,W,h+60,36,cBg); text(24,y+40,20,1,cFg,0,"Add a widget"); static float sx; static Scr s_; (void)s_;
  static float x0; if(ion&&In.down&&!In.own&&In.moved&&In.sy>y+50&&In.sy<y+220){ In.own=O_SWIPE; x0=sx; } if(ion&&In.own==O_SWIPE&&In.sy>y) sx=clampf(x0-(In.x-In.sx),0,NWG*150-W+30);
  for(int i=0;i<NWG;i++){ float x=20+i*150-sx,w=138; if(x>W||x<-w) continue; if(i==WG_TODO&&!hasapp(A_TODO)) { } rrect(x,y+58,w,120,24,wbg(0)); Clip c=clip(x,y+58,w,120); float s=S,ox=OX,oy=OY,k=i==WG_DIAL||i==WG_PHOTO?.72f:.4f; int o=ion; ion=0; S=s*k; float bw=i==WG_DIAL||i==WG_PHOTO?160:328,bh=i==WG_MONTH?290:i==WG_CLOCK||i==WG_NOTE?110:i==WG_DIAL||i==WG_PHOTO?160:200; OX=(ox+x+(w-bw*k)/2)/k; OY=(oy+y+58+(120-bh*k)/2)/k; widget(i,0,0,bw,bh,won(0)); S=s; OX=ox; OY=oy; ion=o; unclip(c); tfit(x+w/2,y+200,14,0,cFg,1,w,WGN[i]);
    if(tap(x,y+58,w,150)){ int w_=WGS[i][0][0],h_=WGS[i][0][1],p,xx,yy; if(w_>cols()) w_=cols(); if(h_>rows()) h_=rows(); if(freecell(rt,nrt,pageT,w_,h_,&p,&xx,&yy)&&nrt<72){ rt[nrt++]=(HI){3,(u8)i,(u8)w_,(u8)h_,(signed char)p,(signed char)xx,(signed char)yy,0}; layout_save(); pageT=p; } sheetT=0; click(); } }
#ifdef PHONEAPP
  if(button(20,y+290,320,44,"Widgets from your apps",0)){ sheetT=0; int k=0; while(k<8&&xr()->wid[k]) k++; if(k<8) h_java(250,k,0,""); else notify(-1,tr("Eight app widgets are the most"),tr("Remove one first"),0); return; }
#endif
  static const char *B[3]={"Wallpaper","Icons","Grid"}; static const int PP[3]={P_WALL,P_ICONS,P_HOME}; for(int i=0;i<3;i++) if(button(20+i*109,y+232,102,48,B[i],0)){ sheetT=0; sWhich=0; go(PP[i]); open_app(A_SET,(Box){20+i*109,y+232,102,48}); return; }
  rrect(158,y+h-46,44,5,2.5f,mix(cBg,cFg,.3f)); if(ion&&In.tap&&In.sy<y){ In.tap=0; sheetT=0; dirty=1; } if(ion&&In.own==O_NONE&&In.moved&&In.y-In.sy>40) { sheetT=0; In.own=O_CARD; }
}

/* ---------- all apps and search ---------- */
static int fold1(int c){ if(c>='A'&&c<='Z') return c+32; static const u16 F[][2]={{0xe1,'a'},{0xc1,'a'},{0xe4,'a'},{0xc4,'a'},{0xe0,'a'},{0xe2,'a'},{0xe9,'e'},{0xc9,'e'},{0xe8,'e'},{0xed,'i'},{0xcd,'i'},{0xf3,'o'},{0xd3,'o'},{0xf6,'o'},{0xd6,'o'},{0x151,'o'},{0x150,'o'},{0xfa,'u'},{0xda,'u'},{0xfc,'u'},{0xdc,'u'},{0x171,'u'},{0x170,'u'},{0xdf,'s'}}; if(c>127) for(unsigned i=0;i<sizeof F/4;i++) if(F[i][0]==c) return F[i][1]; return c; }
static int has(const char *h,const char *n){ if(!n[0]) return 1; for(;*h;){ const char *a=h,*b=n; while(*b&&*a){ const char *a2=a,*b2=b; if(fold1(utf8(&a2))!=fold1(utf8(&b2))) break; a=a2; b=b2; } if(!*b) return 1; utf8(&h); } return 0; }
static int cmpn(const char *a,const char *b){ while(*a&&*b){ int x=fold1(utf8(&a)),y=fold1(utf8(&b)); if(x!=y) return x-y; } return (*a!=0)-(*b!=0); }
static int appmatch(int a,const char *q,int whole){ if(a>=NAPP) return whole?!cmpn(aname(a),q):has(aname(a),q); const char *n[6]={aname(a),dname(a),ANAME[a],tr(ANAME[a]),ALTN[a],tr(ALTN[a])}; for(int i=0;i<6;i++) if(n[i][0]&&(whole?!cmpn(n[i],q):has(n[i],q))) return 1; return 0; }
static void drawer(void){
  if(In.own==O_DRAWER&&dwT==0){ float d=In.y-In.sy,v=clampf(fab(d)/260,0,1); dw=v; if(In.rel){ if(v>.24f||fab(In.vy)>400){ dwT=1; qry[0]=0; dwS.y=dwS.v=0; if(d>0) focus(qry,38,1); } } } else ease(&dw,dwT,16);
  if(dw<=0){ if(!dwT) spPick=-1; return; } a_cover(dw); float a=ALPHA; float o=OY; ALPHA=a*clampf(dw*1.6f,0,1); OY=o+(1-dw)*90; rect(-2,-100,W+4,H+200,cBg); { float A=ALPHA; ALPHA=A*.30f; blit(&walB,0,-(OY-o),W,H,0); ALPHA=A; }
  float y=48; rrect(20,y,320,50,25,cCard); ring(45,y+23,7,2.6f,cSub); line(50,y+28.5f,54.5f,y+33,2.8f,cSub); if(qry[0]){ Clip c=clip(68,y,230,50); float e=utext(68,y+31,17,0,cFg,0,qry); if(fBuf==qry&&((now-fT0)/530)%2==0) rect(e+1,y+14,2,22,cAcc); unclip(c); cross(318,y+25,5,2.4f,cSub); if(tap(296,y,44,50)){ qry[0]=0; fCar=0; click(); } } else { tfit(68,y+31,17,0,spPick>=0?cAcc:cSub,0,230,spPick>=0?"Pick the app for the second half":"Find apps, notes, files"); if(fBuf==qry&&((now-fT0)/530)%2==0) rect(66,y+14,2,22,cAcc); } if(fBuf==qry) anim=1;
  if(tap(20,y,320,50)) focus(qry,38,1);
  static float ch=0; float top=110,bot=fmn(H-8,kbTop()); Clip c=clip(0,top,W,bot-top); if(ion&&In.down&&!In.own&&In.moved&&In.y-In.sy>30&&dwS.y<=0&&!qry[0]&&fab(In.y-In.sy)>fab(In.x-In.sx)){ dwT=0; blur(); In.own=O_CARD; } scroll(&dwS,0,top,W,bot-top,ch); float oy=OY; OY-=dwS.y; y=top+6;
  int L[NAPP+XN],n=0; for(int i=0;i<XB+XN;i++) if((i<NAPPS||i>=XB)&&(qry[0]?hasapp(i):showapp(i))&&appmatch(i,qry,0)) L[n++]=i; for(int i=1;i<n;i++) for(int j=i;j>0&&cmpn(aname(L[j]),aname(L[j-1]))<0;j--){ int t=L[j]; L[j]=L[j-1]; L[j-1]=t; }
  int first=-1; int C=cols(); float cwd=328.f/C;
  for(int i=0;i<n;i++){ float x=16+(i%C+.5f)*cwd,yy=y+40+(i/C)*104; if(yy-dwS.y>bot+60||yy-dwS.y<top-70){ if(first<0) first=L[i]; continue; } int h=held(x-cwd/2,yy-40,cwd,100); icon(L[i],x,yy,h?irad()*.92f:irad()); badge(L[i],x,yy,irad()); ufit(x,yy+48,lsz(),0,cFg,1,cwd-4,aname(L[i])); if(first<0) first=L[i]; if(hold(x-cwd/2,yy-40,cwd,100,430)){ int id=L[i]; blur(); dwT=0; dw=0; pickup(id); OY=o; ALPHA=a; unclip(c); return; } if(tap(x-cwd/2,yy-40,cwd,100)){ OY=o; ALPHA=a; unclip(c); blur(); open_app(L[i],(Box){x-29,yy-29-dwS.y,58,58}); return; } }
  y+=((n+C-1)/C)*104+(n?8:0);
  if(qry[0]){ int hits=0; char b[96];
    { cErr=0; cp_=qry; int op=0; for(const char *q=qry;*q;q++) op|=isop(*q); if(op){ double v=cexpr(); if(!cErr&&!*cp_){ fmtnum(b,v,1); rrect(20,y,320,60,22,cCard); icon(A_CALC,50,y+30,17); utext(78,y+37,20,1,cFg,0,"="); ufit(98,y+37,20,1,cFg,0,230,b); if(tap(20,y,320,60)){ cx[0]=0; int k=slen(qry); if(k<39) memcpy(cx,qry,k+1); cDone=0; OY=o; ALPHA=a; unclip(c); blur(); open_app(A_CALC,(Box){20,y-dwS.y,320,60}); return; } y+=68; hits++; } } }
    #define HIT(APP,T1,T2,DO) { rrect(20,y,320,60,22,held(20,y,320,60)?mix(cCard,cFg,.07f):cCard); icon(APP,50,y+30,17); ufit(78,y+27,15.5f,1,cFg,0,246,T1); ufit(78,y+46,13,0,cSub,0,246,T2); if(tap(20,y,320,60)||(goKey&&first<0&&!hits)){ goKey=0; DO; OY=o; ALPHA=a; unclip(c); blur(); open_app(APP,(Box){20,y-dwS.y,320,60}); return; } y+=68; hits++; }
    static const struct { const char *n; int p; } SE[]={{"Themes",P_THEME},{"Separate colours",P_COL},{"App names",P_APPS},{"Quick settings",P_QSET},{"Font",P_DISP},{"Corners",P_DISP},{"Navigation",P_DISP},{"Sound set",P_SOUND},{"Shortcuts",P_LOCK},{"Wallpaper",P_LOOK},{"Dark mode",P_LOOK},{"Accent colour",P_LOOK},{"Icon pack",P_ICONS},{"Grid",P_HOME},{"Clock style",P_LOCK},{"PIN",P_LOCK},{"Text size",P_DISP},{"Animations",P_DISP},{"Brightness",P_DISP},{"Notifications",P_NOTIF},{"Do not disturb",P_NOTIF},{"Night light",P_DISP},{"Battery",P_BATT},{"Accessibility",P_ACC},{"High contrast",P_ACC},{"Default apps",P_DEF},{"Permissions",P_PERM},{"System update",P_UPD},{"Backup",P_STORE},{"Language",P_LANG},{"Storage",P_STORE},{"Run setup again",P_ABOUT}};
    for(unsigned i=0;i<sizeof SE/sizeof*SE&&hits<14;i++) if(has(tr(SE[i].n),qry)||has(SE[i].n,qry)) HIT(A_SET,tr(SE[i].n),aname(A_SET),go(SE[i].p))
    for(int i=0;i<sv.nn&&hits<14;i++) if(has(sv.note[i],qry)){ int k=0; while(sv.note[i][k]&&sv.note[i][k]!='\n'&&k<60) k++; memcpy(b,sv.note[i],k); b[k]=0; HIT(A_NOTES,b,aname(A_NOTES),nOpen=i) }
    for(int i=0;i<sv.ne&&hits<14;i++) if(has(sv.ev[i].t,qry)){ dstr(b,civil(sv.ev[i].day),1); HIT(A_CAL,sv.ev[i].t,b,(cSel=sv.ev[i].day,cM=evmonth(sv.ev[i].day))) }
    if(hasapp(A_CONTACTS)) for(int i=0;i<sv.nct&&hits<14;i++) if(has(sv.ct[i].name,qry)||has(sv.ct[i].phone,qry)) HIT(A_CONTACTS,sv.ct[i].name,sv.ct[i].phone,ctOpen=i)
    if(hasapp(A_TODO)) for(int i=0;i<sv.ntd&&hits<14;i++) if(has(sv.td[i].t,qry)) HIT(A_TODO,sv.td[i].t,aname(A_TODO),0)
    if(hasapp(A_FILES)) for(int i=D_BIN+1;i<FN&&hits<14;i++) if(dk.nd[i].type&&dk.nd[i].name[0]!='.'&&!fs_under(i,D_BIN)&&has(dk.nd[i].name,qry)){ b[0]=0; fs_path(dk.nd[i].parent,b); HIT(A_FILES,fnm(i),b,(fDir=dk.nd[i].type==1?i:dk.nd[i].parent)) }
#ifdef PHONEAPP
    { rrect(20,y,320,60,22,held(20,y,320,60)?mix(cCard,cFg,.07f):cCard); if(xdef>=XB&&xhas(xdef)) icon(xdef,50,y+30,17); else { chip(50,y+30,16,0x0f9d94); sym(Y_GLOBE,50,y+30,.55f,0xffffff,0xffffff,0x0f9d94); } ufit(78,y+27,15.5f,1,cFg,0,246,qry); tfit(78,y+46,13,0,cSub,0,246,"Search the web"); if(tap(20,y,320,60)||(goKey&&!n&&!hits)){ goKey=0; h_java(215,0,0,qry); blur(); dwT=0; OY=o; ALPHA=a; unclip(c); return; } y+=68; hits++; }
#endif
    if(!n&&!hits){ tfit(180,y+60,16,0,cSub,1,300,"Nothing found"); y+=90; } if(goKey&&first>=0){ goKey=0; OY=o; ALPHA=a; unclip(c); blur(); open_app(first,(Box){W/2-29,140,58,58}); return; } } goKey=0;
  ch=y-top+40; OY=oy; unclip(c); if(kbA>0||fBuf) keyboard(); if(kbA<.5f) if(!sv.x.nav) rrect(128,H-12,104,4.6f,2.3f,mix(cBg,cFg,.75f)); statusbar(cFg); OY=o; ALPHA=a;
}

/* ---------- recent apps ---------- */
#define RW (W*.66f)
#define RH (H*.66f)
static Box cardbox(int i){ return (Box){(W-RW)/2-(i-rcX)*(RW+18),H*.15f,RW,RH}; }
static void recents(void){
  ease(&rc,rcT,14); if(rc<=0) return; a_cover(rc); float a=ALPHA; cc_back(rc); ALPHA=a*rc; static float x0,cy; static int cd=-1; static int fly=-1; static float fv;
  if(ion&&In.down&&!In.own&&In.moved){ if(fab(In.x-In.sx)>fab(In.y-In.sy)){ In.own=O_PAGE; x0=rcX; } else { In.own=O_CARD; cd=-1; for(int i=0;i<nrun;i++){ Box b=cardbox(i); if(inside(In.sx,In.sy,b.x,b.y,b.w,b.h)) cd=i; } } }
  if(ion&&In.own==O_PAGE){ rcX=clampf(x0+(In.x-In.sx)/(RW+18),-.3f,nrun-.7f); if(In.rel){ float t=rcX+In.vx*.0009f; rcG=(int)clampf(ifl(t+.5f),0,nrun-1); } } else ease(&rcX,rcG,14);
  if(ion&&In.own==O_CARD&&cd>=0){ cy=In.y-In.sy; if(cy>0) cy*=.25f; if(In.rel){ if(cy<-110||In.vy<-450){ fly=cd; fv=cy; } cd=-1; } } if(fly>=0){ fv-=2600*fdt; anim=1; if(fv<-H||AK>20){ int k=run[fly]; fly=-1; kill_app(k); if(rcG>=nrun) rcG=nrun-1; if(rcG<0) rcG=0; if(!nrun) rcT=0; } }
  for(int i=nrun-1;i>=0;i--){ Box b=cardbox(i); if(b.x>W||b.x+b.w<0) continue; float dy=i==cd?cy:i==fly?fv:0; b.y+=dy+(1-rc)*40; ALPHA=a*rc*(dy<0?clampf(1+dy/420,0,1):1); int t=th_find(run[i]); shadow(b.x,b.y+6,b.w,b.h,26,20,.35f); rrect(b.x,b.y,b.w,b.h,26,cBg); if(t>=0&&ths[t].w) blit(&ths[t],b.x,b.y,b.w,b.h,26); icon(run[i],b.x+22,b.y-26,17); int so=splitok(run[i])&&dy==0&&H>560; ufit(b.x+48,b.y-20,15.5f,1,0xffffff,0,b.w-60-(so?50:0),aname(run[i])); if(so){ rrect(b.x+b.w-40,b.y-41,28,13,4,0xffffff); rrect(b.x+b.w-40,b.y-25,28,13,4,0xffffff); a_label(b.x+b.w-46,b.y-46,40,40,"Split screen"); if(tap(b.x+b.w-54,b.y-50,56,48)){ spPick=run[i]; rcT=0; rc=0; dwT=1; qry[0]=0; dwS.y=0; click(); ALPHA=a; return; } }
    if(tap(b.x,b.y-46,b.w,b.h+46)){ int id=run[i]; ALPHA=a; open_app(id,b); rcT=0; return; } }
  ALPHA=a*rc; if(!nrun) text(180,H*.46f,17,0,0xffffff,1,"No recent apps"); else if(button(110,H-92,140,46,"Close all",0)){ while(nrun) kill_app(run[0]); rcT=0; }
  ALPHA=a; if(ion&&In.tap){ In.tap=0; rcT=0; dirty=1; }
}

/* ---------- lock screen and PIN ---------- */
static u32 pinhash(const char *p){ u32 h=sv.pins^2166136261u; for(int r=0;r<4000;r++) for(const char *q=p;*q;q++){ h^=(u8)*q+r; h*=16777619u; h^=h>>13; } return h; }
static void pin_change(void){ pinA=.01f; pinSt=sv.pinlen?2:3; pinN=0; pinB[0]=0; dirty=1; }
static void nt_groups(int lk); typedef struct { int k,i,n,key; } Gc; static Gc gcL[60]; static int ngc; static int nt_card(Gc *g,float x0,float y,float w); static void nt_open(Gc *g,Box f);
static int aSec;                                                       /* Android has its own PIN or pattern, which comes first */
static float lkBot; static int ckE,ckWant,fpS,fpBad,fpWant=-1; void hal_x(int op,int a,int b,const void *p,int n);
static void fp_run(int on){ (void)on;
#ifdef PHONEAPP
  if(on!=fpWant){ fpWant=on; h_java(270,on,0,""); }
#endif
}
static int sc_ok(int q){ return q==200?!!(caps&CAP_TORCH):q>0&&hasapp(q-1); } static int torch;
/* the two quick buttons at the bottom of the lock screen */
static void quickbtn(int k){ int q=sv.x.sc[k]; if(!sc_ok(q)) return; float x=k?W-52:52,y=H-60; int h=held(x-30,y-30,60,60),on=q==200&&torch; if(on) disc(x,y,h?28:26,0xffffff); else pane_x(x-26,y-26,52,52,26,0xffffff,0x3a3d46); if(q==200) qt_sym(4,x,y,28,on?0x14161b:0xffffff,on?0xffffff:0x3a3d46); else { Look l=look(q-1); sym(l.sym,x,y,.72f,0xffffff,0xffffff,0x3a3d46); } say_(x-26,y-26,52,52,q==200?tr("Torch"):aname(q-1)); }
/* small round signs under the clock */
static int lw_ok(int t){ if(t==1) return batt>=0; if(t==2) return sv.x.wx.has; if(t==3){ for(int i=0;i<sv.nal;i++) if(sv.al[i].on) return 1; return 0; } if(t==4){ for(int i=0;i<sv.ne;i++) if(sv.ev[i].day>=lt/86400) return 1; return 0; } if(t==5){ for(int i=0;i<sv.ntd;i++) if(!sv.td[i].done) return 1; return 0; } return 0; }
static void lw_draw(int t,float x,float y,u32 on){ float a=ALPHA; ALPHA=a*.20f; disc(x,y,29,on==0xffffff?0xffffff:0); ALPHA=a; char b[24]={0};
  if(t==1){ float v=clampf(batt,0,1); int n=(int)(v*40+.5f); for(int i=0;i<40;i++){ float p=-2.3f+4.6f*i/40,q=p+4.6f/40; ALPHA=a*(i<n?1:.3f); line(x+fsin(p)*23,y-fcos(p)*23,x+fsin(q)*23,y-fcos(q)*23,4,on); } ALPHA=a; cati(b,(int)(v*100+.5f)); utext(x,y+7,19,1,on,1,b); if(battCh) sym(Y_BOLT,x,y+20,.3f,on,on,0); return; }
  if(t==2){ wxsym(sv.x.wx.code,sv.x.wx.day,x,y-9,11); cati(b,sv.x.wx.t); cat(b,"°"); utext(x+1,y+17,16,1,on,1,b); return; }
  if(t==3){ int m=1<<30; for(int i=0;i<sv.nal;i++) if(sv.al[i].on){ int q=sv.al[i].h*60+sv.al[i].m,d=(q-(lt/60)%1440+1440)%1440; if(d<m) m=d; } int q=(m+(lt/60)%1440)%1440; clockstr(b,q*60); sym(Y_CLOCK,x,y-9,.42f,on,on,on==0xffffff?0x444444:0xffffff); utext(x,y+17,14,1,on,1,b); return; }
  if(t==4){ int bd=1<<30,k=-1; for(int i=0;i<sv.ne;i++) if(sv.ev[i].day>=lt/86400&&sv.ev[i].day<bd){ bd=sv.ev[i].day; k=i; } if(k<0) return; Date d=civil(bd); cati(b,d.d); utext(x,y+5,20,1,on,1,b); ufit(x,y+19,10.5f,1,on,1,46,sv.ev[k].t); return; }
  int n=0; for(int i=0;i<sv.ntd;i++) n+=!sv.td[i].done; ring(x,y-10,7,2,on); line(x-3,y-10,x-.6f,y-7.4f,2,on); line(x-.6f,y-7.4f,x+4,y-13,2,on); cati(b,n); utext(x,y+17,17,1,on,1,b); }
static void lock_face(float al){ float a=ALPHA; ALPHA=a*al; u32 on=won(1); float o=OY; int c=sv.clk; if(sv.x.lkpos&&!sv.x.y.clkh) OY+=fmx(0,fmn(H*.16f,H-(c==1?200:366)-190)); float h=lockclock(c,on,wbg(1)); int m=c==1||c==2; lkBot=h+OY-o; if(sv.x.lkmsg[0]){ ufit(m?180:31,h+(c==1?14:20),16,1,on,m,300,sv.x.lkmsg); lkBot+=34; } OY=o; int n=0,L[4]; for(int i=0;i<4;i++) if(sv.x.y.lw[i]&&lw_ok(sv.x.y.lw[i])) L[n++]=sv.x.y.lw[i]; if(n){ for(int i=0;i<n;i++) lw_draw(L[i],m?180+(i-(n-1)*.5f)*72:60+i*72.f,lkBot+36,on); lkBot+=74; }
  quickbtn(0); quickbtn(1); tfit(180,H-26,13.5f,1,on,1,300,sv.pinlen&&(fpS==1||fpS==2)&&al>.99f?fpS==2?"Not recognised, try again":"Touch the fingerprint reader":"Swipe up to open"); rrect(120,H-12,120,4.6f,2.3f,on); ALPHA=a; }
static int pinXn,grpX;
#include "now6.c"
static int lknt(void){ nt_groups(1); int m=(int)((H-100-nowh()-lkBot-6)/80),k=ngc<4?ngc:4; if(m<0) m=0; return k<m?k:m; }        /* the cards never cover the clock */
static void lock_draw(void){
  if(ion&&!unlocked&&lockA<.05f&&!ckE&&hold(ckbx-10,ckby-10,ckbw+20,ckbh+20,520)){ hal_vib(18); In.own=O_CARD; if(sv.pinlen){ ckWant=1; pinSt=1; pinN=0; pinA=.01f; pinApp=-1; } else ckE=1; return; }
  if(ion&&In.down&&In.moved&&!In.own&&!unlocked&&fab(In.y-In.sy)>=fab(In.x-In.sx)) In.own=O_LOCK;
  if(!unlocked&&lockA<.05f) for(int k=0;k<2;k++){ int q=sv.x.sc[k]-1; if(sc_ok(q+1)&&tap(k?W-90:14,H-96,76,74)){ click(); if(q==199){ torch=!torch; hal_torch(torch); return; } if(q==A_CAM&&sv.pinlen){ } if(sv.pinlen){ pinSt=1; pinN=0; pinA=.01f; pinApp=q; } else { unlocked=1; lockA=1; open_app(q,(Box){k?W-70:22,H-82,48,48}); return; } } }
  float o=OY,a=ALPHA; if(In.own==O_LOCK){ lockA=clampf((In.sy-In.y)/(H*.62f),0,1); if(In.rel&&(lockA>.16f||In.vy<-420)){ if(sv.pinlen){ pinSt=1; pinN=0; pinA=.01f; } else unlocked=1; } } else if(!pinSt||unlocked) ease(&lockA,unlocked,11); else ease(&lockA,0,11);
  if(sv.locknt&&lockA<.05f){ int k=lknt(); for(int i=0;i<k;i++){ Gc g=gcL[i]; float y=H-100-nowh()-(i+1)*80; int r=nt_card(&g,16,y,328); if(r==1){ int id=g.k?-1:nts[g.i].app; if(sv.pinlen){ pinSt=1; pinN=0; pinA=.01f; pinApp=id;
#ifdef PHONEAPP
          pinXn=g.k?xn[g.i].id:0;
#endif
        } else { unlocked=1; lockA=1; nt_open(&g,(Box){16,y,328,62}); } return; } if(r) return; } }
  if(lockA<.05f&&!unlocked&&nowbar()){ int id=nowk()==1?A_MUSIC:A_CLOCK; if(id==A_CLOCK) ckTab=nowk()==2?2:1; if(sv.pinlen){ pinSt=1; pinN=0; pinA=.01f; pinApp=id; } else { unlocked=1; lockA=1; open_app(id,(Box){56,H-166,248,48}); } return; }
  OY=o-lockA*260; float v=a*(1-smooth(lockA*1.7f)); if(v>.01f) lock_face(v); anim|=lockA<1; if(sv.locknt&&lockA<.05f&&ngc>lknt()){ char b[40]={0}; int m=lknt(); cat(b,m?"+":""); cati(b,ngc-m); if(!m){ cat(b," "); cat(b,tr("notifications")); } utext(180,H-106-nowh()-m*80,14,1,won(1),1,b); } OY=o; ALPHA=a;
}
static void h_xopen(int id){ (void)id;
#ifdef PHONEAPP
  h_java(224,id,0,"");
#endif
}
static void pin_ok(void){ unlocked=1; pinSt=0; pinN=0; pinB[0]=0; pinBad=0; fpBad=0; if(ckWant){ ckWant=0; ckE=1; } else if(pinXn){ h_xopen(pinXn); pinXn=0; } else if(pinApp>=0){ lockA=1; open_app(pinApp,(Box){20,H-190,320,62}); } pinApp=-1; tone(1,784,60); }
#ifdef PHONEAPP
/* what the fingerprint reader says: 0 listening, 1 the right finger, 2 a wrong one, 3 too many tries, 4 no reader or no finger saved, 5 the PIN is needed first */
static void fp_said(int k){ dirty=1; if(k==0) fpS=1; else if(k==1){ if(!unlocked&&sv.pinlen&&fpBad<5){ pin_ok(); fpS=0; fpWant=0; } } else if(k==2){ fpBad++; fpS=2; hal_vib(60); if(fpBad>=5) fpS=3; } else fpS=k; if(fpS>=3&&k==3) fpBad=5; }
#endif
static void pin_done(void){
  if(pinSt==1||pinSt==2){ if(pinhash(pinB)==sv.pinh){ pinBad=0; if(pinSt==1){ pin_ok(); fpS=0;
#ifdef PHONEAPP
        h_java(271,0,0,"");
#endif
      } else { pinSt=5; tone(1,784,60); } } else { pinBad++; pinShake=1; hal_vib(60); tone(1,160,160); if(pinBad>=5){ pinWait=now+30000; pinBad=3; } } }
  else if(pinSt==3){ memcpy(pinN1,pinB,8); pinSt=4; } else if(pinSt==4){ if(seq(pinN1,pinB)){ sv.pins=rnd(); sv.pinh=pinhash(pinB); sv.pinlen=pinN; pinSt=0; changed(); tone(1,784,60);
#ifdef PHONEAPP
    h_java(271,0,0,"");
#endif
  } else { pinSt=3; pinShake=1; hal_vib(60); } }
  pinN=0; pinB[0]=0;
}
/* the keypad; also used by the welcome screen. returns 1 when a digit row is complete */
static void cc_back(float al);
static void pinpad(float y,u32 fg,u32 key,u32 dot,int len){
  ease(&pinShake,0,7); float sx=pinShake>0?fsin(pinShake*40)*pinShake*12:0; for(int i=0;i<len;i++){ float x=180+(i-(len-1)*.5f)*26+sx; if(i<pinN) disc(x,y,7,dot); else ring(x,y,6,2,fg); }
  y+=34; for(int i=0;i<12;i++){ if(i==9) continue; float x=180+(i%3-1)*88,yy=y+38+(i/3)*78; int h=held(x-40,yy-38,80,76); if(i==11){ if(h) disc(x,yy,33,key); line(x-11,yy,x-5,yy-7,2.4f,fg); line(x-11,yy,x-5,yy+7,2.4f,fg); line(x-5,yy-7,x+10,yy-7,2.4f,fg); line(x-5,yy+7,x+10,yy+7,2.4f,fg); line(x+10,yy-7,x+10,yy+7,2.4f,fg); cross(x+2.5f,yy,2.8f,2.4f,fg); }
    else { if(glassOn&&!h) pane_x(x-35,yy-35,70,70,35,fg,key); else disc(x,yy,35,h?mix(key,fg,.35f):key); char b[2]={(char)(i==10?'0':'1'+i),0}; utext(x,yy+9.5f,27,1,fg,1,b); } if(tap(x-42,yy-38,84,76)){ if(i==11){ if(pinN) pinB[--pinN]=0; } else if(pinN<len&&(int)(now-pinWait)>=0){ pinB[pinN++]=i==10?'0':'1'+i; pinB[pinN]=0; } click(); } }
}
static char ersB[16];
static void erase_all(void){ defaults(); disk_format(); dchanged(); theme(); wallDirty=1; changed(); layout_fix(); while(nrun) kill_app(run[0]); pinSt=0; pinBad=0; nnt=0; blur(); setup_start(); }
static void h112(void){
#ifdef PHONEAPP
  h_java(272,0,0,"");
#endif
}
static void pin_draw(void){
  ease(&pinA,pinSt!=0,16); if(pinA<=0) return; a_cover(pinA); float a=ALPHA; ALPHA=a*pinA;
  if(pinSt==6){ rect(0,0,W,H,cBg); tfit(180,96,24,1,cFg,1,312,"Erase everything?"); tfit(180,126,15,0,cSub,1,320,"All notes, files and settings will be gone."); tfit(180,148,15,0,cSub,1,320,"To confirm, type this word:"); text(180,184,24,1,cAcc,1,"ERASE"); field(200,"ERASE",ersB,15); const char *p=ersB,*q=tr("ERASE"); int ok=1; while(*p&&*q) if(fold1(utf8(&p))!=fold1(utf8(&q))){ ok=0; break; } ok=ok&&!*p&&!*q; if(button(20,268,154,48,"Cancel",0)){ pinSt=1; pinN=0; blur(); } if(button(186,268,154,48,"Erase",ok)&&ok){ erase_all(); ALPHA=a; return; } if(kbA>0||fBuf) keyboard(); ALPHA=a; return; }
  int lk=!unlocked&&pinSt<=1; u32 bg=lk?wbg(1):cBg,fg=lk?won(1):cFg,key=mix(bg,fg,.14f); if(lk){ fg=0xffffff; key=0x5a5e69; cc_back(1); } else rect(0,0,W,H,cBg);
  float y=fmx(74,(H-530)*.5f+44); static const char *T[6]={"","Enter your PIN","Enter your current PIN","New PIN, 4 digits","Repeat the new PIN","PIN"}; tfit(180,y,22,1,fg,1,320,T[pinSt>5?0:pinSt]); if(lk&&(int)(pinWait-now)<=0&&!sv.x.y.fpoff&&fpS) tfit(180,y+28,14.5f,0,fg,1,320,fpS==1?"or touch the fingerprint reader":fpS==2?"Fingerprint not recognised":fpS==3?"Too many wrong fingers. Enter the PIN":fpS==5?"After a restart the PIN is needed once":"");
  if(caps&CAP_PHONE&&lk){ tfit(180,H-14,14.5f,1,fg,1,200,"Emergency call"); if(tap(80,H-34,200,30)){ h112(); click(); } }
  if(pinSt==5){ if(button(60,H*.4f,240,52,"Change PIN",1)){ pinSt=3; } if(button(60,H*.4f+66,240,52,"Remove PIN",0)){ sv.pinlen=0; pinSt=0; changed(); } }
  else { int w=(int)(pinWait-now); if(w>0){ char b[60]={0}; cat(b,tr("Try again in")); cat(b," "); cati(b,w/1000+1); cat(b," s"); utext(180,y+28,15,0,fg,1,b); anim=1; } pinpad(y+58,fg,key,lk?fg:cAcc,pinSt<=2&&sv.pinlen?sv.pinlen:4); if(pinSt&&pinN==(pinSt<=2&&sv.pinlen?sv.pinlen:4)&&ion){ static u32 t; static int arm; if(!arm){ arm=1; t=now; } anim=1; if(now-t>120){ arm=0; pin_done(); } } }
  float by=fmn(H-50,y+58+34+4*78+24); if(pinSt==1&&pinBad>=3){ if(tap(60,by-24,240,40)){ pinSt=6; memset(ersB,0,16); focus(ersB,15,1); click(); } text(180,by,14.5f,1,fg,1,"Forgot PIN?"); } else { text(180,by,16,1,fg,1,"Cancel"); if(tap(90,by-24,180,40)){ pinSt=0; pinApp=-1; pinXn=0; click(); } }
  ALPHA=a;
}
static void lock_now(void){ edm=0; grpX=-1000; epT=0; ckE=0; ckWant=0; if(app>=0){ app_leave(); app=-1; apSt=0; } unlocked=0; lockA=0; qsT=0; qs=0; dwT=0; dw=0; rcT=0; rc=0; fo=-1; mn.on=0; hd.on=0; renA=-1; sheetT=0; sheet=0; blur(); dirty=1; }

static void h_stats(void){
#ifdef PHONEAPP
  h_java(292,0,0,"");
#endif
}
#include "panel7.c"
static void qs_draw(void){ a_cover(qs); if(qsM) nc_draw(); else cc_draw(); }

/* ---------- power menu ---------- */
static void restart(void){ if(saveAt){ hal_save(0,&sv,sizeof sv); saveAt=0; } if(diskAt){ disk_put(); diskAt=0; } }
static void power_draw(void){
  ease(&pm,pmT,16); if(pm<=0) return; float a=ALPHA; ALPHA=a*.55f*pm; rect(0,0,W,H,0); ALPHA=a*pm; static const char *L[4]={"Power off","Restart","Lock","Screenshot"}; static const u8 Q[4]={7,13,6,9}; static const u32 C[4]={0xe5404f,0x3ccf7a,0x4f8dff,0x8d97a6}; int n=NAPPS>8?4:3; float h=n*66.f+12,y0=(H-h)/2+(1-pm)*24; panel(50,y0,260,h,34,cCard);
  for(int i=0;i<n;i++){ float y=y0+6+i*66; if(held(56,y,248,66)){ rrect(58,y+3,244,60,24,cSoft); } chip(88,y+33,20,C[i]); qt_sym(Q[i],88,y+33,24,0xffffff,C[i]); tfit(124,y+39,17.5f,0,i?cFg:0xe5404f,0,170,L[i]); if(i<n-1){ float b=ALPHA; ALPHA=b*.5f; rect(124,y+65.7f,166,.6f,mix(cCard,cSub,.45f)); ALPHA=b; }
    if(tap(56,y,248,66)){ click(); pmT=0; if(i==0){ offSt=1; } else if(i==1){ offSt=2; } else if(i==2) lock_now(); else shot=1; } }
  if(ion&&In.tap){ In.tap=0; pmT=0; dirty=1; } ALPHA=a;
}

/* ---------- alarm screen ---------- */
static void ring_draw(void){ a_cover(1);
  blit(&wal[1],0,0,W,H,0); ALPHA=.45f; rect(0,0,W,H,0); ALPHA=1; char b[24]; clockstr(b,lt%86400); utext(180,H*.27f,92,1,0xffffff,1,b); float p=sv.x.rm?0:fsin(now%1200/1200.f*6.2831f)*.5f+.5f; chip(180,H*.27f+74,24+p*2,0xff9f2e); sym(Y_CLOCK,180,H*.27f+74,.86f,0xffffff,0xffffff,0xff9f2e); ufit(180,H*.27f+132,22,1,0xffffff,1,300,ringL[0]?ringL:tr("Alarm"));
  float y=H-176; panel(30,y,300,62,31,0xff9f2e); tfit(180,y+38,19,1,glassOn?cFg:0x2b1600,1,260,"Snooze 10 minutes"); if(tap(30,y,300,62)){ snoozeAt=lt+600; ringOn=0; alarmN=0; click(); } panel(30,y+76,300,62,31,0x3a3d46); tfit(180,y+114,19,1,glassOn?cFg:0xffffff,1,260,"Stop"); if(tap(30,y+76,300,62)){ ringOn=0; alarmN=0; click(); } anim=1;
}

/* DottiOS's own sign: a letter D made of one ribbon that folds over itself, on a smooth square */
static void logo(float x,float y,float k,float t){ if(t<=0) return; t=clampf(t,0,1); float q=smooth(t),r=46*k*(.86f+.14f*q),a=ALPHA; ALPHA=a*q; shape2(0,x,y,r,0x6f8dff,0x3320c4); u32 w=0xffffff; float u=r/46,th=10.5f*u,x0=x-15*u,y0=y-22*u,y1=y+22*u; line(x0,y0,x0,y1,th,0xbfd0ff);
  float R_=22*u,cx=x0+1.5f*u; for(int i=0;i<24;i++){ float p=i/24.f,p2=(i+1)/24.f; if(p2>t*1.25f) break; float b=-1.5708f+p*3.14159f,c=-1.5708f+p2*3.14159f; line(cx+fcos(b)*R_*1.25f,y+fsin(b)*R_,cx+fcos(c)*R_*1.25f,y+fsin(c)*R_,th,mix(w,0xff9ec4,p)); } ALPHA=a; }
static int bright_(void){ return (int)((caps&(CAP_LIGHT|CAP_PHONE)?1:sv.bright)*256); }
#ifdef PHONEAPP
#define FXGL glOK
static int a_glass_on(void);
#else
#define FXGL 0
static int a_glass_on(void){ return 0; }
#endif
static int warmOn; static void filter(void){ if(FXGL) return;
  static const u8 WG[3][2]={{225,165},{238,205},{205,115}}; const u8 *q_=WG[sv.x.nlS%3]; int m=bright_(),wm=warmOn,g=wm?m*q_[0]/256:m,b=wm?m*q_[1]/256:m; if(m>=255&&!wm) return; for(int i=0;i<nR;i++) for(int y=dR[i].y0;y<dR[i].y1;y++){ u32 *p=scr.px+y*scr.w+dR[i].x0; for(int n=dR[i].x1-dR[i].x0;n-->0;p++){ u32 c=*p; *p=((((c>>16)&255)*m>>8)<<16)|((((c>>8)&255)*g>>8)<<8)|((c&255)*b>>8); } }
}

/* ---------- events from the hardware ---------- */
typedef struct { int t; float x,y; } Ev; static Ev eq[256]; static volatile u32 eh,et;
static int kq[64]; static volatile u32 kh,kt_; static volatile int hwk; static int scrOff;
void os_touch(int t,float x,float y){ if(eh-et>=255) return; eq[eh&255]=(Ev){t,x/S,y/S}; eh++; }
void os_key(int c){ if(kh-kt_<63){ kq[kh&63]=c; kh++; } }
void os_battery(float level,int charging){ if(level!=batt||charging!=battCh){ batt=level; battCh=charging; dirty=1; } }
/* phone buttons. 1 power tapped, 2 power held, 3 volume up, 4 volume down */
void os_button(int k){ hwk=k; lastBtn=k; }
/* ---------- the clock's own editor: a frame with a handle, as large as half the screen ---------- */
static void ck_edit(void){ a_cover(1);
  blit(&wal[1],0,0,W,H,0); u32 on=won(1); int o_=ion; float h=lockclock(sv.clk,on,wbg(1)); static float sy,sh; static int gr; int nf=sv.clk<2&&NFONT>2,nm_=sv.clk<2&&!sv.x.y.clkfn; float x1=ckbx+ckbw,y1=ckby+ckbh,py=H-8-(102+nf*52+nm_*104+18+42+20); (void)h;
  if(ion&&press(x1-26,y1-26,56,56)){ In.own=O_SLIDER; gr=1; sy=In.y; sh=ckhNow(); if(!sv.x.y.clkh&&sv.clk>1) sh=sv.clk==2?224:sv.clk==3?170:250; } else if(ion&&press(ckbx,ckby,ckbw,ckbh)){ In.own=O_SLIDER; gr=2; sy=In.y; sh=sv.x.y.clky; }
  if(ion&&In.own==O_SLIDER&&gr){ if(gr==1) sv.x.y.clkh=(short)clampf(sh+In.y-sy,40,H/2); else sv.x.y.clky=(short)clampf(sh+In.y-sy,-24,H*.30f); if(In.rel){ gr=0; changed(); } dirty=1; }
  float a=ALPHA; ALPHA=a*.9f; for(int k=0;k<4;k++){ float w=k<2?ckbw+16:2.4f,hh=k<2?2.4f:ckbh+16; rrect(k==3?x1+8:ckbx-8,k==1?y1+8:ckby-8,w,hh,1.2f,on); } ALPHA=a; disc(x1+8,y1+8,13,cAcc); line(x1+4,y1+4,x1+12,y1+12,2.4f,cOn); line(x1+12,y1+6,x1+12,y1+12,2.4f,cOn); line(x1+6,y1+12,x1+12,y1+12,2.4f,cOn);
  panel(8,py,344,H-py-8,34,cBg); tfit(24,py+30,16,1,cFg,0,200,"Clock"); if(button(236,py+10,100,36,"Done",1)){ ckE=0; changed(); return; }
  for(int i=0;i<NCLK;i++){ float x=20+i*65; int s_=sv.clk==i; rrect(x,py+56,60,38,16,s_?cAcc:cSoft); tfit(x+30,py+80,13,1,s_?cOn:cFg,1,54,CKN[i]); if(tap(x,py+56,60,38)){ sv.clk=i; sv.x.y.clkh=0; changed(); click(); } }
  static const char *M[2]={"Solid","Glass"},*T[4]={"Normal","Thin","Bold","Heavy"}; int q; float y=py+102; if(nf){ q=seg(y,5,CKF,ckf_at()); if(q>=0){ ckf_set(q); changed(); } y+=52; } if(nm_){ q=seg(y,2,M,sv.x.y.clkg); if(q>=0){ sv.x.y.clkg=q; changed(); } y+=52; q=seg(y,4,T,sv.x.y.clkf&3); if(q>=0){ sv.x.y.clkf=q; changed(); } y+=52; } y+=18;
  u32 C[6]={on,accent_raw(),0xffd23f,0xff8f76,0x86dba9,0x7fb2ff}; for(int i=0;i<6;i++){ float x=52+i*51; int cur=i==0?0:i==1?1:(int)(C[i]|0x1000000); disc(x,y,15,C[i]); ring(x,y,15.5f,1,cSub); if(sv.clkcol==cur) ring(x,y,19,2.6f,cFg); if(tap(x-25,y-22,50,44)){ sv.clkcol=cur; changed(); click(); } } y+=42;
  tfit(24,y,13,0,cSub,0,220,"Drag the corner or the clock"); if(button(250,y-18,86,30,"Reset",0)){ sv.x.y.clkh=sv.x.y.clky=0; sv.x.y.clkf=sv.x.y.clkg=sv.x.y.clkfn=0; changed(); } ion=o_;
}
static void events(void){
  static u32 pm_; static float lx,ly;
  while(et!=eh){ Ev e=eq[et&255]; et++; dirty=1; lastTouch=now;
    if(e.t==0){ In.down=1; In.moved=0; In.tap=In.rel=0; In.press=1; In.own=0; In.x=In.sx=In.px=lx=e.x; In.y=In.sy=In.py=ly=e.y; In.vx=In.vy=0; In.t0=pm_=now; return; }
    if(!In.down) continue;
    if(e.t==1){ In.x=e.x; In.y=e.y; if(fab(e.x-In.sx)>9||fab(e.y-In.sy)>9) In.moved=1; if(In.own==O_PAINT) paint_to(e.x,e.y,0);
      if(now!=pm_){ float k=1000.f/(now-pm_); In.vx=In.vx*.4f+(e.x-lx)*k*.6f; In.vy=In.vy*.4f+(e.y-ly)*k*.6f; lx=e.x;ly=e.y;pm_=now; } }
    if(e.t==2){ In.rel=1; In.tap=!In.moved&&!In.own&&now-In.t0<700; if(now-pm_>90) In.vx=In.vy=0; return; }
  }
}
/* ---------- the three buttons, for people who do not like gestures ---------- */
static void access_page(void); static int redraw_;
static int navat(float x){ return x<120?0:x<240?1:2; }
static void navbar(void){
  if(!sv.x.nav) return; OX=OY=0; ALPHA=1; u32 bt=now-bt0; int dark=offSt==3||scrOff; u32 bg=dark?0:bt<1500?0x08090b:setupOn&&stp0()?WV[0].s[4].b:cBg; rect(0,H,W,60,bg); if(dark||setupOn||bt<1500) return; float y=H+22; int p=In.own==O_NAV&&In.down?navat(In.sx):-1;
  if(p>=0) rrect(30+p*110,y-17,80,34,17,cSoft); line(76,y-8,66,y,3.2f,cFg); line(66,y,76,y+8,3.2f,cFg); disc(180,y,9.5f,cFg); ring(290,y,8,3.2f,cFg);
}
static void nav_do(int k,int over){
  click(); dirty=1; if(over){ if(k==0||qsT){ if(qsT&&ccAdd) ccAdd=0; else if(qsT&&ccE) ccE=0; else if(qsT) qsT=0; else if(pmT) pmT=0; else if(pinSt){ if(pinSt!=1||1){ pinSt=0; pinApp=-1; blur(); } } } if(k==0||!unlocked) return; } if(!unlocked) return;
  if(k==1){ blur(); if(rcT) rcT=0; if(renA>=0) renA=-1; sheetT=0; fo=-1; mn.on=0; if(app>=0&&apSt==2) close_app(); else if(dwT) dwT=0; else pageT=0; return; }
  if(k==2){ if(rcT){ rcT=0; return; } blur(); dwT=0; sheetT=0; fo=-1; renA=-1; mn.on=0; if(app>=0&&apSt==2){ app_leave(); R=(Box){0,0,W,H}; apSt=5; } rcT=1; rcX=rcG=0; return; }
  if(rcT){ rcT=0; return; } if(renA>=0){ blur(); return; } if(fBuf&&fBuf!=qry){ blur(); return; } if(app>=0&&apSt==2){ if(pk.on){ pk.on=0; return; } if(dlg.on||ask.on||shm.on){ dlg.on=ask.on=shm.on=0; blur(); return; } if(app==A_CLOCK&&alOpen>=0){ alOpen=-1; return; } if(app==A_TODO&&tOpen>=0){ if(!sv.td[tOpen].t[0]) td_del(tOpen); tOpen=-1; return; } navB=1; return; }
  if(dwT){ dwT=0; blur(); } else if(sheetT) sheetT=0; else if(fo>=0){ blur(); fo=-1; } else if(mn.on) mn.on=0; else if(edm) edm=0; else pageT=0;
}
#ifdef VERIFY
static u32 vb[SMAX]; void hal_log(const char *s);
static void verify(void){ if(recFull){ hal_log("overflow"); return; } if(warmOn||bright_()<255) return; Surf v={vb,scr.w,scr.h}; replay(&v,0,0,scr.w,scr.h); int bad=0; for(int i=0;i<scr.w*scr.h;i++) { u32 a=vb[i],b=scr.px[i]; for(int k=0;k<24;k+=8){ int d=(int)(a>>k&255)-(int)(b>>k&255); if(d>6||d<-6){ bad++; break; } } } if(bad){ char b[60]="MISMATCH "; cati(b,bad); cat(b," app "); cati(b,app); cat(b," st "); cati(b,apSt); hal_log(b); } }
#else
#define verify()
#endif
static int endframe(void){ navbar(); rows_end(); int ch=rec_end(); verify(); if(ch) filter(); if(In.rel){ In.down=0; In.own=0; anim=1; } if(In.down&&In.own==0) anim=1; In.px=In.x; In.py=In.y; In.press=In.tap=In.rel=0; if(et!=eh) anim=1; return ch>0; }

int os_frame(u32 ms,int local){
  dt=ms-now; now=ms; lt=local; for(int i=0;i<14;i++) if(nts[i].a[0]&&!nts[i].t) nts[i].t=lt; fdt=fmn(dt*.001f,.05f); events(); tBudget=1;
  { static float vx,vy; float k=sv.x.y.gset[5]?(sv.x.y.gset[5]-1)/100.f:.6f; if(sv.x.rm) k=0; if(In.press){ gsid=-2; gsx=In.x; gsy=In.y; } float tx=0,ty=0; if(In.down&&k>0){ tx=clampf((In.x-In.sx)*.09f,-14,14)*k; ty=clampf((In.y-In.sy)*.09f,-14,14)*k; } if(glassOn&&(fab(tx-gspx)+fab(ty-gspy)+fab(vx)+fab(vy)>.15f)){ vx+=((tx-gspx)*300-vx*20)*fdt; vy+=((ty-gspy)*300-vy*20)*fdt; gspx+=vx*fdt; gspy+=vy*fdt; dirty=1; } else { gspx=tx; gspy=ty; vx=vy=0; if(!In.down) gsid=-1; } }      /* a pulled piece of glass stretches and swings back */
  while(kt_!=kh){ int c=kq[kt_&63]; kt_++; dirty=1; lastTouch=now; if(fBuf){ if(c=='\n'&&fBuf==qry) goKey=1; else typecp(c); } else if(app==A_CALC&&apSt==2){ if(c=='\n') ckey('='); else if(c==8) ckey('<'); else if(c==',') ckey('.'); else if((c>='0'&&c<='9')||isop(c)||c=='.'||c=='%'||c=='=') ckey(c); else if(c=='('||c==')') ckey('b'); } else if(pinSt&&c>='0'&&c<='9'&&pinN<4){ pinB[pinN++]=c; pinB[pinN]=0; } else if(pinSt&&c==8&&pinN) pinB[--pinN]=0; }
  if(hwk){ int k=hwk; hwk=0; dirty=1; lastTouch=now; if(k==1){ if(scrOff) scrOff=0; else { if(!setupOn) lock_now(); scrOff=1; } } else if(k==2){ scrOff=0; pmT=1; } else if(k==5||k==6){ redraw_=3; if(!setupOn&&unlocked) nav_do(k==6,pinSt||qs>0||pmT||rcT); } else { sv.sound=k==3; changed(); } if(caps&CAP_LIGHT) hal_light(scrOff?-1:(int)(sv.bright*100)); }
  /* something outside asks for an app (a shared text, a phone number, a notification). The lock screen comes first, and the PIN when there is one */
  if(nextApp>=0&&!setupOn&&!unlocked){ int a=nextApp; nextApp=-1; dirty=1; if(sv.pinlen){ pinSt=1; pinN=0; pinA=.01f; pinApp=a; } else { unlocked=1; lockA=1; open_app(a,(Box){W/2-60,H/2-120,120,240}); } }
  if(nextApp>=0&&spA>=0&&apSt==2&&splitok(nextApp)){ int a=nextApp; nextApp=-1; if(a==spA) spFo=0; else if(a==app) spFo=1; else { int *q=spFo?&app:&spA; app_left(*q); *q=a; run_front(a); } blur(); dirty=1; }
  if(nextApp>=0&&!setupOn){ int a=nextApp; nextApp=-1; open_app(a,(Box){W/2-60,H/2-120,120,240}); } if(offReq){ offSt=offReq; offReq=0; }
  if(restored){ restored=0; while(nrun) kill_app(run[0]); if(sv.lang<0||sv.lang>2) sv.lang=0; if(sv.clk<0||sv.clk>=NCLK) sv.clk=0; sv.bright=clampf(sv.bright,.25f,1); if(sv.x.nth<0||sv.x.nth>6) sv.x.nth=0; sv.x.v=4; relook(); dchanged(); page=pageT=0; notify(A_SET,tr("Backup restored"),tr("Everything is back"),0); }
  if(caps&CAP_LIGHT&&!scrOff){ static const u32 NT[4]={60000,30000,300000,0}; static int dim_; u32 id=now-lastTouch,lim=!unlocked&&!setupOn?15000:NT[sv.nap&3]; int busy=!lim||ringOn||tmRun||rcOn||bPlay||In.down||md.st==2||gSlide; int d=!busy&&id>lim-6000; if(d!=dim_){ dim_=d; hal_light(d?8:(int)(sv.bright*100)); } if(!busy&&id>lim){ dim_=0; if(!setupOn) lock_now(); scrOff=1; dirty=1; hal_light(-1); } }
  beat_tick(); clock_tick(); apps_tick();
  if(alarmN&&(int)(now-alarmAt)>=0){ tone(1,alarmN&1?880:1174.7f,180); hal_vib(120); alarmN--; alarmAt=now+(alarmN&1?220:620); if(ringOn&&alarmN==0) alarmN=12; dirty=1; }
  if(saveAt&&(int)(now-saveAt)>=0){ hal_save(0,&sv,sizeof sv); saveAt=0; if(caps&CAP_LIGHT&&!scrOff) hal_light((int)(sv.bright*100)); }
  if(diskAt&&(int)(now-diskAt)>=0){ disk_put(); diskAt=0; }
  int sec=lt!=lastSec; if(sec){ if(lt/60!=lastSec/60){ dirty=1; if(sv.mode==2&&autodark()!=sv.dark){ theme(); wallDirty=1; } minute_tick(); } else if(tmRun||rcOn||CALLING||(app>=0&&apSt==2&&(app==A_CLOCK||app==A_SET||app==A_TASKS))) dirty=1; } lastSec=lt;
  if(unlocked&&!setupOn&&!ringOn&&sv.autolock&&!(aSec&&!sv.pinlen)&&now-lastTouch>(sv.autolock==1?60000u:300000u)&&!tmRun&&!rcOn&&!bPlay&&md.st!=2&&!gSlide) lock_now();
  if(scrOff){ if(ringOn||(In.down&&!(caps&CAP_LIGHT))){ scrOff=0; if(caps&CAP_LIGHT) hal_light((int)(sv.bright*100)); } else { if(!dirty) return 0; dirty=0; target(&scr); OX=OY=0; ALPHA=1; rect(0,0,W,H,0); allDirty=1; nR=1; dR[0]=(IR){0,0,scr.w,scr.h}; In.press=In.tap=0; if(In.rel) In.down=In.rel=0; return 1; } }
  if(redraw_){ redraw_--; anim=1; }                       /* a page that closed on Back is drawn again without it */
  if(!dirty&&!anim) return 0;
#ifdef PHONEAPP
  natx=natp=nabuf=0;
#endif
  dirty=anim=0; frames++; rows_begin(); glApp=app*100+sPg; warmOn=warmNow(); target(&scr); OX=OY=0; ALPHA=1; ion=1; if(wallDirty) wallpaper_cache(); glassOn=a_glass_on(); rec_begin(&scr,(u32)bright_()*8+(warmOn?1+sv.x.nlS%3:0));
  u32 bt=now-bt0; u32 bbg=0x08090b;
  if(offSt){ ease(&offA,1,8); if(offA>=1){ if(offSt==2){ restart(); if(!hal_power(1)){ offSt=0; offA=0; bt0=now; nrun=0; memset(thApp,0,sizeof thApp); lock_now(); page=pageT=0; dirty=1; } } else if(offSt==1){ restart(); hal_power(0); offSt=3; } }
    if(offSt==3){ rect(0,0,W,H,0); disc(180,H*.5f,4,0x2c2c2c); text(180,H*.5f+40,14,0,0x565656,1,"Tap to turn on"); if(In.tap){ offSt=0; offA=0; bt0=now; nrun=0; memset(thApp,0,sizeof thApp); lock_now(); page=pageT=0; } anim=1; return endframe(); } }
  if(bt<1500){ rect(0,0,W,H,bbg); logo(180,H*.45f,1.1f,bt/1100.f); anim=1; return endframe(); }
  if(setupOn){ setup_draw(); if(bt<1900){ ALPHA=1-(bt-1500)/400.f; rect(0,0,W,H,bbg); logo(180,H*.45f,1.1f,1); ALPHA=1; anim=1; } return endframe(); }

  if(caps&CAP_LOCKED&&!sv.x.askd&&unlocked&&!ringOn){ access_page(); return endframe(); }

  /* which layer gets the touches: the topmost one that is open */
  enum { L_BASE, L_MENU, L_FOLD, L_SHEET, L_REN, L_DRAW, L_REC, L_PIN, L_EDGE, L_QS, L_POWER, L_CK, L_RING }; 
  int top=ringOn?L_RING:ckE?L_CK:pmT||pm>.01f?L_POWER:qsT||qs>0?L_QS:pinSt?L_PIN:epT||epA>.02f?L_EDGE:rcT?L_REC:dwT?L_DRAW:renA>=0?L_REN:sheetT?L_SHEET:fo>=0?L_FOLD:mn.on&&!(In.down&&(int)(mn.t-In.t0)>=0)?L_MENU:L_BASE;   /* the press that opened the menu can still turn into a drag */
  /* gestures that belong to the system come before the apps */
  int bshow=bannerT&&now-bannerT<4200&&nnt&&!ringOn&&qs<=0; if(bannerT&&now-bannerT>=4200&&!alarmN) bannerT=0; if(alarmN&&!ringOn&&bannerT) bshow=1; ease(&ban,bshow,14); if(bshow) anim=1;
  if(ban>.5f&&In.press&&In.sy<104&&nnt&&top!=L_RING){ int id=nts[0].app; alarmN=0; bannerT=0; In.press=0; In.own=O_SWIPE; if(unlocked&&id>=0){ ntdel(0); if(id==A_CAL){ cSel=lt/86400; cM=0; } open_app(id,(Box){16,30,328,66}); } }
  int busyT=app==A_HELP&&apSt==2&&ckT; if(!busyT&&!(edm&&app<0&&unlocked)&&In.press&&qs<=0&&In.sy<30&&(unlocked||!sv.pinlen)&&top<L_PIN&&!pk.on){ In.own=O_QS; In.press=0; }
  if(sv.x.y.p[1]&&In.press&&!In.own&&unlocked&&top==L_BASE&&In.sx>W-16&&In.sy>H*.34f-14&&In.sy<H*.34f+98){ In.own=O_EDGE; In.press=0; }
  if(sv.x.nav&&In.press&&In.sy>=H&&top<L_RING){ In.own=O_NAV; In.press=0; }
  if(In.own==O_NAV&&In.rel&&In.y>=H-20&&navat(In.x)==navat(In.sx)) nav_do(navat(In.x),top>=L_PIN);
  if(!sv.x.nav&&!busyT&&In.press&&top<L_REC&&unlocked&&In.sy>H-26){ In.own=O_HOMEBAR; In.press=0; hbRc=0; }
  if(In.press&&fBuf&&(top<=L_PIN||(top==L_QS&&xrId))&&In.sy>=kbTop()&&!In.own){ In.own=O_KB; kKey=-1; In.press=0; }
  if(In.own==O_QS){ static float q0; static int on; if(!on){ q0=qsT; on=1; mn.on=0; if(!qsT&&qs<.02f){ qsM=In.sx<W*.62f; h_stats(); ccE=ccAdd=0; grpX=-1000; } } qs=clampf(q0+(In.y-In.sy)/(qsM?H*.8f:330),0,1); if(In.rel){ on=0; qsT=In.vy>250?1:In.vy<-250?0:qs>.45f; if(!In.moved){ qsT=q0>.5f; if(!qsT&&In.sx<callW) call_back(); } } } else { ease(&qs,qsT,15); if(!qsT&&xrId){ xrId=0; blur(); } }
  if(In.own==O_HOMEBAR&&In.rel&&!In.moved&&apSt!=4){ In.own=0; In.tap=1; }          /* only a tap: it belongs to whatever lies under the finger, it does not close the app */
  if(In.own==O_HOMEBAR){ float d=fmx(0,In.sy-In.y); static u32 still; if(fab(In.vy)>140||d<70) still=now; else if(now-still>170&&!hbRc){ hbRc=1; hal_vib(14); } if(now!=In.t0){ In.vy*=fexp_neg(fdt*14); } anim=1;
    if(app>=0&&(apSt==2||apSt==1)&&In.moved&&d>4){ app_leave(); apSt=4; }
    if(apSt==4){ float k=1-fmn(d/H,.8f)*.8f; Box b={(W-W*k)/2+(In.x-In.sx)*.55f,(H-H*k)-d*.5f,W*k,H*k}; if(hbRc){ rcX=rcG=0; Box c=cardbox(0); float q=1-fexp_neg(16*fdt*AK); R.x+=(c.x-R.x)*q; R.y+=(c.y-R.y)*q; R.w+=(c.w-R.w)*q; R.h+=(c.h-R.h)*q; } else { float q=1-fexp_neg(40*fdt*AK); R.x+=(b.x-R.x)*q; R.y+=(b.y-R.y)*q; R.w+=(b.w-R.w)*q; R.h+=(b.h-R.h)*q; } }
    if(In.rel){ if(app>=0&&apSt==4){ if(hbRc){ rcT=1; rcX=rcG=0; apSt=5; } else if(d>64||In.vy<-300) apSt=3; else apSt=1; } else if(app>=0&&apSt==2) close_app(); else if(dwT){ dwT=0; blur(); } else if(hbRc){ rcT=1; rcX=rcG=0; } else if(d>50&&pageT>=npage) pageT=0; else if(d>50){ dwT=1; qry[0]=0; dwS.y=0; } else { pageT=0; } } }
  static int lastSt; static float aq; static Box aR; static int aZ; if(apSt!=lastSt){ if(apSt==1){ aZ=lastSt==4; aq=0; aR=(Box){0,0,W,H}; } else if(apSt==3){ aZ=0; aq=1; aR=R; } lastSt=apSt; } int aSty=sv.x.astyle&&!aZ;
  int L=top;
  if(ccAsk){ ccAsk=0; qsT=1; qsM=0; ccE=1; ccAdd=0; } if(L==L_BASE&&!unlocked) mn.on=0;
  if(app>=0&&apSt==2){ ion=L==L_BASE; if(spA>=0) split_draw(); else run_app(1); if(app>=0) if(!sv.x.nav) rrect(128,H-12,104,4.6f,2.3f,app==A_TERM&&kbA<.5f?0x9fb3aa:mix(kbA>.5f?mix(cBg,cFg,.07f):cBg,cFg,.75f)); }
  else {
    int lk=lockA<1; blit(&wal[lk&&lockA<.5f],0,0,W,H,0); if(lk&&lockA>0&&lockA<1&&(sv.wallH!=sv.wallL||sv.wallH<0)){ blit(&wal[1],0,0,W,H,0); ALPHA=smooth(lockA*1.4f-.2f); blit(&wal[0],0,0,W,H,0); ALPHA=1; }
    float p=app>=0?clampf((R.w-58)/(W-58),0,1):0;
    if(lockA>0){ ALPHA=smooth(lockA*1.6f-.5f)*(1-.94f*rc); ion=L==L_BASE&&unlocked&&lockA>.8f&&(app<0||apSt==3); if(ALPHA>0) home_draw(); ALPHA=1; dragtick(); dragdraw(); ion=L==L_MENU; menu_draw(); ion=L==L_FOLD; fold_draw(); ion=L==L_SHEET; sheet_draw(); ion=L==L_REN; ren_draw(); }
    ion=L==L_BASE; if(lockA<1||!unlocked) lock_draw();
    ion=L==L_DRAW; if(unlocked) drawer();
    if(app>=0&&aSty&&(apSt==1||apSt==3)){ aq+=((apSt==1?1.f:0.f)-aq)*(1-fexp_neg(13*fdt*AK)); anim=1; if(apSt==1&&aq>.985f) apSt=2; if(apSt==3&&aq<.02f){ app=-1; apSt=0; dirty=1; }
      if(app>=0){ ALPHA=.35f*aq; rect(0,0,W,H,0); ALPHA=1; if(sv.x.astyle==1){ float k=.93f+.07f*aq; R=(Box){aR.x+aR.w*(1-k)/2,aR.y+aR.h*(1-k)/2,aR.w*k,aR.h*k}; ALPHA=aq; } else { R=aR; R.y+=(1-aq)*(H-aR.y); } blit(&snap,R.x,R.y,R.w,R.h,apSt==2?0:26*(1-aq)+(aR.w<W?20:0)); ALPHA=1; p=aq; } }
    else if(app>=0&&apSt!=2){
      if(apSt==1||apSt==3||apSt==5){ Box t=apSt==1?(Box){0,0,W,H}:apSt==3?icon_box(app):cardbox(0); static Box Rv; static u32 rt_; if(now-rt_>60) Rv=(Box){0,0,0,0}; if(!rt_||now-rt_>60) if(apSt==3&&In.vy<0) Rv.y=In.vy*.4f; rt_=now; float k_=apSt==1?330:260,c_=apSt==1?33:28.5f; spring(&R.x,&Rv.x,t.x,k_,c_); spring(&R.y,&Rv.y,t.y,k_,c_); spring(&R.w,&Rv.w,t.w,k_,c_*1.04f); spring(&R.h,&Rv.h,t.h,k_,c_*1.04f); if(R.w<20) R.w=20; if(R.h<20) R.h=20; if(apSt==1){ if(R.w>W) R.w=W; if(R.h>H) R.h=H; } anim=1; p=clampf((R.w-58)/(W-58),0,1);
        if(apSt==1&&W-R.w<1.2f&&R.y<1.2f) apSt=2; if(apSt==3&&R.w-t.w<2.5f&&fab(R.y-t.y)<3&&fab(R.x-t.x)<3){ app=-1; apSt=0; dirty=1; } if(apSt==5&&fab(R.w-t.w)<3&&fab(R.y-t.y)<3){ app=-1; apSt=0; dirty=1; rc=1; } }
      if(app>=0&&apSt!=5){ ALPHA=.35f*p; rect(0,0,W,H,0); ALPHA=1; }
      float t_r=sv.shape==7?R.w/2:R.w*.235f; if(app>=0&&apSt!=5){ float r=lerp(t_r,p>.97f?0:36,smooth(p*2)); if(p>.97f) r=36*(1-p)/.03f; float ia=1-smooth(p*3.2f-.25f); Look lk_=look(app);
        if(ia>0){ rrect(R.x,R.y,R.w,R.h,fmn(R.w/2,r),lk_.bg); if(p<.12f) icon(app,R.x+R.w/2,R.y+fmn(R.h,R.w)/2,R.w/2); }
        ALPHA=smooth(p*3.2f-.25f); if(ALPHA>0) blit(&snap,R.x,R.y,R.w,R.h,fmn(r,R.w/2)); ALPHA=1; }
      if(apSt==4&&hbRc) { }
    }
    if(apSt==2) anim=1;
    if((!dwT||dw<.5f)&&!(edm&&app<0&&unlocked)){ ion=L==L_BASE; statusbar(app>=0&&R.y<14&&p>.9f?(app==A_TERM?0xd7efe4:cFg):unlocked&&page>npage-.5f&&!hd.on?cFg:won(lockA<.5f)); ion=0; }
  }
  ion=L==L_REC; if(rcT||rc>0){ recents(); if(app>=0&&apSt==5) blit(&snap,R.x,R.y,R.w,R.h,26); }
  ion=L==L_PIN; pin_draw();
  ion=L==L_EDGE; edge_draw();
  ion=L==L_QS; if(qs>0) qs_draw();
  ion=L==L_POWER; power_draw();
  ion=L==L_CK; if(ckE) ck_edit();
  ion=L==L_RING; if(ringOn) ring_draw();
  fp_run(!unlocked&&sv.pinlen&&!sv.x.y.fpoff&&fpBad<5&&fpS<4);
  if(ban>0&&nnt){ float o=OY; int q_=ion; ion=0; OY=(ban-1)*110; if(!glassOn) shadow(12,30,336,66,28,18,.26f); Gc g={0,0,1,nts[0].app}; float dx_=nts[0].dx; nts[0].dx=0; nt_card(&g,12,30,336); nts[0].dx=dx_; ion=q_; OY=o; }
  if(bt<1900){ ALPHA=1-(bt-1500)/400.f; rect(0,0,W,H,bbg); logo(180,H*.45f,1.1f,1); ALPHA=1; anim=1; }
  if(shot&&pm<=0&&qs<=0){ shot=0; Surf t={picb[2],0,0}; picId[2]=-1; int sh_=snap.h; snap.h=scr.h; int grab=0;
#ifdef PHONEAPP
    grab=glassOn&&h_grab(snap.px,scr.w,scr.h);
#endif
    if(!recFull&&!grab) replay(&snap,0,0,scr.w,scr.h); Surf *full=recFull&&!grab?&scr:&snap; flash=1;
#ifdef PHONEAPP
    /* when DottiOS may see the phone's files, a screenshot becomes a real picture there, in full size, so every app finds it */
    if(phone_open()&&h_shot(full->px,scr.w,scr.h)) snap.h=sh_; else
#endif
    { half(full,&t); snap.h=sh_; int i=save_picture(&t,"Screenshot"); if(i>0) notify(A_GALLERY,tr("Screenshot saved"),fnm(i),i); else notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0); } }
  if(flash>0){ ease(&flash,0,9); ALPHA=flash*.8f; rect(0,0,W,H,0xffffff); ALPHA=1; }
  if(offSt){ ALPHA=offA; rect(0,0,W,H,0); ALPHA=1; anim=1; }
  return endframe();
}
void os_resize(int w,int h){ S=w/W; int nb=sv.x.nav?(int)(46*S):0,hh=h-nb; H=hh/S; scr.w=snap.w=w; scr.h=h; snap.h=hh; for(int i=0;i<2;i++){ wal[i].w=w; wal[i].h=hh; } memset(gc,0,sizeof gc); gtop=gcount=0; wallDirty=1; dirty=1; allDirty=1; snap.gen=++sgen; if(apSt==4) apSt=1; layout_fix(); }
static void os_resize_(void){ if(scr.w) os_resize(scr.w,scr.h); }
static void new_sc(void){ if(caps&CAP_TORCH) sv.x.sc[0]=200; if(caps&CAP_PHONE) sv.x.sc[1]=A_CAM+1; }
void os_init(int w,int h,u32 seed){
  caps=hal_caps(); NAPPS=APPCOUNT; lang_init(); defaults(); Save *t=(Save*)picb[0]; int n=hal_load(0,t,sizeof *t);
  if(n>64&&t->magic==MAGIC&&t->ver==2&&n<=(int)sizeof sv){ memcpy(&sv,t,n); if(n<=(int)__builtin_offsetof(Save,x)) sv.x.v=2; sv.size=sizeof sv; } else if(n>0&&migrate1((Save1*)t,n)) changed();
  if(sv.bpm<60) sv.bpm=108; sv.bright=clampf(sv.bright,.25f,1); if(sv.lang<0||sv.lang>2) sv.lang=0; if(sv.clk<0||sv.clk>=NCLK) sv.clk=0; disk_load(); rs=seed|1; if(sv.seen<1&&sv.setup){ sv.seen=1; for(int a=18;a<23&&sv.nhome<72;a++) sv.home[sv.nhome++]=(HI){1,(u8)a,1,1,2,0,0,0}; notify(A_HELP,tr("5 new apps"),tr("Converter, Habits, Tumble, Pairs and Help"),0); changed(); } int newer=sv.seen<2&&sv.setup; sv.seen=2; if(newer){ for(int a=23;a<A_PHONE&&sv.nhome<72;a++) sv.home[sv.nhome++]=(HI){1,(u8)a,1,1,3,0,0,0}; notify(A_STORE,tr("New apps"),tr("Maps, Store and more are on your last page"),0); changed(); } if(sv.x.v<7){ int v_=sv.x.v; sv.x.v=7; if(!sv.x.sc[0]&&!sv.x.sc[1]) new_sc(); if(!sv.x.y.lw[0]){ sv.x.y.lw[0]=1; sv.x.y.lw[1]=2; sv.x.y.lw[2]=3; } if(v_<5&&sv.setup&&caps&CAP_PHONE) for(int a=A_PHONE;a<=A_CAM&&sv.nhome<72;a++) sv.home[sv.nhome++]=(HI){1,(u8)a,1,1,0,0,0,0}; if(sv.setup) notify(A_SET,tr("DottiOS is up to date"),tr("Your notes and settings are still here"),0); changed(); } if(sv.x.nth<0||sv.x.nth>6) sv.x.nth=0; for(int i=0;i<MAXAPP;i++){ sv.x.nm[i][23]=0; sv.x.ipic[i][39]=0; } sv.x.lkmsg[43]=0; apps_init(); theme(); os_resize(w,h); if(!sv.setup) setup_start(); if(caps&CAP_LIGHT) hal_light((int)(sv.bright*100));
}
u32 *os_fb(void){ return scr.px; }
