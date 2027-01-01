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
  Look k={sv.shape,ASYM[id],ACOL[id],AFG[id],AHI[id],ACO2[id]}; u32 base=id==A_CAL?0xe5404f:id==A_EDIT?0xa98a5e:id==A_TERM?0x2fbf71:id==A_CLOCK||id==A_CAM?0x7f8aa3:ACOL[id]; if(pk) k.b2=0;
  if(pk==1){ k.bg=0x2f323b; k.b2=0x14161b; k.fg=mix(base,0xffffff,.22f); k.hi=0xffffff; } else if(pk==2){ k.bg=0xffffff; k.b2=0xeceef3; k.fg=mix(base,0,.18f); k.hi=mix(base,0xffffff,.35f); }
  else if(pk==3){ k.bg=cAcc; k.fg=cOn; k.hi=mix(cOn,cAcc,.4f); } else if(pk==4){ k.bg=mix(base,0xffffff,.66f); k.fg=mix(base,0,.55f); k.hi=mix(base,0xffffff,.1f); }
  else if(pk==5){ k.bg=0x10131c; k.b2=mix(base,0x06080d,.62f); k.fg=mix(base,0xffffff,.3f); k.hi=0xffffff; }
  return k;
}
static Look tint(Look k){ if(sv.x.cib){ k.b2=0; k.bg=sv.x.cib&0xffffff; k.fg=contrast(k.bg,0xffffff)>2?0xffffff:0x1b1e1d; k.hi=mix(k.fg,k.bg,.3f); } if(sv.x.cic){ u32 f=sv.x.cic&0xffffff; if(contrast(f,k.bg)<1.5f) f=contrast(k.bg,0xffffff)>2?0xffffff:0x1b1e1d; k.fg=f; k.hi=mix(f,k.bg,.32f); } return k; }
static Look look(int id){ Look k=tint(packlook(id,sv.pack)); if(id<MAXAPP&&sv.ic[id].on){ int o=sv.ic[id].on; if(o&1) k.shape=sv.ic[id].shape; if(o&2){ k.sym=sv.ic[id].sym; } if(o&4){ k.bg=sv.ic[id].bg; k.b2=0; } if(o&8){ k.fg=sv.ic[id].fg; k.hi=mix(k.fg,k.bg,.35f); } } return k; }

/* a picture from Files as an icon, cut to the icon's shape where that is a circle or a square */
static Surf *thumb(int node);
static void xicon(int id,float x,float y,float r);
static int ipnode(int id){ return id<MAXAPP&&(u8)sv.x.ipic[id][0]>1?fs_find(D_PICS,sv.x.ipic[id]):-1; }
static void cover(Surf *s,float x,float y,float w,float h,float r);
static void icon(int id,float x,float y,float r){ if(id>=NAPP){ xicon(id,x,y,r); return; } if(id<MAXAPP&&sv.x.ipic[id][0]==1&&sv.x.ipic[id][1]){ Look k=look(id); float o=RK; RK=1; shape2(k.shape,x,y,r,k.bg,low(k)); RK=o; const char *q=sv.x.ipic[id]+1; int c=gcp(&q); float z=r*1.16f; gchar(x-cw(c,z,0)/2,y+z*.40f,z,0,0xffffff,c); return; } int n=ipnode(id); Surf *s=n>0?thumb(n):0; if(!s){ icon_draw(look(id),x,y,r); return; } int q=look(id).shape; float k=q==0?.47f:q>2?1:q==1?.62f:.40f,m=q==2?r*.92f:r; float o=RK; RK=1; cover(s,x-m,y-m,m*2,m*2,m*k-(q>2?0:.02f)); RK=o; }

#ifdef PHONEAPP
static void xicon(int id,float x,float y,float r){ int i=id-XB; if(id<XB||i>=XN||!xa[i].got){ shape(sv.shape,x,y,r,cSoft); return; } int q=sv.shape; float k=q==0?.47f:q>2?1:q==1?.62f:.40f,m=q==2?r*.92f:r,o=RK; RK=1; xa[i].s.px=xpx[i]; xa[i].s.w=xa[i].s.h=XI; cover(&xa[i].s,x-m,y-m,m*2,m*2,m*k-(q>2?0:.02f)); RK=o; }
static void badge(int id,float x,float y,float r){ int n=xbadge(id); if(!n) return; char b[8]={0}; if(n>99) cat(b,"99"); else cati(b,n); float bx=x+r*.72f,by=y-r*.72f; disc(bx,by,9.5f,0xe5472d); utext(bx,by+4,11,1,0xffffff,1,b); }
#else
static void xicon(int id,float x,float y,float r){ (void)id; disc(x,y,r,cSoft); } static void badge(int id,float x,float y,float r){ (void)id; (void)x; (void)y; (void)r; }
#endif
/* ---------- wallpapers ---------- */
/* Folded light: a soft field of colour with broad bands lying over each other. Every band is brightest along its upper edge and sinks into the one below. */
typedef struct { u32 top,bot; struct { u32 a,b; signed char y,amp,ph,slope; u8 f,wd; } s[5]; } Wave;
static const Wave WV[NWALL]={
  {0x2a63ff,0x0b1f8f,{{0x8fb4ff,0x3b5bff,22,9,10,-16,9,46},{0xd9b8ff,0x7a4bff,42,11,70,14,8,44},{0xffb3d1,0xd94fd0,60,8,30,-22,10,38},{0xffd9a8,0xff6f91,76,9,90,18,8,34},{0x6fe3ff,0x1b62ff,92,7,50,-10,9,30}}},
  {0x0a1030,0x141c52,{{0x3b5bd6,0x16205e,30,8,20,12,8,46},{0x5f8bff,0x1c2f8f,50,10,80,-14,9,40},{0x8fe0ff,0x1f5fd0,68,7,40,16,9,34},{0x6f6bff,0x241f7a,84,9,10,-12,8,34},{0x3f51c9,0x0c1238,98,6,60,8,9,30}}},
  {0xffd75e,0xff9d2e,{{0xfff0b8,0xffc53d,26,8,40,14,8,46},{0xffd98a,0xff9a3d,46,10,10,-18,9,40},{0xffb27d,0xff6a3d,64,8,80,14,8,36},{0xff8f8f,0xf2385a,82,8,30,-12,9,34},{0xffc46b,0xff7a2f,98,6,60,10,9,30}}},
  {0x2b2d33,0x0c0d10,{{0x5c616c,0x24262c,28,8,30,-14,8,46},{0x80868f,0x2c2f36,48,10,80,14,9,40},{0xa9aeb8,0x3a3d46,66,7,10,-16,8,34},{0x6a6f7a,0x1b1d22,84,8,50,12,9,34},{0x3c3f48,0x0a0b0d,98,6,20,-8,9,30}}},
  {0x7a3cc9,0x3b1470,{{0xd59bff,0x8a46e0,26,8,60,16,8,46},{0xff9ad8,0xc43bb0,46,10,20,-14,9,40},{0xffc1e6,0xe0559f,64,8,90,18,8,36},{0xffb59b,0xd9487f,82,8,40,-12,9,34},{0xa96bff,0x4b1f95,98,6,70,10,9,30}}},
  {0xf9e6da,0xe7b598,{{0xfff6ee,0xf3cdb4,34,6,20,10,7,46},{0xffe3d0,0xe2a184,52,8,70,-12,8,38},{0xf9c6a6,0xc9704f,68,6,30,14,7,34},{0xe69a78,0x96432f,84,7,80,-10,8,34},{0xc9704f,0x6f2b1e,99,5,40,8,7,30}}},
  {0x0f6b4a,0x06281d,{{0x5fe0a0,0x14804f,26,8,10,-14,8,46},{0xa8f0b8,0x1f8a55,46,10,60,16,9,40},{0xe6f7a0,0x5fb04a,64,7,30,-16,8,34},{0x4fd3a8,0x0f6b5a,82,8,80,12,9,34},{0x1f8a55,0x04201a,98,6,50,-8,9,30}}},
  {0xe9f6ff,0xa9d8f7,{{0xffffff,0xbfe3fb,28,8,40,12,8,46},{0xe3f4ff,0x8fcdf7,48,10,80,-14,9,40},{0xffe3ef,0xffb3cf,66,7,20,16,8,34},{0xc9ecff,0x5bb1e8,84,8,60,-12,9,34},{0xffffff,0x8fd0f5,99,5,30,8,9,30}}}};
static void wave(int id,float x,float y,float w,float h){
  if(RECORDING){ Cmd *m=rec(C_WAVE,ifl((x+OX)*S),ifl((y+OY)*S),ifl((x+w+OX)*S+1),ifl((y+h+OY)*S+1)); if(m){ m->i=id; m->a[0]=x; m->a[1]=y; m->a[2]=w; m->a[3]=h; } return; }
  const Wave *q=WV+(id&7); float x0=(x+OX)*S,y0=(y+OY)*S,W_=w*S,H_=h*S; if(W_<1||H_<1) return; int ix0=(int)fmx(CX0,ifl(x0)),ix1=(int)fmn(CX1,ifl(x0+W_+.99f)),iy0=(int)fmx(CY0,ifl(y0)),iy1=(int)fmn(CY1,ifl(y0+H_+.99f)),al=(int)(ALPHA*255);
  for(int ix=ix0;ix<ix1;ix++){ float u=(ix+.5f-x0)/W_,e[5],wd[5]; for(int k=0;k<5;k++){ const typeof(q->s[0]) *s=q->s+k; e[k]=(s->y+s->amp*fsin(u*s->f*.42f+s->ph*.0628f)+s->slope*(u-.5f)+s->amp*.35f*fsin(u*s->f*.9f+s->ph*.11f))*.01f; wd[k]=100.f/s->wd; }
    for(int iy=iy0;iy<iy1;iy++){ float v=(iy+.5f-y0)/H_; u32 c=mix(q->top,q->bot,v); for(int k=0;k<5;k++){ float d=v-e[k]; if(d<-.05f) continue; float t=clampf(d*wd[k],0,1),s=1-(1-t)*(1-t); u32 b=mix(q->s[k].a,q->s[k].b,s); float a=clampf((d*H_+.5f*S)/(1.4f*S),0,1); if(d<0){ float sh=(d+.05f)*20; c=mix(c,0,sh*sh*.16f); } if(a>0){ float ed=clampf(1-d*H_/(3.4f*S),0,1); b=mix(b,0xffffff,ed*ed*.35f); c=mix(c,b,a*(.96f-.26f*t)); } }
      int n=((ix*7+iy*13)^(ix*3+iy*5))&3; int r=(int)(c>>16&255)+n-1,g=(int)(c>>8&255)+n-1,bb=(int)(c&255)+n-1; r=r<0?0:r>255?255:r; g=g<0?0:g>255?255:g; bb=bb<0?0:bb>255?255:bb; blend(T->px+iy*T->w+ix,(u32)r<<16|(u32)g<<8|(u32)bb,al); } }
}
/* the small previews come from a ready picture, so scrolling past them costs nothing */
static u32 wvS[NWALL][150*330]; static Surf wvs[NWALL];
static void wallpaper_draw(int id,float w,float h){ if(w*S>420||!RECORD){ wave(id,0,0,w,h); return; } Surf *s=wvs+id; if(!s->w){ Surf *t=T; Clip c={CX0,CY0,CX1,CY1}; float s_=S,ox=OX,oy=OY,a=ALPHA; int r=RECORD; s->px=wvS[id]; s->w=150; s->h=330; RECORD=0; target(s); S=1; OX=OY=0; ALPHA=1; wave(id,0,0,150,330); RECORD=r; T=t; S=s_; OX=ox; OY=oy; ALPHA=a; CX0=c.a; CY0=c.b; CX1=c.c; CY1=c.d; s->gen=++sgen; } blit(s,0,0,w,h,0); }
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
static float lockclock0(int st,u32 on,u32 bg); static int clkF;
static float lockclock(int st,u32 on,u32 bg){ int ch=sv.x.y.clkh; float dy=sv.x.y.clky; int fn=sv.x.y.clkfn; if(fn<0||fn>=NFONT) fn=0; if(st<2&&!fn&&(ch||sv.x.y.clkg||sv.x.y.clkf)){ u32 c=clkc(on,bg); Date d=civil(lt/86400); char dt[48]; dstr(dt,d,2); if(!sv.x.lkdate) utext(180,82+dy,18,1,on,1,dt); float h=clampf(ckhNow(),40,H/2),y=(sv.x.lkdate?74:104)+dy; bigclock(y,h,c,sv.x.y.clkg); return y+h+22; }
  static const float D[5]={250,110,224,170,250}; float k=ch?clampf(ch/D[st%5],.4f,st==2?1.5f:1.12f):1,s=S,ox=OX,oy=OY; S=s*k; OX=(ox+180*(1-k))/k; OY=(oy+dy+60*(1-k))/k; clkF=fn; float r=lockclock0(st,on,bg); S=s; OX=ox; OY=oy; ckbx=180-154*k; ckbw=304*k; ckby=60+dy+(st==1?36:36)*k; ckbh=(r-94)*k; return 60+(r-60)*k+dy; }
static float lockclock0(int st,u32 on,u32 bg){
  char b[48]; u32 c=clkc(on,bg); Date d=civil(lt/86400); clockstr(b,lt%86400); int i=0; while(b[i]!=':') i++;
  char dt[48]; dstr(dt,d,2); if(sv.x.lkdate) dt[0]=0;
  if(st<2&&clkF) setfont(clkF);
  if(st==0){ b[i]=0; setfont(sv.x.font); utext(31,82,18,1,on,0,dt); setfont(clkF?clkF:sv.x.font); utext(26,200,128,1,c,0,b); utext(26,312,128,1,c,0,b+i+1); setfont(sv.x.font); return 330; }
  if(st==1){ float z=104; while(z>60&&utextw(z,1,b)>318) z-=3; utext(180,176,z,1,c,1,b); setfont(sv.x.font); utext(180,82,18,1,on,1,dt); return 200; }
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
  if(kind==WG_TODO){ panel(x,y,w,h,28,cCard); int left=0; for(int i=0;i<sv.ntd;i++) left+=!sv.td[i].done; tfit(x+22,y+32,17,1,cFg,0,w-74,"To-do"); cati(b,left); disc(x+w-30,y+26,14,cAcc); utext(x+w-30,y+31,14,1,cOn,1,b); float yy=y+48; for(int i=0;i<sv.ntd&&yy+20<y+h;i++) if(!sv.td[i].done){ ring(x+30,yy+9,6.5f,2,cSub); ufit(x+46,yy+14,14.5f,0,cFg,0,w-64,sv.td[i].t); yy+=27; } if(!left) tfit(x+22,yy+14,14.5f,0,cSub,0,w-40,"All done"); return A_TODO; }
  if(kind==WG_PHOTO){ int best=-1; for(int i=1;i<FN;i++) if(dk.nd[i].type==2&&!dk.nd[i].src&&dk.nd[i].parent==D_PICS&&dk.nd[i].name[0]!='.'&&fkind(i)==K_PIC&&(best<0||dk.nd[i].time>=dk.nd[best].time)) best=i; Surf *s=best>0?picture(3,best):0; if(s) cover(s,x,y,w,h,28); else { rrect(x,y,w,h,28,cCard); sym(Y_GALLERY,x+w/2,y+h/2-8,fmn(w,h)/64,cSub,cAcc,cCard); tfit(x+w/2,y+h-14,13,0,cSub,1,w-20,"No pictures yet"); } return A_GALLERY; }
  return -1;
}
