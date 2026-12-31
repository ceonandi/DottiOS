/* Apps added after the first 0.2 build: Converter, Habits, Stack, Pairs, and Help with a device check. */
static const char *devlog; static int lastBtn;                       /* the phone's start log, and the last button pressed */

/* ================= Converter ================= */
typedef struct { const char *n; double k; } Unit;
static const char *CVN[8]={"Length","Weight","Heat","Volume","Speed","Area","Data","Time"};
static const Unit CVU[8][8]={{{"km",1000},{"m",1},{"cm",.01},{"mm",.001},{"mi",1609.344},{"yd",.9144},{"ft",.3048},{"in",.0254}},{{"t",1000},{"kg",1},{"dkg",.01},{"g",.001},{"mg",.000001},{"lb",.45359237},{"oz",.028349523125},{"st",6.35029318}},
  {{"°C",0},{"°F",0},{"K",0}},{{"l",1},{"dl",.1},{"cl",.01},{"ml",.001},{"m³",1000},{"gal US",3.785411784},{"cup US",.2365882365},{"fl oz US",.0295735295625}},{{"km/h",1},{"m/s",3.6},{"mph",1.609344},{"kn",1.852}},
  {{"km²",1000000},{"ha",10000},{"m²",1},{"cm²",.0001},{"ac",4046.8564224},{"ft²",.09290304}},{{"B",1},{"KB",1e3},{"MB",1e6},{"GB",1e9},{"TB",1e12},{"KiB",1024},{"MiB",1048576},{"GiB",1073741824}},{{"s",1},{"min",60},{"h",3600},{"d",86400},{"wk",604800},{"yr",31557600}}};
static int cvC,cvA=0,cvB=4,cvP; static char cvS[18]="1"; static int cvFresh=1;
static double cvnum(const char *s){ double v=0,f=0; int n=0; for(;*s;s++){ if(*s=='-') n=1; else if(*s=='.') f=1; else if(f){ f/=10; v+=(*s-'0')*f; } else v=v*10+(*s-'0'); } return n?-v:v; }
static double cvgo(double v){ if(cvC==2){ double c=cvA==0?v:cvA==1?(v-32)/1.8:v-273.15; return cvB==0?c:cvB==1?c*1.8+32:c+273.15; } return v*CVU[cvC][cvA].k/CVU[cvC][cvB].k; }
static void app_conv(void){
  tfit(24,84,30,1,cFg,0,312,"Converter"); for(int i=0;i<8;i++){ float x=20+(i&3)*81,y=100+(i>>2)*40; int on=cvC==i; rrect(x,y,77,34,17,on?cAcc:cCard); tfit(x+38.5f,y+22,13.5f,1,on?cOn:cFg,1,68,CVN[i]); if(tap(x,y,77,37)){ cvC=i; cvA=0; cvB=i==0||i==6?4:1; if(i==0) cvB=1; cvP=0; click(); } }
  char b[48]; for(int k=0;k<2;k++){ float y=186+k*72; rrect(20,y,320,64,24,cCard); if(k){ fmtnum(b,cvgo(cvnum(cvS)),1); } else { b[0]=0; cat(b,cvS); } float z=30; while(z>16&&utextw(z,1,b)>196) z-=1; utext(40,y+42,z,1,k?cAcc:cFg,0,b); int on=cvP==k+1; rrect(252,y+11,78,42,21,on?cAcc:cSoft); ufit(284,y+37.5f,15.5f,1,on?cOn:cFg,1,48,CVU[cvC][k?cvB:cvA].n); { u32 c=on?cOn:cFg; line(313,y+29.5f,317,y+34,2,c); line(317,y+34,321,y+29.5f,2,c); } if(tap(236,y,104,64)){ cvP=on?0:k+1; click(); } }
  disc(180,254,17,cBg); disc(180,254,14,cSoft); line(176,249,176,259,2,cFg); line(173.5f,256.5f,176,259.5f,2,cFg); line(184,249,184,259,2,cFg); line(184,248.5f,186.5f,251.5f,2,cFg); if(tap(158,236,44,36)){ int t=cvA; cvA=cvB; cvB=t; click(); }
  float y0=334,ch=(H-26-y0)/4; if(ch>72) ch=72;
  if(cvP){ int n=0; while(n<8&&CVU[cvC][n].n) n++; int *v=cvP==1?&cvA:&cvB; for(int i=0;i<n;i++){ float x=20+(i&1)*164,y=y0+(i>>1)*ch; rrect(x,y,156,ch-8,20,*v==i?cAcc:cCard); ufit(x+78,y+(ch-8)/2+6,17,1,*v==i?cOn:cFg,1,140,CVU[cvC][i].n); if(tap(x,y,156,ch-4)){ *v=i; cvP=0; click(); } } return; }
  static const char KS[]="789456123-0."; for(int i=0;i<12;i++){ float x=20+(i%3)*81,y=y0+(i/3)*ch; int p=held(x,y,77,ch); rrect(x,y,77,ch-8,(ch-8)/2,p?mix(cCard,cFg,.15f):cCard); char s[3]={KS[i],0}; if(KS[i]=='-'){ float X=x+38.5f,Y=y+(ch-8)/2; plus(X,Y-3,6.5f,2.4f,cFg); line(X-6.5f,Y+8.5f,X+6.5f,Y+8.5f,2.4f,cFg); } else utext(x+38.5f,y+(ch-8)/2+9,25,0,cFg,1,s); if(tap(x,y,81,ch)){ click(); int n=slen(cvS); if(KS[i]=='-'){ if(cvS[0]=='-') memmove(cvS,cvS+1,n); else if(n<16){ memmove(cvS+1,cvS,n+1); cvS[0]='-'; } } else { if(cvFresh){ cvS[0]=0; n=0; } if(KS[i]=='.'){ int has_=0; for(int q=0;q<n;q++) has_|=cvS[q]=='.'; if(has_) continue; if(!n) cat(cvS,"0"); } else if(n==1&&cvS[0]=='0') cvS[0]=0; if(slen(cvS)<13){ s[1]=0; cat(cvS,s); } } cvFresh=0; } }
  if(button(263,y0,77,ch*2-8,"C",0)){ cvS[0]='0'; cvS[1]=0; } { float x=263,y=y0+ch*2,cx_=x+38,cy=y+ch-4; rrect(x,y,77,ch*2-8,38,held(x,y,77,ch*2)?mix(cAcc,0,.15f):cAcc); line(cx_-11,cy,cx_-5,cy-7,2.4f,cOn); line(cx_-11,cy,cx_-5,cy+7,2.4f,cOn); line(cx_-5,cy-7,cx_+10,cy-7,2.4f,cOn); line(cx_-5,cy+7,cx_+10,cy+7,2.4f,cOn); line(cx_+10,cy-7,cx_+10,cy+7,2.4f,cOn); if(tap(x,y,77,ch*2)){ int n=slen(cvS); cvS[n-1]=0; if(n<2||(n==2&&cvS[0]=='-')){ cvS[0]='0'; cvS[1]=0; } cvFresh=0; click(); } }
}

/* ================= Habits: a dot for every day you did it ================= */
static Scr hbS; static int hbO=-1; static const u32 HC[8]={0x2bb673,0x3a63f0,0xff8a1f,0xe04f9a,0x8a5bd6,0x12a594,0xe5472d,0xf2b705};
static void hb_roll(void){ int d=lt/86400; for(int i=0;i<sv.nhb;i++){ int k=d-sv.hb[i].last; if(k<=0) continue; if(k>95) memset(sv.hb[i].d,0,12); else while(k--){ sv.hb[i].d[2]=sv.hb[i].d[2]<<1|sv.hb[i].d[1]>>31; sv.hb[i].d[1]=sv.hb[i].d[1]<<1|sv.hb[i].d[0]>>31; sv.hb[i].d[0]<<=1; } sv.hb[i].last=d; changed(); } }
static int hb_on(int i,int ago_){ return ago_<96?sv.hb[i].d[ago_>>5]>>(ago_&31)&1:0; }
static int hb_streak(int i){ int n=0,a=hb_on(i,0)?0:1; while(a+n<96&&hb_on(i,a+n)) n++; return n; }
static void hb_del(int i){ for(;i<sv.nhb-1;i++) sv.hb[i]=sv.hb[i+1]; sv.nhb--; changed(); }
static void app_habit(void){
  hb_roll(); atitle(A_HABIT,312); char b[40]; if(hbO>=sv.nhb) hbO=-1; int wd=(civil(lt/86400).wd+6)%7;
  if(hbO>=0){ int i=hbO,tot=0; field(118,"What do you want to do every day?",sv.hb[i].n,31); rrect(20,184,320,182,26,cCard); for(int c=0;c<13;c++) for(int r=0;r<7;r++){ int ag=(12-c)*7+wd-r; float x=44+c*22.7f,y=208+r*22.4f; if(ag<0) continue; int on=hb_on(i,ag); tot+=on; disc(x,y,on?9:ag?3.4f:8,on?HC[i]:cSoft); if(!ag&&!on) disc(x,y,5.5f,cCard); if(ag<96&&tap(x-11,y-11,22,22)){ sv.hb[i].d[ag>>5]^=1u<<(ag&31); changed(); click(); } }
    b[0]=0; cati(b,hb_streak(i)); text(60,398,13.5f,0,cSub,0,"Days in a row"); utext(48,399,20,1,cFg,2,b); b[0]=0; cati(b,tot); utext(232,399,20,1,cFg,2,b); text(242,398,13.5f,0,cSub,0,"In 13 weeks"); if(button(20,420,154,48,"Delete",0)){ blur(); hb_del(i); hbO=-1; return; } if(button(186,420,154,48,"Done",1)){ blur(); if(!sv.hb[i].n[0]) hb_del(i); hbO=-1; changed(); } return; }
  Clip c=clip(0,112,W,H-112); scroll(&hbS,0,112,W,H-112,sv.nhb*98+110); float o=OY; OY-=hbS.y; if(!sv.nhb){ for(int i=0;i<7;i++) disc(96+i*28,H*.38f,i<5?9:4,i<5?HC[i]:cSoft); tfit(180,H*.38f+48,17,0,cSub,1,310,"Tap + and add one small habit."); }
  for(int i=0;i<sv.nhb;i++){ float y=118+i*98; rrect(20,y,320,90,26,cCard); int s=hb_streak(i); ufit(40,y+31,17,1,cFg,0,180,sv.hb[i].n); if(s){ b[0]=0; cati(b,s); cat(b," "); cat(b,tr(s==1?"day":"days")); utext(258,y+31,14.5f,1,HC[i],2,b); } for(int k=0;k<7;k++){ int on=hb_on(i,6-k); disc(48+k*30.5f,y+63,on?10:4,on?HC[i]:cSoft); } int t=hb_on(i,0); disc(304,y+45,24,t?HC[i]:cSoft); if(t) check(304,y+45,22,0xffffff); else disc(304,y+45,19,cCard); if(tap(272,y,68,90)){ sv.hb[i].d[0]^=1; changed(); tone(1,t?440:784,70); if(!t) hal_vib(20); } if(tap(20,y,250,90)){ hbO=i; click(); } }
  OY=o; unclip(c); if(sv.nhb<8&&fabtn()){ hbO=sv.nhb++; memset(&sv.hb[hbO],0,sizeof sv.hb[0]); sv.hb[hbO].last=lt/86400; focus(sv.hb[hbO].n,31,1); click(); }
}

/* ================= Stack: falling groups of dots ================= */
#define KW 9
#define KH 15
static u8 kb_[KH][KW]; static int kc[4][2],kn,kx,ky,kp,knext,kst,kscore,krows; static u32 kt0; static float kfl[KH]; static float ksx; static int kmv,kdr;
static const signed char KP[8][9]={{3,-1,0,0,0,1,0},{3,0,0,1,0,0,1},{4,-1,0,0,0,1,0,2,0},{4,0,0,1,0,0,1,1,1},{4,-1,0,0,0,1,0,0,1},{4,-1,0,0,0,0,1,1,1},{4,-1,1,0,1,0,0,1,0},{4,-1,0,0,0,1,0,1,1}};
static const u32 KC[8]={0x35b6e6,0xffc52e,0x3a63f0,0xff8a3d,0x8a5bd6,0x2bb673,0xe5472d,0xe04f9a};
static int kfit(int x,int y,int c[4][2]){ for(int i=0;i<kn;i++){ int a=x+c[i][0],b=y+c[i][1]; if(a<0||a>=KW||b>=KH||(b>=0&&kb_[b][a])) return 0; } return 1; }
static void kspawn(void){ kp=knext; knext=rnd()>>8&7; kn=KP[kp][0]; for(int i=0;i<kn;i++){ kc[i][0]=KP[kp][1+i*2]; kc[i][1]=KP[kp][2+i*2]; } kx=KW/2; ky=0; kt0=now; if(!kfit(kx,ky,kc)){ kst=2; tone(1,130,260); if(kscore>sv.dbest){ sv.dbest=kscore; changed(); } } }
static void kland(void){ for(int i=0;i<kn;i++) if(ky+kc[i][1]>=0) kb_[ky+kc[i][1]][kx+kc[i][0]]=kp+1; int m=0; for(int y=KH-1;y>=0;y--){ int full=1; for(int x=0;x<KW;x++) full&=kb_[y][x]!=0; if(full){ m++; for(int q=y;q>0;q--) memcpy(kb_[q],kb_[q-1],KW); memset(kb_[0],0,KW); kfl[y]=1; y++; } } if(m){ krows+=m; kscore+=m*m*10; tone(1,520+m*130,130); hal_vib(25); } else tone(0,0,0); kspawn(); }
static void app_stack(void){
  char b[24]={0}; tfit(24,80,28,1,cFg,0,140,"Tumble"); cati(b,kscore); utext(336,80,28,1,cAcc,2,b); b[0]=0; cat(b,tr("Best")); cat(b," "); cati(b,sv.dbest); utext(336,100,13.5f,0,cSub,2,b); float cs=fmn(326.f/KW,(H-30-112)/KH),x0=180-cs*KW/2,y0=112; rrect(x0-6,y0-6,cs*KW+12,cs*KH+12,24,cCard);
  if(kst){ float a=190; for(int i=0;i<KP[knext][0];i++) disc(a+KP[knext][1+i*2]*13,70+KP[knext][2+i*2]*13,5.6f,KC[knext]); }
  if(ion&&In.press&&!In.own&&In.sy>100&&In.sy<H-26){ In.own=O_SWIPE; ksx=In.sx; kmv=kdr=0; if(kst!=1&&(kst==0||now-kt0>500)){ memset(kb_,0,sizeof kb_); kst=1; kscore=krows=0; knext=rnd()>>8&7; kspawn(); kmv=1; click(); } }
  if(kst==1&&ion&&In.own==O_SWIPE){ while(In.x-ksx>cs*.8f){ ksx+=cs*.8f; kmv=1; if(kfit(kx+1,ky,kc)) kx++; } while(In.x-ksx<-cs*.8f){ ksx-=cs*.8f; kmv=1; if(kfit(kx-1,ky,kc)) kx--; }
    if(!kdr&&In.y-In.sy>46&&In.vy>700&&fab(In.y-In.sy)>fab(In.x-In.sx)){ kdr=1; kmv=1; while(kfit(kx,ky+1,kc)){ ky++; kscore++; } kland(); }
    else if(In.rel&&!kmv&&!In.moved){ int r[4][2]; for(int i=0;i<kn;i++){ r[i][0]=-kc[i][1]; r[i][1]=kc[i][0]; } static const signed char TR[5][2]={{0,0},{-1,0},{1,0},{0,-1},{2,0}}; for(int t=0;t<5;t++) if(kfit(kx+TR[t][0],ky+TR[t][1],r)){ kx+=TR[t][0]; ky+=TR[t][1]; memcpy(kc,r,sizeof kc); break; } click(); } }
  if(kst==1){ int sp=620-krows*14; if(sp<130) sp=130; if((int)(now-kt0)>=sp){ kt0=now; if(kfit(kx,ky+1,kc)) ky++; else kland(); } anim=1; }
  for(int y=0;y<KH;y++){ if(kfl[y]>0){ kfl[y]-=fdt*3; anim=1; } for(int x=0;x<KW;x++){ float X=x0+(x+.5f)*cs,Y=y0+(y+.5f)*cs; int v=kb_[y][x]; if(v) disc(X,Y,cs*.45f,KC[v-1]); else disc(X,Y,kfl[y]>0?cs*.45f*kfl[y]:1.6f,kfl[y]>0?0xffd23f:cSoft); } }
  if(kst==1){ int g=ky; while(kfit(kx,g+1,kc)) g++; for(int i=0;i<kn;i++){ if(g+kc[i][1]>=0) ring(x0+(kx+kc[i][0]+.5f)*cs,y0+(g+kc[i][1]+.5f)*cs,cs*.38f,1.8f,mix(cCard,KC[kp],.6f)); } for(int i=0;i<kn;i++) if(ky+kc[i][1]>=0) disc(x0+(kx+kc[i][0]+.5f)*cs,y0+(ky+kc[i][1]+.5f)*cs,cs*.45f,KC[kp]); }
  else { float cy=y0+cs*KH/2; rrect(48,cy-72,264,144,30,cBg); text(180,cy-22,24,1,cFg,1,kst?"Full!":"Fill whole rows"); tfit(180,cy+8,14.5f,0,cSub,1,244,"Drag to move, tap to turn"); tfit(180,cy+30,14.5f,0,cSub,1,244,"Flick down to drop"); tfit(180,cy+55,14.5f,1,cAcc,1,244,"Tap to start"); }
}

/* ================= Pairs ================= */
static u8 pr[20]; static float prA[20]; static int prO[2]={-1,-1},prN,prM,prS; static u32 prT;       /* pr: symbol, +64 found */
static void pairs_new(void){ for(int i=0;i<20;i++) pr[i]=i/2; for(int i=19;i>0;i--){ int j=(rnd()>>8)%(i+1); u8 t=pr[i]; pr[i]=pr[j]; pr[j]=t; } prO[0]=prO[1]=-1; prN=prM=0; prS=1; dirty=1; }
static void app_pairs(void){
  static const u8 SY[10]={Y_HEART,Y_STAR,Y_MOON,Y_BOLT,Y_HOUSE,Y_CROWN,Y_CAT,Y_LEAF,Y_GHOST,Y_PLANET}; static const u32 C[10]={0xe5472d,0xf2a705,0x3a63f0,0xff8a1f,0x12a594,0x8a5bd6,0xe04f9a,0x2bb673,0x5b6673,0x2b8fe0}; if(!prS) pairs_new(); char b[30]={0}; tfit(24,80,28,1,cFg,0,150,"Pairs"); cati(b,prM); utext(336,80,28,1,cAcc,2,b); b[0]=0; if(sv.pbest){ cat(b,tr("Best")); cat(b," "); cati(b,sv.pbest); utext(336,100,13.5f,0,cSub,2,b); }
  if(prO[1]>=0){ anim=1; if(now-prT>750){ prO[0]=prO[1]=-1; } } float ch=fmn(100,(H-26-70-112)/5),r=fmn(37,ch*.46f);
  for(int i=0;i<20;i++){ float x=60+(i&3)*80,y=116+(i>>2)*ch+ch/2; int up=pr[i]&64||i==prO[0]||i==prO[1]; ease(&prA[i],up,13); float q=fab(prA[i]*2-1),k=pr[i]&63; float w=r*fmx(q,.06f); if(prA[i]>.5f){ rrect(x-w,y-r,w*2,r*2,w,pr[i]&64?mix(C[(int)k],cBg,.55f):C[(int)k]); if(q>.6f) sym(SY[(int)k],x,y,r/30,0xffffff,0xffffff,C[(int)k]); } else { rrect(x-w,y-r,w*2,r*2,w,cCard); if(q>.6f) disc(x,y,r*.28f,cSoft); }
    if(!up&&prO[1]<0&&tap(x-r,y-r,r*2,r*2)){ click(); if(prO[0]<0) prO[0]=i; else { prO[1]=i; prT=now; prM++; if(pr[prO[0]]==pr[i]){ pr[prO[0]]|=64; pr[i]|=64; prO[0]=prO[1]=-1; prN++; tone(1,700+prN*50,90); if(prN==10){ tone(1,1046,260); if(!sv.pbest||prM<sv.pbest){ sv.pbest=prM; changed(); } } } } } }
  float y=H-82; if(prN==10){ b[0]=0; cat(b,tr("Moves:")); cat(b," "); cati(b,prM); utext(40,y+29,18,1,cFg,0,b); } else tfit(24,y+28,14,0,cSub,0,170,"Find two of a kind"); if(button(200,y,140,46,"New game",prN==10)) pairs_new();
}

/* ================= Help ================= */
typedef struct { const char *q,*means,*act; } Hp;
#define HN1 7
#define HN2 9
#define HN3 11
static const Hp HP1[HN1]={
 {"Storage is full","DottiOS has a fixed amount of room for files, and it is used up.","Empty the Bin in Files. Pictures and recordings are usually the biggest."},
 {"No microphone here.","The app or browser that shows DottiOS does not let it use the microphone.","Open the page in Chrome and tap Allow. On the PC and the A13, recording does not work yet."},
 {"That is not a DottiOS backup","The file you picked is something else, or it is damaged. Nothing was changed.","Pick the file named DottiOS-backup. Do not open and save it in another app first."},
 {"No SD card","The phone version keeps everything on an SD card. It could not find or read one.","Turn the phone off, put in a card formatted as FAT32 or exFAT, and start again."},
 {"My alarm did not ring","The Android app rings by itself, also when it is closed. In a browser, alarms only work while DottiOS is open.","After Force stop, open DottiOS once. Check that Android lets DottiOS send notifications."},
 {"I forgot my PIN","Nobody can read your PIN, not even DottiOS. It can only be removed by erasing.","After 3 wrong tries, tap Forgot PIN and type the word shown. Then restore a backup."},
 {"Everything is slow","DottiOS draws every dot with the processor.","Close apps in recent apps, and set Animations to Fast or Off in Settings."}};
static const Hp HP2[HN2]={
 {"Only official released binaries...","Samsung still has a lock on. The phone refuses anything that Samsung did not make.","Start Android, connect to Wi-Fi, and check that OEM unlocking is on. It can take up to 7 days."},
 {"SW REV. CHECK FAIL","The file is older than the software on the phone. Samsung never lets you go back.","Download the firmware with the same build number as your phone, or a newer one."},
 {"Complete(Write) operation failed","The file did not arrive, or the phone refused it. Read the small red text on the phone for the reason.","Use another cable, plug it into the back of the PC, and restart Download mode."},
 {"Can’t open the serial(COM) port","The PC sees something, but cannot talk to the phone.","Install Samsung’s USB driver, close Smart Switch, and try another USB port."},
 {"Custom binary blocked by FRP lock","The theft protection of your Google account is blocking the change.","Flash the full official firmware, sign in with your Google account, then turn on OEM unlocking."},
 {"Unofficial software warning","This is normal after unlocking. It appears at every start.","Press the power button to go on."},
 {"DottiOS stays black","The program may be running while the screen is not.","Wait a minute, then press Volume up once. If it stays black, hold Volume down and Power."},
 {"The screen works, touch does not","The touch layer did not wake up with the screen.","Press Volume up once. If that does not help, restart and send the start log."},
 {"The phone keeps starting DottiOS","Android asked for recovery, and DottiOS now lives there.","Flash stock-A13-recovery.tar with Odin. That puts the original back."}};
static const Hp HP3[HN3]={
 {"Firmware","All of Samsung’s software for the phone, in a few big files.",0},{"Flash","To write software into the phone’s memory, over what was there.",0},{"Odin","Samsung’s Windows program that flashes a phone over a cable.",0},{"Download mode","A blue screen where the phone waits for files from Odin.",0},
 {"Bootloader","The first program that runs. It decides what the phone may start. Unlocking it allows other systems.",0},{"Recovery","A small second system for repairs. DottiOS is put there, so Android stays.",0},{"vbmeta","Samsung’s list of approved software. If the list and the software do not match, the phone will not start.",0},
 {"EFS","The part that holds your phone’s identity for calls. If it breaks, calls stop working. DottiOS never touches it.",0},{"Knox","Samsung’s safe for payments and private files. Unlocking breaks it forever.",0},{"Kernel","The core that talks to the hardware. On the A13, DottiOS uses Samsung’s own.",0},{"Brick","A phone that no longer starts. Most can be saved with Odin. A broken bootloader often cannot.",0}};
static int hpP,hpO=-1; static Scr hpS; static float hpH=600; static int ckT; static int ckR[5]; static u8 ckG[70]; static int ckN; static u32 ckA;
static float paras(float x,float y,float w,const char *s,float z,u32 c){ return flow(tr(s),x,y,w,z,z*1.42f,0,c,-1,0,0,0,0); }
static void devcheck(void){
  if(ckT==1){ static const u32 C[5]={0xff0000,0x00ff00,0x0000ff,0xffffff,0x000000}; rect(0,0,W,H,C[ckN]); tfit(180,H/2,16,1,ckN==1||ckN==3?0:0xffffff,1,320,"Look for spots or lines, then tap"); if(ion&&In.tap){ In.tap=0; if(++ckN>4){ ckT=0; ckR[0]=3; } } return; }
  if(ckT==2){ rect(0,0,W,H,cBg); int left=0; float cw_=W/7,ch=H/10; if(ion&&In.down){ if(!In.own) In.own=O_SWIPE; int c=(int)(In.x/cw_),r=(int)(In.y/ch); if(c>=0&&c<7&&r>=0&&r<10) ckG[r*7+c]=1; } for(int i=0;i<70;i++){ left+=!ckG[i]; disc((i%7+.5f)*cw_,(i/7+.5f)*ch,ckG[i]?20:7,ckG[i]?0x2bb673:cSub); } rrect(70,H*.5f-17,220,34,17,cCard); tfit(180,H*.5f+5.5f,15.5f,1,cFg,1,200,"Slide over every dot"); if(!left){ ckT=0; ckR[1]=1; tone(1,784,90); } else if(now-ckA>25000){ ckT=0; ckR[1]=2; } anim=1; return; }
}
static void app_help(void){
  if(ckT){ devcheck(); return; } float y,o; char b[60];
  if(!hpP){ atitle(A_HELP,312); y=124; if(rowi(&y,Y_PULSE,0x0f766e,"Check this device","Screen, touch, sound, battery")){ hpP=1; hpS.y=0; } if(rowi(&y,Y_HELP,0xff8a1f,"Problems in DottiOS","What a message means and what to do")){ hpP=2; hpO=-1; hpS.y=0; } if(rowi(&y,Y_BOLT,0xe5472d,"Galaxy A13 problems","Odin, black screen, touch")){ hpP=3; hpO=-1; hpS.y=0; } if(rowi(&y,Y_TEXT,0x3a63f0,"Words explained","Bootloader, vbmeta, Knox and more")){ hpP=4; hpS.y=0; } if(devlog&&rowi(&y,Y_TERM,0x24302e,"Start log","What happened when this phone started")){ hpP=5; hpS.y=0; } return; }
  Clip c=clip(0,34,W,H-34); scroll(&hpS,0,34,W,H-34,hpH); o=OY; OY-=hpS.y; if(back()){ hpP=0; OY=o; unclip(c); return; } static const char *TT[6]={"","Check this device","Problems in DottiOS","Galaxy A13 problems","Words explained","Start log"}; tfit(24,122,27,1,cFg,0,312,TT[hpP]); y=142;
  if(hpP==1){ static const char *N[5]={"Screen","Touch","Sound","Vibration","Buttons"},*T1[5]={"Tap to see five plain colours","Tap, then slide over every dot","Tap to play a tone","Tap to feel a buzz","Press a volume button"}; static const char *BAD[5]={"A spot or line that stays in every colour is damage in the screen, not in DottiOS.","Some spots did not answer. Clean the screen, take off the case and try again.","Check that Sound is on in quick settings and the volume is up. The A13 has no sound yet.","Many PCs and tablets have no vibration. On the A13 it is not tested yet.",0}; if(lastBtn) ckR[4]=1;
    for(int i=0;i<5;i++){ if(i==4&&!(caps&CAP_LIGHT)) continue; int s=ckR[i],q=s==3; float h=q?112:64; if(s==2&&BAD[i]) h=126; rrect(20,y,320,h,22,cCard); u32 k=s==1?0x2bb673:s==2?0xe5472d:cSoft; disc(50,y+32,13,k); if(s==1) check(50,y+32,13,0xffffff); if(s==2) cross(50,y+32,5,2.6f,0xffffff); tfit(76,y+28,16.5f,1,cFg,0,240,N[i]); tfit(76,y+48,13,0,cSub,0,250,s==1?"Works":s==2?"Problem":T1[i]);
      if(q){ if(button(76,y+62,118,40,"It worked",1)) ckR[i]=1; if(button(204,y+62,118,40,"It did not",0)) ckR[i]=2; } else { if(s==2&&BAD[i]) paras(40,y+58,284,BAD[i],13.5f,cSub); if(i<4&&tap(20,y,320,h)){ click(); if(i==0){ ckT=1; ckN=0; } else if(i==1){ ckT=2; ckA=now; memset(ckG,0,70); } else if(i==2){ hal_sound(1,660,500); ckR[2]=3; } else { hal_vib(300); ckR[3]=3; } } } y+=h+8; }
    static const char *A[2]={"Battery","Files"}; for(int i=0;i<2;i++){ rrect(20,y,320,54,20,cCard); text(40,y+34,16.5f,1,cFg,0,A[i]); b[0]=0; if(i==0){ if(batt>=0){ cati(b,(int)(batt*100+.5f)); cat(b,"%"); } else cat(b,tr("This device does not say")); } else { fsize(b,DSZ-dk.used); cat(b," "); cat(b,tr("free")); } ufit(320,y+34,15,0,cSub,2,190,b); y+=62; } }
  else if(hpP==5){ rrect(14,y,332,20,20,cCard); float h=flow(devlog,26,y+12,308,12.5f,17,2,cFg,-1,0,0,0,0); y+=h+40; tfit(24,y,13.5f,0,cSub,0,312,"The same text is in log.txt on the SD card."); y+=20; }
  else { const Hp *p=hpP==2?HP1:hpP==3?HP2:HP3; int n=hpP==2?HN1:hpP==3?HN2:HN3; for(int i=0;i<n;i++){ if(hpP==4){ float h=paras(40,y+34,284,p[i].means,14.5f,cFg); rrect(20,y,320,h+48,22,cCard); tfit(40,y+28,17,1,cAcc,0,284,p[i].q); paras(40,y+34,284,p[i].means,14.5f,cFg); y+=h+56; continue; }
      int op=hpO==i; float h=52; if(op) h=58+20+paras(0,-5000,284,p[i].means,14.5f,cFg)+30+paras(0,-5000,284,p[i].act,14.5f,cFg)+12; rrect(20,y,320,h,22,op?cCard:held(20,y,320,h)?mix(cCard,cFg,.07f):cCard); tfit(40,y+32,15.5f,1,cFg,0,252,p[i].q); if(op){ line(311,y+29,316,y+24,2.4f,cSub); line(316,y+24,321,y+29,2.4f,cSub); float yy=y+58; text(40,yy+10,13,1,cAcc,0,"What it means"); yy+=14; yy+=paras(40,yy,284,p[i].means,14.5f,cFg)+10; text(40,yy+12,13,1,cAcc,0,"What to do"); yy+=16; paras(40,yy,284,p[i].act,14.5f,cFg); } else { line(311,y+24,316,y+29,2.4f,cSub); line(316,y+29,321,y+24,2.4f,cSub); } if(tap(20,y,320,op?52:h)){ hpO=op?-1:i; click(); } y+=h+8; } }
  hpH=y-34+40; OY=o; unclip(c);
}
