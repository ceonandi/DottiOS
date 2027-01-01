static float bri_get(void); static void bri_set(float v,int end); static int bri_all(void); static void bri_ask(void);
static void logo(float x,float y,float k,float t);
/* Settings: every choice previews live, is saved, and can be reset. */
static void home_draw(void); static void lock_face(float a); static void setup_start(void); static void layout_fix(void); static int pin_open; static void pin_change(void); static void backup_make(void);
static int wallDirty=1; static u32 frames; static int lowHome;

static void field(float y,const char *ph,char *b,int cap){ rrect(20,y,320,52,18,cCard); Clip c=clip(30,y,300,52); if(b[0]||fBuf==b){ float w=utextw(16,0,b),sh=fmx(0,w-280); float e=utext(40-sh,y+32,16,0,cFg,0,b); if(fBuf==b){ anim=1; if(((now-fT0)/530)%2==0) rect(e+1,y+15,2,22,cAcc); } } else text(40,y+32,16,0,cSub,0,ph); unclip(c); if(tap(20,y,320,52)) focus(b,cap,1); }
#ifdef PHONEAPP
static void ns_about(int k);
#endif
static int small(float x,float y,int s,int on){ disc(x,y,held(x-22,y-22,44,44)?17:19,on?cAcc:cSoft); if(s<0){ ring(x-1.8f,y-1.8f,6.4f,2.6f,on?cOn:cFg); line(x+3.4f,y+3.4f,x+8,y+8,2.9f,on?cOn:cFg); } else sym(s,x,y,.62f,on?cOn:cFg,on?cOn:cFg,on?cAcc:cSoft); if(s<0||s==Y_FILES||(s==Y_SWAP&&y==62)) a_label(x-20,y-20,40,40,s<0?"Search":s==Y_SWAP?"Sort by":"Save"); if(tap(x-23,y-23,46,46)){ click(); return 1; } return 0; }
/* a one-line name dialog, a yes/no dialog and a list from the bottom, shared by several apps */
static struct { int on; char t[40]; const char *ti; void (*cb)(const char*); } dlg;
static struct { int on; const char *ti,*ok; void (*cb)(void); } ask;
static struct { int on,n; const char *ti,*l[9]; void (*cb)(int); } shm;
static void askname(const char *ti,const char *v,void (*cb)(const char*)){ memset(dlg.t,0,40); int n=slen(v); if(n>34){ n=34; while(n&&((u8)v[n]&0xc0)==0x80) n--; } memcpy(dlg.t,v,n); dlg.ti=ti; dlg.cb=cb; dlg.on=1; focus(dlg.t,34,1); }
static void askyes2(const char *ti,const char *ok,void (*cb)(void)){ ask.ti=ti; ask.ok=ok; ask.cb=cb; ask.on=1; } static void askyes(const char *ti,void (*cb)(void)){ askyes2(ti,"Delete",cb); }
static void menu(const char *ti,const char *const *l,int n,void (*cb)(int)){ if(n>9)n=9; shm.ti=ti; shm.n=n; shm.cb=cb; for(int i=0;i<n;i++) shm.l[i]=l[i]; shm.on=1; dirty=1; }
static char *clipF; static int clipN,clipLn,clipC,clipE; static void clip_cb(int k); static void clip_pick(int k){ clip_cb(k>=clipE?99:k); }
static void dialogs(void){
  if(dlg.on){ float a=ALPHA; ALPHA=.45f; rect(0,0,W,H,0); ALPHA=a; float y=fmn(H*.2f,fmx(8,kbTop()-190)); rrect(20,y,320,178,34,cBg); tfit(44,y+42,20,1,cFg,0,270,dlg.ti); rrect(40,y+60,280,48,18,cCard); float e=ufit(54,y+90,16,0,cFg,0,250,dlg.t); if(((now-fT0)/530)%2==0) rect(e+1,y+73,2,22,cAcc); anim=1;
    if(button(40,y+118,134,44,"Cancel",0)){ dlg.on=0; blur(); } else if((button(186,y+118,134,44,"OK",1)||fBuf!=dlg.t)){ dlg.on=0; blur(); if(dlg.t[0]) dlg.cb(dlg.t); } In.tap=0; }
  if(ask.on){ float a=ALPHA; ALPHA=.45f; rect(0,0,W,H,0); ALPHA=a; float y=H-190; rrect(16,y,328,150,34,cBg); tfit(180,y+50,18,1,cFg,1,290,ask.ti); if(button(36,y+82,138,48,"Cancel",0)) ask.on=0; else if(button(186,y+82,138,48,ask.ok,1)){ ask.on=0; ask.cb(); } In.tap=0; }
  if(shm.on){ float rh=fmn(50,(H-120)/shm.n),h=shm.n*rh+74,y=H-h,a=ALPHA; ALPHA=.45f; rect(0,0,W,H,0); ALPHA=a; rrect(0,y,W,h+40,34,cBg); tfit(28,y+38,18,1,cFg,0,300,shm.ti); int hit=-1; for(int i=0;i<shm.n;i++){ float yy=y+54+i*rh; if(held(16,yy,328,rh)) rrect(16,yy+2,328,rh-4,18,cCard); tfit(34,yy+rh/2+6,16.5f,0,cFg,0,290,shm.l[i]); if(tap(16,yy,328,rh)) hit=i; } if(hit>=0){ shm.on=0; click(); shm.cb(hit); } else if(ion&&In.tap&&In.sy<y) shm.on=0; In.tap=0; }
}
#define DLG_IN int dion=ion; if(dlg.on||ask.on||shm.on) ion=0;
#define DLG_OUT ion=dion; dialogs();
static u32 cpu[NAPP]; static float batt; static int battCh; static void switch_app(int id); static void kill_app(int a); static int isrun(int a); static void usebar(float x,float y,float w,int v); static float usedby(int c,int v); static float spT[NVOL],spF[NVOL]; static void iconless(void){} static void fsizef(char *o,float n);

static u32 miniEdge;
/* the real home or lock screen, drawn small. k: scale */
static int ckE; void ck_open(void);
static int npages(void); static int pgcount(int p); static void pgswap(int a,int b);
static void mini(float x,float y,float k,int lock){
  float s=S,ox=OX,oy=OY; int o=ion; ion=0; Clip c=clip(x,y,W*k,H*k); S=s*k; OX=(ox+x)/k; OY=(oy+y)/k;
  wall_any(lock,W,H); if(lock){ lock_face(1); } else { lowHome=1; home_draw(); lowHome=0; } text(24,24,14.5f,1,won(lock),0,"");
  S=s; OX=ox; OY=oy; unclip(c); ion=o;
  float R=26*k; u32 bg=miniEdge?miniEdge:cBg; for(int q=0;q<4;q++){ float X=q&1?x+W*k:x,Y=q&2?y+H*k:y; Clip z=clip(q&1?X-R:X,q&2?Y-R:Y,R,R); ring(q&1?X-R:X+R,q&2?Y-R:Y+R,R+R*.35f,R*.7f,bg); unclip(z); }
}

/* ---------- colour picker ---------- */
static struct { int on; u32 *dst,old; float h,s,v,a; int grab; void (*cb)(void); u32 fl; } pk;
static u32 svb[96*56]; static Surf svS={svb,96,56}; static float svH=-1; static void acc_cb(void); static int pickOn(void){ return pk.on; }
static void pick(u32 *dst,void (*cb)(void)){ pk.on=1; pk.dst=dst; pk.old=*dst; pk.cb=cb; pk.h=.05f; tohsv(*dst&0xffffff,&pk.h,&pk.s,&pk.v); pk.grab=0; pk.fl=0; click(); }
static void pickf(u32 *dst,u32 cur){ u32 o=*dst; pick(&cur,acc_cb); pk.dst=dst; pk.old=o; pk.fl=0x1000000; }
static void remember(u32 c){ for(int i=0;i<6;i++) if(sv.recent[i]==(c|0x1000000)){ for(;i>0;i--) sv.recent[i]=sv.recent[i-1]; sv.recent[0]=c|0x1000000; return; } for(int i=5;i>0;i--) sv.recent[i]=sv.recent[i-1]; sv.recent[0]=c|0x1000000; }
static void picker(void){
  ease(&pk.a,pk.on,18); if(pk.a<=0) return; float al=ALPHA; ALPHA=al*.4f*pk.a; rect(0,0,W,H,0); ALPHA=al; float ph=404,y=H-ph*pk.a; rrect(0,y,W,ph+60,34,cBg); if(!pk.on) return;
  text(24,y+38,20,1,cFg,0,"Pick a colour"); u32 c=hsv(pk.h,pk.s,pk.v); char b[10]="#"; for(int i=20;i>=0;i-=4){ char t[2]={"0123456789ABCDEF"[c>>i&15],0}; cat(b,t); } utext(284,y+37,15,2,cSub,2,b); disc(314,y+32,15,c);
  if(svH!=pk.h){ svH=pk.h; svS.gen=++sgen; for(int j=0;j<56;j++) for(int i=0;i<96;i++) svb[j*96+i]=hsv(pk.h,i/95.f,1-j/55.f); } blit(&svS,24,y+58,312,170,20);
  float kx=24+pk.s*312,ky=y+58+(1-pk.v)*170; kx=clampf(kx,36,324); ky=clampf(ky,y+70,y+216); disc(kx,ky,13,0xffffff); disc(kx,ky,10,c);
  for(int i=0;i<104;i++){ float x=24+i*3; Clip q=clip(x,y+244,3.4f,34); rrect(24,y+244,312,34,17,hsv(i/104.f,.85f,.95f)); unclip(q); } float hx=clampf(24+pk.h*312,41,319); disc(hx,y+261,15,0xffffff); disc(hx,y+261,11.5f,hsv(pk.h,.85f,.95f));
  if(press(12,y+50,336,186)){ In.own=O_SLIDER; pk.grab=1; } else if(press(12,y+236,336,50)){ In.own=O_SLIDER; pk.grab=2; }
  if(ion&&In.own==O_SLIDER&&pk.grab){ if(pk.grab==1){ pk.s=clampf((In.x-24)/312,0,1); pk.v=1-clampf((In.y-y-58)/170,0,1); } else pk.h=clampf((In.x-24)/312,0,.999f); *pk.dst=hsv(pk.h,pk.s,pk.v)|pk.fl; if(pk.cb) pk.cb(); changed(); if(In.rel) pk.grab=0; }
  float x=41; for(int i=0;i<6;i++) if(sv.recent[i]){ disc(x,y+306,14,sv.recent[i]&0xffffff); ring(x,y+306,14,1.4f,cSoft); if(tap(x-20,y+288,40,38)){ u32 q=sv.recent[i]&0xffffff; tohsv(q,&pk.h,&pk.s,&pk.v); *pk.dst=q|pk.fl; if(pk.cb) pk.cb(); changed(); click(); } x+=44; }
  if(button(24,y+334,150,48,"Cancel",0)){ *pk.dst=pk.old; if(pk.cb) pk.cb(); pk.on=0; changed(); } if(button(186,y+334,150,48,"Use colour",1)){ remember(*pk.dst&0xffffff); pk.on=0; changed(); }
  if(ion&&In.tap&&In.sy<y){ In.tap=0; remember(*pk.dst&0xffffff); pk.on=0; dirty=1; }
}

/* ---------- pages ---------- */
enum { P_MAIN, P_LOOK, P_WALL, P_ICONS, P_ICON, P_HOME, P_LOCK, P_DISP, P_SOUND, P_TIME, P_LANG, P_STORE, P_ABOUT, P_THEME, P_COL, P_APPS, P_QSET, P_NOTIF, P_BATT, P_ACC, P_DEF, P_PERM, P_UPD, P_PHONE, P_GLASS, NPAGE };
static int sPar=P_ICONS; static int sPg,sApp,sWhich,sAsk; static Scr sS[NPAGE]; static float sHt[NPAGE]; static u32 iconTmp;
static const u32 ACC8[9]={0xd9432a,0xe8590c,0xf2b705,0x2bb673,0x0f9d94,0x2f7bff,0x7a4fe0,0xe04f9a,0x3a4442};
#define LR(Y,H_) rowcard(&Y,H_,held(20,Y-(fab(Y-rjE)<.6f?8:0),320,H_))
/* a row grows with its words: with large letters both the name and the line under it may need more lines */
static int row(float *y,const char *a,const char *b,int tg){ float mw=tg==-2?262:tg>=0?222:284,q=FS>1?FS:1; const char *ta=tr(a),*tb=b?tr(b):0; int na=FS>1&&utextw(16.5f,0,ta)*.86f>mw?lines(ta,16.5f,mw):1,n=b&&two(tb,13.5f,mw)?lines(tb,13.5f,mw):1; float m=(na-1)*21*q,h=(b?n>1?47+17*n*(n>2||q>1?q:1):64:54)+m;
  rowcard(y,h,held(20,*y-(fab(*y-rjE)<.6f?8:0),320,h)); if(na>1) flow(ta,40,*y+(b?11.5f:16),mw,16.5f,21,0,cFg,-1,0,0,0,0); else ufit(40,*y+(b?28:33),16.5f,0,cFg,0,mw,ta); if(n>1) flow(tb,40,*y+33.5f+m,mw,13.5f,17,0,cSub,-1,0,0,0,0); else if(b) ufit(40,*y+48+m,13.5f,0,cSub,0,mw,tb); if(tg>=0) toggle(272,*y+h/2-14,tg); if(tg==-2) chev(316,*y+h/2,5.5f,1,cSub); int t=tap(20,*y,320,h); if(t) click(); *y+=h+8; return t; }
static int rowi(float *y,int symb,u32 col,const char *a,const char *b){ const char *tb=tr(b); int n=FS>1&&two(tb,13,214)?lines(tb,13,214):1; float h=60+(n-1)*17*FS; rowcard(y,h,held(20,*y-(fab(*y-rjE)<.6f?8:0),320,h)); float yy=*y; chip(51,yy+h/2,15.5f,col); sym(symb,51,yy+h/2,15.5f/29,0xffffff,0xffffff,mix(col,0,.05f)); tfit(80,yy+27,16.5f,0,cFg,0,214,a); if(n>1) flow(tb,80,yy+32,214,13,17,0,cSub,-1,0,0,0,0); else ufit(80,yy+46,13,0,cSub,0,214,tb); chev(318,yy+h/2,5,1,mix(cSub,cCard,.3f)); int t=tap(20,yy,320,h); if(t) click(); *y+=h+8; return t; }
static void head(float *y,const char *s){ *y+=8; tfit(38,*y+12,13.5f,0,cSub,0,304,s); *y+=22; }
static void go(int p){ sPg=p; sS[p].y=sS[p].v=0; sAsk=0; }
static int navB; static int back(void){ a_label(16,44,40,36,"Back"); int t=tap(8,36,64,52)||(ion&&navB); if(t) navB=0; chev(34,62,8,-1,cFg); if(t) click(); return t; }
static void acc_cb(void){ theme(); } static void icbg_cb(void){ sv.ic[sApp].on|=4; } static void icfg_cb(void){ sv.ic[sApp].on|=8; } static void clk_cb(void){ sv.clkcol|=0x1000000; }
static void accentrow(float *y){
  float yy=*y; rrect(20,yy,320,112,20,cCard); int cur=sv.accent; for(int i=0;i<10;i++){ float x=50+(i%5)*65,yc=yy+31+(i/5)*50; u32 c=i==0?(sv.dark?WALL[widx(0)].accd:WALL[widx(0)].acc):ACC8[i-1]; int on=i==0?cur<0:cur==(int)c; disc(x,yc,19,c); if(i==0) text(x,yc+5,12,1,contrast(c,0xffffff)>2.6f?0xffffff:0x141414,1,"Auto"); if(on){ ring(x,yc,22.5f,2.6f,cFg); if(i) check(x,yc,12,contrast(c,0xffffff)>2.2f?0xffffff:0x141414); } if(tap(x-30,yc-25,60,50)){ sv.accent=i==0?-1:(int)c; theme(); changed(); click(); } }
  *y=yy+120;
}
static void modes(float y){
  static const char *M[3]={"Light","Dark","Auto"}; for(int i=0;i<3;i++){ float x=24+i*106,w=100,h=118; int on=sv.mode==i; u32 b0=i==1?0x0f1110:0xf1f3f2,c0=i==1?0x1e2120:0xffffff,f0=i==1?0xf3f5f4:0x161a19; if(on) rrect(x-3,y-3,w+6,h+6,23,cAcc); rrect(x,y,w,h,20,b0);
    if(i==2){ Clip q=clip(x+w/2,y,w/2,h); rrect(x,y,w,h,20,0x0f1110); unclip(q); } rrect(x+12,y+16,40,9,4.5f,f0); for(int r=0;r<2;r++){ rrect(x+12,y+38+r*34,w-24,26,9,c0); if(i==2){ Clip q=clip(x+w/2,y,w/2,h); rrect(x+12,y+38+r*34,w-24,26,9,0x1e2120); unclip(q); } disc(x+26,y+51+r*34,6,r?0xffd23f:cAcc); } text(x+w/2,y+h+24,14.5f,on,on?cFg:cSub,1,M[i]); if(tap(x,y,w,h+34)){ sv.mode=i; theme(); wallDirty=1; changed(); click(); } }
}
static void wallgrid(float *y,int which,int cols,float w){
  float h=w*1.56f,g=(312-cols*w)/(cols-1); int *v=which?&sv.wallL:&sv.wallH;
  for(int i=0;i<NWALL;i++){ float x=24+(i%cols)*(w+g),yy=*y+(i/cols)*(h+30); Clip q=clip(x,yy,w,h); float ox=OX,oy=OY; OX+=x; OY+=yy; wallpaper_draw(i,w,h); OX=ox; OY=oy; unclip(q);
    for(int k=0;k<4;k++){ float cx=k&1?x+w:x,cy=k&2?yy+h:yy; Clip z=clip(k&1?cx-12:cx,k&2?cy-12:cy,12,12); ring(k&1?cx-12:cx+12,k&2?cy-12:cy+12,18,12,cBg); unclip(z); }
    if(*v==i){ disc(x+w/2,yy+h,13,cAcc); check(x+w/2,yy+h,12,cOn); } else tfit(x+w/2,yy+h+16,11.5f,0,cSub,1,w+g-4,WALL[i].name); if(tap(x,yy,w,h+24)){ *v=i; wallDirty=1; theme(); changed(); click(); } }
  *y+=((NWALL+cols-1)/cols)*(h+30)+6;
}
/* ---------- everything that makes up the look: undo, reset and themes ---------- */
static void os_resize_(void); static int undoN;
static void relook(void){ static int nav0=-1; theme(); wallDirty=1; if(nav0!=sv.x.nav){ nav0=sv.x.nav; os_resize_(); } layout_fix(); changed(); }
#define LKA ((int)__builtin_offsetof(Save,nhome)-(int)__builtin_offsetof(Save,mode))
#define LKB ((int)__builtin_offsetof(Save,x.nth)-(int)__builtin_offsetof(Save,x))
typedef struct { u8 a[LKA],b[LKB]; } Lk; static Lk lkr[16],lkc,lkt; static int lkOn;
/* switches that also live in quick settings are left out, so undo never touches them */
static void lk_get(Lk *k){ static Save *z=&sv; u32 r[6]; int w=z->warm,q=z->quiet,h=z->h24,t=z->tz,d=z->dark; float b=z->bright; memcpy(r,z->recent,24); memset(z->recent,0,24); z->warm=z->quiet=z->h24=z->tz=z->dark=0; z->bright=0; memcpy(k->a,&z->mode,LKA); memcpy(k->b,&z->x,LKB); memcpy(z->recent,r,24); z->warm=w; z->quiet=q; z->h24=h; z->tz=t; z->bright=b; z->dark=d; }
static void lk_set(const Lk *k){ Save *z=&sv; u32 r[6]; int w=z->warm,q=z->quiet,h=z->h24,t=z->tz; float b=z->bright; memcpy(r,z->recent,24); memcpy(&z->mode,k->a,LKA); memcpy(&z->x,k->b,LKB); memcpy(z->recent,r,24); z->warm=w; z->quiet=q; z->h24=h; z->tz=t; z->bright=b; relook(); }
static int samem(const void *a,const void *b,int n){ const u8 *p=a,*q=b; while(n--) if(*p++!=*q++) return 0; return 1; }
/* one step per finished change: never in the middle of a drag, a colour pick or typing */
static void lk_tick(void){ if(!ion||(In.down&&!In.rel)||pk.on||fBuf||dlg.on) return; lk_get(&lkt); if(!lkOn){ lkOn=1; lkc=lkt; return; } if(samem(&lkt,&lkc,sizeof lkc)) return; if(undoN==16){ memmove(lkr,lkr+1,sizeof(Lk)*15); undoN--; } lkr[undoN++]=lkc; lkc=lkt; dirty=1; }
static void undobtn(void){ if(!undoN) return; if(button(254,43,86,38,"Undo",0)&&undoN){ blur(); pk.on=0; lkc=lkr[--undoN]; lk_set(&lkc); } }
static void sec_reset(int p){
  if(p==P_THEME){ look_defaults(); } else if(p==P_LOOK){ sv.mode=0; sv.accent=-1; sv.wallH=sv.wallL=0; sv.picH[0]=sv.picL[0]=0; sv.x.cbg=sv.x.ctx=sv.x.cib=sv.x.cic=0; }
  else if(p==P_COL){ sv.accent=-1; sv.x.cbg=sv.x.ctx=sv.x.cib=sv.x.cic=0; } else if(p==P_WALL){ if(sWhich){ sv.wallL=0; sv.picL[0]=0; } else { sv.wallH=0; sv.picH[0]=0; } }
  else if(p==P_ICONS){ sv.pack=sv.shape=0; memset(sv.ic,0,sizeof sv.ic); memset(sv.x.ipic,0,sizeof sv.x.ipic); sv.x.isz=0; sv.x.cib=sv.x.cic=0; sv.labels=1; }
  else if(p==P_HOME){ sv.cols=4; sv.labels=1; sv.x.isz=0; sv.x.y.dk=sv.x.y.dkn=sv.x.y.dkr=sv.x.y.dka=sv.x.y.dkl=0; } else if(p==P_LOCK){ sv.x.y.clkh=sv.x.y.clky=0; sv.x.y.clkf=sv.x.y.clkg=sv.x.y.clkfn=sv.x.y.pv=0; sv.clk=1; sv.clkcol=0; sv.locknt=1; sv.x.lkpos=sv.x.lkdate=0; memset(sv.x.lkmsg,0,44); sv.x.sc[0]=caps&CAP_TORCH?200:0; sv.x.sc[1]=caps&CAP_PHONE?A_CAM+1:0; }
  else if(p==P_GLASS){ sv.x.y.gl=0; sv.x.y.grm=0; memset(sv.x.y.gset,0,6); } else if(p==P_QSET) sv.x.y.ccn=0; else if(p==P_DISP){ sv.fsz=1; sv.anim=2; sv.x.font=sv.x.rnd=sv.x.astyle=sv.x.nav=0; } else if(p==P_SOUND){ sv.sound=1; sv.x.snd=0; } else if(p==P_APPS){ sv.x.plain=0; memset(sv.x.nm,0,sizeof sv.x.nm); }
  blur(); relook();
}
static void resetbtn(float *y,int p){ if(button(20,*y+6,320,48,"Reset this page",0)) sec_reset(p); *y+=68; }

/* ---------- themes ---------- */
#define NPRE 8
static const struct { const char *n; u8 mode,wall,pack,shape,clk,clkcol,snd,font,rnd; u32 bg,cib; } PRE[NPRE]={
  {"Aurora",0,0,0,0,1,0,0,0,0,0,0},{"Night swim",1,1,5,0,2,0,3,0,0,0x0a0f22,0},{"Citrus",0,2,0,0,0,0,1,0,0,0,0},{"Graphite",1,3,1,0,1,0,2,0,0,0,0},
  {"Orchid",1,4,3,0,1,1,3,0,0,0x180c20,0},{"Dunes",0,5,2,0,3,0,2,3,0,0xf7eee7,0},{"Fern",1,6,0,0,1,1,1,0,0,0x0a1510,0},{"Sky",0,7,4,0,2,0,1,0,0,0,0}};
/* the glass, the dock and the clock belong to a theme too; themes from 0.5 do not have them and leave them alone */
static void th_more(Theme *t,int put){ int i=(int)(t-sv.x.th); if(i<0||i>5) return; u8 *x=(u8*)&sv.x.y.thx[i]; if(put&&!x[0]) return; u8 *p[14]={&sv.x.y.gl,sv.x.y.gset,sv.x.y.gset+1,sv.x.y.gset+2,sv.x.y.gset+3,sv.x.y.gset+4,sv.x.y.gset+5,&sv.x.y.grm,&sv.x.y.dk,&sv.x.y.dkn,&sv.x.y.dkr,&sv.x.y.dka,&sv.x.y.dkl,&sv.x.y.clkg}; for(int k=0;k<14;k++) if(put) *p[k]=x[k+1]; else x[k+1]=*p[k]; if(put){ sv.x.y.clkf=sv.x.y.thx[i].clkf; sv.x.y.clkh=sv.x.y.thx[i].clkh; sv.x.y.clky=sv.x.y.thx[i].clky; } else { x[0]=1; sv.x.y.thx[i].clkf=sv.x.y.clkf; sv.x.y.thx[i].clkh=sv.x.y.clkh; sv.x.y.thx[i].clky=sv.x.y.clky; } }
static void th_get(Theme *t){ th_more(t,0); char n[24]; memcpy(n,t->name,24); memset(t,0,sizeof *t); memcpy(t->name,n,24); t->mode=sv.mode; t->pack=sv.pack; t->shape=sv.shape; t->snd=sv.x.snd; t->font=sv.x.font; t->rnd=sv.x.rnd; t->astyle=sv.x.astyle; t->isz=sv.x.isz; t->accent=sv.accent; t->wallH=sv.wallH; t->wallL=sv.wallL; t->clk=sv.clk; t->clkcol=sv.clkcol; t->cbg=sv.x.cbg; t->ctx=sv.x.ctx; t->cib=sv.x.cib; t->cic=sv.x.cic; memcpy(t->picH,sv.picH,40); memcpy(t->picL,sv.picL,40); memcpy(t->ic,sv.ic,sizeof sv.ic); }
static void th_put(const Theme *t){ th_more((Theme*)t,1); sv.mode=t->mode; sv.pack=t->pack; sv.shape=t->shape; sv.x.snd=t->snd; sv.x.font=t->font; sv.x.rnd=t->rnd; sv.x.astyle=t->astyle; sv.x.isz=t->isz; sv.accent=t->accent; sv.wallH=t->wallH; sv.wallL=t->wallL; sv.clk=t->clk; sv.clkcol=t->clkcol; sv.x.cbg=t->cbg; sv.x.ctx=t->ctx; sv.x.cib=t->cib; sv.x.cic=t->cic; memcpy(sv.picH,t->picH,40); memcpy(sv.picL,t->picL,40); memcpy(sv.ic,t->ic,sizeof sv.ic); relook(); chime(); }
static void th_pre(int i,Theme *t){ memset(t,0,sizeof *t); cat(t->name,PRE[i].n); t->mode=PRE[i].mode; t->wallH=t->wallL=PRE[i].wall; t->pack=PRE[i].pack; t->shape=PRE[i].shape; t->clk=PRE[i].clk; t->clkcol=PRE[i].clkcol; t->snd=PRE[i].snd; t->font=PRE[i].font; t->rnd=PRE[i].rnd; t->accent=-1; t->cbg=PRE[i].bg?PRE[i].bg|0x1000000:0; t->cib=PRE[i].cib; }
/* a theme as text. Every number is checked again when it is read */
static char thf[9000];
static void th_text(const Theme *t){
  char *o=thf; o[0]=0; cat(o,"{\"app\":\"DottiOS\",\"theme\":1,\"name\":\""); for(const char *p=t->name;*p;p++) if(*p!='"'&&*p!='\\'){ char c[2]={*p,0}; cat(o,c); } cat(o,"\",\n\"numbers\":["); int v[17]={t->mode,t->pack,t->shape,t->snd,t->font,t->rnd,t->astyle,t->isz,t->accent,t->wallH<0?0:t->wallH,t->wallL<0?0:t->wallL,t->clk,t->clkcol,(int)t->cbg,(int)t->ctx,(int)t->cib,(int)t->cic};
  for(int i=0;i<17;i++){ if(i) cat(o,","); cati(o,v[i]); } cat(o,"],\n\"icons\":["); int f=1; for(int i=0;i<MAXAPP;i++) if(t->ic[i].on){ const Icn *q=t->ic+i; int w[6]={i,q->on,q->shape,q->sym,(int)q->bg,(int)q->fg}; if(!f) cat(o,","); f=0; cat(o,"\n["); for(int k=0;k<6;k++){ if(k) cat(o,","); cati(o,w[k]); } cat(o,"]"); } cat(o,"]}\n");
}
static int th_num(const char **p,const char *e,int *v){ while(*p<e&&**p!='-'&&(**p<'0'||**p>'9')){ if(**p=='}'||(u8)**p==0) return 0; (*p)++; } if(*p>=e) return 0; int n=**p=='-'; if(n)(*p)++; u32 r=0; int d=0; while(*p<e&&**p>='0'&&**p<='9'&&d<10){ r=r*10+(**p-'0'); (*p)++; d++; } *v=n?-(int)r:(int)r; return d>0; }
static const char *tk_find(const char *p,const char *e,const char *k){ int n=slen(k); for(;p+n<e;p++){ int i=0; while(i<n&&p[i]==k[i]) i++; if(i==n) return p+n; } return 0; }
static int th_is(const char *p,int n){ const char *e=p+(n<200?n:200); return tk_find(p,e,"\"DottiOS\"")&&tk_find(p,e,"\"theme\":"); }
static int th_read(const char *p,int n){
  const char *e=p+n; if(sv.x.nth>=6||!th_is(p,n)) return 0; const char *q=tk_find(p,e,"\"name\":\""); static Theme t; memset(&t,0,sizeof t); if(!q) return 0; int k=0; while(q<e&&*q!='"'&&k<23&&(u8)*q>=32) t.name[k++]=*q++; while(k&&((u8)t.name[k-1]&0xc0)==0x80&&(q<e&&((u8)*q&0xc0)==0x80)) t.name[--k]=0; if(!k) cat(t.name,"Theme");
  q=tk_find(p,e,"\"numbers\":["); if(!q) return 0; int v[17]; for(int i=0;i<17;i++) if(!th_num(&q,e,v+i)) return 0;
  #define IN(x,m) if(x<0||x>=(m)) return 0;
  IN(v[0],3) IN(v[1],NPACK) IN(v[2],NSHAPE) IN(v[3],NSND) IN(v[4],5) IN(v[5],3) IN(v[6],3) IN(v[7],3) if(v[8]<-1||v[8]>0xffffff) return 0; IN(v[9],NWALL) IN(v[10],NWALL) IN(v[11],NCLK) for(int i=12;i<17;i++) IN(v[i],0x2000000)
  t.mode=v[0]; t.pack=v[1]; t.shape=v[2]; t.snd=v[3]; t.font=v[4]; t.rnd=v[5]; t.astyle=v[6]; t.isz=v[7]; t.accent=v[8]; t.wallH=v[9]; t.wallL=v[10]; t.clk=v[11]; t.clkcol=v[12]; t.cbg=v[13]; t.ctx=v[14]; t.cib=v[15]; t.cic=v[16];
  q=tk_find(p,e,"\"icons\":["); while(q){ int w[6],i=0; while(i<6&&th_num(&q,e,w+i)) i++; if(i<6) break; if(w[0]<0||w[0]>=MAXAPP||w[2]<0||w[2]>=NSHAPE||w[3]<0||w[3]>=NSYM) return 0; t.ic[w[0]]=(Icn){(u8)(w[1]&15),(u8)w[2],(u8)w[3],0,(u32)w[4]&0xffffff,(u32)w[5]&0xffffff}; }
  sv.x.y.thx[sv.x.nth].on=0; sv.x.th[sv.x.nth++]=t; changed(); return 1;
}
static int thSel=-1; static void tm_save(const char *n){ if(sv.x.nth>=6) return; Theme *t=sv.x.th+sv.x.nth; memset(t,0,sizeof *t); int k=slen(n); if(k>23){ k=23; while(k&&((u8)n[k]&0xc0)==0x80) k--; } memcpy(t->name,n,k); th_get(t); thSel=sv.x.nth++; changed(); }
static void th_del(void){ if(thSel<0||thSel>=sv.x.nth) return; for(int i=thSel;i<sv.x.nth-1;i++) { sv.x.th[i]=sv.x.th[i+1]; sv.x.y.thx[i]=sv.x.y.thx[i+1]; } sv.x.nth--; thSel=-1; changed(); }
static void notify(int ap,const char *a,const char *b,int arg);
static int th_file(const Theme *t){ char n[FNL+12]; th_text(t); fs_uniq(D_DOCS,t->name,".theme",n); int i=fs_mk(D_DOCS,n,2); if(i>0&&!fs_write(i,thf,slen(thf))){ fs_del(i); i=-1; } return i; }
static void themecard(float x,float y,float w,float h,const Theme *t,int on){
  if(on) rrect(x-3,y-3,w+6,h+6,23,cAcc); int wl=t->wallH>=0&&t->wallH<NWALL?t->wallH:0; Clip q=clip(x,y,w,h-34); float ox=OX,oy=OY; OX+=x; OY+=y; wallpaper_draw(wl,w,h); OX=ox; OY=oy; u32 on_=WALL[wl].on; char b[12]; clockstr(b,lt%86400); setfont(t->font); utext(x+12,y+30,20.5f,1,t->clkcol>1?(u32)t->clkcol&0xffffff:on_,0,b); setfont(sv.x.font); unclip(q);
  u32 bg=t->cbg?t->cbg&0xffffff:t->mode==1?0x0f1110:0xf1f3f2,fg=t->ctx?t->ctx&0xffffff:contrast(bg,0xffffff)>contrast(bg,0x161a19)?0xf7f8f8:0x161a19; rrect(x,y+h-52,w,52,18,bg); static const u8 A[3]={A_NOTES,A_SNAKE,A_BEATS}; u32 a0=cAcc,o0=cOn; cAcc=t->accent>=0?(u32)t->accent:t->mode==1?WALL[wl].accd:WALL[wl].acc; cOn=contrast(cAcc,0xffffff)>2.9f?0xffffff:0x141414;
  for(int i=0;i<3;i++){ Look l=packlook(A[i],t->pack); l.shape=t->shape; if(t->cib){ l.bg=t->cib&0xffffff; l.fg=l.hi=contrast(l.bg,0xffffff)>2?0xffffff:0x1b1e1d; } if(t->cic) l.fg=t->cic&0xffffff; icon_draw(l,x+28+i*34,y+h-60,13.5f); } disc(x+w-24,y+h-60,9,cAcc); cAcc=a0; cOn=o0; tfit(x+w/2,y+h-14,14,1,fg,1,w-20,t->name); for(int k=0;k<4;k++){ float cx=k&1?x+w:x,cy=k&2?y+h:y; Clip z=clip(k&1?cx-18:cx,k&2?cy-18:cy,18,18); ring(k&1?cx-18:cx+18,k&2?cy-18:cy+18,24.5f,13,cBg); if(on) ring(k&1?cx-18:cx+18,k&2?cy-18:cy+18,20.8f,5.2f,cAcc); unclip(z); }
}
static int th_is_cur(const Theme *t){ static Theme c; memcpy(c.name,t->name,24); th_get(&c); return samem(&c,t,sizeof c); }
static void pg_theme(float *yy){
  float y=*yy,k=.3f,mw=W*k,mh=H*k,g=(W-2*mw)/3; mini(g,y,k,0); mini(g*2+mw,y,k,1); y+=mh+22; head(&y,"Your themes");
  for(int i=0;i<sv.x.nth;i++){ Theme *t=sv.x.th+i; int cur=th_is_cur(t); rrect(20,y,320,62,20,held(20,y,190,62)?mix(cCard,cFg,.07f):cCard); int wl=t->wallH>=0?t->wallH&7:0; disc(52,y+31,19,WALL[wl].bg); disc(58,y+36,9,t->accent>=0?(u32)t->accent:WALL[wl].accd); if(cur) check(52,y+31,16,WALL[wl].on); ufit(82,y+36.5f,16.5f,1,cFg,0,138,t->name);
    if(small(248,y+31,Y_FILES,0)){ int f=th_file(t); if(f>0) notify(A_FILES,tr("Theme saved in Documents"),fnm(f),f); else notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0); if(f>0&&caps&CAP_EXPORT){ char n[40]={0}; cat(n,t->name); cat(n,".json"); hal_export(n,thf,slen(thf)); } }
    disc(306,y+31,19,held(284,y+9,44,44)?cSub:cSoft); cross(306,y+31,5.5f,2.8f,cFg); if(tap(283,y+8,46,46)){ click(); thSel=i; askyes("Delete this theme?",th_del); } if(tap(20,y,200,62)){ click(); static Theme q; q=*t; th_more(t,1); th_put(&q); } y+=70; }
  if(!sv.x.nth){ tfit(38,y+10,14,0,cSub,0,304,"Change anything you like, then save it here."); y+=26; } if(sv.x.nth<6){ if(button(20,y+4,320,48,"Save this look",1)) askname("Name of the theme","",tm_save); y+=64; } else { tfit(38,y+10,14,0,cSub,0,304,"Six themes fit here. Delete one to save another."); y+=28; }
  if(caps&CAP_IMPORT&&sv.x.nth<6&&row(&y,"Add a theme file","From this device",-2)) hal_import(0);
  for(int i=D_BIN+1,s=0;i<FN&&s<6&&sv.x.nth<6;i++) if(dk.nd[i].type==2&&seq(ext(dk.nd[i].name),".theme")&&!fs_under(i,D_BIN)){ int have=0; for(int j=0;j<sv.x.nth;j++){ int n=slen(sv.x.th[j].name),m=1; for(int q=0;q<n;q++) m&=dk.nd[i].name[q]==sv.x.th[j].name[q]; have|=m; } if(have) continue; s++; if(row(&y,dk.nd[i].name,"Theme file. Tap to add",-2)&&!th_read((char*)fs_data(i),dk.nd[i].len)) notify(A_SET,tr("That is not a DottiOS theme"),tr("Nothing was changed"),0); }
  y+=8; head(&y,"Ready to use"); for(int i=0;i<NPRE;i++){ static Theme t; th_pre(i,&t); float x=24+(i&1)*162,q=y+(i>>1)*142; themecard(x,q,150,130,&t,th_is_cur(&t)); if(tap(x,q,150,130)){ th_put(&t); click(); } } y+=((NPRE+1)/2)*142+4;
  tfit(38,y+10,13.5f,0,cSub,0,304,"A theme sets colours, icons, wallpaper, clock and sounds."); tfit(38,y+29,13.5f,0,cSub,0,304,"Your own pictures are not part of a theme file."); y+=40; resetbtn(&y,P_THEME); *yy=y;
}

/* ---------- own colours ---------- */
static void hex6(char *b,u32 c){ b[0]=0; cat(b,"#"); for(int i=20;i>=0;i-=4){ char t[2]={"0123456789ABCDEF"[c>>i&15],0}; cat(b,t); } }
static int colrow(float *y,const char *n,int set,u32 cur){ rrect(20,*y,320,60,20,held(20,*y,230,60)?mix(cCard,cFg,.07f):cCard); disc(50,*y+30,16,cur); ring(50,*y+30,16,1.4f,cSoft); char b[10]; hex6(b,cur); tfit(80,*y+27,16,1,cFg,0,170,n); if(set) utext(80,*y+46,13,0,cSub,0,b); else tfit(80,*y+46,13,0,cSub,0,170,"From the theme"); int r=0; if(set){ disc(308,*y+30,16,cSoft); cross(308,*y+30,4.6f,2.4f,cFg); if(tap(284,*y+6,48,48)) r=2; } else chev(316,*y+30,5.5f,1,cSub); if(tap(20,*y,262,60)) r=1; if(r) click(); *y+=68; return r; }
static void pg_col(float *yy){
  float y=*yy; rrect(20,y,320,184,28,mix(cBg,cFg,.12f)); rrect(24,y+4,312,176,25,cBg); text(44,y+40,20,1,cFg,0,"This is how it looks"); rrect(40,y+54,280,46,16,cCard); tfit(56,y+82,15,0,cSub,0,240,"Smaller text on a card"); for(int i=0;i<3;i++) icon(i==0?A_NOTES:i==1?A_FILES:A_CLOCK,62+i*48,y+138,19); rrect(212,y+118,108,40,20,cAcc); tfit(266,y+143,15,1,cOn,1,96,"Button"); y+=200;
  int r=colrow(&y,"Background",sv.x.cbg!=0,cBg); if(r==1) pickf(&sv.x.cbg,cBg); else if(r){ sv.x.cbg=0; theme(); changed(); }
  r=colrow(&y,"Buttons",sv.accent>=0,cAcc); if(r==1){ if(sv.accent<0) sv.accent=(int)accent_raw(); pick((u32*)&sv.accent,acc_cb); } else if(r){ sv.accent=-1; theme(); changed(); }
  r=colrow(&y,"Text",sv.x.ctx!=0,cFg); if(r==1) pickf(&sv.x.ctx,cFg); else if(r){ sv.x.ctx=0; theme(); changed(); }
  r=colrow(&y,"Icon background",sv.x.cib!=0,sv.x.cib?sv.x.cib&0xffffff:look(A_NOTES).bg); if(r==1) pickf(&sv.x.cib,sv.x.cib?sv.x.cib&0xffffff:cAcc); else if(r){ sv.x.cib=0; changed(); }
  r=colrow(&y,"Icon symbol",sv.x.cic!=0,sv.x.cic?sv.x.cic&0xffffff:look(A_NOTES).fg); if(r==1) pickf(&sv.x.cic,sv.x.cic?sv.x.cic&0xffffff:0xffffff); else if(r){ sv.x.cic=0; changed(); }
  tfit(38,y+10,13.5f,0,cSub,0,304,"If text would be hard to read, it is made a little"); tfit(38,y+29,13.5f,0,cSub,0,304,"lighter or darker by itself."); y+=42; resetbtn(&y,P_COL); *yy=y;
}

/* ---------- app names ---------- */
static void namefield(float y,int a){ char *b=nmbuf(a); int own=ownname(a)!=0; rrect(20,y,320,56,20,cCard); Clip c=clip(30,y,250,56); if(fBuf==b){ float w=utextw(17,1,b),sh=fmx(0,w-226),e=utext(40-sh,y+34,17,1,cFg,0,b); if(!b[0]) utext(40,y+34,17,0,cSub,0,basename_(a)); if(((now-fT0)/530)%2==0) rect(e+1,y+17,2,22,cAcc); anim=1; } else ufit(40,y+34,17,1,own?cFg:cSub,0,236,aname(a)); unclip(c); if(own||b[0]){ disc(310,y+28,15,cSoft); cross(310,y+28,4.4f,2.4f,cFg); if(tap(284,y+2,54,52)){ memset(b,0,24); fCar=0; blur(); changed(); click(); } } else if(fBuf!=b) sym(Y_PAINT,310,y+28,.5f,cSub,cSub,cCard); if(tap(20,y,262,56)){ focus(b,24,1); autoshift(); click(); } }
static void pg_apps(float *yy){
  float y=*yy; rrect(20,y,320,96,24,cCard); static const u8 A[4]={A_NOTES,A_GALLERY,A_CALC,A_CAL}; for(int i=0;i<4;i++){ icon(A[i],62+i*78.6f,y+38,20); ufit(62+i*78.6f,y+80,12.5f,0,cFg,1,74,aname(A[i])); } y+=108;
  if(row(&y,"Show Dotti on system apps",sv.x.plain?"Off: Notes":"On: DottiNotes",!sv.x.plain)){ sv.x.plain=!sv.x.plain; changed(); } y+=6; head(&y,"Tap an app to rename it");
  for(int i=0;i<NAPPS;i++) if(hasapp(i)){ int own=ownname(i)!=0; rrect(20,y,320,60,20,held(20,y,320,60)?mix(cCard,cFg,.07f):cCard); icon(i,52,y+30,20); ufit(84,y+(own?28:36),16.5f,1,cFg,0,210,aname(i)); if(own) ufit(84,y+47,13,0,cSub,0,210,basename_(i)); chev(318,y+30,5.5f,1,cSub); if(tap(20,y,320,60)){ sApp=i; sPar=P_APPS; go(P_ICON); click(); } y+=68; } resetbtn(&y,P_APPS); *yy=y;
}
/* a box for emoji: opens the emoji page of the keyboard. the text starts after a mark, so it is never taken for the name of a picture */
static int emobox(float *y,const char *head_,char *b,int cap){ int ch=0; rrect(20,*y,320,56,20,cCard); int on=b[0]==1; if(on&&(b[1]||fBuf==b+1)){ Clip c=clip(30,*y,300,56); float e=utext(40,*y+36,22,0,cFg,0,b+1); if(fBuf==b+1){ anim=1; if(((now-fT0)/530)%2==0) rect(e+1,*y+15,2,26,cAcc); } unclip(c); } else tfit(40,*y+34,16,0,cSub,0,280,head_);
  if(tap(20,*y,320,56)){ if(!on){ memset(b,0,cap); b[0]=1; } focus(b+1,cap-2,1); 
#ifdef PHONEAPP
    kbEmo=1;
#endif
    ch=1; click(); } if(on&&!b[1]&&fBuf!=b+1){ b[0]=0; ch=1; } *y+=66; return ch; }
static void pg_ipic(float *yy){
  float y=*yy,x=24; int any=0; int cur=ipnode(sApp); for(int i=FN-1;i>0&&any<8;i--) if(dk.nd[i].type==2&&!dk.nd[i].src&&dk.nd[i].parent==D_PICS&&dk.nd[i].name[0]!='.'&&fkind(i)==K_PIC){ Surf *s=thumb(i); if(cur==i) rrect(x-3,y-3,76,76,18,cAcc); if(s) cover(s,x,y,70,70,16); else rrect(x,y,70,70,16,cCard); if(tap(x,y,70,70)){ if(cur==i) memset(sv.x.ipic[sApp],0,40); else memcpy(sv.x.ipic[sApp],dk.nd[i].name,40); changed(); click(); } x+=80.6f; if(++any%4==0){ x=24; y+=80; } } if(any%4) y+=80;
  if(!any){ tfit(38,y+12,14,0,cSub,0,304,"Your photos and drawings appear here."); y+=24; } else { tfit(38,y+8,13.5f,0,cSub,0,304,cur>0?"Tap the picture again to take it off.":"Tap a picture to use it as this icon."); y+=20; } if(caps&CAP_IMPORT){ if(button(20,y+2,320,46,"Add photo",0)) hal_import(1); y+=56; } *yy=y;
}

/* ---------- lock screen parts ---------- */
#ifdef PHONEAPP
void h_glretry(void);
#endif
static void pg_glass(float *yy){ float y=*yy; static const char *M[3]={"Off","Matt glass","Liquid Glass"}; static float sx=180,sy=0;
  /* the live preview: straight lines, so the bending can be seen */
  { Clip c=clip(20,y,320,190); rrect(20,y,320,190,28,mix(cCard,cFg,.04f)); static const u32 K[5]={0xff6b4a,0xffd23f,0x2bb673,0x3a63f0,0xd13b66}; for(int i=0;i<13;i++) rect(28+i*25,y,8,190,K[i%5]); for(int i=0;i<4;i++) rect(20,y+22+i*46,320,4,cFg); float gy=y+95+sy; pane_x(sx-105,gy-42,210,84,38,cFg,cCard); text(sx,gy-4,19,1,cFg,1,"Liquid Glass"); tfit(sx,gy+18,13.5f,0,cFg,1,170,"Drag me"); unclip(c); static float x0,y0; if(press(sx-105,gy-42,210,84)){ In.own=O_PAINT+90; x0=sx; y0=sy; } if(ion&&In.own==O_PAINT+90){ sx=clampf(x0+In.x-In.sx,100,260); sy=clampf(y0+In.y-In.sy,-60,60); anim=1; } y+=204; }
  int q=seg(y,3,M,2-sv.x.y.gl); if(q>=0){ sv.x.y.gl=2-q;
#ifdef PHONEAPP
    if(q) h_glretry();
#endif
    relook(); } y+=62;
  if(!glassCan()) { tfit(38,y+4,13.5f,0,cSub,0,304,"Too slow for glass here, so panels are solid"); y+=26; }
  if(row(&y,"Reduce transparency","Solid panels everywhere",sv.x.y.grm)){ sv.x.y.grm=!sv.x.y.grm; relook(); }
  static const char *N[6]={"Transparency","Refraction","Blur","Tint","Glint","Motion"}; static const float D[6]={.62f,.62f,.16f,.30f,.62f,.6f}; for(int i=0;i<6;i++){ if(sv.x.y.gl==1&&(i==1||i==4)) continue; int v0=sv.x.y.gset[i]; head(&y,N[i]); float v=slider(y,v0?(v0-1)/100.f:D[i],80+i); if(v>=0){ sv.x.y.gset[i]=1+(int)(v*100); changed(); } y+=60; }
#ifdef PHONEAPP
  if(gperf>0){ char b[90]={0}; static const char *Q[4]={"simplest","simple","no colour split","full"}; cat(b,tr("One frame takes")); cat(b," "); cati(b,(int)gperf); cat(b,"."); cati(b,(int)(gperf*10)%10); cat(b," ms, "); cat(b,tr(Q[sv.x.y.glq&3])); utext(24,y+10,13.5f,0,cSub,0,b); y+=22; tfit(38,y+8,13,0,cSub,0,304,"Measured on this phone. When it is slow, DottiOS lowers the quality."); y+=26; }
#endif
  resetbtn(&y,P_GLASS); *yy=y; }
static void qt_sym(int t,float x,float y,float r,u32 f,u32 bg);
static const char *LWN[6]={"None","Battery","Weather","Next alarm","Next event","To-do"};
static const char *CKF[5]={"Round","Roboto","Lora","Comic","Type"}; static const u8 CKM[5]={0,2,3,4,1}; static int ckf_at(void){ for(int i=0;i<5;i++) if(CKM[i]==sv.x.y.clkfn) return i; return 0; } static void ckf_set(int i){ sv.x.y.clkfn=CKM[i]; }
static void pg_lock(float *yy){
  float y=*yy; head(&y,"Clock position"); static const char *P[2]={"Top","Lower"}; int q=seg(y,2,P,sv.x.lkpos); if(q>=0){ sv.x.lkpos=q; changed(); } y+=62; if(row(&y,"Date",0,!sv.x.lkdate)){ sv.x.lkdate=!sv.x.lkdate; changed(); }
  y+=6; head(&y,"Message"); char *b=sv.x.lkmsg; rrect(20,y,320,56,20,cCard); { Clip c=clip(30,y,300,56); if(b[0]||fBuf==b){ float w=utextw(16,0,b),sh=fBuf==b?fmx(0,w-280):0; float e=fBuf==b?utext(40-sh,y+34,16,0,cFg,0,b):ufit(40,y+34,16,0,cFg,0,280,b); if(fBuf==b){ anim=1; if(((now-fT0)/530)%2==0) rect(e+1,y+17,2,22,cAcc); } } else tfit(40,y+34,16,0,cSub,0,280,"For example your phone number"); unclip(c); } if(tap(20,y,320,56)){ focus(b,43,1); autoshift(); sS[P_LOCK].y=fmx(0,y-200); click(); } y+=70;
  head(&y,"Quick buttons"); static int open=-1; for(int k=0;k<2;k++){ int a=sv.x.sc[k]; if(row(&y,k?"Right corner":"Left corner",a==200?tr("Torch"):a>0&&hasapp(a-1)?aname(a-1):tr("None"),-2)) open=open==k?-1:k; if(open==k){ int L[NAPP+2],n=0; L[n++]=0; if(caps&CAP_TORCH) L[n++]=200; for(int i=0;i<NAPPS;i++) if(hasapp(i)) L[n++]=i+1; int rw=(n+5)/6; rrect(20,y,320,rw*52+10.f,26,cCard); for(int i=0;i<n;i++){ float x=50+(i%6)*52,yc=y+31+(i/6)*52; if(L[i]==a) shape(0,x,yc,24,cAcc); if(!L[i]){ disc(x,yc,19,cSoft); cross(x,yc,6,2.8f,cFg); } else if(L[i]==200){ chip(x,yc,20,0x3a3f4a); qt_sym(4,x,yc,22,0xffffff,0x3a3f4a); } else icon(L[i]-1,x,yc,20); if(tap(x-26,yc-26,52,52)){ sv.x.sc[k]=L[i]; open=-1; changed(); click(); } } y+=rw*52+20; } }
  y+=6; head(&y,"Widgets under the clock"); for(int t=1;t<6;t++){ int at=-1; for(int i=0;i<4;i++) if(sv.x.y.lw[i]==t) at=i; if(row(&y,LWN[t],0,at>=0)){ if(at>=0){ for(int i=at;i<3;i++) sv.x.y.lw[i]=sv.x.y.lw[i+1]; sv.x.y.lw[3]=0; } else for(int i=0;i<4;i++) if(!sv.x.y.lw[i]){ sv.x.y.lw[i]=t; break; } changed(); } } tfit(38,y+6,13,0,cSub,0,304,"Up to four, shown when they have something to say."); y+=22;
  if(sv.clk<2){ head(&y,"Clock font"); int q=seg(y,NFONT>2?5:1,CKF,ckf_at()); if(q>=0){ ckf_set(q); changed(); } y+=58; }
  if(sv.pinlen&&row(&y,"Hide what notifications say","While the screen is locked with a PIN",!sv.x.y.pv)){ sv.x.y.pv=!sv.x.y.pv; changed(); } y+=6; *yy=y;
}

/* ---------- quick settings buttons ---------- */
#define NQT 12
static const char *QTN[NQT]={"Dark","Sound","Night light","Quiet","Torch","Settings","Lock","Power","Find","Screenshot","New note","Timer"};
static int qt_ok(int t){ return t!=4||caps&CAP_TORCH; }
static int qt_at(int i){ int t=sv.x.qsl[i]-1; if(t>=0&&t<NQT&&qt_ok(t)) return t; static const u8 D[8]={0,1,2,3,4,5,6,7}; t=D[i]; return qt_ok(t)?t:8; }
static void qt_sym(int t,float x,float y,float r,u32 f,u32 bg){ float k=r/31; if(t==13){ ring(x,y,9*k,2.8f*k,f); rect(x+3*k,y-12*k,10*k,9*k,bg); float p[6]={x+2*k,y-4*k,x+12*k,y-4*k,x+10*k,y-13*k}; poly(p,3,f); return; }
  if(t==20){ for(int q=0;q<3;q++) for(int i=0;i<12;i++){ float a=-.82f+i*.1367f,b=a+.1367f,R_=(6.5f+q*5.6f)*k; if(!q){ disc(x,y+9*k,2.9f*k,f); } line(x+fsin(a)*R_,y+9*k-fcos(a)*R_,x+fsin(b)*R_,y+9*k-fcos(b)*R_,2.9f*k,f); } return; }
  if(t==21){ line(x-6*k,y-6*k,x+6*k,y+6*k,2.5f*k,f); line(x+6*k,y+6*k,x,y+12*k,2.5f*k,f); line(x,y+12*k,x,y-12*k,2.5f*k,f); line(x,y-12*k,x+6*k,y-6*k,2.5f*k,f); line(x+6*k,y-6*k,x-6*k,y+6*k,2.5f*k,f); return; }
  if(t==22){ for(int q=0;q<4;q++) rrect(x+(-12.5f+q*6.6f)*k,y+(9-(q+1)*4.6f)*k,4.6f*k,(q+1)*4.6f*k,1.4f*k,f); return; }
  if(t==23){ rrect(x-12*k,y-6.5f*k,22*k,13*k,4*k,f); rrect(x+11*k,y-2.4f*k,2.6f*k,5*k,1*k,f); line(x-1*k-4*k,y,x+3*k,y,2.4f*k,bg); line(x-1*k,y-4*k,x-1*k,y+4*k,2.4f*k,bg); return; }
  if(t==24){ sym(Y_MOON,x,y,.78f*k,f,f,bg); return; } if(t==0||t==1||t==2) sym(t==0?Y_MOON:t==1?Y_MUSIC:Y_SUN,x,y,.8f*k,f,f,bg); else if(t==3){ disc(x,y,11*k,f); line(x-5*k,y,x+5*k,y,3.6f*k,bg); } else if(t==4) sym(Y_BOLT,x,y,.8f*k,f,f,bg); else if(t==5) sym(Y_SET,x,y,.78f*k,f,f,bg);
  else if(t==6){ ring(x,y-4*k,5.5f*k,2.6f*k,f); rrect(x-8.5f*k,y-3*k,17*k,13*k,4*k,f); disc(x,y+3.5f*k,2*k,bg); } else if(t==7){ ring(x,y+k,9*k,3*k,f); rect(x-4*k,y-11*k,8*k,9*k,bg); line(x,y-10*k,x,y,3.2f*k,f); } else if(t==8){ ring(x-2*k,y-2*k,8*k,3*k,f); line(x+4.5f*k,y+4.5f*k,x+10*k,y+10*k,3.4f*k,f); }
  else if(t==9){ rrect(x-12*k,y-8*k,24*k,17*k,4.5f*k,f); disc(x,y+k,4.8f*k,bg); } else if(t==10) sym(Y_NOTES,x,y,.72f*k,f,f,bg); else { ring(x,y+k,9.5f*k,2.8f*k,f); line(x,y+k,x+4*k,y-3*k,2.6f*k,f); line(x,y-12*k,x,y-9*k,3*k,f); } }
static void qt_draw(int t,float x,float y,float r,u32 bg,u32 f){ disc(x,y,r,bg); qt_sym(t,x,y,r,f,bg); }
static int ccAsk;
static void pg_qs(float *yy){ float y=*yy; if(row(&y,"Edit the control centre","Move, resize, add or take away its tiles",-2)) ccAsk=1; if(row(&y,"Put the first tiles back",0,-1)){ sv.x.y.ccn=0; changed(); } y+=8; tfit(38,y+4,13.5f,0,cSub,0,304,"Swipe down at the top right corner to open it."); y+=14; tfit(38,y+10,13.5f,0,cSub,0,304,"Anywhere else at the top opens the notifications."); y+=34; if(row(&y,"Group notifications by app",0,!sv.x.y.grp)){ sv.x.y.grp=!sv.x.y.grp; changed(); } *yy=y; }

/* ---------- fonts, corners, animation style, navigation ---------- */
static void pg_disp1(float *yy){
  float y=*yy; head(&y,"Font"); static const char *N[5]={"Inter","Typewriter","Roboto","Lora","Comic Relief"}; for(int i=0;i<NFONT;i++){ LR(y,52); setfont(i); utext(40,y+33,18,1,cFg,0,N[i]); float x=40+utextw(18,1,N[i])+14; ufit(x,y+33,15,0,cSub,0,280-x,"Áá Őő Üü 0123"); setfont(sv.x.font); if(sv.x.font==i){ disc(312,y+26,12,cAcc); check(312,y+26,11,cOn); } if(tap(20,y,320,52)){ sv.x.font=i; theme(); changed(); click(); } y+=58; } y+=8;
  head(&y,"Corners"); static const char *C[3]={"Round","Softer","Sharp"}; int q=seg(y,3,C,sv.x.rnd%3); if(q>=0){ sv.x.rnd=q; theme(); changed(); } y+=68; *yy=y;
}
static void pg_disp2(float *yy){
  float y=*yy; head(&y,"Apps open with"); static const char *A[3]={"Zoom","Fade","Slide"}; int q=seg(y,3,A,sv.x.astyle%3); if(q>=0){ sv.x.astyle=q; changed(); } y+=68; head(&y,"Navigation"); static const char *N[2]={"Gestures","Buttons"}; q=seg(y,2,N,sv.x.nav); if(q>=0){ sv.x.nav=q; relook(); } y+=58; tfit(38,y+10,13.5f,0,cSub,0,304,sv.x.nav?"Back, Home and Recent apps at the bottom":"Swipe up from the bottom edge"); y+=34; *yy=y;
}

/* ---------- system pages: notifications, battery, accessibility, default apps, permissions, files, update ---------- */
static int hourin(int a,int b){ int h=lt/3600%24; return a==b?1:a<b?h>=a&&h<b:h>=a||h<b; }
static int quietNow(void){ return sv.quiet||(sv.x.dndOn&&hourin(sv.x.dndA,sv.x.dndB)); }
static int warmNow(void){ return sv.warm||(sv.x.nlOn&&hourin(sv.x.nlA,sv.x.nlB)); }
static void hours(float *y,u8 *a,u8 *b){ rrect(20,*y,320,60,20,cCard); for(int k=0;k<2;k++){ u8 *v=k?b:a; float x=100+k*160; char t[12]; clockstr(t,*v*3600); tfit(x,*y+20,12,0,cSub,1,80,k?"Until":"From"); utext(x,*y+44,18,1,cFg,1,t); chev(x-52,*y+31,6,-1,cFg); chev(x+52,*y+31,6,1,cFg); if(tap(x-78,*y,54,60)){ *v=(*v+23)%24; changed(); click(); } if(tap(x+26,*y,54,60)){ *v=(*v+1)%24; changed(); click(); } } *y+=68; }
static void pg_notif(float *yy){ float y=*yy; if(row(&y,"Do not disturb","No sound and no pop-ups",sv.quiet)){ sv.quiet=!sv.quiet; changed(); } if(row(&y,"Every night","Turns on by itself",sv.x.dndOn)){ sv.x.dndOn=!sv.x.dndOn; if(sv.x.dndA==sv.x.dndB){ sv.x.dndA=22; sv.x.dndB=7; } changed(); } if(sv.x.dndOn) hours(&y,&sv.x.dndA,&sv.x.dndB); tfit(38,y+8,13.5f,0,cSub,0,304,"Alarms and timers always ring."); y+=26; if(row(&y,"On the lock screen",0,sv.locknt)){ sv.locknt=!sv.locknt; changed(); } y+=6; head(&y,"Which apps may notify you"); static const u8 A[9]={A_CLOCK,A_CAL,A_TODO,A_FILES,A_GALLERY,A_NOTES,A_WX,A_WEB,A_SET}; for(int i=0;i<9;i++) if(hasapp(A[i])){ int a=A[i],on=!(sv.x.noNt[a>>3]>>(a&7)&1); LR(y,56); icon(a,50,y+28,18); ufit(80,y+34,16.5f,1,cFg,0,180,aname(a)); toggle(272,y+14,on); if(tap(20,y,320,56)){ sv.x.noNt[a>>3]^=1<<(a&7); changed(); click(); } y+=64; } *yy=y; }
static void pg_batt(float *yy){ float y=*yy; char b[60]={0}; rrect(20,y,320,120,30,cCard); if(batt>=0){ cati(b,(int)(batt*100+.5f)); cat(b,"%"); utext(40,y+62,46,1,cFg,0,b); tfit(320,y+56,15,0,cSub,2,170,battCh?"Charging":"On battery"); rrect(40,y+82,280,18,9,cSoft); rrect(40,y+82,fmx(18,280*batt),18,9,batt<.16f?0xe5472d:0x2bb673); } else { tfit(180,y+66,16,0,cSub,1,290,"This device does not say how full it is"); } y+=132;
  head(&y,"Last 24 hours"); rrect(20,y,320,150,26,cCard); int n=0; for(int i=0;i<144;i++) if(sv.x.bat[i]){ n++; float v=(sv.x.bat[i]-1)/100.f,h=fmx(3,v*104); rrect(38+i*1.96f,y+126-h,1.7f,h,.8f,v<.16f?0xe5472d:cAcc); } if(!n) tfit(180,y+80,14.5f,0,cSub,1,280,"The chart fills while DottiOS is open."); else { tfit(38,y+142,11.5f,0,cSub,0,100,"24 h ago"); tfit(320,y+142,11.5f,0,cSub,2,100,"Now"); } y+=162; head(&y,"Busiest apps since the start"); u32 tot=0; int L[NAPP],m=0; for(int i=0;i<NAPP;i++) if(cpu[i]>2000){ L[m++]=i; tot+=cpu[i]; } for(int i=1;i<m;i++) for(int j=i;j>0&&cpu[L[j]]>cpu[L[j-1]];j--){ int t=L[j]; L[j]=L[j-1]; L[j-1]=t; } for(int k=0;k<m&&k<5;k++){ LR(y,54); icon(L[k],48,y+27,16); ufit(74,y+33,15.5f,1,cFg,0,180,aname(L[k])); b[0]=0; cati(b,(int)(cpu[L[k]]*100.f/tot+.5f)); cat(b,"%"); utext(320,y+33,15,1,cSub,2,b); y+=62; } tfit(38,y+8,13.5f,0,cSub,0,304,"Dark mode, lower brightness and calm screens use less."); y+=24; *yy=y; }
static void pg_acc(float *yy){ float y=*yy; rrect(20,y,320,88,24,cCard); text(40,y+36,19,1,cFg,0,"Text size preview"); tfit(40,y+62,15,0,cSub,0,280,"This is how small text will look."); y+=102; head(&y,"Text size"); static const char *F[4]={"Small","Normal","Large","Huge"}; int q=seg(y,4,F,sv.fsz); if(q>=0){ sv.fsz=q; theme(); changed(); } y+=64; if(row(&y,"High contrast","Black and white, stronger colours",sv.x.hc)){ sv.x.hc=!sv.x.hc; theme(); changed(); } if(row(&y,"Reduced motion","Screens change without moving",sv.x.rm)){ sv.x.rm=!sv.x.rm; theme(); changed(); } if(row(&y,"Navigation buttons","Back, Home and Recent apps at the bottom",sv.x.nav)){ sv.x.nav=!sv.x.nav; relook(); } if(caps&CAP_VIB&&row(&y,"Test vibration",0,-1)) hal_vib(200); *yy=y; }
static const char *DFN[4]; static const u8 DFA[4][2];
static void pg_def(float *yy){ float y=*yy; for(int k=0;k<4;k++){ int a=DFA[k][0],b=DFA[k][1]; if(k==2) continue; if(!hasapp(a)&&!hasapp(b)) continue; rrect(20,y,320,112,24,cCard); tfit(40,y+30,16,1,cFg,0,280,DFN[k]); for(int s=0;s<2;s++){ int id=DFA[k][s]; if(!hasapp(id)) continue; int on=(sv.x.defs[k]&1)==s; float x=32+s*150; rrect(x,y+44,146,54,20,on?mix(cCard,cAcc,.28f):cSoft); icon(id,x+26,y+71,16); ufit(x+48,y+76,13.5f,on,cFg,0,92,aname(id)); if(tap(x,y+44,146,54)){ sv.x.defs[k]=s; changed(); click(); } } y+=120; } *yy=y; }
static void pg_perm(float *yy){ float y=*yy; if(caps&CAP_MIC&&row(&y,"Microphone",aname(A_REC),!sv.x.noMic)){ sv.x.noMic=!sv.x.noMic; changed(); } if(caps&CAP_ASK&&row(&y,"Web search with Claude","Search and Weather use it",!sv.x.noLoc)){ sv.x.noLoc=!sv.x.noLoc; changed(); } y+=6; if(caps&CAP_PHONE){ if(row(&y,"Files and photos on this phone",caps&CAP_LOCKED?"Not allowed yet":caps&CAP_PART?"Photos and videos only":"All files",-2)) hal_x(XPERM,0,0,0,0); } if(caps&(CAP_REAL|CAP_SD|CAP_PHONE)){ head(&y,"Your own photos, music and files"); static const u8 A[4]={A_GALLERY,A_MUSIC,A_VIDEO,A_NOTES}; for(int i=0;i<4;i++) if(hasapp(A[i])){ int a=A[i],on=!(sv.x.noFil[a>>3]>>(a&7)&1); LR(y,56); icon(a,50,y+28,18); ufit(80,y+34,16.5f,1,cFg,0,180,aname(a)); toggle(272,y+14,on); if(tap(20,y,320,56)){ sv.x.noFil[a>>3]^=1<<(a&7); dkgen++; changed(); click(); } y+=64; } } tfit(38,y+10,13.5f,0,cSub,0,304,"All apps are part of DottiOS. Off means they do not look."); y+=30; *yy=y; }
static void pg_upd(float *yy){ float y=*yy; rrect(20,y,320,96,26,cCard); logo(70,y+48,.66f,1); utext(114,y+44,22,1,cFg,0,"DottiOS " VER); tfit(114,y+68,14,0,cSub,0,214,caps&CAP_PHONE?"Installed as an Android app":caps&CAP_SD?"Installed as the phone’s recovery system":"This page always opens the newest version"); y+=110; head(&y,"How updates work"); { const char *u=tr(caps&CAP_PHONE?"Settings, This phone, Updates looks for a new version and installs it over this one. Notes, files and settings stay.":caps&CAP_LIGHT?"A new version is a new file that you flash with Odin, the same way as the first time. DottiOS never writes to the phone’s own system by itself. Your notes and files stay on the SD card.":"When a new version is ready, close this page and open it again. Notes, files and settings carry over."); float h=20+lines(u,14.5f,286)*21*(FS>1?FS:1); rrect(20,y,320,h,24,cCard); flow(u,38,y+10,286,14.5f,21,0,cFg,-1,0,0,0,0); y+=h+12; } if(caps&CAP_PHONE){ if(button(20,y,320,50,"Open the download page",1)){ static const char *U="https://github.com/ceonandi/DottiOS/releases/latest"; hal_x(XTAB,0,0,U,slen(U)); } y+=62; } head(&y,"What is new"); static const char *NN[5]={"A new look with its own icons and wallpapers","Control centre with tiles you can move and resize","Notifications in groups, widgets on the lock screen","Edit the home screen by holding an empty place","1,906 emoji, 1,002 of them drawn by Nandi"},*N1[3]={"Dotti only on the nine system apps","Big buttons to add photos and folders","DottiSearch says it is a preview here"},*N2[3]={"Dotti only on the nine system apps","Your real folders in DottiFiles","Your real photos and albums in DottiPics"};  const char **N=NN; int nn=5; (void)N1; (void)N2; rrect(20,y,320,nn*30+20.f,24,cCard); for(int i=0;i<nn;i++){ disc(40,y+24+i*30,3.6f,cAcc); tfit(54,y+29+i*30,13.5f,0,cFg,0,276,N[i]); } y+=nn*30+34; *yy=y; }
static void pg_nl(float *yy){ float y=*yy; head(&y,"Night light"); if(row(&y,"Warmer colours now",0,sv.warm)){ sv.warm=!sv.warm; changed(); } if(row(&y,"Every evening","Turns on by itself",sv.x.nlOn)){ sv.x.nlOn=!sv.x.nlOn; if(sv.x.nlA==sv.x.nlB){ sv.x.nlA=20; sv.x.nlB=7; } changed(); } if(sv.x.nlOn) hours(&y,&sv.x.nlA,&sv.x.nlB); static const char *N[3]={"Light","Medium","Strong"}; static const u8 M[3]={1,0,2}; int c=sv.x.nlS==1?0:sv.x.nlS==2?2:1,q=seg(y,3,N,c); if(q>=0){ sv.x.nlS=M[q]; changed(); } y+=66; *yy=y; }
#ifdef PHONEAPP
static void switch_app(int id); static int hold(float x,float y,float w,float h,int ms);
#include "phone.c"
#endif
static void app_set(void){
#ifdef PHONEAPP
  if(sPg==P_PHONE){ xpage(A_SET); return; }
#endif
  int o2=ion; if(pk.on||dlg.on||ask.on) ion=0; int p=sPg; Clip c=clip(0,34,W,H-34); scroll(&sS[p],0,34,W,H-34,sHt[p]); float o=OY; OY-=sS[p].y; float y; char b[80];
  static const char *PT[NPAGE]={"Settings","Wallpaper and colours","Wallpaper","Icons","Edit icon","Home screen","Lock screen","Display","Sound","Date and time","Language","Storage","About","Themes","Colours","Apps","Control centre","Notifications","Battery","Accessibility","Default apps","Permissions","System update","This phone","Liquid Glass"};
  if(p==P_MAIN){ atitle(A_SET,312); y=120;
    rrect(20,y,320,78,28,cCard); disc(60,y+39,24,cAcc); b[0]=0; if(sv.name[0]){ const char *q=sv.name; int cp=utf8(&q); int n=(int)(q-sv.name); memcpy(b,sv.name,n); b[n]=0; cap1(b); (void)cp; utext(60,y+47,22,1,cOn,1,b); } else sym(Y_PERSON,60,y+39,.72f,cOn,cOn,cAcc);
    static char nm[28]; if(fBuf==nm){ Clip q=clip(96,y,190,78); float e=utext(96,y+45,19,1,cFg,0,nm); if(((now-fT0)/530)%2==0) rect(e+1,y+26,2,24,cAcc); unclip(q); anim=1; if(!seq(nm,sv.name)){ memcpy(sv.name,nm,28); changed(); } if(button(262,y+20,66,38,"Done",1)) blur(); } else { ufit(96,y+36,19,1,cFg,0,220,sv.name[0]?sv.name:tr("Your name")); tfit(96,y+57,13.5f,0,cSub,0,220,"Tap to change"); if(tap(20,y,320,78)){ memcpy(nm,sv.name,28); focus(nm,27,1); click(); } } y+=90;
    if(rowi(&y,Y_STAR,0xf2b705,"Themes","Everything together, save your own")) go(P_THEME);
    if(rowi(&y,Y_PAINT,0xff6f9c,"Wallpaper and colours","Light, dark, own colours")) go(P_LOOK);
    if(rowi(&y,Y_GEM,0x4aa8d8,"Liquid Glass","How clear, how strongly it bends")) go(P_GLASS);
    if(rowi(&y,Y_DOTS,0x3a63f0,"Icons","Packs, shapes, size, your pictures")) go(P_ICONS);
    if(rowi(&y,Y_DOTS,0x6d28d9,"Apps","Names, with or without Dotti")) go(P_APPS);
    if(caps&CAP_PHONE&&rowi(&y,Y_CAM,0x24302e,"This phone","Updates, calls, alarms, locks, backups")){ go(P_PHONE);
#ifdef PHONEAPP
      pgFor=-1; pgApp=-1;
#endif
    }
    if(rowi(&y,Y_HOUSE,0x12a594,"Home screen","Grid size, names, layout")) go(P_HOME);
    if(rowi(&y,Y_KEY,0x8a5bd6,"Lock screen","Clock, message, shortcuts, PIN")) go(P_LOCK);
    if(rowi(&y,Y_SET,0x0891b2,"Control centre","Tiles, sizes and order")) go(P_QSET);
    if(rowi(&y,Y_SUN,0xff8a1f,"Display","Fonts, corners, animations, navigation")) go(P_DISP);
    if(rowi(&y,Y_HEART,0xdb2777,"Accessibility","Text size, contrast, less motion")) go(P_ACC);
    if(rowi(&y,Y_FLAG,0xe5472d,"Notifications","Do not disturb, one app at a time")) go(P_NOTIF);
    if(rowi(&y,Y_BOLT,0x2bb673,"Battery","Level, last 24 hours, busy apps")) go(P_BATT);
    if(rowi(&y,Y_MUSIC,0xd13b66,"Sound","Sound sets and quiet mode")) go(P_SOUND);
    if(rowi(&y,Y_CLOCK,0x24302e,"Date and time","24-hour clock")) go(P_TIME);
    if(rowi(&y,Y_FLAG,0x2b8fe0,"Language",LNAME[sv.lang])) go(P_LANG);
    if(rowi(&y,Y_GEM,0x3a63f0,"Default apps","What opens pictures, text and pages")) go(P_DEF);
    if(rowi(&y,Y_KEY,0x15803d,"Permissions","Microphone, web search, your files")) go(P_PERM);
    if(rowi(&y,Y_SWAP,0x0891b2,"System update","Version and what is new")) go(P_UPD);
    if(rowi(&y,Y_FILES,0x5b6673,"Storage","Space used by your files")) go(P_STORE);
    if(rowi(&y,Y_SMILE,0x2bb673,"About","Version, setup, reset")) go(P_ABOUT); y+=40; if(fBuf==nm) y+=KBH;
  } else {
    int par=p==P_WALL||p==P_COL?P_LOOK:p==P_ICON?sPar:P_MAIN; if(back()){ blur(); go(par); OY=o; unclip(c); return; } tfit(24,124,29,1,cFg,0,312,PT[p]); y=144; undobtn();
    if(p==P_LOOK){
      float k=.34f,mw=W*k,mh=H*k,g=(W-2*mw)/3; mini(g,y,k,0); mini(g*2+mw,y,k,1); text(g+mw/2,y+mh+20,13.5f,0,cSub,1,"Home screen"); text(g*2+mw*1.5f,y+mh+20,13.5f,0,cSub,1,"Lock screen"); if(tap(g,y,mw,mh+26)){ sWhich=0; go(P_WALL); click(); } if(tap(g*2+mw,y,mw,mh+26)){ sWhich=1; go(P_WALL); click(); } y+=mh+36;
      if(row(&y,"Home wallpaper",0,-2)){ sWhich=0; go(P_WALL); } if(row(&y,"Lock wallpaper",0,-2)){ sWhich=1; go(P_WALL); } y+=8;
      head(&y,"Appearance"); modes(y); y+=164; if(sv.mode==2){ tfit(24,y-2,13.5f,0,cSub,0,312,"Dark from 19:00 to 7:00"); y+=16; }
      head(&y,"Accent colour"); accentrow(&y); if(row(&y,"Custom colour",0,-2)){ static u32 tmp; (void)tmp; if(sv.accent<0) sv.accent=(int)accent_raw(); pick((u32*)&sv.accent,acc_cb); }
      if(row(&y,"Separate colours","Background, buttons, text and icons",-2)) go(P_COL);
      if(row(&y,"Eye comfort","Warmer colours",sv.warm)){ sv.warm=!sv.warm; changed(); } resetbtn(&y,p);
    } else if(p==P_THEME) pg_theme(&y); else if(p==P_COL) pg_col(&y); else if(p==P_APPS) pg_apps(&y); else if(p==P_QSET) pg_qs(&y); else if(p==P_NOTIF) pg_notif(&y); else if(p==P_BATT) pg_batt(&y); else if(p==P_ACC) pg_acc(&y); else if(p==P_DEF) pg_def(&y); else if(p==P_PERM) pg_perm(&y); else if(p==P_UPD) pg_upd(&y);
    else if(p==P_WALL){
#ifdef PHONEAPP
      { char *b=sWhich?sv.picL:sv.picH; int *w=sWhich?&sv.wallL:&sv.wallH; static u32 h0; head(&y,"Emoji pattern"); if(emobox(&y,"Choose up to 8 emoji",b,40)){ if(b[0]==1) *w=-1; else *w=0; wallDirty=1; } u32 h=0; for(int i=0;i<40;i++) h=h*33+(u8)b[i]; if(h!=h0&&*w<0&&b[0]==1){ h0=h; wallDirty=1; } y+=4; }
#endif

      float k=.36f; mini((W-W*k)/2,y,k,sWhich); y+=H*k+22; static const char *T[2]={"Home screen","Lock screen"}; int q=seg(y,2,T,sWhich); if(q>=0) sWhich=q; y+=64;
      wallgrid(&y,sWhich,4,70); y+=6; if(row(&y,"Use on both screens",0,-1)){ if(sWhich){ sv.wallH=sv.wallL; memcpy(sv.picH,sv.picL,40); } else { sv.wallL=sv.wallH; memcpy(sv.picL,sv.picH,40); } wallDirty=1; theme(); changed(); }
      if(NAPPS>8){ int any=0; float x=24; head(&y,"Your pictures"); for(int i=1;i<FN&&any<8;i++) if(dk.nd[i].type==2&&!dk.nd[i].src&&dk.nd[i].parent==D_PICS&&dk.nd[i].name[0]!='.'&&fkind(i)==K_PIC){ Surf *s=thumb(i); if(s) cover(s,x,y,70,70,16); else rrect(x,y,70,70,16,cCard); if(tap(x,y,70,70)){ char *n=sWhich?sv.picL:sv.picH; memcpy(n,dk.nd[i].name,40); if(sWhich) sv.wallL=-1; else sv.wallH=-1; wallDirty=1; theme(); changed(); click(); } x+=80.6f; any++; if(any%4==0){ x=24; y+=80; } } if(!any){ tfit(38,y+16,14,0,cSub,0,304,"Your photos and drawings appear here."); y+=30; } else if(any%4) y+=80; y+=8; } resetbtn(&y,p);
    } else if(p==P_ICONS){
      rrect(20,y,320,208,30,cCard); for(int i=0;i<8;i++){ int a=i; icon(a,62+(i&3)*78.6f,y+52+(i>>2)*96,28); ufit(62+(i&3)*78.6f,y+98+(i>>2)*96,12,0,cFg,1,74,aname(a)); } y+=222;
      if(glassCan()&&sv.x.y.gl<2){ if(row(&y,"Glass icons","On the home screen, DottiOS apps only",sv.x.y.gico)){ sv.x.y.gico=!sv.x.y.gico; changed(); } y+=4; }
      head(&y,"Icon pack"); for(int i=0;i<NPACK;i++){ float x=24+(i%3)*106,yy=y+(i/3)*92; int on=sv.pack==i; rrect(x,yy,100,84,20,on?mix(cCard,cAcc,.22f):cCard); if(on) ring(x+86,yy+14,3,6,cAcc); for(int q=0;q<3;q++){ static const u8 A[3]={A_NOTES,A_SNAKE,A_BEATS}; Look l=packlook(A[q],i); icon_draw(l,x+25+q*25,yy+34,14.5f); } text(x+50,yy+70,13.5f,on,cFg,1,PKN[i]); if(tap(x,yy,100,84)){ sv.pack=i; changed(); click(); } } y+=196;
      head(&y,"Shape"); rrect(20,y,320,68,20,cCard); for(int i=0;i<NSHAPE;i++){ float x=44+i*38.8f; shape(i,x,y+34,15.5f,sv.shape==i?cAcc:mix(cSoft,cSub,.4f)); if(tap(x-19,y,38,68)){ sv.shape=i; changed(); click(); } } y+=84;
      head(&y,"Size"); { static const char *Z[3]={"Small","Normal","Large"}; static const u8 M[3]={1,0,2}; int c=sv.x.isz==1?0:sv.x.isz==2?2:1,q=seg(y,3,Z,c); if(q>=0){ sv.x.isz=M[q]; changed(); } y+=62; } if(row(&y,"Names under icons",0,sv.labels)){ sv.labels=!sv.labels; changed(); } y+=6;
      head(&y,"Change one app"); for(int i=0;i<NAPPS;i++) if(hasapp(i)){ LR(y,58); icon(i,52,y+29,20); ufit(84,y+34.5f,16.5f,1,cFg,0,sv.ic[i].on||sv.x.ipic[i][0]?138:210,aname(i)); if(sv.ic[i].on||sv.x.ipic[i][0]) tfit(300,y+34,13,0,cSub,2,80,"Changed"); chev(318,y+29,5.5f,1,cSub); if(tap(20,y,320,58)){ sApp=i; sPar=P_ICONS; go(P_ICON); click(); } y+=66; }
      resetbtn(&y,p);
    } else if(p==P_ICON){
      Look l=look(sApp); icon(sApp,180,y+56,52); ufit(180,y+136,18,1,cFg,1,300,aname(sApp)); y+=156;
      head(&y,"Name"); namefield(y,sApp); y+=66; head(&y,"Your picture"); pg_ipic(&y); y+=8;
#ifdef PHONEAPP
      head(&y,"Emoji"); emobox(&y,"Choose an emoji for the icon",sv.x.ipic[sApp],40);
#endif

      head(&y,"Shape"); rrect(20,y,320,68,20,cCard); for(int i=0;i<NSHAPE;i++){ float x=44+i*38.8f; shape(i,x,y+34,15.5f,l.shape==i?cAcc:mix(cSoft,cSub,.4f)); if(tap(x-19,y,38,68)){ sv.ic[sApp].shape=i; sv.ic[sApp].on|=1; changed(); click(); } } y+=84;
      head(&y,"Colour"); rrect(20,y,320,112,20,cCard); for(int i=0;i<10;i++){ static const u32 C[9]={0xe5472d,0xff8a1f,0xffcf33,0x2bb673,0x12a594,0x3a63f0,0x8a5bd6,0xff6f9c,0x24302e}; float x=50+(i%5)*65,yc=y+31+(i/5)*50; if(i<9){ disc(x,yc,19,C[i]); if(l.bg==C[i]) ring(x,yc,22.5f,2.6f,cFg); } else { for(int q=0;q<12;q++) disc(x+fsin(q*.5236f)*14,yc-fcos(q*.5236f)*14,5,hsv(q/12.f,.8f,.95f)); plus(x,yc,5,2.4f,cFg); } if(tap(x-30,yc-25,60,50)){ if(i<9){ sv.ic[sApp].bg=C[i]; sv.ic[sApp].on|=4; if(!(sv.ic[sApp].on&8)){ sv.ic[sApp].fg=contrast(C[i],0xffffff)>2?0xffffff:0x2e2300; sv.ic[sApp].on|=8; } changed(); click(); } else { sv.ic[sApp].bg=l.bg; pick(&sv.ic[sApp].bg,icbg_cb); } } } y+=120;
      if(row(&y,"Symbol colour",0,-2)){ sv.ic[sApp].fg=l.fg; pick(&sv.ic[sApp].fg,icfg_cb); } y+=6;
      head(&y,"Symbol"); int rows=(NSYM+5)/6; rrect(20,y,320,rows*52+12.f,20,cCard); for(int i=0;i<NSYM;i++){ float x=50+(i%6)*52,yc=y+32+(i/6)*52; int on=l.sym==i; if(on) disc(x,yc,23,cAcc); else disc(x,yc,21,cSoft); sym(i,x,yc,.62f,on?cOn:cFg,on?cOn:cSub,on?cAcc:cSoft); if(tap(x-26,yc-26,52,52)){ sv.ic[sApp].sym=i; sv.ic[sApp].on|=2; changed(); click(); } } y+=rows*52+26;
      if(button(20,y,320,48,"Reset this icon",0)){ sv.ic[sApp].on=0; memset(sv.x.ipic[sApp],0,40); memset(sv.x.nm[sApp],0,24); blur(); changed(); } y+=66; if(fBuf) y+=KBH;
    } else if(p==P_HOME){ if(caps&CAP_PHONE){ if(row(&y,"Use DottiOS as home screen","The same page switches back",-2)) hal_x(XPERM,2,0,0,0); tfit(38,y+8,13,0,cSub,0,304,"Your Android apps are in the App Library and in Find."); y+=26; }
      float k=.42f; mini((W-W*k)/2,y,k,0); y+=H*k+20; static const char *G[3]={"3 across","4 across","5 across"}; head(&y,"Grid"); int q=seg(y,3,G,sv.cols-3); if(q>=0){ sv.cols=q+3; layout_fix(); changed(); } y+=64;
      if(npages()>1){ static int ps; if(ps>=npages()) ps=0; head(&y,"Order of the pages"); int n=npages(); float w=320.f/n; if(w>64) w=64; for(int i=0;i<n;i++){ float x=180-n*w/2+i*w; int cnt=pgcount(i); rrect(x+3,y,w-6,62,12,i==ps?cAcc:cCard); char b[8]={0}; cati(b,i+1); utext(x+w/2,y+27,17,1,i==ps?cOn:cFg,1,b); b[0]=0; cati(b,cnt); utext(x+w/2,y+48,12,0,i==ps?cOn:cSub,1,b); if(tap(x,y,w,62)){ ps=i; click(); } } y+=72; if(button(20,y,156,44,"Move left",0)&&ps>0){ pgswap(ps,ps-1); ps--; } if(button(184,y,156,44,"Move right",0)&&ps<n-1){ pgswap(ps,ps+1); ps++; } y+=58; }
      if(row(&y,"Edge panel","Pull the handle on the right edge",sv.x.y.p[1])){ sv.x.y.p[1]=!sv.x.y.p[1]; changed(); }
      if(row(&y,"Lock the layout","Icons cannot be moved by accident",sv.x.y.lklay)){ sv.x.y.lklay=!sv.x.y.lklay; changed(); }
      if(row(&y,"Double tap to lock","On an empty spot of the home screen",sv.x.y.p[0])){ sv.x.y.p[0]=!sv.x.y.p[0]; changed(); }
      if(row(&y,"App names","Show names under icons",sv.labels)){ sv.labels=!sv.labels; changed(); }
      if(row(&y,"Reset layout",sAsk==2?"Tap again to put every icon back":"Put every icon and widget back",-1)){ if(sAsk==2){ home_defaults(); layout_fix(); changed(); sAsk=0; } else sAsk=2; }
      { static const char *K[4]={"2 rows","1 row","Off","Floating"},*N_[4]={"Auto","4","5","6"}; head(&y,"Dock"); q=seg(y,4,K,sv.x.y.dk&3); if(q>=0){ sv.x.y.dk=q; layout_fix(); changed(); } y+=60; tfit(38,y+6,13,0,cSub,0,304,sv.x.y.dk==2?"The icons moved to the pages. They come back with the dock.":"Hold an icon to move it in or out"); y+=24;
        if(sv.x.y.dk!=2){ head(&y,"Icons in a row"); int n=sv.x.y.dkn; q=seg(y,4,N_,n>3?n-3:0); if(q>=0){ sv.x.y.dkn=q?q+3:0; layout_fix(); changed(); } y+=64; if(row(&y,"Names in the dock",0,!sv.x.y.dkl)){ sv.x.y.dkl=!sv.x.y.dkl; changed(); }
          head(&y,"Transparency"); float v=slider(y,sv.x.y.dka?(sv.x.y.dka-1)/100.f:0,71); if(v>=0){ sv.x.y.dka=1+(int)(v*100); changed(); } y+=62; head(&y,"Corners"); v=slider(y,sv.x.y.dkr?(sv.x.y.dkr-1)/100.f:.8f,72); if(v>=0){ sv.x.y.dkr=1+(int)(v*100); changed(); } y+=62; } }
      head(&y,"Icon size"); { static const char *Z[3]={"Small","Normal","Large"}; static const u8 M[3]={1,0,2}; int c=sv.x.isz==1?0:sv.x.isz==2?2:1; q=seg(y,3,Z,c); if(q>=0){ sv.x.isz=M[q]; changed(); } y+=64; }
      rrect(20,y,320,112,20,cCard); static const char *HL[3]={"Hold an icon to move it.","Drop it on another icon to make a folder.","Hold an empty spot to add widgets."}; for(int i=0;i<3;i++){ disc(42,y+28+i*28,3.6f,cAcc); tfit(56,y+33+i*28,14.5f,0,cFg,0,272,HL[i]); } y+=126; resetbtn(&y,p);
    } else if(p==P_GLASS){ pg_glass(&y);
    } else if(p==P_LOCK){
      float k=.42f; mini((W-W*k)/2,y,k,1); y+=H*k+20; head(&y,"Clock style"); for(int i=0;i<NCLK;i++){ float x=20+i*65; int on=sv.clk==i; rrect(x,y,60,44,16,on?cAcc:cCard); tfit(x+30,y+27,13.5f,1,on?cOn:cFg,1,54,CKN[i]); if(tap(x,y,60,44)){ sv.clk=i; changed(); click(); } } y+=60;
      head(&y,"Clock colour"); rrect(20,y,320,60,20,cCard); for(int i=0;i<6;i++){ u32 C[6]={won(1),accent_raw(),0xffd23f,0xff8f76,0x86dba9,0}; float x=52+i*51; int cur=i==0?0:i==1?1:(int)(C[i]|0x1000000); if(i<5) disc(x,y+30,17,C[i]); else { for(int q=0;q<12;q++) disc(x+fsin(q*.5236f)*13,y+30-fcos(q*.5236f)*13,4.6f,hsv(q/12.f,.8f,.95f)); plus(x,y+30,4.6f,2.2f,cFg); } ring(x,y+30,17.5f,1,cSoft); if(i<5&&sv.clkcol==cur) ring(x,y+30,21,2.6f,cFg); if(tap(x-25,y,50,60)){ if(i<5){ sv.clkcol=cur; changed(); click(); } else { if(!(sv.clkcol>>24)) sv.clkcol=0x1ffffff; pick((u32*)&sv.clkcol,clk_cb); } } } y+=74;
      if(row(&y,"Size and material","Drag the clock to size, solid or glass",-2)) ckE=1;
      pg_lock(&y);
      if(row(&y,"PIN",sv.pinlen?"On. Tap to change or remove":"Off. Tap to set a PIN",-2)) pin_change();
      if(caps&CAP_PHONE){ if(row(&y,"Fingerprint",!sv.pinlen?"Set a PIN first":"Works as soon as the screen turns on",sv.pinlen&&!sv.x.y.fpoff)&&sv.pinlen){ sv.x.y.fpoff=!sv.x.y.fpoff; changed(); } tfit(38,y+4,13,0,cSub,0,304,"It uses the fingers saved in Android. After a restart and after"); tfit(38,y+20,13,0,cSub,0,304,"5 wrong tries the PIN is needed."); y+=32; }
      if(row(&y,"Notifications","Show them on the lock screen",sv.locknt)){ sv.locknt=!sv.locknt; changed(); }
      head(&y,"Lock by itself"); static const char *AL[3]={"Never","1 minute","5 minutes"}; int q=seg(y,3,AL,sv.autolock); if(q>=0){ sv.autolock=q; changed(); } y+=64;
      tfit(38,y+4,13.5f,0,cSub,0,304,"The PIN locks the screen. It does not encrypt files."); y+=26; resetbtn(&y,p); if(fBuf) y+=KBH;
    } else if(p==P_DISP){
      rrect(20,y,320,88,24,cCard); text(40,y+36,19,1,cFg,0,"Text size preview"); tfit(40,y+62,15,0,cSub,0,280,"This is how small text will look."); y+=102;
      head(&y,"Text size"); static const char *F[4]={"Small","Normal","Large","Huge"}; int q=seg(y,4,F,sv.fsz); if(q>=0){ sv.fsz=q; theme(); changed(); } y+=62; pg_disp1(&y);
      head(&y,"Animation speed"); static const char *A[4]={"Off","Fast","Normal","Calm"}; q=seg(y,4,A,sv.anim); if(q>=0){ sv.anim=q; theme(); changed(); } y+=58; { static float d; static int t; float tx=t?1:0; if(!ease(&d,tx,9)&&(now/1400)%2!=(u32)t) t=!t; rrect(24,y,312,34,17,cCard); disc(41+d*278,y+17,11,cAcc); anim=1; } y+=52; pg_disp2(&y);
      head(&y,"Brightness"); static int bl_; float v=slider(y,bri_get(),1); if(v>=0){ bl_=1; bri_set(v,In.rel); } else if(bl_){ bl_=0; bri_set(bri_get(),1); } y+=58; if(caps&CAP_PHONE&&row(&y,"Brightness in every app",bri_all()?"On":"Now only while DottiOS is open. Tap to allow it",-2)) bri_ask(); y+=6; if(row(&y,"High contrast","Black and white, stronger colours",sv.x.hc)){ sv.x.hc=!sv.x.hc; theme(); changed(); } y+=6; pg_nl(&y);
      if(caps&CAP_LIGHT){ y+=8; head(&y,"Screen turns off after"); static const char *N[4]={"30 s","1 minute","5 minutes","Never"}; static const u8 M[4]={1,0,2,3}; int c=0; for(int i=0;i<4;i++) if(M[i]==sv.nap) c=i; q=seg(y,4,N,c); if(q>=0){ sv.nap=M[q]; changed(); } y+=64; } resetbtn(&y,p);
    } else if(p==P_SOUND){
      if(row(&y,"Sound","Taps, beats and timers",sv.sound)){ sv.sound=!sv.sound; changed(); } if(row(&y,"Quiet mode","No sound and no pop-up",sv.quiet)){ sv.quiet=!sv.quiet; changed(); } y+=8; head(&y,"Sound set"); for(int i=0;i<NSND;i++){ float yy=y; if(row(&y,SNDN[i],0,-1)){ sv.x.snd=i; changed(); chime(); } if(sv.x.snd==i){ disc(312,yy+28,12,cAcc); check(312,yy+28,11,cOn); } } resetbtn(&y,p);
    } else if(p==P_TIME){
      Date d=civil(lt/86400); clockstr(b,lt%86400); rrect(20,y,320,118,28,cCard); utext(180,y+64,48,1,cFg,1,b); dstr(b,d,2); utext(180,y+94,16,0,cSub,1,b); y+=132; if(row(&y,"24-hour clock",0,sv.h24)){ sv.h24=!sv.h24; changed(); }
      if(caps&CAP_TZ){ b[0]=0; cat(b,sv.tz<0?"-":"+"); int a=sv.tz<0?-sv.tz:sv.tz; cati(b,a/2); cat(b,a&1?":30":":00"); float ry=y,tx=In.sx; if(row(&y,"Time zone",b,-1)){ if(tx>285&&sv.tz<28) sv.tz++; else if(tx>235&&tx<=285&&sv.tz>-24) sv.tz--; changed(); } disc(262,ry+33,17,cSoft); line(256,ry+33,268,ry+33,2.6f,cFg); disc(308,ry+33,17,cSoft); plus(308,ry+33,6,2.6f,cFg); }
    } else if(p==P_LANG){ for(int i=0;i<3;i++){ float yy=y; if(row(&y,LNAME[i],0,-1)){ sv.lang=i; theme(); seed_notes(); changed(); } if(sv.lang==i){ disc(312,yy+28,12,cAcc); check(312,yy+28,11,cOn); } } }
    else if(p==P_STORE){ for(int z_=0;z_<4;z_++){ int v=VORD[z_]; if(v&&!spT[v]) continue; rrect(20,y,320,146,28,cCard); tfit(40,y+34,17,1,cFg,0,134,VNM[v]); char t[24]; fsizef(b,v>=2?(spT[v]-spF[v])*1024:usedby(-1,0)); if(spT[v]){ fsizef(t,spT[v]*1024); cat(b," / "); cat(b,t); } ufit(320,y+34,14.5f,0,cSub,2,136,b); usebar(40,y+48,280,v); static const char *N[5]={"Pictures","Videos","Music","Docs","Other"}; static const u32 UC_[5]={0x8a5bd6,0xe5472d,0xdb2777,0x3a63f0,0x9aa5a1}; for(int k=0;k<5;k++){ float x=40+(k&1)*146,yy=y+82+(k>>1)*22; disc(x+4,yy-4,4,UC_[k]); tfit(x+14,yy,13,0,cSub,0,66,N[k]); fsizef(b,usedby(k,v)); utext(x+132,yy,13,1,cFg,2,b); } y+=156; }
      if(row(&y,"Open Files",0,-2)) switch_app(A_FILES); if(caps&(CAP_REAL|CAP_SD|CAP_PHONE)&&row(&y,"Change system files","DottiOS and Android folders on a card",sv.x.adv)){ if(sv.x.adv){ sv.x.adv=0; changed(); sAsk=0; } else if(sAsk==7){ sv.x.adv=1; changed(); sAsk=0; } else sAsk=7; } if(sAsk==7){ tfit(38,y+6,13.5f,0,0xe5472d,0,304,"Tap again to allow it. Deleting these can lose data."); y+=22; } y+=8; head(&y,"Backup");
      if(caps&CAP_EXPORT){ if(row(&y,"Back up","Save notes, files and settings as one file",-2)) backup_make(); } else { tfit(38,y+12,13.5f,0,cSub,0,304,"Open this page in Chrome to save a backup."); y+=26; }
      if(caps&(CAP_IMPORT|CAP_BACKUP)&&row(&y,"Restore",sAsk==5?"Tap again. This replaces everything here.":"Put a backup file back",-1)){ if(sAsk==5){ sAsk=0; hal_import(2); } else sAsk=5; }
      tfit(38,y+10,13.5f,0,cSub,0,304,"The backup file is not encrypted. Your PIN stays as it is."); if(caps&(CAP_REAL|CAP_SD|CAP_PHONE)){ y+=20; tfit(38,y+10,13.5f,0,cSub,0,304,"Photos, music and other files you added are not in it."); } y+=24; }
    else { logo(180,y+52,1,1); utext(180,y+134,24,1,cFg,1,"DottiOS " VER); y+=164;
      rrect(20,y,320,118,26,cCard); static const char *L[3]={"Kernel","Screen","Running for"}; for(int i=0;i<3;i++){ b[0]=0; if(i==0) cat(b,KNAME); if(i==1){ cati(b,(int)(W*S+.5f)); cat(b," × "); cati(b,(int)(H*S+.5f)); } if(i==2) mmss(b,now/1000); text(40,y+34+i*32,15,0,cSub,0,L[i]); utext(320,y+34+i*32,15,1,cFg,2,b); } y+=132;
#ifdef PHONEAPP
      if(row(&y,"Source code","All of DottiOS on GitHub",-2)) h_java(17,0,0,"https://github.com/ceonandi/DottiOS"); y+=8;
#endif
      if(row(&y,"Run setup again","Your notes and files stay",-2)) setup_start();
      if(row(&y,"Reset looks",sAsk==3?"Tap again to reset":"Icons, colours, wallpapers, clock, sizes",-1)){ if(sAsk==3){ look_defaults(); relook(); sAsk=0; } else sAsk=3; }
      if(button(20,y+6,320,50,sAsk==4?"Tap again to erase everything":"Erase everything",sAsk==4)){ if(sAsk==4){ defaults(); disk_format(); dchanged(); theme(); wallDirty=1; changed(); layout_fix(); setup_start(); sPg=0; } sAsk=4; } y+=74; }
  }
  sHt[p]=y-34+24; OY=o; unclip(c); ion=o2; if(dlg.on||ask.on) dialogs(); picker(); lk_tick();
}
