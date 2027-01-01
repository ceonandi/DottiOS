/* DottiOS look: wallpapers, clock faces, home widgets. All drawn in units, so any of them can be shown small as a live preview. */
/* Only the system apps carry Dotti in their name; everything else, now or added later, has a plain name. aname() is the one name shown everywhere: the person's own name first, then DottiNotes or Notes */
static const char *ANAME[NAPP]={"Clock","Calc","Snake","Beats","Notes","Calendar","Paint","Settings","Files","Pics","Contacts","Tasks","Recorder","Text","Terminal","Monitor","Mines","Merge","Convert","Habits","Tumble","Pairs","Help","Music","Video","Search","Weather","Maps","Store","Phone","Messages","Camera"};
static const char *ALTN[NAPP]={"Alarm","Calculator","","","","","Drawing","","","Gallery","","To-do","Voice","Text Editor","","Task Manager","","","Converter","","","","","Songs","Movies","Browser","Forecast","World map","Apps","Dialer","SMS","Photo"};   /* 0.2 names still work in Find and Terminal */
static int sysapp(int a){ static const char *S[11]={"Clock","Calc","Notes","Calendar","Files","Pics","Contacts","Store","Phone","Messages","Camera"}; for(int i=0;i<11;i++) if(seq(ANAME[a],S[i])) return 1; return 0; }
static const char *dname(int a){ static char b[NAPP][24]; if(!b[a][0]){ cat(b[a],"Dotti"); cat(b[a],ANAME[a]); } return b[a]; }   /* also the 0.3 name, so Find still knows DottiSnake */
#include "phone0.c"
static const char *ownname(int a){ if(a>=NAPP) return xown(a); const char *p=sv.x.nm[a]; while(*p==' ') p++; return *p?p:0; }
static const char *basename_(int a){ return sv.x.plain||!sysapp(a)?tr(ANAME[a]):dname(a); }
static const char *aname(int a){ if(a>=NAPP) return xname(a); const char *p=ownname(a); return p?p:basename_(a); }
static int back(void);
static void atitle(int a,float w){ const char *s=aname(a); float z=34; while(z>21&&utextw(z,1,s)>w) z-=1; ufit(24,98,z,1,cFg,0,w,s); }
enum { A_CLOCK, A_CALC, A_SNAKE, A_BEATS, A_NOTES, A_CAL, A_PAINT, A_SET, A_FILES, A_GALLERY, A_CONTACTS, A_TODO, A_REC, A_EDIT, A_TERM, A_TASKS, A_MINES, A_MERGE, A_CONV, A_HABIT, A_STACK, A_PAIRS, A_HELP, A_MUSIC, A_VIDEO, A_WEB, A_WX, A_MAPS, A_STORE, A_PHONE, A_MSG, A_CAM };
/* what this device can run at all, and what the person has kept */
static int canapp(int a){ if(a<0||a>=NAPPS) return 0; if(a==A_REC) return (caps&CAP_MIC)!=0; if(a==A_MUSIC||a==A_VIDEO) return (caps&CAP_MEDIA)!=0; if(a==A_WEB) return 0; if(a>=A_PHONE) return (caps&CAP_PHONE)!=0; if(a==A_WX) return (caps&(CAP_ASK|CAP_PHONE))!=0;
#ifdef LITE
  if(a==A_MAPS) return 0;
#endif
  return 1; }
static const char *noplay(void){ return caps&CAP_PHONE?"This phone cannot play this file":"This browser cannot play this file"; }
static int hasapp(int a){ if(a>=NAPP) return xhas(a); return canapp(a)&&!(sv.x.gone>>a&1); }
static int showapp(int a){ if(a>=NAPP) return xhas(a)&&!xhid(a); return hasapp(a)&&!(sv.x.hide>>a&1); }

/* the look of one app icon: pack first, then the person's own choices */
static Look packlook(int id,int pk){
  Look k={sv.shape,ASYM[id],ACOL[id],AFG[id],AHI[id]}; u32 base=id==A_CAL?0xe5472d:id==A_EDIT?0x8d6e4a:id==A_TERM?0x2bb673:id==A_CLOCK?0x4a5a57:ACOL[id];
  if(pk==1){ k.bg=0x1b1e1d; k.fg=0xffffff; k.hi=0x8f9894; } else if(pk==2){ k.bg=0xffffff; k.fg=mix(base,0,.18f); k.hi=mix(base,0xffffff,.35f); }
  else if(pk==3){ k.bg=cAcc; k.fg=cOn; k.hi=mix(cOn,cAcc,.4f); } else if(pk==4){ k.bg=mix(base,0xffffff,.66f); k.fg=mix(base,0,.55f); k.hi=mix(base,0xffffff,.1f); }
  else if(pk==5){ k.bg=0x10151b; k.fg=mix(base,0xffffff,.3f); k.hi=0xffffff; }
  return k;
}
static Look tint(Look k){ if(sv.x.cib){ k.bg=sv.x.cib&0xffffff; k.fg=contrast(k.bg,0xffffff)>2?0xffffff:0x1b1e1d; k.hi=mix(k.fg,k.bg,.3f); } if(sv.x.cic){ u32 f=sv.x.cic&0xffffff; if(contrast(f,k.bg)<1.5f) f=contrast(k.bg,0xffffff)>2?0xffffff:0x1b1e1d; k.fg=f; k.hi=mix(f,k.bg,.32f); } return k; }
static Look look(int id){ Look k=tint(packlook(id,sv.pack)); if(id<MAXAPP&&sv.ic[id].on){ int o=sv.ic[id].on; if(o&1) k.shape=sv.ic[id].shape; if(o&2){ k.sym=sv.ic[id].sym; } if(o&4) k.bg=sv.ic[id].bg; if(o&8){ k.fg=sv.ic[id].fg; k.hi=mix(k.fg,k.bg,.35f); } } return k; }

/* a picture from Files as an icon, cut to the icon's shape where that is a circle or a square */
static Surf *thumb(int node);
static void xicon(int id,float x,float y,float r);
static int ipnode(int id){ return id<MAXAPP&&(u8)sv.x.ipic[id][0]>1?fs_find(D_PICS,sv.x.ipic[id]):-1; }
static void cover(Surf *s,float x,float y,float w,float h,float r);
static void icon(int id,float x,float y,float r){ if(id>=NAPP){ xicon(id,x,y,r); return; } if(id<MAXAPP&&sv.x.ipic[id][0]==1&&sv.x.ipic[id][1]){ Look k=look(id); float o=RK; RK=1; shape(k.shape,x,y,r,k.bg); RK=o; const char *q=sv.x.ipic[id]+1; int c=gcp(&q); float z=r*1.16f; gchar(x-cw(c,z,0)/2,y+z*.40f,z,0,0xffffff,c); return; } int n=ipnode(id); Surf *s=n>0?thumb(n):0; if(!s){ icon_draw(look(id),x,y,r); return; } int q=look(id).shape; float k=q==0||q>2?1:q==1?.62f:.40f,m=q==2?r*.92f:r; float o=RK; RK=1; cover(s,x-m,y-m,m*2,m*2,m*k-(q==0||q>2?0:.02f)); RK=o; }

#ifdef PHONEAPP
static void xicon(int id,float x,float y,float r){ int i=id-XB; if(id<XB||i>=XN||!xa[i].got){ disc(x,y,r,cSoft); return; } int q=sv.shape; float k=q==0||q>2?1:q==1?.62f:.40f,m=q==2?r*.92f:r,o=RK; RK=1; xa[i].s.px=xpx[i]; xa[i].s.w=xa[i].s.h=XI; cover(&xa[i].s,x-m,y-m,m*2,m*2,m*k-(q==0||q>2?0:.02f)); RK=o; }
static void badge(int id,float x,float y,float r){ int n=xbadge(id); if(!n) return; char b[8]={0}; if(n>99) cat(b,"99"); else cati(b,n); float bx=x+r*.72f,by=y-r*.72f; disc(bx,by,9.5f,0xe5472d); utext(bx,by+4,11,1,0xffffff,1,b); }
#else
static void xicon(int id,float x,float y,float r){ (void)id; disc(x,y,r,cSoft); } static void badge(int id,float x,float y,float r){ (void)id; (void)x; (void)y; (void)r; }
#endif
/* ---------- wallpapers ---------- */
static void wallpaper_draw(int id,float w,float h){
  const Wall *q=WALL+id; float k=w/360,al=ALPHA; Clip c=clip(0,0,w,h); rect(0,0,w,h,q->bg);
  if(id==0){ disc(330*k,h*1.0f,190*k,0x0e6b64); disc(330*k,h*.52f,166*k,0xff6b4a); disc(24*k,h*.71f,122*k,0xffd166); disc(330*k,h*.52f,64*k,0xfff1dc); disc(196*k,h*.70f,30*k,0xffb3c7); disc(24*k,h*.71f,48*k,0x0b5351); }
  else if(id==1){ static const u16 st[]={30,52,96,40,150,57,344,12,330,56,46,33,334,30,24,44,196,31}; disc(268*k,h*.40f,84*k,0xffe7a3); disc(180*k,h*1.02f,290*k,0x2347b8); disc(60*k,h*1.02f,214*k,0x2f6fe0); disc(372*k,h*.98f,104*k,0x8fe3ff); for(unsigned i=0;i<sizeof st/2;i+=2) disc(st[i]*k,h*st[i+1]*.01f,(i%3?2.2f:3.6f)*k,0xffffff); }
  else if(id==2){ disc(60*k,h*.62f,168*k,0xff7a2f); disc(60*k,h*.62f,118*k,0xfff1c9); disc(60*k,h*.62f,62*k,0xff7a2f); disc(330*k,h*.84f,140*k,0xf2385a); disc(300*k,h*.46f,44*k,0xfff1c9); }
  else if(id==3){ float g=15*k; int nx=26,ny=(int)(h/g)+2; for(int y=0;y<ny;y++) for(int x=0;x<nx;x++){ float px=x*g-(y&1?g/2:0),py=y*g,dx=(px-w*.62f)/w,dy=(py-h*.64f)/w,d=sq(dx*dx+dy*dy),r=(1-fab(d-.46f)*2.6f)*g*.52f; if(r>.5f*k) disc(px,py,r,0xf4f4f4); } }
  else if(id==4){ for(int i=0;i<6;i++){ float a=i*1.0472f+.3f; disc(262*k+fsin(a)*82*k,h*.50f-fcos(a)*82*k,58*k,i&1?0xf59bd0:0xe0559f); } disc(262*k,h*.50f,44*k,0xffd166); disc(40*k,h*.86f,150*k,0x7d3f95); for(int i=0;i<6;i++){ float a=i*1.0472f; disc(56*k+fsin(a)*40*k,h*.72f-fcos(a)*40*k,28*k,0xffc9e6); } disc(56*k,h*.72f,20*k,0xff8a4a); }
  else if(id==5){ disc(246*k,h*.38f,66*k,0xf2785c); disc(330*k,h*1.06f,330*k,0xe2a184); disc(20*k,h*1.10f,310*k,0xc9704f); disc(300*k,h*1.24f,320*k,0x96432f); disc(96*k,h*.29f,9*k,0xc9704f); disc(122*k,h*.31f,6*k,0xc9704f); }
  else if(id==6){ disc(300*k,h*.98f,200*k,0x0b2d21); shape(6,276*k,h*.44f,110*k,0x1f8a55); shape(6,120*k,h*.66f,92*k,0x2bb673); shape(6,330*k,h*.70f,74*k,0x86dba9); disc(210*k,h*.57f,34*k,0xff6b4a); disc(60*k,h*.50f,20*k,0xffd166); disc(320*k,h*.54f,13*k,0xffd166); }
  else { static const u16 b[]={290,40,92,60,66,120,330,72,70,170,54,34,214,78,48,110,86,58,30,46,22,250,66,14,140,36,10}; static const u32 cl[]={0x5bb1e8,0x8fd0f5,0xff9db0,0xffffff,0x3f97d6,0xffffff,0xffd166,0x3f97d6,0xff9db0}; for(int i=0;i<9;i++){ float x=b[i*3]*k,y=h*b[i*3+1]*.01f,r=b[i*3+2]*k; disc(x,y,r,cl[i]); disc(x-r*.36f,y-r*.36f,r*.17f,i==3||i==5?0xbfe2f6:0xffffff); } }
  ALPHA=al; unclip(c);
}
/* which: 0 home, 1 lock */
static const char *wemo(int which){ const char *n=which?sv.picL:sv.picH; return (which?sv.wallL:sv.wallH)<0&&n[0]==1&&n[1]?n+1:0; }
static void emo_pattern(const char *e,float w,float h){ rect(0,0,w,h,WALL[0].bg); int c[8],n=0; while(*e&&n<8){ int q=gcp(&e); if(q>126) c[n++]=q; } if(!n) return; float k=w/360,g=72*k,a=ALPHA; int i=0; for(float y=g*.2f;y<h+g;y+=g*.86f,i++) for(int x=-1;x<6;x++){ float z=(i+x)&1?34*k:26*k,px=x*g+(i&1?g*.5f:0)+g*.3f; ALPHA=a*((i+x)&1?.62f:.42f); int q=c[(unsigned)(i*3+x+7)%n]; gchar(px-cw(q,z,0)/2,y+z*.4f,z,0,0xffffff,q); } ALPHA=a; }
static Surf *wpic(int which){ const char *n=which?sv.picL:sv.picH; if(n[0]==1) return 0; if((which?sv.wallL:sv.wallH)>=0||!n[0]) return 0; return picture(which,fs_find(D_PICS,n)); }
static int widx(int which){ int v=which?sv.wallL:sv.wallH; return v>=0&&v<NWALL?v:0; }
static void wall_any(int which,float w,float h){ const char *e=wemo(which); if(e){ emo_pattern(e,w,h); return; } Surf *p=wpic(which); if(p){ cover(p,0,0,w,h,0); float a=ALPHA; for(int i=0;i<60;i++){ float f=1-i/60.f; ALPHA=a*.34f*f; rect(0,h*.4f*i/60,w,h*.4f/60+.02f,0); rect(0,h-h*.36f*(i+1)/60,w,h*.36f/60+.02f,0); } ALPHA=a; } else wallpaper_draw(widx(which),w,h); }
static u32 won(int which){ return wpic(which)?0xffffff:WALL[widx(which)].on; }
static u32 wbg(int which){ return wpic(which)?0x222222:WALL[widx(which)].bg; }

/* ---------- lock screen clocks ---------- */
#define NCLK 5
static const char *CKN[NCLK]={"Stack","Line","Dial","Words","Dots"};
static void clockstr(char *b,int t){ int h=t/3600%24; if(!sv.h24){ h%=12; if(!h) h=12; } b[0]=0; if(sv.h24) cat2(b,h); else cati(b,h); cat(b,":"); cat2(b,t/60%60); }
static void hands(float x,float y,float r,u32 c,u32 h){ int s=lt%86400; float a=s/43200.f*6.2831853f,m=(s%3600)/3600.f*6.2831853f; line(x,y,x+fsin(a)*r*.46f,y-fcos(a)*r*.46f,r*.09f,c); line(x,y,x+fsin(m)*r*.72f,y-fcos(m)*r*.72f,r*.057f,c); disc(x,y,r*.074f,h); }
static void words(char o[3][24]){
  static const char *N[3][13]={{"twelve","one","two","three","four","five","six","seven","eight","nine","ten","eleven","twelve"},{"tizenkettő","egy","kettő","három","négy","öt","hat","hét","nyolc","kilenc","tíz","tizenegy","tizenkettő"},{"zwölf","eins","zwei","drei","vier","fünf","sechs","sieben","acht","neun","zehn","elf","zwölf"}};
  int m=lt/60%60,h=lt/3600%24,k=(m+2)/5; if(k==12){ k=0; h++; } int a=h%12,b=(h+1)%12; for(int i=0;i<3;i++) o[i][0]=0;
  if(LANG==0){ static const char *P[]={"","five past","ten past","quarter past","twenty past","twenty-five past","half past","twenty-five to","twenty to","quarter to","ten to","five to"}; if(!k){ cat(o[0],N[0][a]); cat(o[1],"o’clock"); } else { const char *p=P[k]; int n=0; while(p[n]!=' ') n++; memcpy(o[0],p,n); o[0][n]=0; cat(o[1],p+n+1); cat(o[2],N[0][k>6?b:a]); } }
  else if(LANG==1){ static const char *P[]={"","öt","tíz","","húsz","huszonöt","","harmincöt","negyven","","ötven","ötvenöt"}; if(k==3||k==6||k==9){ cat(o[0],k==3?"negyed":k==6?"fél":"három-"); if(k==9){ cat(o[1],"negyed"); cat(o[2],N[1][b]); } else cat(o[1],N[1][b]); } else { cat(o[0],a==2?"két":a==0?"tizenkét":N[1][a]); cat(o[1],"óra"); cat(o[2],P[k]); } }
  else { static const char *P[]={"","fünf nach","zehn nach","Viertel nach","zwanzig nach","fünf vor halb","halb","fünf nach halb","zwanzig vor","Viertel vor","zehn vor","fünf vor"}; if(!k){ cat(o[0],a==1?"ein":N[2][a]); cat(o[1],"Uhr"); } else if(k==6){ cat(o[0],"halb"); cat(o[1],N[2][b]); } else { const char *p=P[k]; int n=0; while(p[n]!=' ') n++; memcpy(o[0],p,n); o[0][n]=0; cat(o[1],p+n+1); cat(o[2],N[2][k>=5?b:a]); } }
}
static const u8 DD[10][7]={{14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},{14,17,1,6,1,17,14},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{14,16,30,17,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
static u32 clkc(u32 on,u32 bg){ u32 c=sv.clkcol==0?on:sv.clkcol==1?accent_raw():(u32)sv.clkcol&0xffffff; if(sv.clkcol&&contrast(c,bg)<1.7f) c=on; return c; }
#include "clock6.c"
/* returns the height used */
static float lockclock0(int st,u32 on,u32 bg);
static float lockclock(int st,u32 on,u32 bg){ int ch=sv.x.y.clkh; float dy=sv.x.y.clky; if(st<2&&(ch||sv.x.y.clkg||sv.x.y.clkf)){ u32 c=clkc(on,bg); Date d=civil(lt/86400); char dt[48]; dstr(dt,d,2); if(!sv.x.lkdate) utext(180,82+dy,18,1,on,1,dt); float h=clampf(ckhNow(),40,H/2),y=(sv.x.lkdate?74:104)+dy; bigclock(y,h,c,sv.x.y.clkg); return y+h+22; }
  static const float D[5]={250,110,224,170,250}; float k=ch?clampf(ch/D[st%5],.4f,st==2?1.5f:1.12f):1,s=S,ox=OX,oy=OY; S=s*k; OX=(ox+180*(1-k))/k; OY=(oy+dy+60*(1-k))/k; float r=lockclock0(st,on,bg); S=s; OX=ox; OY=oy; ckbx=180-154*k; ckbw=304*k; ckby=60+dy+(st==1?36:36)*k; ckbh=(r-94)*k; return 60+(r-60)*k+dy; }
static float lockclock0(int st,u32 on,u32 bg){
  char b[48]; u32 c=clkc(on,bg); Date d=civil(lt/86400); clockstr(b,lt%86400); int i=0; while(b[i]!=':') i++;
  char dt[48]; dstr(dt,d,2); if(sv.x.lkdate) dt[0]=0;
  if(st==0){ b[i]=0; utext(31,82,18,1,on,0,dt); utext(26,200,136,1,c,0,b); utext(26,314,136,1,c,0,b+i+1); return 330; }
  if(st==1){ utext(180,82,18,1,on,1,dt); utext(180,176,104,1,c,1,b); return 200; }
  if(st==2){ for(int k=0;k<60;k++){ float a=k*.1047198f; disc(180+fsin(a)*112,196-fcos(a)*112,k%5?2.2f:5,c); } hands(180,196,112,c,on==c?0xff6b4a:on); utext(180,348,18,1,on,1,dt); return 366; }
  if(st==3){ char w[3][24]; words(w); utext(31,82,18,1,on,0,dt); float y=146; for(int k=0;k<3;k++) if(w[k][0]){ float z=58; while(z>30&&utextw(z,1,w[k])>304) z-=2; utext(29,y,z,1,k==2||(k==1&&!w[2][0])?c:on,0,w[k]); y+=60; } return y-20; }
  int t=lt%86400,h=t/3600; if(!sv.h24){ h%=12; if(!h) h=12; } int g[4]={h/10,h%10,t/600%6,t/60%10}; utext(33,82,18,1,on,0,dt); float al=ALPHA;
  for(int q=0;q<4;q++) for(int y=0;y<7;y++) for(int x=0;x<5;x++){ int lit=DD[g[q]][y]>>(4-x)&1; if(q==0&&!sv.h24&&h<10) lit=0; ALPHA=lit?al:al*.22f; disc(40+(q&1)*98+x*16.5f,114+(q>>1)*128+y*16.5f,lit?7.2f:3,lit?c:on); } ALPHA=al; return 352;
}

/* ---------- home widgets ---------- */
#ifdef PHONEAPP
static void xwdraw(int k,float x,float y,float w,float h){ if(k<0||k>7) return; x+=4; y+=4; w-=8; h-=8; if(xws[k].w>0) cover(&xws[k],x,y,w,h,24); else { rrect(x,y,w,h,24,cCard); sym(Y_BAG,x+w/2,y+h/2,.7f,cSub,cSub,cCard); } }
#endif
static const char *WGN[NWG]={"Date","Dial clock","Month","Note","To-do","Photo","Digital clock"};
static const u8 WGS[NWG][4][2]={{{4,2},{4,1}},{{2,2},{1,1}},{{4,3},{4,2}},{{4,1},{4,2},{2,2}},{{4,2},{2,2},{4,3}},{{2,2},{4,2},{4,3},{1,1}},{{4,1},{2,1}}};
static int wgdef(int k){ return k==WG_DIAL||k==WG_PHOTO?2:4; }
static void greet(char *b){ int h=lt/3600%24; cat(b,tr(h<5?"Good night":h<11?"Good morning":h<18?"Good afternoon":"Good evening")); if(sv.name[0]){ cat(b,", "); cat(b,sv.name); } }
/* draws in the box and returns the app a tap should open, or -1 */
static int widget(int kind,float x,float y,float w,float h,u32 on){
#ifdef PHONEAPP
  if(kind>=NWG){ xwdraw(kind-NWG,x,y,w,h); return -1; }
#else
  if(kind>=NWG) return -1;
#endif
  char b[60]={0}; int td=lt/86400; Date d=civil(td); x+=6; y+=5; w-=12; h-=10;
  if(kind==WG_DATE){ dstr(b,d,0); float z=h>140?38:32; ufit(x+6,y+z+10,z,1,on,0,w-10,b); dstr(b,d,1); utext(x+7,y+z+38,19,0,on,0,b); float yy=y+z+58; int done=0;
    for(int i=0;i<sv.ne&&h>120;i++) if(sv.ev[i].day==td){ float ww=fmn(utextw(15,0,sv.ev[i].t)+52,w-10); panel(x+6,yy,ww,38,19,cCard); disc(x+25,yy+19,5,cAcc); ufit(x+38,yy+24.5f,15,0,cFg,0,ww-50,sv.ev[i].t); done=1; break; }
    if(!done&&h>120&&sv.name[0]){ b[0]=0; greet(b); ufit(x+7,yy+16,16,0,on,0,w-14,b); } return A_CAL; }
  if(kind==WG_CLOCK){ clockstr(b,lt%86400); utext(x+w/2,y+h*.5f+fmn(h*.27f,22),fmn(h*.78f,fmn(w*.36f,66)),1,on,1,b); return A_CLOCK; }
  if(kind==WG_DIAL){ float r=fmn(w,h)/2-2; panel(x+w/2-r,y+h/2-r,r*2,r*2,r,cCard); for(int i=0;i<12;i++){ float a=i*.5236f; disc(x+w/2+fsin(a)*r*.84f,y+h/2-fcos(a)*r*.84f,i%3?r*.028f:r*.055f,cFg); } hands(x+w/2,y+h/2,r*.9f,cFg,cAcc); return A_CLOCK; }
  if(kind==WG_MONTH){ int n=dim(d.y,d.m),off=(civil(td-d.d+1).wd+6)%7,rows=(n+off+6)/7; panel(x,y,w,h,30,cCard); dstr(b,d,3); float hh=fmn(h*.17f,46); utext(x+22,y+hh*.86f,20,1,cFg,0,b); b[0]=0; cati(b,d.y); utext(x+w-22,y+hh*.86f,15,0,cSub,2,b); float rh=(h-hh-14)/rows,cx0=x+30,cw=(w-60)/6,r=fmn(15,fmn(rh*.48f,cw*.44f));
    for(int i=0;i<n;i++){ int c=(i+off)%7,q=(i+off)/7; float px=cx0+c*cw,py=y+hh+rh*(q+.5f)+2; int t=i+1==d.d; if(t) disc(px,py,r,cAcc); b[0]=0; cati(b,i+1); utext(px,py+5,fmn(13.5f,rh*.44f),t,t?cOn:c>4?cSub:cFg,1,b); if(!t&&hasev(td-d.d+1+i)) disc(px,py+r*.8f,2,cAcc); } return A_CAL; }
  if(kind==WG_NOTE){ rrect(x,y,w,h,28,0xffd84d); Clip q=clip(x,y,w,h-12); if(sv.nn) flow(sv.note[0],x+20,y+12,w-40,14.5f,22,1,0x2e2300,-1,0,0,0,0); else text(x+22,y+38,17,1,0x2e2300,0,"Write a note"); unclip(q); return A_NOTES; }
  if(kind==WG_TODO){ panel(x,y,w,h,28,cCard); int left=0; for(int i=0;i<sv.ntd;i++) left+=!sv.td[i].done; text(x+22,y+32,17,1,cFg,0,"To-do"); cati(b,left); disc(x+w-30,y+26,14,cAcc); utext(x+w-30,y+31,14,1,cOn,1,b); float yy=y+48; for(int i=0;i<sv.ntd&&yy+20<y+h;i++) if(!sv.td[i].done){ ring(x+30,yy+9,6.5f,2,cSub); ufit(x+46,yy+14,14.5f,0,cFg,0,w-64,sv.td[i].t); yy+=27; } if(!left) tfit(x+22,yy+14,14.5f,0,cSub,0,w-40,"All done"); return A_TODO; }
  if(kind==WG_PHOTO){ int best=-1; for(int i=1;i<FN;i++) if(dk.nd[i].type==2&&!dk.nd[i].src&&dk.nd[i].parent==D_PICS&&dk.nd[i].name[0]!='.'&&fkind(i)==K_PIC&&(best<0||dk.nd[i].time>=dk.nd[best].time)) best=i; Surf *s=best>0?picture(3,best):0; if(s) cover(s,x,y,w,h,28); else { rrect(x,y,w,h,28,cCard); sym(Y_GALLERY,x+w/2,y+h/2-8,fmn(w,h)/64,cSub,cAcc,cCard); tfit(x+w/2,y+h-14,13,0,cSub,1,w-20,"No pictures yet"); } return A_GALLERY; }
  return -1;
}
