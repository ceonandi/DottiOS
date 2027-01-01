/* DottiOS apps. Each app is one function that draws itself and reads touches. */

static void notify(int ap,const char *a,const char *b,int arg);
static int rcOn,rcG,hbRc,goKey,pinApp=-1,ringOn; static int snoozeAt; static char ringL[24];
static int ctOpen=-1,fDir,offReq; static u32 cpu[NAPP]; static int app=-1;
static int has(const char *h,const char *n); static int cmpn(const char *a,const char *b); static int fold1(int c);

/* ================= Clock ================= */
static int ckTab; static u32 swT0,swAcc; static int swRun; static u32 lap[4]; static int laps;
static int tmSet=300,tmRun,tmLeft; static u32 tmEnd; static u32 alarmAt; static int alarmN;
static void mmss(char *b,int s){ b[0]=0; if(s>=3600){ cati(b,s/3600); cat(b,":"); } cat2(b,s/60%60); cat(b,":"); cat2(b,s%60); }
static void dotring(float cx,float cy,float r,float frac,u32 on,u32 off){
  int n=(int)(frac*60+.999f); for(int i=0;i<60;i++){ float a=i*.1047198f; disc(cx+fsin(a)*r,cy-fcos(a)*r,i%5?3.1f:5,i<n?on:off); }
}
/* a number you spin with a finger */
static void wheel(float x,float y,float w,int *v,int n,int id){
  static int own; static float acc_,py; rrect(x,y,w,150,28,cCard); rrect(x+8,y+52,w-16,46,16,cSoft);
  if(press(x,y,w,150)){ In.own=O_SLIDER; own=id; acc_=0; py=In.sy; } int mine=ion&&In.own==O_SLIDER&&own==id; if(mine){ acc_+=py-In.y; py=In.y; while(acc_>30){ acc_-=30; *v=(*v+1)%n; click(); changed(); } while(acc_<-30){ acc_+=30; *v=(*v+n-1)%n; click(); changed(); } if(In.rel&&!In.moved){ if(In.sy<y+50) *v=(*v+n-1)%n; else if(In.sy>y+100) *v=(*v+1)%n; changed(); } }
  Clip c=clip(x,y,w,150); float off=mine?acc_:0; for(int k=-2;k<=2;k++){ int q=((*v+k)%n+n)%n; char b[4]={0}; cat2(b,q); float yy=y+75+k*44-off*1.4f,d=fab(yy-y-75)/44; float a=ALPHA; ALPHA=a*clampf(1.15f-d*.55f,0,1); utext(x+w/2,yy+12-d*2,34-d*9,1,cFg,1,b); ALPHA=a; } unclip(c);
}
static int alOpen=-1; static Scr alS; static const char *ckL[4]={"Alarm","Clock","Stopwatch","Timer"};
static void alsub(char *o,int i){ o[0]=0; if(sv.al[i].t[0]){ cat(o,sv.al[i].t); cat(o,", "); } int d=sv.al[i].days; if(!d) cat(o,tr("Once")); else if(d==127) cat(o,tr("Every day")); else if(d==31) cat(o,tr("Weekdays")); else if(d==96) cat(o,tr("Weekend")); else for(int k=0;k<7;k++) if(d>>k&1){ char t[24]; t[0]=0; cat(t,DAYS[LANG][(k+1)%7]); int n=0,c=0; while(t[n]&&c<(LANG==1?2:3)){ n++; while(((u8)t[n]&0xc0)==0x80) n++; c++; } t[n]=0; cat(o,t); cat(o," "); } }
static void alarm_tab(void){
  char b[90]; if(alOpen>=0){ int i=alOpen,h=sv.al[i].h,m=sv.al[i].m; wheel(40,130,132,&h,24,11); wheel(188,130,132,&m,60,12); utext(180,216,34,1,cFg,1,":"); if(h!=sv.al[i].h||m!=sv.al[i].m){ sv.al[i].h=h; sv.al[i].m=m; sv.al[i].on=1; }
    for(int k=0;k<7;k++){ float x=42+k*46; int on=sv.al[i].days>>k&1; disc(x,318,19,on?cAcc:cCard); char t[2]={DAY1[LANG][k],0}; utext(x,323.5f,15,1,on?cOn:cFg,1,t); if(tap(x-23,295,46,46)){ sv.al[i].days^=1<<k; sv.al[i].on=1; changed(); click(); } }
    rrect(20,354,320,52,18,cCard); Clip c=clip(30,354,300,52); if(sv.al[i].t[0]||fBuf==sv.al[i].t){ float e=utext(40,386,16,0,cFg,0,sv.al[i].t); if(fBuf==sv.al[i].t){ anim=1; if(((now-fT0)/530)%2==0) rect(e+1,369,2,22,cAcc); } } else text(40,386,16,0,cSub,0,"Label"); unclip(c); if(tap(20,354,320,52)) focus(sv.al[i].t,19,1);
    if(button(20,420,154,48,"Delete",0)){ blur(); for(int k=i;k<sv.nal-1;k++) sv.al[k]=sv.al[k+1]; sv.nal--; alOpen=-1; changed(); } if(button(186,420,154,48,"Done",1)){ blur(); alOpen=-1; changed(); } return; }
  Clip c=clip(0,112,W,H-218); scroll(&alS,0,112,W,H-218,sv.nal*86+100); float o=OY; OY-=alS.y; if(!sv.nal) text(180,H*.4f,17,0,cSub,1,"No alarms. Tap + to add one.");
  for(int i=0;i<sv.nal;i++){ float y=118+i*86; rrect(20,y,320,78,24,cCard); b[0]=0; clockstr(b,sv.al[i].h*3600+sv.al[i].m*60); utext(40,y+42,32,1,sv.al[i].on?cFg:cSub,0,b); alsub(b,i); ufit(40,y+64,13.5f,0,cSub,0,216,b); toggle(272,y+25,sv.al[i].on); if(tap(256,y,84,78)){ sv.al[i].on^=1; changed(); click(); } if(tap(20,y,236,78)){ alOpen=i; click(); } }
  OY=o; unclip(c); if(sv.nal<12){ float x=300,y=H-146; disc(x,y,held(x-30,y-30,60,60)?26:28,cAcc); plus(x,y,9,3.4f,cOn); if(tap(x-30,y-30,60,60)){ int i=sv.nal++; memset(&sv.al[i],0,sizeof sv.al[0]); sv.al[i].on=1; sv.al[i].h=7; alOpen=i; changed(); click(); } }
}
static void app_clock(void){
  static const u8 TB[4]={3,0,1,2}; if(ckTab==0) atitle(A_CLOCK,312); else title(ckTab==3?"Alarm":ckL[ckTab+1]);
  char b[24]; float r=122,cy=fmn(H*.42f,H-252-r);
  if(ckTab==3){ alarm_tab(); if(alOpen>=0) return; } else
  if(ckTab==0){
    int s=lt%86400; dotring(180,cy,r,(s%60+1)/60.f,cAcc,cSoft);
    hands(180,cy,r,cFg,cAcc);
    clockstr(b,lt%86400); text(180,cy+r+82,54,1,cFg,1,b); char c[48]; dstr(c,civil(lt/86400),2); utext(180,cy+r+110,16,0,cSub,1,c);
  } else if(ckTab==1){
    u32 e=swAcc+(swRun?now-swT0:0); dotring(180,cy,r,(e%60000)/60000.f,cAcc,cSoft); mmss(b,e/1000); text(180,cy+12,48,1,cFg,1,b); b[0]=0; cat(b,"."); cat2(b,e/10%100); text(180,cy+42,20,0,cSub,1,b);
    for(int i=0;i<laps&&i<3&&cy+r+50+i*25<H-180;i++){ char l[24]; mmss(l,lap[i]/1000); cat(l,"."); cat2(l,lap[i]/10%100); char n[24]={0}; cat(n,tr("Lap")); cat(n," "); cati(n,laps-i); text(92,cy+r+44+i*25,15,0,cSub,0,n); text(268,cy+r+44+i*25,15,0,cFg,2,l); }
    if(button(40,H-172,134,52,swRun?"Lap":"Reset",0)){ if(swRun){ for(int i=3;i>0;i--) lap[i]=lap[i-1]; lap[0]=e; laps++; } else { swAcc=0; laps=0; } }
    if(button(186,H-172,134,52,swRun?"Stop":"Start",1)){ if(swRun){ swAcc=e; swRun=0; } else { swT0=now; swRun=1; } }
    if(swRun) anim=1;
  } else {
    int left=tmRun?(int)(tmEnd-now+999)/1000:tmLeft?tmLeft:tmSet; int going=tmRun||tmLeft; float fr=tmRun?(tmEnd-now)/(tmSet*1000.f):left/(float)tmSet;
    dotring(180,cy,r,fr,cAcc,cSoft); mmss(b,left); text(180,cy+17,50,1,cFg,1,b);
    if(!going){ static const int P[5]={1,3,5,10,25};
      for(int i=0;i<5;i++){ float x=24+i*64; int on=tmSet==P[i]*60; rrect(x,cy+r+30,56,40,20,on?cAcc:cSoft); b[0]=0; cati(b,P[i]); cat(b," "); cat(b,tr("min")); text(x+28,cy+r+55,14,1,on?cOn:cFg,1,b); if(tap(x,cy+r+30,56,40)){ tmSet=P[i]*60; click(); } }
      if(tap(92,cy-60,40,120)&&tmSet>60) { tmSet-=60; click(); } if(tap(228,cy-60,40,120)&&tmSet<5940){ tmSet+=60; click(); }
      line(94,cy,106,cy,3,cSub); plus(260,cy,6,3,cSub);
      if(button(100,H-172,160,52,"Start",1)){ tmEnd=now+tmSet*1000; tmRun=1; }
    } else {
      if(button(40,H-172,134,52,"Cancel",0)){ tmRun=0; tmLeft=0; }
      if(button(186,H-172,134,52,tmRun?"Pause":"Resume",1)){ if(tmRun){ tmLeft=left; tmRun=0; } else { tmEnd=now+tmLeft*1000; tmLeft=0; tmRun=1; } }
    }
  }
  int cur=0; for(int i=0;i<4;i++) if(TB[i]==ckTab) cur=i; int q=seg(H-98,4,ckL,cur); if(q>=0) ckTab=TB[q];
}
static void clock_tick(void){
#ifdef PHONEAPP
  if(tmRun&&(int)(tmEnd-now)<=0){ tmRun=0; tmLeft=0; dirty=1; } return;
#endif
  if(tmRun&&(int)(tmEnd-now)<=0){ tmRun=0; tmLeft=0; alarmN=12; alarmAt=now; notify(A_CLOCK,tr("Time’s up"),tr("Tap to stop the timer sound"),0); dirty=1; } }
static void ring_go(const char *l){ ringOn=1; memset(ringL,0,24); int n=slen(l); if(n>23)n=23; memcpy(ringL,l,n); alarmN=12; alarmAt=now; dirty=1; }
static void minute_tick(void){
#ifdef PHONEAPP
  return;
#endif

  int t=lt%86400,h=t/3600,m=t/60%60,d=(civil(lt/86400).wd+6)%7; for(int i=0;i<sv.nal;i++) if(sv.al[i].on&&sv.al[i].h==h&&sv.al[i].m==m&&(!sv.al[i].days||sv.al[i].days>>d&1)){ if(!sv.al[i].days){ sv.al[i].on=0; changed(); } ring_go(sv.al[i].t); }
  if(h==8&&m==0) for(int i=0;i<sv.ne;i++) if(sv.ev[i].day==lt/86400) notify(A_CAL,sv.ev[i].t,tr("Today"),0);
}

/* ================= Calculator ================= */
static char cx[40]; static int cDone; static const char *cp_; static int cErr;
static double cexpr(void);
static double cnum(void){
  if(*cp_=='-'){ cp_++; return -cnum(); }
  double v=0; if(*cp_=='('){ cp_++; v=cexpr(); if(*cp_==')') cp_++; }
  else { int any=0; while(*cp_>='0'&&*cp_<='9'){ v=v*10+(*cp_++-'0'); any=1; } if(*cp_=='.'){ cp_++; double k=.1; while(*cp_>='0'&&*cp_<='9'){ v+=(*cp_++-'0')*k; k*=.1; any=1; } } if(!any) cErr=1; }
  while(*cp_=='%'){ v/=100; cp_++; } return v;
}
static double cterm(void){ double v=cnum(); while(*cp_=='*'||*cp_=='/'){ char o=*cp_++; double b=cnum(); if(o=='*') v*=b; else if(b==0){ cErr=2; } else v/=b; } return v; }
static double cexpr(void){ double v=cterm(); while(*cp_=='+'||*cp_=='-'){ char o=*cp_++; double b=cterm(); v=o=='+'?v+b:v-b; } return v; }
static void fmtnum(char *o,double v,int group){
  o[0]=0; if(v<0){ v=-v; if(v>5e-9) cat(o,"-"); } if(!(v<1e12)){ cat(o,"Too big"); return; }
  int dec=v<1e4?8:v<1e7?5:2; double m=1; for(int i=0;i<dec;i++) m*=10;
  int hi=(int)(v/1e6),lo=(int)(v-hi*1e6); int fr=(int)((v-hi*1e6-lo)*m+.5); if(fr>=m){ fr=0; if(++lo>=1000000){ lo=0; hi++; } }
  char d[16]={0}; if(hi){ cati(d,hi); cat2(d,lo/10000); cat2(d,lo/100); cat2(d,lo); } else cati(d,lo);
  int n=slen(d); for(int i=0;i<n;i++){ char c[2]={d[i],0}; if(group&&i&&(n-i)%3==0) cat(o," "); cat(o,c); }
  if(fr){ char f[10]; f[dec]=0; for(int i=dec-1;i>=0;i--){ f[i]='0'+fr%10; fr/=10; } for(int i=dec-1;f[i]=='0';i--) f[i]=0; cat(o,"."); cat(o,f); }
}
static int isop(char c){ return c=='+'||c=='-'||c=='*'||c=='/'; }
static int chOn; static Scr chS;
static void hist_add(const char *e,const char *v){ if(sv.nch==30) { for(int i=0;i<29;i++) sv.ch[i]=sv.ch[i+1]; sv.nch--; } memset(&sv.ch[sv.nch],0,sizeof sv.ch[0]); memcpy(sv.ch[sv.nch].e,e,slen(e)); int n=slen(v); if(n>23)n=23; memcpy(sv.ch[sv.nch].r,v,n); sv.nch++; changed(); }
static void ckey(char k){
  int n=slen(cx); char last=n?cx[n-1]:0;
  if(k=='C'){ cx[0]=0; cDone=0; return; }
  if(k=='<'){ if(n) cx[n-1]=0; cDone=0; return; }
  if(k=='='){ if(!n) return; cErr=0; cp_=cx; double v=cexpr(); if(!cErr&&!*cp_){ char b[40]; fmtnum(b,v,0); if(b[0]!='T'){ if(!seq(cx,b)) hist_add(cx,b); cx[0]=0; cat(cx,b); cDone=1; } } return; }
  if(cDone&&!isop(k)&&k!='%') { cx[0]=0; n=0; last=0; } cDone=0;
  if(isop(k)){ if(!n&&k!='-') return; if(isop(last)){ if(n==1) return; cx[--n]=0; } }
  if(k=='%'&&(!n||isop(last)||last=='(')) return;
  if(k=='.'){ int i=n; while(i&&cx[i-1]>='0'&&cx[i-1]<='9') i--; if(i&&cx[i-1]=='.') return; if(i==n) ckey('0'),n=slen(cx); }
  if(k=='b'){ int o=0; for(int i=0;i<n;i++) o+=cx[i]=='('?1:cx[i]==')'?-1:0; k=(o>0&&n&&!isop(last)&&last!='(')?')':'('; if(k=='('&&n&&!isop(last)&&last!='('){ if(n<30){ cx[n++]='*'; cx[n]=0; } } }
  if(n<30){ cx[n]=k; cx[n+1]=0; }
}
static void pretty(char *o,const char *s){ o[0]=0; for(;*s;s++){ if(*s=='*') cat(o," × "); else if(*s=='/') cat(o," ÷ "); else if(*s=='-'&&o[0]) cat(o," – "); else if(*s=='+') cat(o," + "); else { char c[2]={*s,0}; cat(o,c); } } }
static void app_calc(void){
  atitle(A_CALC,264); char b[120]; { float x=318,y=62; disc(x,y,19,chOn?cAcc:cSoft); ring(x,y,8.5f,2.4f,chOn?cOn:cFg); line(x,y,x,y-5,2.2f,chOn?cOn:cFg); line(x,y,x+4,y+1.5f,2.2f,chOn?cOn:cFg); if(tap(x-26,y-26,52,52)){ chOn=!chOn; chS.y=0; click(); } }
  if(chOn){ Clip c=clip(0,112,W,H-190); scroll(&chS,0,112,W,H-190,sv.nch*76+20); float o=OY; OY-=chS.y; if(!sv.nch) text(180,H*.42f,17,0,cSub,1,"No calculations yet"); for(int i=0;i<sv.nch;i++){ int k=sv.nch-1-i; float y=118+i*76; rrect(20,y,320,68,22,held(20,y,320,68)?mix(cCard,cFg,.07f):cCard); pretty(b,sv.ch[k].e); ufit(320,y+28,14.5f,0,cSub,2,270,b); b[0]=0; cat(b,"= "); cat(b,sv.ch[k].r); ufit(320,y+54,21,1,cFg,2,270,b); if(tap(20,y,320,68)){ cx[0]=0; cat(cx,sv.ch[k].r); cDone=1; chOn=0; click(); } } OY=o; unclip(c); if(sv.nch&&button(100,H-74,160,44,"Clear history",0)){ sv.nch=0; changed(); } return; } pretty(b,cx); float gy=H-26-5*76-10; float z=46; if(!b[0]) cat(b,"0"); while(utextw(z,1,b)>312&&z>17) z-=1; utext(336,gy-58,z,1,cFg,2,b);
  int ops=0; for(int i=1;cx[i];i++) if(isop(cx[i])||cx[i]=='%') ops=1; if(cx[0]=='(') ops=1;
  if(ops&&!cDone){ cErr=0; cp_=cx; double v=cexpr(); if(cErr==2) text(336,gy-24,17,0,cSub,2,"Can’t divide by zero"); else if(!cErr&&!*cp_){ char r[40]; fmtnum(r,v,1); utext(336,gy-22,22,0,cSub,2,r); } }
  static const char KS[]="Cb%/789*456-123+0.<=";
  for(int i=0;i<20;i++){ float x=24+(i%4)*78+39,y=gy+(i/4)*76+38; char k=KS[i]; int op=i%4==3,eq=k=='='; int p=held(x-39,y-38,78,76);
    u32 c=eq?cAcc:op||i<3?cSoft:cCard; if(p) c=mix(c,eq?0:cFg,.18f); disc(x,y,p?31:33.5f,c); u32 tc=eq?cOn:op?cAcc:cFg;
    if(k=='<'){ line(x-11,y,x-5,y-7,2.2f,tc); line(x-11,y,x-5,y+7,2.2f,tc); line(x-5,y-7,x+10,y-7,2.2f,tc); line(x-5,y+7,x+10,y+7,2.2f,tc); line(x+10,y-7,x+10,y+7,2.2f,tc); cross(x+2.5f,y,2.8f,2.2f,tc); }
    else if(k=='-') line(x-8,y,x+8,y,3.4f,tc); else if(k=='+') plus(x,y,8,3.4f,tc); else if(k=='*') cross(x,y,6.2f,3.4f,tc); else if(k=='='){ line(x-8,y-4.5f,x+8,y-4.5f,3.4f,tc); line(x-8,y+4.5f,x+8,y+4.5f,3.4f,tc); }
    else if(k=='/'){ line(x-8,y,x+8,y,3.4f,tc); disc(x,y-8,2.5f,tc); disc(x,y+8,2.5f,tc); }
    else { char s[4]={k,0}; if(k=='b'){ s[0]='('; s[1]=' '; s[2]=')'; s[3]=0; } text(x,y+9,k=='b'?21:26,k=='C'||k=='b'||k=='%',tc,1,s); }
    if(tap(x-39,y-38,78,76)){ ckey(k); click(); }
  }
}

/* ================= Notes ================= */
static int nOpen=-1; static Scr nS,nE; static int nAsk;
static const u32 NC[4]={0xffd84d,0xff9d8a,0x8fd8c4,0x9fc2ff};
static void note_close(void); static void app_notes2(void); static void rec_note(void){}

/* ================= Paint ================= */
#ifdef BARE
#define PMAX (720*1100)
#define UNDO 2
#else
#define PMAX (672*1330)
#define UNDO 4
#endif
static u32 pbuf[PMAX],pun[UNDO][PMAX]; static Surf pS={pbuf,0,0}; static int pUn,pTop,pCol=1,pInit; static float plx,ply;
static const u32 PC[8]={0x1b1e1d,0xe5472d,0xff9f1c,0xffd23f,0x2bb673,0x2f7bff,0x8a4fd3,0xff7fa8};
static float pH(void){ return ifl(H-96-150); }
static void paint_clear(void){ pS.gen=++sgen; for(int i=0;i<pS.w*pS.h;i++) pbuf[i]=0xffffff; }
static void paint_push(void){ memcpy(pun[pTop],pbuf,pS.w*pS.h*4); pTop=(pTop+1)%UNDO; if(pUn<UNDO) pUn++; }
static float pzz(void){ return sv.psize<2?11:sv.psize; }
static void picker(void); static void pick(u32 *dst,void (*cb)(void)); static int pickOn(void);
static void paint_to(float x,float y,int first){
  pS.gen=++sgen;
  Surf *t=T; Clip c={CX0,CY0,CX1,CY1}; float s=S,ox=OX,oy=OY; target(&pS); S=2; OX=OY=0; if(first){ plx=x; ply=y; }
  line(plx-12,ply-96,x-12,y-96,pzz()*(pCol<0?1.4f:1),pCol<0?0xffffff:pCol==8?sv.pcol:PC[pCol]); plx=x; ply=y; T=t; S=s; OX=ox; OY=oy; CX0=c.a;CY0=c.b;CX1=c.c;CY1=c.d; dirty=1;
}
static void paint_keep(void){ if(!pInit||!pS.w) return; int n=qoi_enc(pbuf,pS.w,pS.h,qbuf,sizeof qbuf),i=fs_mk(D_PICS,".paint",2); if(n&&i>0) fs_write(i,qbuf,n); }
static void paint_load(int node){ int w,h; Node *n=dk.nd+node; picId[2]=-1; if(!qoi_size(fs_data(node),n->len,&w,&h)||!qoi_dec(fs_data(node),n->len,picb[2],PICMAX)) return; paint_clear(); float k=fmn(pS.w/(float)w,pS.h/(float)h); if(k>1&&w>300) k=fmn(k,(float)pS.w/w); int tw=(int)(w*k),th=(int)(h*k),ox=(pS.w-tw)/2,oy=w==pS.w?0:(pS.h-th)/2; for(int y=0;y<th&&y+oy<pS.h;y++) for(int x=0;x<tw;x++){ int sx=(int)(x/k),sy=(int)(y/k); if(sx<w&&sy<h) pbuf[(y+oy)*pS.w+x+ox]=picb[2][sy*w+sx]; } }
static int pOpen; static u32 pSaved;
static void app_paint(void){
  int o2=ion; if(pickOn()) ion=0;
  float h=pH(); int pw=672,ph=(int)h*2; if(pw*ph>PMAX) ph=PMAX/pw;
  if(!pInit||pS.w!=pw||pS.h!=ph){ if(pInit) paint_keep(); pS.w=pw; pS.h=ph; paint_clear(); pInit=1; pUn=0; if(!pOpen) pOpen=fs_find(D_PICS,".paint"); }
  if(pOpen>0){ if(!seq(dk.nd[pOpen].name,".paint")) paint_push(); paint_load(pOpen); pOpen=0; }
  { const char *n_=aname(A_PAINT); float z_=26; while(z_>15&&utextw(z_,1,n_)>104) z_-=1; ufit(24,78,z_,1,cFg,0,104,n_); }
  if(NAPPS>8&&button(276,48,68,38,pSaved&&now-pSaved<1600?"Saved":"Save",1)){ int i=save_picture(&pS,tr("Drawing")); if(i>0) pSaved=now|1; else notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0); } if(pSaved&&now-pSaved<1700) anim=1;
  if(button(NAPPS>8?132:188,48,68,38,"Undo",0)&&pUn){ pTop=(pTop+UNDO-1)%UNDO; pUn--; memcpy(pbuf,pun[pTop],pw*ph*4); pS.gen=++sgen; }
  if(button(NAPPS>8?204:268,48,68,38,"Clear",0)){ paint_push(); paint_clear(); }
  if(press(12,96,336,h)){ paint_push(); In.own=O_PAINT; paint_to(In.sx,In.sy,1); }
  blit(&pS,12,96,336,h,22);
  float y=H-124; for(int i=0;i<9;i++){ float x=32+i*37.f; int on=pCol==i; u32 c=i==8?sv.pcol:PC[i]; if(on) disc(x,y,18,cFg); if(on) disc(x,y,15.5f,cBg); if(i==8&&!sv.pmix) for(int q=0;q<12;q++) disc(x+fsin(q*.5236f)*9.5f,y-fcos(q*.5236f)*9.5f,4,hsv(q/12.f,.8f,.95f)); else disc(x,y,on?12.5f:13.5f,c); if(i==8) plus(x,y,4.2f,2.2f,!sv.pmix?cFg:contrast(c,0xffffff)>2?0xffffff:0x141414); if(i==0&&sv.dark) ring(x,y,13,1.5f,cSub); if(tap(x-18,y-24,37,46)){ pCol=i; click(); if(i==8){ if(!sv.pmix) sv.pcol=0x12a594; sv.pmix=1; pick(&sv.pcol,0); } } }
  y=H-70; float v=(pzz()-2)/48; static int grab; rrect(24,y-6,178,12,6,cSoft); { float q[8]={30,y-1.5f,196,y-6,196,y+6,30,y+1.5f}; poly(q,4,mix(cSoft,cSub,.35f)); } float kx=30+v*166,kr=fmx(6,pzz()*.5f); disc(kx,y,kr+3,cBg); disc(kx,y,kr,pCol<0?cSub:pCol==8?sv.pcol:PC[pCol]); if(sv.dark||pCol<0) ring(kx,y,kr,1.4f,cSub); if(press(12,y-24,200,48)){ In.own=O_SLIDER; grab=1; } if(grab&&ion&&In.own==O_SLIDER){ sv.psize=2+48*clampf((In.x-30)/166,0,1); changed(); if(In.rel) grab=0; } else if(!In.down) grab=0;
  if(button(222,y-21,114,42,"Eraser",pCol<0)) pCol=pCol<0?1:-1;
  ion=o2; picker();
}

/* ================= Calendar ================= */
static int cM=0,cSel=-1,cEd=-1; static float cSlide;
static int evmonth(int day){ Date t=civil(lt/86400),d=civil(day); return (d.y-t.y)*12+d.m-t.m; }
static int dim(int y,int m){ static const u8 d[]={31,28,31,30,31,30,31,31,30,31,30,31}; return m==2&&(y%4==0&&(y%100||y%400==0))?29:d[m-1]; }
static int hasev(int day){
#ifdef PHONEAPP
  if(xevday(day)) return 1;
#endif
  for(int i=0;i<sv.ne;i++) if(sv.ev[i].day==day) return 1; return 0; }
static void ev_done(void){ if(cEd>=0){ if(fBuf==sv.ev[cEd].t) blur(); if(!sv.ev[cEd].t[0]){ for(int i=cEd;i<sv.ne-1;i++) sv.ev[i]=sv.ev[i+1]; sv.ne--; } cEd=-1; changed(); } }
static void app_cal(void){
  int td=lt/86400; Date t=civil(td); if(cSel<0) cSel=td; int m0=t.y*12+t.m-1+cM,y=m0/12,m=m0%12+1; char b[48]={0};
  if(cEd>=0&&fBuf!=sv.ev[cEd].t) ev_done();
  float lift=kbA*fmx(0,fmn(230,560-(H-KBH))); float o=OY; Clip k=clip(0,34,W,H); OY-=lift;
  { Date q={y,m,1,0}; dstr(b,q,3); ufit(24,98,34,1,cFg,0,226,b); b[0]=0; } cati(b,y); utext(24,122,15,0,cSub,0,b);
  if(tap(250,60,48,52)){ cM--; click(); } if(tap(298,60,52,52)){ cM++; click(); } chev(274,86,8,-1,cFg); chev(324,86,8,1,cFg);
  if(ion&&In.down&&!In.own&&In.moved&&fab(In.x-In.sx)>fab(In.y-In.sy)&&inside(In.sx,In.sy,0,130,W,340)) In.own=O_SWIPE;
  if(ion&&In.own==O_SWIPE&&In.rel){ if(In.x-In.sx>50) cM--; else if(In.x-In.sx<-50) cM++; dirty=1; }
  for(int i=0;i<7;i++){ char t[2]={DAY1[LANG][i],0}; utext(42+i*46,158,13,1,cSub,1,t); }
  int d1=todays(y,m,1),off=(civil(d1).wd+6)%7,n=dim(y,m);
  for(int i=0;i<n;i++){ int c=(i+off)%7,r=(i+off)/7; float x=42+c*46,yy=188+r*47; int d=d1+i,on=d==cSel; if(on) disc(x,yy,20,cAcc); else if(d==td) ring(x,yy,19,2.2f,cAcc); else disc(x,yy,19,cCard); b[0]=0; cati(b,i+1); text(x,yy+5.5f,15.5f,d==td||on,on?cOn:c>4?cSub:cFg,1,b); if(hasev(d)) disc(x,yy+13,2.4f,on?cOn:cAcc); if(tap(x-23,yy-23,46,46)){ ev_done(); cSel=d; click(); } }
  float ey=188+((n+off+6)/7)*47+4; dstr(b,civil(cSel),2); utext(24,ey+8,17,1,cFg,0,b); ey+=22; int cnt=0;
  for(int i=0;i<sv.ne;i++) if(sv.ev[i].day==cSel&&cnt<4){ rrect(20,ey,320,42,16,cCard); disc(42,ey+21,5,cAcc); Clip q=clip(56,ey,240,42); float ex=utext(58,ey+26.5f,15.5f,0,cFg,0,sv.ev[i].t); if(cEd==i&&fBuf){ if(((now-fT0)/530)%2==0) rect(ex+1,ey+11,2,20,cAcc); if(!sv.ev[i].t[0]) text(64,ey+26.5f,15.5f,0,cSub,0,"What’s happening?"); anim=1; } unclip(q); cross(318,ey+21,5,2.2f,cSub);
    if(tap(298,ey,42,42)){ click(); if(cEd>=0&&cEd!=i) ev_done(); else { sv.ev[i].t[0]=0; cEd=i; ev_done(); } break; } if(tap(20,ey,278,42)){ cEd=i; focus(sv.ev[i].t,55,1); } ey+=48; cnt++; }
#ifdef PHONEAPP
  if(cEd<0){ float y0=ey; int n_=0; for(int i=0;i<nxe;i++) n_+=xe[i].day==cSel; static Scr xs; float hh=H-y0-76; if(n_&&hh>40){ Clip z=clip(0,y0,W,hh); scroll(&xs,0,y0,W,hh,n_*48+4); float oo=OY; OY-=xs.y; for(int i=0;i<nxe;i++) if(xe[i].day==cSel){ rrect(20,ey,320,42,16,held(20,ey,320,42)?mix(cCard,cFg,.07f):cCard); disc(42,ey+21,5,xe[i].col); char h_[16]={0}; if(xe[i].min>=0){ cat2(h_,xe[i].min/60); cat(h_,":"); cat2(h_,xe[i].min%60); } ufit(58,ey+26.5f,15.5f,0,cFg,0,210,xe[i].t); utext(326,ey+26.5f,13.5f,0,cSub,2,h_); if(tap(20,ey,320,42)){ click(); h_java(206,0,0,xe[i].id); } ey+=48; } OY=oo; unclip(z); }
    ey=H-72; if(xst[XS_CAL]){ if(button(186,ey+2,154,40,"Phone calendar",0)) h_java(207,cSel,0,""); } else if(button(186,ey+2,154,40,"Show my calendar",0)) h_java(203,5,0,""); }
#endif
  if(cEd<0&&sv.ne<EVS&&cnt<4&&button(20,ey+2,136,40,"Add event",0)){ cEd=sv.ne++; sv.ev[cEd].day=cSel; sv.ev[cEd].t[0]=0; focus(sv.ev[cEd].t,55,1); }
  OY=o; unclip(k);
}

/* ================= Snake ================= */
#define SW 15
static int sH=20,sL,sDir,sNext,sFx,sFy,sState,sScore; static u16 sB[SW*40]; static u32 sT; static float sgx,sgy;
static void snake_food(void){ for(;;){ sFx=rnd()%SW; sFy=rnd()%sH; int ok=1; for(int i=0;i<sL;i++) if(sB[i]==sFy*SW+sFx) ok=0; if(ok) return; } }
static void snake_new(void){ sL=4; for(int i=0;i<4;i++) sB[i]=(sH/2)*SW+6-i; sDir=sNext=0; sScore=0; sState=1; sT=now; snake_food(); }
static void app_snake(void){
  int nh=(int)((H-26-112-20)/22); if(nh>39) nh=39; if(nh!=sH){ sH=nh; sState=0; } float x0=15,y0=108,bh=sH*22.f; char b[24]={0};
  text(24,80,28,1,cFg,0,"Snake"); cati(b,sScore); text(336,80,28,1,cAcc,2,b); b[0]=0; cat(b,tr("Best")); cat(b," "); cati(b,sv.best); text(336-60,80,14,0,cSub,2,b);
  rrect(x0-5,y0-5,340,bh+10,22,cCard); for(int y=0;y<sH;y++) for(int x=0;x<SW;x++) disc(x0+x*22+11,y0+y*22+11,1.6f,cSoft);
  if(ion&&In.press&&!In.own&&In.sy>90){ In.own=O_SWIPE; sgx=In.sx; sgy=In.sy; if(sState!=1&&(sState==0||now-sT>400)) { snake_new(); click(); } }
  if(ion&&In.own==O_SWIPE){ float dx=In.x-sgx,dy=In.y-sgy; if(fmx(fab(dx),fab(dy))>16){ int d=fab(dx)>fab(dy)?(dx>0?0:2):(dy>0?1:3); if((d^sDir)!=2) sNext=d; sgx=In.x; sgy=In.y; } }
  if(sState==1){ u32 st=170-(sL>40?80:sL*2); if(now-sT>=st){ sT=now; sDir=sNext; int hx=sB[0]%SW+(sDir==0)-(sDir==2),hy=sB[0]/SW+(sDir==1)-(sDir==3),p=hy*SW+hx; int dead=hx<0||hy<0||hx>=SW||hy>=sH; for(int i=0;i<sL-1&&!dead;i++) if(sB[i]==p) dead=1;
      if(dead){ sState=2; tone(1,130,260); if(sScore>sv.best){ sv.best=sScore; changed(); } }
      else { int eat=hx==sFx&&hy==sFy; if(eat&&sL<SW*sH-1) sL++; for(int i=sL-1;i>0;i--) sB[i]=sB[i-1]; sB[0]=p; if(eat){ sScore++; tone(1,520+sScore%8*60,70); snake_food(); } } } anim=1; }
  if(sState){ disc(x0+sFx*22+11,y0+sFy*22+11,8.5f+fsin(now*.006f),0xff5b45); static const u32 G=0x2bb673;
    for(int i=sL-1;i>=0;i--){ float x=x0+sB[i]%SW*22+11,y=y0+sB[i]/SW*22+11; disc(x,y,i?10-fmn(4,i*.12f):11,mix(G,cAcc,i&&i%4==0?.45f:0)); if(!i){ float ex=sDir&1?4.5f:2,ey=sDir&1?2:4.5f; (void)ey; float fx=(sDir==0)-(sDir==2),fy=(sDir==1)-(sDir==3); disc(x+fx*3-fy*4.5f,y+fy*3-fx*4.5f,2.8f,0xffffff); disc(x+fx*3+fy*4.5f,y+fy*3+fx*4.5f,2.8f,0xffffff); (void)ex; } } }
  if(sState!=1){ float cy=y0+bh/2; rrect(60,cy-62,240,124,28,cBg); tfit(180,cy-10,24,1,cFg,1,224,sState?"Ouch!":"Swipe to steer"); b[0]=0; if(sState){ cat(b,tr("Dots eaten:")); cat(b," "); cati(b,sScore); } text(180,cy+22,16,0,cSub,1,sState?b:"Tap to start"); if(sState) text(180,cy+46,14,0,cSub,1,"Tap to try again"); }
}

/* ================= Beats ================= */
static int bPlay,bStep=-1; static u32 bT; static float bPop[8]; static int bPaint;
static const u32 BC[8]={0xff5d8f,0xff8a3d,0xffc52e,0x3fc58a,0x35b6e6,0x5b7cff,0x9b6bff,0x9aa5a1};
static const float BF[5]={880.0f,783.99f,659.25f,523.25f,440.0f};
static void beat_tick(void){ if(!bPlay) return; u32 st=15000/sv.bpm; if(now-bT<st) return; bT=now-bT>400?now:bT+st; bStep=(bStep+1)&7; dirty=1;
  for(int r=7;r>=0;r--) if(sv.beats[r]>>(7-bStep)&1){ bPop[r]=1; if(r<5) tone(1,BF[r]*.5f,170); else tone(r==5?2:r==6?3:4,0,0); } }
static void app_beats(void){
  atitle(A_BEATS,312); float y0=fmx(126,(H-150-8*41)/2+10); char b[12]={0};
  for(int r=0;r<8;r++){ if(bPop[r]>0){ bPop[r]-=fdt*4; anim=1; } for(int c=0;c<8;c++){ float x=36+c*41.1f,y=y0+r*41+20; int on=sv.beats[r]>>(7-c)&1,cur=bPlay&&c==bStep; float R=on?15:7; if(cur) R+=on?fmx(0,bPop[r])*4.5f:2; disc(x,y,R,on?BC[r]:cur?cSub:cSoft); if(on&&cur) disc(x,y,R*.38f,0xffffff); } }
  if(ion&&In.down&&!In.rel&&(In.own==O_SWIPE||press(12,y0,336,328))){ int c=(int)((In.x-15.5f)/41.1f),r=(int)((In.y-y0)/41); if(In.own!=O_SWIPE){ bPaint=c>=0&&c<8&&r>=0&&r<8?!(sv.beats[r]>>(7-c)&1):1; In.own=O_SWIPE; }
    if(c>=0&&c<8&&r>=0&&r<8&&In.y>y0){ int on=sv.beats[r]>>(7-c)&1; if(on!=bPaint){ sv.beats[r]^=1<<(7-c); changed(); if(bPaint&&!bPlay){ if(r<5) tone(1,BF[r]*.5f,170); else tone(r==5?2:r==6?3:4,0,0); } } } }
  float y=y0+8*41+22; if(button(24,y,46,46,"",0)&&sv.bpm>60){ sv.bpm-=6; changed(); } line(41,y+23,53,y+23,3,cFg); cati(b,sv.bpm); text(98,y+26,20,1,cFg,1,b); text(98,y+42,11.5f,0,cSub,1,"tempo"); if(button(126,y,46,46,"",0)&&sv.bpm<200){ sv.bpm+=6; changed(); } plus(149,y+23,6,3,cFg);
  if(button(186,y,150,46,bPlay?"Stop":"Play",1)){ bPlay=!bPlay; bStep=-1; bT=now-10000; }
  if(button(24,y+58,148,42,"Shuffle",0)){ for(int r=0;r<5;r++) sv.beats[r]=(u8)(rnd()&rnd()&rnd()); sv.beats[5]=0x88|(rnd()&rnd()&0x12); sv.beats[6]=0x22; sv.beats[7]=(u8)(rnd()|0x55); changed(); }
  if(button(186,y+58,150,42,"Clear",0)){ memset(sv.beats,0,8); changed(); }
  if(!sv.sound) text(180,y+122,13,0,cSub,1,"Sound is off in quick settings");
}

