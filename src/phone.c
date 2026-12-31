/* Pages that belong to the phone: calls, messages, contacts, app updates and so on. Android (Java) says what is on a page, one line per part;
   DottiOS draws it in its own look and tells Android what was tapped. */
static char pgt[60000]; static int pgApp=-1,pgFor=-1; static char pgId[40],pgTi[80],pgFl[8]; static Scr pgS; static float pgH=600; static int pgEnd;
static char pgk[6][12],pgb[6][600],pgv[6][600]; static int pgn; static u32 pgT; static int ctSrc; static int xdial;
static const char *cell(const char *p,char *o,int max){ int n=0; while(*p&&*p!='\t'&&*p!='\n'){ if(n<max-1) o[n++]=*p; p++; } while(n&&n==max-1&&((u8)o[n-1]&0xc0)==0x80) n--; o[n]=0; return *p=='\t'?p+1:p; }
static int xnum(const char *s){ int v=0,g=*s=='-'; s+=g; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; return g?-v:v; }
static u32 xhex(const char *s){ u32 v=0; for(;*s;s++){ int d=*s>='0'&&*s<='9'?*s-'0':(*s|32)>='a'&&(*s|32)<='f'?(*s|32)-87:-1; if(d<0) break; v=v*16+d; } return v; }
static char *pgfield(const char *k){ for(int i=0;i<pgn;i++) if(seq(pgk[i],k)) return pgb[i]; if(pgn>=6) return pgb[5]; memset(pgk[pgn],0,12); cat(pgk[pgn],k); memset(pgb[pgn],0,600); memset(pgv[pgn],0,600); return pgb[pgn++]; }
static void pgact(const char *a){ if(!a[0]) return; if(seq(a,"!own")){ ctSrc=1; return; } if(seq(a,"!close")){ return; } static char s[4200]; s[0]=0; cat(s,a); for(int i=0;i<pgn;i++){ cat(s,"\x1f"); cat(s,pgk[i]); cat(s,"="); cat(s,pgb[i]); } h_java(201,pgApp,0,s); pgT=now; }
static void picon(const char *q,float x,float y,float r){ if(q[0]=='a') icon(XB+xnum(q+1),x,y,r); else if(q[0]=='d') icon(xnum(q+1),x,y,r); else if(q[0]=='n'){ static const u32 C[6]={0xe5472d,0xff8a1f,0x2bb673,0x3a63f0,0x8a5bd6,0xe04f9a}; u32 h=xhash(q+1)%6; disc(x,y,r,C[h]); char b[6]={0}; const char *z=q+1; int cp=*z?utf8(&z):0; if((cp>='0'&&cp<='9')||cp=='+'||cp<33) sym(Y_PERSON,x,y,r*.028f,0xffffff,0xffffff,C[h]); else { memcpy(b,q+1,z-q-1); cap1(b); utext(x,y+r*.36f,r*1.02f,1,0xffffff,1,b); } }
  else if(q[0]=='s'){ int s=xnum(q+1); const char *z=q; while(*z&&*z!=',') z++; u32 c=*z?xhex(z+1):cAcc; disc(x,y,r,c); if(s>=0&&s<NSYM) sym(s,x,y,r/29,0xffffff,0xffffff,c); } }
/* the page of one app. Returns when Android has not answered yet with an empty page */
static void xpage(int a){
  if(pgFor!=a){ pgFor=a; if(pgApp!=a){ pgApp=a; pgt[0]=0; pgId[0]=0; pgTi[0]=0; pgFl[0]=0; pgn=0; } h_java(200,a,0,""); pgT=now; }
  const char *p=pgt; char t[8],c1[260],c2[300],c3[1300],c4[300],c5[60]; float bot=H; int hasy=0; for(const char *q=pgt;*q;){ if(q[0]=='Y') hasy=1; while(*q&&*q!='\n') q++; if(*q) q++; }
  float kt=kbA>0?kbTop():H; if(hasy) bot=fmn(H-14,kt)-60; else bot=fmn(H,kt);
  int hb=0; for(const char *f=pgFl;*f;f++) if(*f=='b') hb=1; float top=34; Clip c=clip(0,top,W,bot-top); int o2=ion; if(In.sy>bot&&In.own!=O_SCROLL&&!hasy) ; scroll(&pgS,0,top,W,bot-top,pgH);
  float o=OY; OY-=pgS.y; float y; if(hb){ if(back()){ blur(); h_java(202,a,0,""); OY=o; unclip(c); return; } tfit(24,122,28,1,cFg,0,312,pgTi); y=142; } else { atitle(a,312); y=118; }
  if(!pgt[0]){ if(now-pgT>250) tfit(180,H*.45f,15,0,cSub,1,300,"One moment"); anim=1; }
  static char act[260]; act[0]=0; char ycell[260]={0},yh[80]={0};
  while(*p){ char k=*p; const char *q=p+1; if(*q==' ') q++; while(*p&&*p!='\n') p++; if(*p) p++; float sy=y-pgS.y; int off=sy>H+80||sy<-420;
    if(k=='H'){ cell(q,c1,200); y+=4; if(!off) tfit(24,y+14,15,1,cSub,0,312,c1); y+=26; }
    else if(k=='P'){ cell(q,c3,1300); y+=flow(tr(c3),24,y,312,14.5f,21,0,cSub,-1,0,0,0,0)+10; }
    else if(k=='D'){ cell(q,c1,200); ufit(180,y+26,25,1,cFg,1,316,c1); y+=38; }
    else if(k=='d'){ cell(q,c1,200); ufit(180,y+16,15,0,cSub,1,316,tr(c1)); y+=28; }
    else if(k=='A'){ cell(q,c1,200); picon(c1,180,y+48,46); y+=106; }
    else if(k=='R'||k=='S'){ q=cell(q,c1,260); q=cell(q,c5,60); q=cell(q,c2,200); q=cell(q,c4,300); char r[24]; cell(q,r,24); float h=c4[0]?64:56,x=c5[0]?82:40; if(!off){ rrect(20,y,320,h,20,held(20,y,320,h)&&c1[0]?mix(cCard,cFg,.07f):cCard); if(c5[0]) picon(c5,52,y+h/2,19); float rw=k=='S'?62:r[0]?utextw(12.5f,0,r)+14:0,mw=328-x-rw-(k=='R'&&c1[0]&&!r[0]?22:6); ufit(x,y+(c4[0]?28:h/2+5.5f),16.5f,1,cFg,0,mw,tr(c2)); if(c4[0]) ufit(x,y+49,13.5f,0,cSub,0,mw,tr(c4)); if(k=='S') toggle(272,y+h/2-14,r[0]=='1'); else if(r[0]) utext(326,y+h/2+4,12.5f,0,cSub,2,r); else if(c1[0]) chev(318,y+h/2,5.5f,1,cSub); if(c1[0]&&tap(20,y,320,h)){ click(); act[0]=0; cat(act,c1); } } y+=h+8; }
    else if(k=='B'){ q=cell(q,c1,260); q=cell(q,c2,60); q=cell(q,t,8); char a2[200]={0},n2[60]={0}; q=cell(q,a2,200); cell(q,n2,60); int two=a2[0]!=0; if(button(20,y+4,two?154:320,48,c2,t[0]=='1')){ act[0]=0; cat(act,c1); } if(two&&button(186,y+4,154,48,n2,0)){ act[0]=0; cat(act,a2); } y+=64; }
    else if(k=='F'){ char key[12],hint[80],val[600],live[60]; q=cell(q,key,12); q=cell(q,hint,80); q=cell(q,val,600); cell(q,live,60); char *b=pgfield(key); field(y,hint,b,590); for(int i=0;i<pgn;i++) if(pgb[i]==b&&live[0]&&!seq(pgb[i],pgv[i])){ memcpy(pgv[i],b,600); act[0]=0; cat(act,live); } if(fBuf==b&&0) anim=1; y+=60; }
    else if(k=='M'){ q=cell(q,t,8); q=cell(q,c3,1300); cell(q,c5,60); int me=t[0]=='1'; float w=fmn(utextw(15.5f,0,c3)+34,260),h=0; { float al=ALPHA; Clip z={CX0,CY0,CX1,CY1}; CX1=CX0; h=flow(c3,0,y,w-32,15.5f,21,0,cFg,-1,0,0,0,0); CX0=z.a; CY0=z.b; CX1=z.c; CY1=z.d; ALPHA=al; } float x=me?340-w:20; if(!off){ rrect(x,y,w,h+18,18,me?cAcc:cCard); flow(c3,x+16,y+7,w-32,15.5f,21,0,me?cOn:cFg,-1,0,0,0,0); if(c5[0]) utext(me?336:24,y+h+32,11.5f,0,cSub,me?2:0,c5); } y+=h+22+(c5[0]?18:0); }
    else if(k=='O'){ int n=0; const char *z=q; for(const char *w=q;*w&&*w!='\n';w++) n+=*w=='\t'; n=(n+1)/4; if(n>4)n=4; for(int i=0;i<n;i++){ q=cell(q,c1,200); q=cell(q,t,8); q=cell(q,c2,40); q=cell(q,c5,10); float x=180+(i-(n-1)*.5f)*(n>3?80:98); u32 col=c5[0]?xhex(c5):cCard; disc(x,y+32,held(x-38,y,76,92)?27:30,col); sym(xnum(t),x,y+32,.92f,c5[0]?0xffffff:cFg,c5[0]?0xffffff:cAcc,col); tfit(x,y+80,13,0,cFg,1,78,c2); if(tap(x-40,y,80,92)){ click(); act[0]=0; cat(act,c1); } } (void)z; y+=100; }
    else if(k=='K'){ static const char *N[12]={"1","2","3","4","5","6","7","8","9","*","0","#"},*L[12]={"","ABC","DEF","GHI","JKL","MNO","PQRS","TUV","WXYZ","","+",""}; cell(q,c1,60); char *b=pgfield("n"); int len=slen(b); { float z=len>13?26:34; ufit(172,y+30,z,1,cFg,1,250,b[0]?b:" "); if(len){ cross(322,y+20,7,2.6f,cSub); if(tap(292,y-4,60,50)){ int n=len; while(n>0&&((u8)b[n-1]&0xc0)==0x80) n--; if(n) b[n-1]=0; click(); } } y+=48; } float g=fmn(74,(H-60-(y-pgS.y)-84)/4); if(g<54) g=54;
      for(int i=0;i<12;i++){ float x=180+(i%3-1)*98,yy=y+g*.5f+(i/3)*g,r=g*.44f; disc(x,yy,r,held(x-46,yy-g/2,92,g)?mix(cCard,cFg,.12f):cCard); utext(x,yy+(L[i][0]?4:9),24,1,cFg,1,N[i]); if(L[i][0]) utext(x,yy+18,10,1,cSub,1,L[i]); if(i==10&&hold(x-46,yy-g/2,92,g,480)){ if(len<30) cat(b,"+"); In.own=O_CARD; } if(tap(x-46,yy-g/2,92,g)){ if(len<40) cat(b,N[i]); h_java(205,N[i][0],0,""); hal_vib(10); } } y+=g*4+8; pgfield("n"); }
    else if(k=='Y'){ q=cell(q,ycell,260); cell(q,yh,80); }
  }
  pgH=y-top+30; OY=o; unclip(c); ion=o2;
  if(pgEnd){ if(pgH>bot-top) pgS.y=pgH-(bot-top); else pgS.y=0; pgEnd=0; dirty=1; }
  if(hasy){ char *b=pgfield("m"); float yy=bot+6; rect(0,bot,W,H-bot+40,cBg); rrect(16,yy,264,48,24,cCard); Clip z=clip(28,yy,240,48); float w=utextw(16,0,b),e=utext(34-(fBuf==b?fmx(0,w-226):0),yy+30,16,0,cFg,0,b); if(fBuf==b){ anim=1; if(((now-fT0)/530)%2==0) rect(e+1,yy+13,2,22,cAcc); } else if(!b[0]) tfit(34,yy+30,16,0,cSub,0,220,yh); unclip(z); if(tap(16,yy,264,48)){ focus(b,590,1); autoshift(); pgEnd=1; } int snd=button(290,yy+2,56,44,"›",b[0]!=0); if(fDoneKey&&!fBuf){ fDoneKey=0; snd=1; } if(snd&&b[0]){ act[0]=0; cat(act,ycell); } }
  if(act[0]){ static char q[260]; memcpy(q,act,260); pgact(q); }
}
static void pgset(char *d){ /* first line: id, flags, title. Flags: b back button, e start at the end, r forget what was typed */
  char a[8],id[40],fl[8],ti[80]; const char *p=cell(d,a,8); p=cell(p,id,40); p=cell(p,fl,8); p=cell(p,ti,80); while(*p&&*p!='\n') p++; if(*p) p++; int ap=xnum(a);
  if(seq(id,"!close")){ if(ap==A_SET&&sPg==P_PHONE){ sPg=P_MAIN; pgFor=-1; } return; }
  int nw=ap!=pgApp||!seq(id,pgId),rs=0; for(char *f=fl;*f;f++) rs|=*f=='r'; if(ap!=pgApp&&pgFor>=0&&pgFor!=ap) return; pgApp=ap; memcpy(pgId,id,40); memcpy(pgFl,fl,8); memcpy(pgTi,ti,80); int n=slen(p); if(n>(int)sizeof pgt-1) n=sizeof pgt-1; memmove(pgt,p,n); pgt[n]=0;
  if(nw||rs){ if(nw){ pgS.y=pgS.v=0; if(fBuf>=pgb[0]&&fBuf<pgb[0]+sizeof pgb) blur(); } char *kf=0; for(int i=0;i<pgn;i++) if(fBuf==pgb[i]) kf=fBuf; if(!kf||nw) pgn=0; else for(int i=0;i<pgn;i++) memset(pgb[i],0,600); if(kf&&!nw) fCar=0;
    for(const char *q=pgt;*q;){ if(q[0]=='F'){ char k[12],h[80],v[600]; const char *z=q+1; if(*z==' ') z++; z=cell(z,k,12); z=cell(z,h,80); cell(z,v,600); char *b=pgfield(k); memcpy(b,v,600); for(int i=0;i<pgn;i++) if(pgb[i]==b) memcpy(pgv[i],v,600); } if(q[0]=='K'){ char v[60]; const char *z=q+1; if(*z==' ') z++; cell(z,v,60); char *b=pgfield("n"); memset(b,0,600); cat(b,v); } while(*q&&*q!='\n') q++; if(*q) q++; } }
  for(char *f=fl;*f;f++) if(*f=='e'&&(nw||rs||pgS.y>pgH-(H-34)-160)) pgEnd=2; dirty=1; }
static void app_phone(void){ xpage(A_PHONE); } static void app_msg(void){ xpage(A_MSG); }

/* ---------- camera: Android's picture on the layer below, DottiOS's buttons on top ---------- */
static int camOn,camM,camRec,camSec,camFl; static char camQ[500]; static u32 camF;
static void app_cam(void){
  if(!camOn){ camOn=1; camQ[0]=0; h_java(260,0,camM,""); } rect(0,0,W,H,0); static const char *M[3]={"Photo","Video","QR code"}; u32 wh=0xffffff;
  if(camOn==3){ rect(0,0,W,H,cBg); tfit(180,H*.4f,17,1,cFg,1,310,"The camera is not allowed yet"); if(button(80,H*.4f+30,200,48,"Allow camera",1)){ camOn=0; h_java(203,4,0,""); } return; }
  if(camOn==4){ rect(0,0,W,H,cBg); tfit(180,H*.4f,17,1,cFg,1,310,"The camera is busy or missing"); if(button(80,H*.4f+30,200,48,"Try again",1)) camOn=0; return; }
  if(camRec){ char b[16]={0}; mmss(b,(now-camF)/1000); rrect(134,44,92,32,16,0xe5472d); utext(180,65.5f,16,1,wh,1,b); anim=1; } else { rrect(18,42,76,36,18,0x202020); tfit(56,65,14,1,camFl?0xffd23f:wh,1,70,camFl?"Light on":"Light off"); if(tap(14,38,84,46)){ camFl=!camFl; h_java(260,4,camFl,""); click(); } }
  float y=H-206; if(!camRec) for(int i=0;i<3;i++){ float x=180+(i-1)*104; if(camM==i) rrect(x-48,y,96,34,17,0xffd23f); else rrect(x-48,y,96,34,17,0x202020); tfit(x,y+22.5f,14.5f,1,camM==i?0x1b1e1d:wh,1,88,M[i]); if(tap(x-50,y-4,100,42)&&camM!=i){ camM=i; camQ[0]=0; h_java(260,5,i,""); click(); } }
  y=H-104; if(camM<2){ ring(180,y,38,5,wh); int r=camRec; if(r) rrect(166,y-14,28,28,8,0xe5472d); else disc(180,y,held(140,y-40,80,80)?25:29,camM?0xe5472d:wh); if(tap(138,y-42,84,84)){ h_java(260,2,0,""); } }
  if(!camRec){ disc(296,y,25,0x202020); sym(Y_SWAP,296,y,.7f,wh,wh,0x202020); if(tap(266,y-30,60,60)){ h_java(260,3,0,""); click(); } int best=-1; for(int i=1;i<FN;i++) if(dk.nd[i].type==2&&dk.nd[i].src>=2&&fkind(i)==K_PIC&&(best<0||dk.nd[i].time>dk.nd[best].time)) best=i; Surf *s=best>0?thumb(best):0; if(s) cover(s,39,y-25,50,50,25); else disc(64,y,25,0x202020); if(tap(34,y-30,60,60)) switch_app(A_GALLERY); }
  if(camM==2&&camQ[0]){ rrect(20,96,320,132,26,cCard); Clip c=clip(20,96,320,72); flow(camQ,38,106,284,15,20,0,cFg,-1,0,0,0,0); unclip(c); if(button(36,176,138,40,"Copy",0)){ clip_put(camQ); h_java(261,0,0,camQ); } if(button(186,176,138,40,"Open",1)) h_java(261,1,0,camQ); } else if(camM==2) { ring(180,H*.42f,96,4,0xffd23f); tfit(180,H*.42f+130,15,1,wh,1,300,"Point at a QR code"); }
}

/* ---------- the row above the keyboard: words, emoji, voice ---------- */
static int wordat(void){ int a=fCar; while(a>0&&fBuf[a-1]!=' '&&fBuf[a-1]!='\n'&&((u8)fBuf[a-1]>=128||(fBuf[a-1]|32)>='a'&&(fBuf[a-1]|32)<='z'||fBuf[a-1]=='\'')) a--; return a; }
static void kstrip(float y0){ static int e0=-1,c0; if(!fBuf) return; if(!xr()->noSug&&(e0!=edits||c0!=fCar)){ e0=edits; c0=fCar; char w[40]={0}; int a=wordat(),n=fCar-a; if(n>0&&n<39){ memcpy(w,fBuf+a,n); } else sugg[0][0]=sugg[1][0]=sugg[2][0]=0; h_java(232,LANG,0,w); }
  for(int i=0;i<3;i++) if(sugg[i][0]){ float x=52+i*86; int h=held(x,y0,84,42); if(h) rrect(x+2,y0+5,80,34,12,mix(cBg,cFg,.16f)); ufit(x+42,y0+27,15.5f,i==0,cFg,1,78,sugg[i]); }
  int s=-1; if(ion&&In.own==O_KB&&In.sy<y0+42&&In.sy>=y0&&In.rel){ s=In.x<50?3:In.x>W-46?4:(int)((In.x-52)/86); In.rel=0; } sym(Y_SMILE,28,y0+22,.62f,cFg,cBg,cBg); sym(Y_MIC,W-26,y0+22,.6f,cFg,cFg,cBg);
  if(s>=0&&s<3&&sugg[s][0]){ int a=wordat(),up=(u8)fBuf[a]<128&&fBuf[a]>='A'&&fBuf[a]<='Z'; while(fCar>a) typecp(8); const char *q=sugg[s]; int first=1; while(*q){ int c=utf8(&q); typecp(first&&up?upper(c):c); first=0; } typecp(' '); sugg[0][0]=sugg[1][0]=sugg[2][0]=0; click(); } if(s==3){ kbEmo=1; click(); } if(s==4){ click(); h_java(233,LANG,0,""); } }
static void kemoji(float y0){ static const char E[]="😀😂🥹😊😍😘😎🤔😴😭😡🥳🤯😱🙄😅👍👎👏🙏💪👋🤝✌🤞🫶❤🧡💛💚💙💜🖤💔🔥✨⭐🎉🎁🎂🌈☀🌙⛄🐶🐱🐸🦊🌸🌻🍕🍔🍟☕🍺⚽🎮🎵🚗✈🏠📱💻📷✅❌❗❓💯🇭🇺";
  const char *q=E; for(int i=0;i<70&&*q;i++){ float x=22+(i%10)*35.1f,y=y0+30+(i/10)*35; int c=utf8(&q); if(c>=0x1f1e6&&c<=0x1f1ff) break; gchar(x-14,y+9,24,0,cFg,c); if(ion&&In.own==O_KB&&In.rel&&fab(In.x-x)<17.5f&&fab(In.y-y)<17.5f){ typecp(c); In.rel=0; click(); } } float y=y0+KBH; rrect(20,y,154,36,14,cCard); tfit(97,y+24,15,1,cFg,1,140,"abc"); rrect(186,y,154,36,14,cCard); tfit(263,y+24,15,1,cFg,1,140,"Delete"); if(ion&&In.own==O_KB&&In.rel&&In.y>y){ if(In.x<180) kbEmo=0; else typecp(8); click(); In.rel=0; } }
