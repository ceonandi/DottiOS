/* The control centre: tiles of several sizes that can be moved, resized, added and taken away. And the notification centre: the lock screen's picture, the clock and the notifications, grouped by app. Part of shell.c. */
enum { CT_WIFI=20, CT_BT, CT_DATA, CT_SAVER, CT_CALLS, CT_BRI=30, CT_VOL, CT_MUSIC, CTN };
static int qsM;                                                       /* 0 control centre, 1 notifications */
static int ccE,ccAdd,ccDrag=-1; static float ccDx,ccDy; static Scr ccS;
static const char *ctname(int t){ static const char *N[13]={"Wi-Fi","Bluetooth","Mobile data","Battery saver","No disturbance","","","","","","Brightness","Volume","Music"}; return t<NQT?QTN[t]:t>=20&&t<CTN?N[t-20]:""; }
static int ct_ok(int t){ if(t<NQT) return qt_ok(t); if(t>=CT_WIFI&&t<=CT_CALLS) return !!(caps&CAP_PHONE); if(t==CT_VOL) return !!(caps&CAP_PHONE); if(t==CT_MUSIC) return hasapp(A_MUSIC); return t==CT_BRI; }
/* sizes: 0 small, 1 wide, 2 large, 3 tall, 4 full width */
static const u8 CW_[5]={1,2,2,1,4},CH_[5]={1,1,2,2,1};
static int ct_next(int t,int s){ if(t==CT_BRI||t==CT_VOL) return s==3?4:3; if(t==CT_MUSIC) return s==2?4:s==4?1:2; return s==0?1:s==1?2:0; }
static void cc_init(void){ if(sv.x.y.ccn) return; static const u8 P[][2]={{CT_MUSIC,2},{CT_WIFI,0},{CT_BT,0},{CT_DATA,0},{4,0},{3,1},{CT_BRI,3},{CT_VOL,3},{0,1},{1,0},{2,0},{CT_SAVER,0},{CT_CALLS,0},{9,0},{11,0},{10,0},{6,0},{5,0},{7,0}},Q[][2]={{CT_BRI,3},{3,1},{0,0},{1,0},{2,0},{9,0},{5,0},{8,0},{10,0},{11,0},{6,0},{7,0},{CT_MUSIC,2}}; int n=0; const u8 (*p)[2]=caps&CAP_PHONE?P:Q; int m=caps&CAP_PHONE?sizeof P/2:sizeof Q/2; for(int i=0;i<m&&n<24;i++) if(ct_ok(p[i][0])){ sv.x.y.cct[n]=p[i][0]+1; sv.x.y.ccs[n]=p[i][1]; n++; } sv.x.y.ccn=n; }
static struct { signed char x,y; } ccP[24]; static int ccRows;
static void cc_place(void){ u8 g[40][4]; memset(g,0,sizeof g); ccRows=0; for(int i=0;i<sv.x.y.ccn;i++){ int w=CW_[sv.x.y.ccs[i]%5],h=CH_[sv.x.y.ccs[i]%5],ok=0; for(int y=0;y<38&&!ok;y++) for(int x=0;x+w<=4&&!ok;x++){ int f=1; for(int b=0;b<h;b++) for(int a=0;a<w;a++) f&=!g[y+b][x+a]; if(f){ for(int b=0;b<h;b++) for(int a=0;a<w;a++) g[y+b][x+a]=1; ccP[i].x=x; ccP[i].y=y; if(y+h>ccRows) ccRows=y+h; ok=1; } } } }
static void cc_del(int i){ for(;i<sv.x.y.ccn-1;i++){ sv.x.y.cct[i]=sv.x.y.cct[i+1]; sv.x.y.ccs[i]=sv.x.y.ccs[i+1]; } sv.x.y.ccn--; changed(); }
static int ct_on(int t){ if(t==0) return sv.dark; if(t==1) return sv.sound; if(t==2) return warmNow(); if(t==3) return quietNow(); if(t==4) return torch;
#ifdef PHONEAPP
  if(t==CT_WIFI) return xst[XS_WIFI]>0; if(t==CT_BT) return xst[XS_BT]>0; if(t==CT_DATA) return xst[XS_DATA]>0; if(t==CT_SAVER) return xst[XS_SAVER]>0; if(t==CT_CALLS) return xst[XS_DND]>0;
#endif
  return 0; }
static int ct_sw(int t){ return t<5||(t>=CT_WIFI&&t<=CT_CALLS); }
/* returns 1 when the panel has to stop drawing */
static int ct_tap(int t,Box f){ click(); if(t==0){ sv.mode=sv.dark?0:1; theme(); wallDirty=1; changed(); } else if(t==1){ sv.sound=!sv.sound; changed(); } else if(t==2){ sv.warm=!sv.warm; changed(); } else if(t==3){ sv.quiet=!sv.quiet; changed(); } else if(t==4){ torch=!torch; hal_torch(torch); }
  else if(t==8){ qsT=0; if(!unlocked) return 1; if(app>=0) close_app(); dwT=1; qry[0]=0; dwS.y=0; focus(qry,38,1); } else if(t==5||t==11||t==10||t==CT_MUSIC){ qsT=0; if(!unlocked) return 1; if(t==5) go(P_MAIN); if(t==11) ckTab=2; if(t==10&&sv.nn<NOTES){ if(app==A_NOTES) kill_app(A_NOTES); for(int k=sv.nn;k>0;k--) memcpy(sv.note[k],sv.note[k-1],NLEN); sv.nn++; memset(sv.note[0],0,NLEN); nOpen=0; nE.y=0; changed(); } open_app(t==5?A_SET:t==11?A_CLOCK:t==10?A_NOTES:A_MUSIC,f); return 1; }
  else if(t==6){ lock_now(); return 1; } else if(t==7){ qsT=0; pmT=1; } else if(t==9){ qsT=0; shot=1; }
#ifdef PHONEAPP
  else if(t>=CT_WIFI&&t<=CT_CALLS){ static const u8 M[5]={0,1,2,4,5}; static const u8 X[5]={XS_WIFI,XS_BT,XS_DATA,XS_SAVER,XS_DND}; h_java(221,M[t-CT_WIFI],xst[X[t-CT_WIFI]],""); if(t!=CT_CALLS) qsT=0; }
#endif
  return 0; }
static void cc_back(float al){ float a=ALPHA; ALPHA=a*al; blit(&walB,0,0,W,H,0); ALPHA=a*al*(sv.dark?.50f:.30f); rect(0,0,W,H,0x10131c); ALPHA=a; }
/* brightness: on a phone Android's own, in the browser the picture is made darker */
static float bri_get(void){
#ifdef PHONEAPP
  return clampf((xst[XS_BRI]%1000)/100.f,0,1);
#endif
  return clampf((sv.bright-.25f)/.75f,0,1); }
static void bri_set(float v,int end){ dirty=1;
#ifdef PHONEAPP
  int q=(int)(v*100+.5f),all=xst[XS_BRI]/1000*1000; if(q<1) q=1; if(q!=xst[XS_BRI]%1000||end){ xst[XS_BRI]=all+q; h_java(293,q,end,""); } return;
#endif
  (void)end; sv.bright=.25f+.75f*v; changed(); }
static int bri_all(void){
#ifdef PHONEAPP
  return xst[XS_BRI]>=1000;
#endif
  return 1; }
static void bri_ask(void){
#ifdef PHONEAPP
  h_java(294,0,0,"");
#endif
}
static float cc_level(int t){ if(t==CT_BRI) return bri_get();
#ifdef PHONEAPP
  return clampf(xst[XS_VOL]/100.f,0,1);
#endif
  return 0; }
static void cc_setlevel(int t,float v,int end){ if(t==CT_BRI) bri_set(v,end);
#ifdef PHONEAPP
  else { int q=(int)(v*100+.5f); static int l_=-1; if(q!=l_||end){ l_=q; xst[XS_VOL]=q; h_java(290,q,0,""); } }
#endif
  dirty=1; }
/* one tile */
static void ct_draw(int t,int s,float x,float y,float w,float h,int press_){
  float r=38; int on=ct_on(t); u32 gl=sv.dark?0x3a3d46:0xe9ebf1,bg=on?0xffffff:0x2a2d36,ac=t==2?0xff9f2e:t==3||t==CT_CALLS?0x7a6bff:t==CT_WIFI||t==CT_BT?0x2f7bff:t==CT_DATA?0x2fbf58:t==4?0x2f7bff:t==1?0xe5404f:t==CT_SAVER?0xf5a800:0x2f6bff; (void)gl; if(press_){ x+=w*.02f; y+=h*.02f; w*=.96f; h*=.96f; }
  if(t==CT_BRI||t==CT_VOL){ float v=cc_level(t); pane_x(x,y,w,h,r,0xffffff,0x2a2d36); Clip c=clip(x,h>w?y+h*(1-v):y,h>w?w:w*v,h>w?h*v+.5f:h); rrect(x,y,w,h,r,0xffffff); unclip(c); float ix=h>w?x+w/2:x+34,iy=h>w?y+h-32:y+h/2; int over=h>w?v*h>34:v*w>36; u32 ic=over?0x3a3f4a:0xffffff; if(t==CT_BRI) sym(Y_SUN,ix,iy,.72f,ic,ic,0xffffff); else { rrect(ix-10,iy-4,6,8,1.5f,ic); float p[6]={ix-7,iy,ix+1,iy-9,ix+1,iy+9}; poly(p,3,ic); for(int k=0;k<2;k++) if(v>k*.5f){ Clip z=clip(ix+3,iy-12,12,24); ring(ix-1,iy,7.5f+k*4.6f,2.2f,ic); unclip(z); } } return; }
  if(t==CT_MUSIC){ pane_x(x,y,w,h,r,0xffffff,0x2a2d36); u32 f=0xffffff; int big=h>100; const char *ti=md.node&&!md.vid?(md.ti[0]?md.ti:dk.nd[md.node].name):tr("Not playing"); if(w>100||big) ufit(x+(big?18:20),y+(big?36:h/2+5),big?16:14.5f,1,f,0,w-(big?34:w>200?150:70),ti); if(big&&md.node&&md.ar[0]) ufit(x+18,y+56,13.5f,0,0xc9ccd6,0,w-34,md.ar); float cy=big?y+h-38:y+h/2,cx=big?x+w/2:x+w-(w>200?74:34); int pl=md.node&&!md.vid&&md.st==2; u32 k=md.node&&!md.vid?f:0x9ba0ac; if(pl){ rrect(cx-8,cy-10,5.4f,20,2,k); rrect(cx+2.6f,cy-10,5.4f,20,2,k); } else { float p[6]={cx-7,cy-11,cx-7,cy+11,cx+11,cy}; poly(p,3,k); } if(big||w>200) for(int q=-1;q<2;q+=2){ float X=cx+q*46; for(int z=0;z<2;z++){ float p[6]={X+q*(z*9-9),cy-7.5f,X+q*(z*9-9),cy+7.5f,X+q*(z*9),cy}; poly(p,3,k); } } return; }
  if(on) rrect(x,y,w,h,r,bg); else pane_x(x,y,w,h,r,0xffffff,bg); float ix=x+38,iy=y+38; if(s==0){ ix=x+w/2; iy=y+h/2; } if(s&&on) disc(ix,iy,25,ac); else if(s){ float a=ALPHA; ALPHA=a*.16f; disc(ix,iy,25,0xffffff); ALPHA=a; } qt_sym(t,ix,iy,s?27:32,on?(s?0xffffff:ac):0xffffff,on?(s?ac:bg):bg);
  u32 f=on?0x14161b:0xffffff,g=on?0x666b77:0xc9ccd6; const char *nm=ctname(t); if(s==1){ tfit(x+70,y+(ct_sw(t)?34:43),14.5f,1,f,0,w-82,nm); if(ct_sw(t)) tfit(x+70,y+53,13,0,g,0,w-82,on?"On":"Off"); } else if(s>1){ tfit(x+20,y+h-(ct_sw(t)?40:24),16,1,f,0,w-36,nm); if(ct_sw(t)) tfit(x+20,y+h-20,13.5f,0,g,0,w-36,on?"On":"Off"); } else say_(x,y,w,h,tr(nm));
}
static void cc_add(void){ float y0=H*.30f; panel(8,y0,344,H-y0+30,34,cCard); tfit(28,y0+38,19,1,cFg,0,230,"Add a control"); if(button(262,y0+14,76,36,"Done",1)){ ccAdd=0; return; } static Scr s; static float ch=0; Clip c=clip(8,y0+58,344,H-y0-58); scroll(&s,8,y0+58,344,H-y0-58,ch); float o=OY; OY-=s.y; int n=0; for(int t=0;t<CTN;t++){ if(!ct_ok(t)||!ctname(t)[0]) continue; int have=0; for(int i=0;i<sv.x.y.ccn;i++) have|=sv.x.y.cct[i]==t+1; if(have) continue; float x=63+(n%3)*117,y=y0+100+(n/3)*104; n++; chip(x,y,27,0x5b6475); if(t==CT_MUSIC) sym(Y_MUSIC,x,y,.78f,0xffffff,0xffffff,0x5b6475); else if(t==CT_BRI||t==CT_VOL) sym(Y_SUN,x,y,.78f,0xffffff,0xffffff,0x5b6475); else qt_sym(t,x,y,29,0xffffff,0x5b6475); tfit(x,y+47,13,0,cFg,1,108,ctname(t)); if(tap(x-56,y-36,112,96)&&sv.x.y.ccn<24){ int i=sv.x.y.ccn++; sv.x.y.cct[i]=t+1; sv.x.y.ccs[i]=t==CT_BRI||t==CT_VOL?3:t==CT_MUSIC?2:0; changed(); click(); } } if(!n) tfit(180,y0+120,15,0,cSub,1,300,"Every control is already there"); ch=60+((n+2)/3)*104; OY=o; unclip(c); if(ion&&In.tap&&In.sy<y0){ ccAdd=0; In.tap=0; } }
static void cc_draw(void){
  cc_init(); cc_place(); float a=ALPHA,q=clampf(qs,0,1); cc_back(q); ALPHA=a*smooth(q*1.5f-.2f); float o=OY,ox=OX; OY-=(1-q)*36; int o2=ion; if(ccAdd) ion=0;
  if(ccE){ if(button(W-96,42,80,38,"Done",1)){ ccE=0; ccAdd=0; } if(button(16,42,118,38,"Add",0)) ccAdd=1; } else { char b[40]; Date d=civil(lt/86400); dstr(b,d,2); utext(26,68,17,1,0xffffff,0,b); ring(W-34,62,15,1.6f,0xffffff); line(W-39,67,W-29,57,3.4f,0xffffff); say_(W-54,42,40,40,tr("Edit")); if(tap(W-60,38,56,46)){ ccE=1; click(); } }
  float top=92,pit=82,sz=74; Clip c=clip(0,top-6,W,H-top-14); float th=ccRows*pit+30; int up=ion&&In.down&&!In.own&&In.moved&&In.y<In.sy&&fab(In.y-In.sy)>fab(In.x-In.sx); if(up&&!ccE&&(In.sy>H-50||th<=H-top-20)) In.own=O_QS; if(ccDrag<0&&th>H-top-20) scroll(&ccS,0,top,W,H-top-20,th); float oy=OY; OY-=ccS.y; static int grab=-1; static u32 movT;
  for(int i=0;i<sv.x.y.ccn;i++){ int t=sv.x.y.cct[i]-1,s=sv.x.y.ccs[i]%5; if(!ct_ok(t)) continue; float w=CW_[s]*pit-8,h=CH_[s]*pit-8,x=20+ccP[i].x*pit,y=top+ccP[i].y*pit; (void)sz; if(ccE&&!sv.x.rm&&ccDrag!=i){ x+=fsin(now*.011f+i*1.7f)*.8f; y+=fcos(now*.013f+i)*.6f; anim=1; } if(ccDrag==i){ continue; }
    int sl=t==CT_BRI||t==CT_VOL;
    if(!ccE&&sl){ if(ion&&press(x,y,w,h)){ grab=t; In.own=O_SLIDER; In.press=0; } if(grab==t&&ion&&In.own==O_SLIDER){ float v=h>w?clampf((y+h-8-(In.y-OY))/(h-16),0,1):clampf((In.x-OX-x-8)/(w-16),0,1); cc_setlevel(t,v,In.rel); if(In.rel) grab=-1; } }
    ct_draw(t,s,x,y,w,h,!ccE&&!sl&&held(x,y,w,h));
    if(ccE){ disc(x+8,y+8,12,0xe9ebf1); line(x+3,y+8,x+13,y+8,2.6f,0x14161b); disc(x+w-8,y+h-8,12,0xffffff); line(x+w-12,y+h-4,x+w-4,y+h-12,2.2f,0x14161b); if(tap(x-8,y-8,34,34)){ cc_del(i); click(); break; } if(tap(x+w-28,y+h-28,38,38)){ sv.x.y.ccs[i]=ct_next(t,s); changed(); click(); break; } if(ion&&In.down&&In.moved&&!In.own&&inside(In.sx,In.sy,x,y,w,h)){ ccDrag=i; In.own=O_DRAG; ccDx=In.sx-x; ccDy=In.sy-OY-y; movT=now; hal_vib(12); } continue; }
    if(hold(x,y,w,h,480)&&!sl){ ccE=1; hal_vib(18); In.own=O_CARD; break; }
    if(t==CT_MUSIC&&md.node&&!md.vid){ int big=h>100; float cy=big?y+h-38:y+h/2,cx=big?x+w/2:x+w-(w>200?74:34); if(tap(cx-22,cy-26,44,52)){ md_tog(); click(); break; } if((big||w>200)&&tap(cx-70,cy-26,46,52)){ md_step(-1); click(); break; } if((big||w>200)&&tap(cx+24,cy-26,46,52)){ md_step(1); click(); break; } }
    if(s==0||s==3) a_label(x,y,w,h,ctname(t)); if(!sl&&tap(x,y,w,h)&&ct_tap(t,(Box){x,y-ccS.y,w,h})){ OY=o; OX=ox; unclip(c); ALPHA=a; ion=o2; return; } }
  if(ccDrag>=0){ anim=1; int i=ccDrag,t=sv.x.y.cct[i]-1,s=sv.x.y.ccs[i]%5; float w=CW_[s]*pit-8,h=CH_[s]*pit-8,X=In.x-ccDx,Y=In.y-OY-ccDy; if(now-movT>140) for(int k=0;k<sv.x.y.ccn;k++) if(k!=i){ int z=sv.x.y.ccs[k]%5; if(inside(In.x,In.y,20+ccP[k].x*pit,top+ccP[k].y*pit,CW_[z]*pit-8,CH_[z]*pit-8)){ u8 T_=sv.x.y.cct[i],S_=sv.x.y.ccs[i]; int d=k>i?1:-1; for(int j=i;j!=k;j+=d){ sv.x.y.cct[j]=sv.x.y.cct[j+d]; sv.x.y.ccs[j]=sv.x.y.ccs[j+d]; } sv.x.y.cct[k]=T_; sv.x.y.ccs[k]=S_; ccDrag=k; movT=now; hal_vib(6); changed(); break; } } ct_draw(t,s,X,Y,w,h,0); if(!In.down||In.rel) ccDrag=-1; }
  OY=oy; unclip(c); ion=o2; if(ccAdd) cc_add(); OY=o; OX=ox; ALPHA=a;
  if(ion&&In.tap&&!ccE){ qsT=0; In.tap=0; dirty=1; } if(ion&&In.rel&&In.moved&&!ccE&&!In.own&&In.x-In.sx>70&&fab(In.y-In.sy)<50){ qsM=1; dirty=1; }
}

/* ---------- notification centre and the cards of the lock screen ---------- */
static int grpX=-1000;                                                 /* the app whose cards are spread out */
/* the groups: */      /* k 0 DottiOS's own, 1 Android's */
static int nt_key(int k,int i){
#ifdef PHONEAPP
  if(k) return xn[i].app>=XB?xn[i].app:-2-(int)(xhash(xn[i].ap)%100000);
#endif
  return nts[i].app; }
static void nt_groups(int lk){ ngc=0; int kn=1;
#ifdef PHONEAPP
  kn=2;
#endif
  for(int k=0;k<kn;k++){ int m=nnt;
#ifdef PHONEAPP
    if(k) m=nxn;
#endif
    for(int i=0;i<m&&ngc<60;i++){ int key=nt_key(k,i),at=-1; if(!sv.x.y.grp) for(int q=0;q<ngc;q++) if(gcL[q].k==k&&gcL[q].key==key&&gcL[q].n>0) at=q; if(at>=0){ if(grpX==key&&!lk){ for(int q=ngc;q>at+1;q--) gcL[q]=gcL[q-1]; int e=at+1; while(e<ngc&&gcL[e+1].n==0&&e+1<=ngc&&gcL[e].key==key&&gcL[e].n==0) e++; gcL[at+1]=(Gc){k,i,0,key}; ngc++; (void)e; } gcL[at].n++; } else gcL[ngc++]=(Gc){k,i,1,key}; } } }
static int nt_priv(void){ return !unlocked&&sv.pinlen&&!sv.x.y.pv; }
static char xrB[300]; static int xrId;
static float gch(Gc *g){
#ifdef PHONEAPP
  if(g->k&&xrId==xn[g->i].id) return 126;
#endif
  return 70; }
/* draws one card. 0 nothing, 1 opened, 2 thrown away, 3 something else was done and the list has to be drawn again */
static int nt_card(Gc *g,float x0,float y,float w){ int i=g->i; const char *who,*a,*b=""; float *dx; int *gone,t,ap,clr=1,rep=0; float h=gch(g);
  if(g->k==0){ Nt *n=nts+i; ap=n->app; who=ap>=0?aname(ap):"DottiOS"; a=n->a; b=n->b; dx=&n->dx; gone=&n->gone; t=n->t; }
#ifdef PHONEAPP
  else { Xn *n=xn+i; ap=n->app; who=ap>=XB?aname(ap):n->ap; a=n->a; b=n->b; dx=&n->dx; gone=&n->gone; t=n->t; clr=n->fl&1; rep=n->fl&2&&unlocked; }
#endif
  static int drag=-1; int id=g->k*1000+i; if(ion&&clr&&In.down&&!In.own&&In.moved&&fab(In.x-In.sx)>fab(In.y-In.sy)&&inside(In.sx,In.sy,x0,y,w,h)){ In.own=O_CARD; drag=id; }
  if(ion&&In.own==O_CARD&&drag==id){ *dx=In.x-In.sx; if(In.rel){ drag=-1; if(fab(*dx)>90||fab(In.vx)>500) *gone=*dx>0?1:-1; } } else if(*gone){ *dx+=*gone*1600*fdt; anim=1; if(fab(*dx)>W){
      int key=g->key; int all=g->n>1&&grpX!=key; if(g->k==0){ for(int q=nnt-1;q>=0;q--) if(q==i||(all&&nts[q].app==key)) ntdel(q); }
#ifdef PHONEAPP
      else for(int q=nxn-1;q>=0;q--) if(q==i||(all&&nt_key(1,q)==key&&xn[q].fl&1)){ h_java(222,xn[q].id,0,""); for(int z=q;z<nxn-1;z++) xn[z]=xn[z+1]; nxn--; }
#endif
      dirty=1; return 2; } } else ease(dx,0,16);
  float al=ALPHA; ALPHA=al*(1-fmn(1,fab(*dx)/W)); float x=x0+*dx; int stack=g->n>1&&grpX!=g->key; if(stack) for(int q=g->n>2?2:1;q>0;q--){ float k=ALPHA; ALPHA=k*(q==2?.35f:.6f); rrect(x+q*9,y+10+q*6,w-q*18,h-10,24,cCard); ALPHA=k; }
  panel(x,y,w,h,26,cCard); if(ap>=0) icon(ap,x+33,y+35,18); else { chip(x+33,y+35,18,0x5b6475); sym(Y_DOTS,x+33,y+35,.55f,0xffffff,0xffffff,0x5b6475); } char tm[20]; ago(tm,t); int pv=nt_priv(); u32 s1=glassOn?mix(cSub,cFg,.35f):cSub;
  utext(x+w-18,y+27,12.5f,0,s1,2,tm); float tw=utextw(12.5f,0,tm),rw=rep&&!stack&&xrId==0?66:0; char nb[60]={0}; if(pv){ cati(nb,g->n); cat(nb," "); cat(nb,tr(g->n>1?"new notifications":"new notification")); ufit(x+62,y+29,15,1,cFg,0,w-90-tw,who); ufit(x+62,y+49,14,0,cFg,0,w-82,nb); } else { int only=!b[0]&&a[0]; ufit(x+62,y+27,15,1,cFg,0,w-90-tw,a[0]&&!only?a:who); if(only) b=a; char l2[200]={0}; if(!only&&(!b[0]||g->n>1)){ cat(l2,who); if(b[0]) cat(l2,": "); } int ln=slen(l2); { int z=0; while(b[z]&&ln+z<198) { l2[ln+z]=b[z]; z++; } l2[ln+z]=0; } if(stack){ cat(nb,"+"); cati(nb,g->n-1); } float nw=nb[0]?utextw(12.5f,1,nb)+14:0; float aw_=w-82-nw-rw; if(two(l2,14,aw_)&&!stack&&g->n<2){ Clip c=clip(x+62,y+31,aw_+2,37); flow(l2,x+62,y+32,aw_,13,16.5f,0,cFg,-1,0,0,0,0); unclip(c); } else ufit(x+62,y+50,14,0,cFg,0,aw_,l2); if(nb[0]) utext(x+w-18-rw,y+50,12.5f,1,s1,2,nb); } ALPHA=al;
#ifdef PHONEAPP
  if(g->k){ Xn *n=xn+i; if(rep&&xrId!=n->id&&!stack&&button(x+w-78,y+34,64,28,"Reply",0)){ xrId=n->id; memset(xrB,0,300); focus(xrB,299,1); autoshift(); return 3; }
    if(xrId==n->id){ rrect(x+14,y+76,w-100,40,20,cSoft); Clip c=clip(x+24,y+76,w-120,40); float q=utextw(15,0,xrB),e=utext(x+28-fmx(0,q-(w-130)),y+101,15,0,cFg,0,xrB); if(((now-fT0)/530)%2==0) rect(e+1,y+86,2,20,cAcc); unclip(c); anim=1; if(tap(x+14,y+76,w-100,40)) focus(xrB,299,1); int go_=button(x+w-78,y+78,64,36,"Send",1)||fDoneKey; fDoneKey=0; if(go_){ if(xrB[0]) h_java(223,n->id,0,xrB); xrId=0; blur(); return 3; } } }
#endif
  if(tap(x,y,w,70)){ if(stack&&unlocked){ grpX=g->key; click(); return 3; } return 1; } return 0; }
static void nt_open(Gc *g,Box f){ 
#ifdef PHONEAPP
  if(g->k){ h_java(224,xn[g->i].id,0,""); qsT=0; return; }
#endif
  (void)f; ntopen(g->i); }
static void nc_draw(void){
  float a=ALPHA,q=clampf(qs,0,1),o=OY; OY=o-(1-q)*H; blit(&wal[1],0,0,W,H,0); if(sv.dark){ ALPHA=a*.25f; rect(0,0,W,H,0); ALPHA=a; } static Scr ns; static float th; u32 on=won(1); Clip c=clip(0,0,W,H); int bot=(int)(H-20-(xrId&&kbA>0?KBH+40:0)); if(ion&&In.down&&!In.own&&In.moved&&In.y<In.sy&&fab(In.y-In.sy)>fab(In.x-In.sx)&&!xrId&&(In.sy>H-50||th<=bot)) In.own=O_QS; if(th>bot||xrId) scroll(&ns,0,0,W,bot,th); else ease(&ns.y,0,16); float oy=OY; OY-=ns.y;
  char b[48]; Date d=civil(lt/86400); dstr(b,d,2); utext(180,84,18,1,on,1,b); clockstr(b,lt%86400); utext(180,166,92,1,on,1,b); float y=196; nt_groups(0);
#ifdef PHONEAPP
  if(!xst[XS_NLS]&&unlocked){ const char *u=tr("See and answer the notifications of all your apps here."); float h=20+lines(u,14.5f,288)*21*(FS>1?FS:1); panel(16,y,328,h+50,26,cCard); flow(u,36,y+12,288,14.5f,21,0,cFg,-1,0,0,0,0); if(button(36,y+h,288,38,"Turn on",1)){ h_java(203,3,0,""); goto out; } y+=h+62; }
#endif
  if(ngc){ text(24,y+22,18,1,on,0,"Notifications"); if(button(W-106,y,90,32,"Clear",0)){ nnt=0;
#ifdef PHONEAPP
      for(int i=0;i<nxn;i++) if(!(xn[i].fl&1)) xst[11]=0; h_java(220,0,0,"");
#endif
      goto out; } y+=44; } else text(180,y+50,16,0,on,1,"No notifications");
  for(int i=0;i<ngc;i++){ Gc *g=gcL+i; if(g->n>1&&grpX==g->key){ ufit(24,y+18,15,1,on,0,190,g->key>=0?aname(g->key):"Android"); if(button(W-130,y-2,114,30,"Show less",0)){ grpX=-1000; goto out; } y+=36; } float h=gch(g); int r=y-ns.y>-90&&y-ns.y<H+20?nt_card(g,16,y,328):0; if(r==1){ OY=o; unclip(c); ALPHA=a; nt_open(g,(Box){16,y-ns.y,328,h}); return; } if(r) goto out; y+=h+12+(g->n>1&&grpX!=g->key?g->n>2?10:5:0); }
  out: th=y+40+(xrId?KBH:0); OY=oy; unclip(c); rrect(128,H-12,104,4.6f,2.3f,on); OY=o; ALPHA=a; if(xrId&&(kbA>0||fBuf)) keyboard(); if(ion&&In.tap&&!xrId){ qsT=0; In.tap=0; dirty=1; }
  if(ion&&In.rel&&In.moved&&!In.own&&In.sx-In.x>70&&fab(In.y-In.sy)<50){ qsM=0; dirty=1; }
}
