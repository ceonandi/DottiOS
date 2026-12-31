/* Notifications of all Android apps and the phone's own switches, in the panel at the top. Used by shell.c, Android app only. */
#define XNN (nxn||!xst[XS_NLS])
#define XNH (nxn*80+(xst[XS_NLS]?0:120)+(xrId?KBH+120:0))
#define QSH 534
static int xrId; static char xrB[300];
#define XCLEAR for(int i=0;i<nxn;i++) if(!(xn[i].fl&1)) xst[11]=0; h_java(220,0,0,"");
/* returns 1 when the panel has to stop drawing */
static int xcards(float y){
  if(!xst[XS_NLS]){ rrect(16,y,328,108,24,cCard); flow(tr("See and answer the notifications of all your apps here."),36,y+10,288,14.5f,21,0,cFg,-1,0,0,0,0); if(button(36,y+60,288,38,"Turn on",1)){ h_java(203,3,0,""); return 1; } y+=120; }
  for(int i=0;i<nxn;i++){ Xn *n=xn+i; float x=16,w=328,h=72,x0=x; static int drag=-1; if(xrId==n->id) h=126;
    if(ion&&n->fl&1&&In.down&&!In.own&&In.moved&&fab(In.x-In.sx)>fab(In.y-In.sy)&&inside(In.sx,In.sy,x,y,w,h)){ In.own=O_CARD; drag=n->id; }
    if(ion&&In.own==O_CARD&&drag==n->id){ n->dx=In.x-In.sx; if(In.rel){ drag=-1; if(fab(n->dx)>90||fab(In.vx)>500) n->gone=n->dx>0?1:-1; } } else if(n->gone){ n->dx+=n->gone*1600*fdt; anim=1; if(fab(n->dx)>W){ h_java(222,n->id,0,""); for(int k=i;k<nxn-1;k++) xn[k]=xn[k+1]; nxn--; dirty=1; return 0; } } else ease(&n->dx,0,16);
    float a=ALPHA; ALPHA*=1-fmn(1,fab(n->dx)/W); x=x0+n->dx; rrect(x,y,w,h,24,held(x,y,w,72)?mix(cCard,cFg,.07f):cCard); if(n->app>=XB) icon(n->app,x+34,y+36,18); else { disc(x+34,y+36,18,cAcc); disc(x+34,y+36,6,cOn); }
    char b[16]; ago(b,n->t); utext(x+w-18,y+24,12,0,cSub,2,b); float tw=utextw(12,0,b),rw=n->fl&2?70:0; ufit(x+62,y+26,12.5f,1,cSub,0,w-90-tw,n->app>=XB?aname(n->app):n->ap); ufit(x+62,y+44,15,1,cFg,0,w-82-rw,n->a); ufit(x+62,y+62,13.5f,0,cSub,0,w-82-rw,n->b); ALPHA=a;
    if(n->fl&2&&xrId!=n->id&&button(x+w-82,y+32,68,32,"Reply",0)){ xrId=n->id; memset(xrB,0,300); focus(xrB,299,1); autoshift(); return 1; }
    if(xrId==n->id){ rrect(x+14,y+76,w-100,40,20,cSoft); Clip c=clip(x+24,y+76,w-120,40); float q=utextw(15,0,xrB),e=utext(x+28-fmx(0,q-(w-130)),y+101,15,0,cFg,0,xrB); if(((now-fT0)/530)%2==0) rect(e+1,y+86,2,20,cAcc); unclip(c); anim=1; if(tap(x+14,y+76,w-100,40)) focus(xrB,299,1); int go_=button(x+w-78,y+78,64,36,"Send",1)||fDoneKey; fDoneKey=0; if(go_){ if(xrB[0]) h_java(223,n->id,0,xrB); xrId=0; blur(); return 1; } }
    else if(tap(x,y,w,72)){ h_java(224,n->id,0,""); qsT=0; return 1; }
    y+=h+8; }
  return 0; }
#define XCARDS if(xcards(y0+8+36+nnt*70)){ ALPHA=a; OY=o; unclip(c); return; }
static void xswitches(void){ static const char *N[6]={"Wi-Fi","Bluetooth","Data","Volume","Saver","Calls off"}; static const u8 Y[6]={Y_GLOBE,Y_DOTS,Y_SWAP,Y_MUSIC,Y_LEAF,Y_MOON};
  text(28,434,15,1,cFg,0,"This phone"); for(int i=0;i<6;i++){ float x=46+i*53.6f,y=466; int on=xst[i]>0; disc(x,y,held(x-26,y-24,52,60)?19:21,on?cAcc:cSoft); if(i==3&&!on) on=0; sym(Y[i],x,y,.62f,on?cOn:cFg,on?cOn:cFg,on?cAcc:cSoft); tfit(x,y+37,11.5f,0,cFg,1,52,N[i]); if(tap(x-26,y-24,52,62)){ click(); h_java(221,i,xst[i],""); if(i<3||i==4) qsT=0; } } }
#define QSX xswitches();
