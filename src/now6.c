/* What is going on right now, on the lock screen (music, timer, stopwatch), and the edge panel with the apps used most. Part of shell.c. */
static int nowk(void){ return md.node&&!md.vid&&md.st>=2&&md.st<4?1:tmRun?2:swRun?3:0; } static float nowh(void){ return nowk()?68:0; }
/* returns 1 when it was tapped */
static int nowbar(void){ int k=nowk(); if(!k) return 0; float x=56,y=H-166,w=248,h=48; char b[40]={0}; panel(x,y,w,h,24,cCard); int id=k==1?A_MUSIC:A_CLOCK; icon(id,x+26,y+24,16);
  if(k==1){ ufit(x+52,y+22,14,1,cFg,0,150,md.ti[0]?md.ti:dk.nd[md.node].name); tfit(x+52,y+38,12,0,cSub,0,150,md.st==2?"Playing":"Paused"); float cx=x+w-30,cy=y+24; if(md.st==2){ rrect(cx-6,cy-8,4.4f,16,1.6f,cFg); rrect(cx+1.6f,cy-8,4.4f,16,1.6f,cFg); } else { float p[6]={cx-5,cy-8,cx-5,cy+8,cx+8,cy}; poly(p,3,cFg); } if(tap(x+w-58,y,58,h)){ md_tog(); click(); return 0; } }
  else { u32 e=k==2?(u32)((int)(tmEnd-now)>0?tmEnd-now+999:0):swAcc+(now-swT0); mmss(b,e/1000); tfit(x+52,y+29,15,1,cFg,0,110,k==2?"Timer":"Stopwatch"); utext(x+w-18,y+31,19,1,cFg,2,b); anim=1; }
  return tap(x,y,w,h); }
static float epA; static int epT;
static void edge_draw(void){ if(!sv.x.y.p[1]) return; float hy=H*.34f; if(unlocked&&!epT&&epA<.02f&&qs<=0&&app!=A_CAM&&app!=A_VIDEO){ float a=ALPHA; ALPHA=.55f; rrect(W-5,hy,3.4f,84,1.7f,mix(cFg,cBg,.35f)); ALPHA=a; }
  if(In.own==O_EDGE){ epA=clampf((In.sx-In.x)/90,0,1); if(In.rel) epT=epA>.35f||In.vx<-250; } else ease(&epA,epT,18); if(epA<=.01f) return; float a=ALPHA; ALPHA=a*.25f*epA; rect(0,0,W,H,0); ALPHA=a; int L[NAPP+XN],n=0; for(int i=0;i<NAPPS;i++) if(showapp(i)) L[n++]=i; for(int i=XB;i<XB+XN;i++) if(showapp(i)) L[n++]=i; bycount(L,n); if(n>8) n=8;
  float h=n*62+22,x=W-76*epA,y=(H-h)/2; panel(x,y,68,h,30,cBg); for(int i=0;i<n;i++){ float cy=y+42+i*62; icon(L[i],x+34,cy,held(x,cy-31,68,62)?23:25); say_(x+9,cy-25,50,50,aname(L[i])); if(tap(x,cy-31,68,62)){ epT=0; click(); int id=L[i]; if(app<0) open_app(id,(Box){x+9,cy-25,50,50}); else if(app!=id) switch_app(id); return; } } if(ion&&In.tap){ In.tap=0; epT=0; } }
