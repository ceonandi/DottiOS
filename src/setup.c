/* The welcome screen: shown on the first start, or from Settings. */
enum { ST_HELLO, ST_LANG, ST_MODE, ST_ACC, ST_WALL, ST_NAME, ST_PIN, ST_GEST, ST_DONE };
static int stp,stDir=1; static float stX; static int gx,gOk; static u32 gT; static char sPin[8]; static int sPinSt;
/* the Android app cannot see any files until the person allows it: say why first, then open Android's own page */
static void access_page(void){ rect(0,0,W,H,cBg); chip(150,H*.17f,38,0x2b8fe0); sym(Y_FILES,150,H*.17f,1.15f,0xffffff,0xffffff,0x2b8fe0); chip(214,H*.17f+12,33,0x8a5bd6); sym(Y_GALLERY,214,H*.17f+12,1,0xffffff,0xffffff,0x8a5bd6); tfit(180,H*.17f+92,28,1,cFg,1,320,"Your files and photos"); float y=H*.17f+116;
  static const char *T[3]={"DottiFiles shows your folders and DottiPics shows your photos and videos. For that, Android has to let DottiOS see them.","Android now opens a settings page. Turn on access for DottiOS there, then come back.","DottiOS never sends your files anywhere. They are only changed when you do it, and deleting always asks first."};
  float z=15,q=FS>1?FS:1,h; for(;;z-=.5f){ h=20; for(int i=0;i<3;i++) h+=lines(tr(T[i]),z,258)*z*1.4f*q+12; if(h<=H-y-146||z<12) break; }
  rrect(20,y,320,h,28,cCard); y+=16; for(int i=0;i<3;i++){ disc(44,y+z*.75f*q,4,cAcc); flow(tr(T[i]),62,y,258,z,z*1.4f,0,cFg,-1,0,0,0,0); y+=lines(tr(T[i]),z,258)*z*1.4f*q+12; }
  if(button(24,H-132,312,56,"Allow access",1)){ sv.x.askd=1; changed(); hal_x(XPERM,0,0,0,0); } if(button(24,H-68,312,48,"Not now",0)){ sv.x.askd=1; changed(); } statusbar(cFg); }
static void setup_start(void){ if(app>=0){ app_leave(); app=-1; apSt=0; } blur(); kbA=0; setupOn=1; stp=0; stX=0; gx=0; gOk=0; sPinSt=0; pinN=0; pinB[0]=0; pk.on=0; dirty=1; }
static void step(int d){ blur(); stp+=d; if(stp==ST_GEST&&sv.x.nav) stp+=d; stDir=d; stX=1; pinN=0; pinB[0]=0; sPinSt=0; gx=gOk=0; click(); changed(); }

/* The hello words rise one after the other */
static const char *HW[8]={"Hello","Szia","Hallo","Hola","Bonjour","Ciao","Olá","Cześć"};
static void bubbles(void){ blit(&wal[1],0,0,W,H,0); ALPHA=.16f; rect(0,0,W,H,0); ALPHA=1; }
static void hello(void){
  bubbles(); static u32 t0; if(!t0||now-t0>60000) t0=now; u32 t=(now-t0)%2200; int i=(now-t0)/2200%8; float in=smooth(clampf(t/420.f,0,1)),out=smooth(clampf(((int)t-1850)/350.f,0,1)); if(sv.x.rm) in=1,out=0;
  ALPHA=in*(1-out); utext(180,H*.40f+(1-in)*26-out*26,64,1,0xffffff,1,HW[i]); ALPHA=1;
  utext(180,H-62,15,0,0xffffff,1,"DottiOS " VER); float y=H-156; panel(40,y,280,58,29,0xffffff); int lang_=LANG; tfit(180,y+36,18,1,glassOn?cFg:0x16181d,1,240,"Get started"); (void)lang_; if(tap(40,y,280,58)) step(1); anim=1;
}
static int nextb(const char *s){ return button(24,H-80,312,56,s,1); }
static void sample(float y){ rrect(20,y,320,104,24,cCard); rrect(38,y+18,116,38,19,cAcc); tfit(96,y+42.5f,15,1,cOn,1,100,"Button"); toggle(170,y+23,1); disc(250,y+37,15,cAcc); check(250,y+37,13,cOn); ring(296,y+37,14,3,cAcc); rrect(38,y+74,284,12,6,cSoft); rrect(38,y+74,180,12,6,cAcc); disc(218,y+80,11,cAcc); }

static void gesture(float y0){
  static const char *T[5]={"Go home","Recent apps","Quick settings","Search","Move icons"},*D[5]={"Swipe up from the bottom edge","Swipe up from the bottom and hold","Swipe down from the top edge","Swipe down in the middle of home","Hold any icon, then drag it"};
  if(gx>4){ disc(180,H*.40f,54,cAcc); check(180,H*.40f,48,cOn); text(180,H*.40f+104,22,1,cFg,1,"You know them all"); return; }
  float k=clampf((H-y0-190)/H,.3f,.5f),w=W*k,h=H*k,x=180-w/2,y=y0+6; rrect(x-7,y-7,w+14,h+14,26,mix(cFg,cBg,.12f)); miniEdge=mix(cFg,cBg,.12f); mini(x,y,k,0); miniEdge=0; Clip c=clip(x,y,w,h);
  float t=(now%2300)/2300.f,m=smooth((t-.12f)/.42f),f=smooth(t*8)*(1-smooth((t-.86f)*8)); float px=x+w/2,py=y+h/2; u32 card=cCard;
  if(gx==0){ float s=1-m*.8f,q=smooth((t-.5f)/.2f); ALPHA=1-q; rrect(x+w*(1-s)/2,y+(h-h*s)*.5f-m*h*.1f,w*s,h*s,16*k*2,cBg); rrect(x+w/2-w*s*.35f,y+h/2-m*h*.1f-h*s*.3f,w*s*.7f,10*s,5*s,cAcc); ALPHA=1; py=y+h-4-m*h*.42f; }
  else if(gx==1){ float s=1-m*.34f; for(int i=-1;i<2;i+=2){ ALPHA=smooth((t-.55f)*5); rrect(x+w/2+i*w*.72f-w*.33f,y+h*.17f,w*.66f,h*.66f,12,card); ALPHA=1; } rrect(x+w*(1-s)/2,y+(h-h*s)*.5f,w*s,h*s,14,cBg); rrect(x+w/2-w*s*.35f,y+h/2-h*s*.3f,w*s*.7f,10*s,5*s,cAcc); py=y+h-4-m*h*.34f; }
  else if(gx==2){ rrect(x,y-h*.55f+m*h*.55f-20,w,h*.55f+20,16,cBg); for(int i=0;i<8;i++) disc(x+w*(.16f+(i&3)*.226f),y-h*.55f+m*h*.55f+h*(.2f+(i>>2)*.13f),w*.075f,i<2?cAcc:cSoft); py=y+4+m*h*.5f; }
  else if(gx==3){ ALPHA=m; rrect(x,y,w,h,0,cBg); rrect(x+w*.08f,y+h*.08f,w*.84f,h*.065f,h*.032f,card); for(int i=0;i<12;i++) disc(x+w*(.16f+(i&3)*.226f),y+h*(.25f+(i>>2)*.12f),w*.07f,ACOL[i%8]); ALPHA=1; py=y+h*.3f+m*h*.3f; }
  else { float ix=x+w*.27f,iy=y+h-219*k; float q=smooth((t-.4f)/.35f); px=ix+q*w*.32f; py=iy-q*h*.26f; disc(px,py-4*m,irad()*k*(1+.25f*m),0xffcf33); }
  unclip(c); ALPHA=f*.35f; disc(px,py,17,0xffffff); ALPHA=f*.9f; disc(px,py,9,0xffffff); ring(px,py,13,2,cAcc); ALPHA=1; { u32 fr=mix(cFg,cBg,.12f); float R=26*k; for(int q=0;q<4;q++){ float X=q&1?x+w:x,Y=q&2?y+h:y; Clip z=clip(q&1?X-R:X,q&2?Y-R:Y,R,R); ring(q&1?X-R:X+R,q&2?Y-R:Y+R,R+R*.35f,R*.7f,fr); unclip(z); } }
  float yy=y+h+44; if(gOk){ disc(180,yy-6,17,cAcc); check(180,yy-6,16,cOn); if(now-gT>750){ gOk=0; gx++; dirty=1; } } else { char b[40]={0}; cati(b,gx+1); cat(b,". "); cat(b,tr(T[gx])); utext(180,yy,20,1,cFg,1,b); tfit(180,yy+25,15,0,cSub,1,320,D[gx]); }
  if(!gOk&&In.down){ float d=In.sy-In.y,adx=fab(In.x-In.sx); static u32 st; if(fab(In.vy)>120) st=now; In.vy*=.8f; int ok=0; if(gx==0) ok=In.rel&&In.sy>H-130&&d>80; else if(gx==1) ok=In.sy>H-130&&d>80&&now-st>220&&!In.rel; else if(gx==2) ok=In.rel&&In.sy<140&&d<-70; else if(gx==3) ok=In.rel&&In.sy>140&&In.sy<H-130&&d<-60&&adx<120; else ok=!In.rel&&adx<14&&fab(d)<14&&now-In.t0>430; if(ok){ gOk=1; gT=now; tone(1,784,80); hal_vib(20); } }
  anim=1;
}
static void done(void){
  bubbles(); float k=clampf((1-stX)*1.2f,0,1),y=H*.36f; logo(180,y,1.1f*(.8f+.2f*k),k); char b[60]={0}; cat(b,tr("All set")); if(sv.name[0]){ cat(b,", "); cat(b,sv.name); } cat(b,"!"); ufit(180,y+112,32,1,0xffffff,1,320,b); tfit(180,y+140,16,0,0xffffff,1,320,"You can change all of this in Settings.");
  panel(40,H-104,280,58,29,0xffffff); tfit(180,H-68,18,1,glassOn?cFg:0x16181d,1,240,"Open DottiOS"); if(tap(40,H-104,280,58)){ setupOn=0; sv.setup=1; unlocked=1; lockA=1; page=pageT=0; changed(); layout_fix(); click(); } anim=1;
}
static void setup_draw(void){
  if(In.press&&fBuf&&In.sy>=kbTop()){ In.own=O_KB; kKey=-1; In.press=0; } ease(&stX,0,12);
  if(stp==ST_HELLO){ hello(); return; } rect(0,0,W,H,cBg); int o2=ion; if(pk.on) ion=0;
  if(stp==ST_DONE){ done(); ion=o2; return; }
  chev(34,52,8,-1,cFg); if(tap(8,24,60,56)) { step(-1); ion=o2; return; } for(int i=1;i<ST_DONE;i++) rrect(180-3.5f*15+(i-1)*15+3,48.5f,i==stp?13:7,7,3.5f,i<=stp?cAcc:mix(cSoft,cSub,.3f));
  float o=OX; OX+=stX*W*.55f*stDir; ALPHA=1-stX; static const char *T[9]={"","Language","Light or dark?","Pick a colour","Wallpaper","What’s your name?","Set a PIN","Try the gestures",""},*S_[9]={"","You can change it any time.","Auto turns dark in the evening.","It colours buttons, switches and more.","For your home and lock screen.","DottiOS will greet you with it.","4 digits to unlock. You can skip this.","Do each one right here on the screen.",""};
  tfit(24,114,31,1,cFg,0,312,T[stp]); tfit(24,140,15.5f,0,cSub,0,312,S_[stp]); float y=166; int go_=0;
  if(stp==ST_LANG){ static const char *G[3]={"Hello","Szia","Hallo"}; static const u32 C[3]={0x3a63f0,0x2bb673,0xffcf33}; for(int i=0;i<3;i++){ int on=sv.lang==i; if(on) rrect(17,y-3,326,86,29,cAcc); rrect(20,y,320,80,26,cCard); disc(62,y+40,24,C[i]); utext(62,y+45.5f,fmn(14.5f,14.5f),1,i==2?0x3a2c00:0xffffff,1,G[i]); utext(102,y+47,20,1,cFg,0,LNAME[i]); if(on){ disc(306,y+40,14,cAcc); check(306,y+40,13,cOn); } if(tap(20,y,320,80)){ sv.lang=i; theme(); seed_notes(); changed(); click(); } y+=94; } go_=nextb("Next"); }
  else if(stp==ST_MODE){ float k=clampf((H-440)/H,.16f,.44f); mini((W-W*k)/2,y,k,0); modes(H-262); go_=nextb("Next"); }
  else if(stp==ST_ACC){ sample(y+6); y+=126; accentrow(&y); if(row(&y,"Custom colour",0,-2)){ if(sv.accent<0) sv.accent=(int)accent_raw(); pick((u32*)&sv.accent,acc_cb); } go_=nextb("Next"); }
  else if(stp==ST_WALL){ float gh=2*(70*1.56f+30),k=clampf((H-y-gh-104)/H,.1f,.34f),mw=W*k; mini(180-mw-9,y,k,0); mini(189,y,k,1); y+=H*k+18; int old=sv.wallH; wallgrid(&y,0,4,70); if(sv.wallH!=old) sv.wallL=sv.wallH; go_=nextb("Next"); }
  else if(stp==ST_NAME){ rrect(20,y+4,320,68,26,cCard); disc(58,y+38,20,cAcc); if(sv.name[0]){ char b[6]; const char *q=sv.name; utf8(&q); int n=(int)(q-sv.name); memcpy(b,sv.name,n); b[n]=0; cap1(b); utext(58,y+45,19,1,cOn,1,b); } else sym(Y_PERSON,58,y+38,.6f,cOn,cOn,cAcc); Clip c=clip(90,y,240,76); float e=90; if(sv.name[0]) e=utext(92,y+45,20,1,cFg,0,sv.name); else if(fBuf!=sv.name) text(92,y+45,20,1,cSub,0,"Your name"); if(fBuf==sv.name){ anim=1; if(((now-fT0)/530)%2==0) rect(e+2,y+25,2.4f,26,cAcc); } unclip(c); if(tap(20,y,320,76)||(!sv.name[0]&&!fBuf&&stX<.3f&&!gx)){ focus(sv.name,27,1); gx=1; }
    if(sv.name[0]){ char b[60]={0}; greet(b); ufit(180,y+112,19,1,cFg,1,320,b); } float by=fmn(H-80,kbTop()-64); go_=button(24,by,312,52,sv.name[0]?"Next":"Skip",sv.name[0]!=0); }
  else if(stp==ST_PIN){ tfit(180,y+8,16,1,cAcc,1,300,sPinSt==2?"PIN is set":sPinSt?"Repeat the PIN":"Choose 4 digits"); if(sPinSt==2){ disc(180,H*.42f,48,cAcc); check(180,H*.42f,44,cOn); go_=nextb("Next"); } else { pinpad(y+34,cFg,cCard,cAcc,4); if(pinN==4){ if(!sPinSt){ memcpy(sPin,pinB,8); sPinSt=1; } else if(seq(sPin,pinB)){ sv.pins=rnd(); sv.pinh=pinhash(pinB); sv.pinlen=4; sPinSt=2; tone(1,784,60); changed(); } else { sPinSt=0; pinShake=1; hal_vib(60); } pinN=0; pinB[0]=0; } if(button(110,H-66,140,44,"Skip",0)){ go_=1; } } }
  else if(stp==ST_GEST){ gesture(156); if(gx>4) go_=nextb("Next"); else if(In.tap&&inside(In.sx,In.sy,120,H-58,120,50)){ In.tap=0; go_=1; } if(gx<=4) text(180,H-28,15,1,cSub,1,"Skip"); }
  OX=o; ALPHA=1; if(go_) step(1); if(kbA>0||fBuf) keyboard(); ion=o2; picker(); statusbar(cFg);
}
static int stp0(void){ return stp==ST_HELLO||stp==ST_DONE; }
