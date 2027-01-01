/* What Android tells DottiOS, and the list of things that have to ring. Part of android.c. */
static void xapps(char *d){ static u8 on[XN]; memset(on,0,sizeof on); XR *r=xr(); int ch=0; static char seen[1];(void)seen;
  for(const char *p=d;*p;){ char key[200],cat_[8],nm[40]; p=cell(p,key,200); p=cell(p,cat_,8); p=cell(p,nm,40); while(*p&&*p!='\n') p++; if(*p) p++; if(!key[0]) continue; int fresh=key[0]=='*'; char *k=key+fresh; u32 h=xhash(k); int i=0; while(i<XN&&r->h[i]!=h) i++;
    if(i==XN){ for(i=0;i<XN&&r->h[i];i++); if(i==XN){ for(i=0;i<XN;i++) if(!on[i]&&!xa[i].on&&!infold(XB+i)){ int u=0; for(int q=0;q<nrt;q++) u|=rt[q].type==1&&rt[q].id==XB+i; if(!u) break; } if(i==XN) continue; } r->h[i]=h; r->fl[i]=0; r->cnt[i]=0; memset(r->own[i],0,24); xa[i].got=0; ch=1; }
    on[i]=1; memcpy(xa[i].nm,nm,40); xa[i].cat=(u8)xnum(cat_); if(!xa[i].got||fresh) h_java(210,i,(int)look(A_CLOCK).bg,k); }
  for(int i=0;i<XN;i++) xa[i].on=on[i]; xfed=1; layout_fix(); if(ch) changed(); dirty=1; allDirty=1; }
void os_icon(int i,const u32 *p){ if(i<0||i>=XN) return; memcpy(xpx[i],p,sizeof xpx[i]); xa[i].got=1; xa[i].s.gen=++sgen;
  int pk=sv.pack; if(pk){ Look k=tint(packlook(A_CLOCK,pk)); u32 lo=255,hi=0; for(int q=0;q<XI*XI;q+=7){ u32 c=xpx[i][q],l=((c>>16&255)*3+(c>>8&255)*6+(c&255))/10; if(l<lo)lo=l; if(l>hi)hi=l; } u32 bg=xpx[i][XI*8+8],bl=((bg>>16&255)*3+(bg>>8&255)*6+(bg&255))/10; int inv=bl*2>lo+hi; float s=hi>lo?1.f/(hi-lo):0; for(int q=0;q<XI*XI;q++){ u32 c=xpx[i][q]; float l=(((c>>16&255)*3+(c>>8&255)*6+(c&255))/10-(float)lo)*s; if(inv) l=1-l; xpx[i][q]=mix(k.bg,k.fg,clampf(l,0,1)); } }
  dirty=1; if(app<0) allDirty=1; }
void os_wpic(int k,int w,int h,const u32 *p){ if(k<0||k>7) return; if(w<=0||w*h>XWMAX){ xws[k].w=0; dirty=1; return; } memcpy(xwpx[k],p,w*h*4L); xws[k].px=xwpx[k]; xws[k].w=w; xws[k].h=h; xws[k].gen=++sgen; dirty=1; }
static void xpack(void){ static int pk=-1; static u32 ib; if(!xfed) return; if(pk<0){ pk=sv.pack; ib=sv.x.cib^sv.x.cic^(sv.pack==3?cAcc:0); } u32 q=sv.x.cib^sv.x.cic^(sv.pack==3?cAcc:0); if(pk!=sv.pack||ib!=q){ pk=sv.pack; ib=q; h_java(211,0,0,""); } }
/* alarms, the timer, reminders: handed to Android whenever one of them changes */
static void xsync(int force){ static u32 last; static int tr0; xpack(); { static int l_=-1; if(l_!=LANG*2+!!sv.h24){ l_=LANG*2+!!sv.h24; h_java(291,LANG,!!sv.h24,""); } } if(kbSys!=xr()->kb){ kbSys=xr()->kb; blur(); }
  u32 h=2166136261u; const u8 *q=(const u8*)&sv.nal; for(unsigned i=0;i<sizeof sv.nal+sizeof sv.al;i++) h=(h^q[i])*16777619u; for(int i=0;i<sv.ntd;i++) if(sv.td[i].due&&!sv.td[i].done) h=(h^(u32)sv.td[i].due^xhash(sv.td[i].t))*16777619u; h=(h^(tmRun?tmEnd:0)^(u32)LANG)*16777619u; (void)force; (void)tr0; if(h==last) return; last=h;
  static char b[9000]; b[0]=0; for(int i=0;i<sv.nal;i++) if(sv.al[i].on&&slen(b)<8000){ cat(b,"A\t"); cati(b,i); cat(b,"\t"); cati(b,sv.al[i].h*60+sv.al[i].m); cat(b,"\t"); cati(b,sv.al[i].days&127); cat(b,"\t"); cat(b,sv.al[i].t); cat(b,"\n"); }
  for(int i=0;i<sv.ntd;i++) if(sv.td[i].due>lt&&!sv.td[i].done&&slen(b)<8700){ cat(b,"T\t"); cati(b,i); cat(b,"\t"); cati(b,sv.td[i].due); cat(b,"\t0\t"); cat(b,sv.td[i].t); cat(b,"\n"); } if(tmRun){ cat(b,"R\t0\t"); cati(b,(int)(tmEnd-now)); cat(b,"\t0\t"); cat(b,"\n"); } h_java(225,0,0,b); }
void os_feed(int k,char *d){ dirty=1; const char *p=d;
#ifdef DTEST
  if(k==99){ char c[20]; p=cell(p,c,20); int v=xnum(p); if(seq(c,"edm")) edm=v; if(seq(c,"qs")){ qsT=v>0; qsM=v==2; } if(seq(c,"cce")){ ccE=v>0; ccAdd=v>1; } if(seq(c,"pm")) pmT=v; if(seq(c,"ring")) ringOn=v; if(seq(c,"lw")){ sv.x.y.lw[0]=1; sv.x.y.lw[1]=3; sv.x.y.lw[2]=4; sv.x.y.lw[3]=5; } if(seq(c,"clkfn")) sv.x.y.clkfn=v; if(seq(c,"fold")){ for(int i=0;i<nrt;i++) if(rt[i].type==2){ fo=rt[i].id; foA=0; break; } } if(seq(c,"dk")) sv.x.y.dk=v; if(seq(c,"edge")) sv.x.y.p[1]=v; if(seq(c,"timer")){ tmEnd=now+v*1000; tmRun=1; } if(seq(c,"untimer")) tmRun=0; if(seq(c,"gico")) sv.x.y.gico=v; if(seq(c,"shot")) shot=1; if(seq(c,"swap")) pgswap(0,1); if(seq(c,"clkh")) sv.x.y.clkh=v; if(seq(c,"clkg")) sv.x.y.clkg=v; if(seq(c,"clkf")) sv.x.y.clkf=v; if(seq(c,"clk")) sv.clk=v; if(seq(c,"wall")) sv.wallH=sv.wallL=v; if(seq(c,"dark")) sv.mode=v; if(seq(c,"gl")) sv.x.y.gl=v; if(seq(c,"lang")){ sv.lang=v; } if(seq(c,"split")) spPick=v; if(seq(c,"ckedit")) ckE=v; if(seq(c,"fsz")) sv.fsz=v; if(seq(c,"lock")) lock_now(); if(seq(c,"emo")){ sv.wallH=-1; sv.picH[0]=1; sv.picH[1]=0; cat(sv.picH,"🍕🦔🌈🚀"); sv.x.ipic[A_CALC][0]=1; sv.x.ipic[A_CALC][1]=0; cat(sv.x.ipic[A_CALC],"🧡"); wallDirty=1; } if(seq(c,"home")) edm=0; if(seq(c,"home")){ app=-1; apSt=0; dwT=0; dw=0; rcT=0; qsT=0; qs=0; blur(); } if(seq(c,"go")) go(v); if(seq(c,"page")) pageT=v; if(seq(c,"pin")){ sv.pinlen=v?4:0; sv.pinh=pinhash("1234"); } if(seq(c,"cksz")){ /* where things are */ } relook(); }
  if(k==96){ static char b[40000]; b[0]=0; for(int i=0;i<natx;i++) if(slen(b)<39000){ cati(b,(int)atx[i].x); cat(b,"\t"); cati(b,(int)atx[i].y); cat(b,"\t"); cati(b,(int)atx[i].w); cat(b,"\t"); cati(b,(int)atx[i].h); cat(b,"\t"); cat(b,abuf+atx[i].s); cat(b,"\n"); } h_java(996,0,0,b); }
  if(k==97){ char b[300]={0}; cat(b,"notes "); cati(b,sv.nn); cat(b," icons "); cati(b,sv.nhome); cat(b," size "); cati(b,sv.size); cat(b," lang "); cati(b,sv.lang); cat(b," cols "); cati(b,sv.cols); cat(b," glass "); cati(b,sv.x.y.gl); cat(b," dock "); cati(b,sv.x.y.dk); cat(b," spare "); int z=0; for(unsigned i=0;i<sizeof sv.x.y;i++) z+=((u8*)&sv.x.y)[i]!=0; cati(b,z); h_java(999,0,0,b); }
  if(k==98){ static char b[2000]; b[0]=0; for(int i=0;i<nrt;i++) if(rt[i].type==1){ cati(b,rt[i].id); cat(b,","); } else if(rt[i].type==2) for(int q=0;q<sv.fold[rt[i].id].n;q++){ cati(b,sv.fold[rt[i].id].app[q]); cat(b,","); } else { cat(b,"w"); cati(b,rt[i].id); cat(b,","); } h_java(999,0,0,b); }
#endif
  if(k==1) pgset(d); else if(k==2) xapps(d);
  else if(k==3){ static Xn o[40]; int m=nxn; memcpy(o,xn,sizeof o); nxn=0; while(*p&&nxn<40){ Xn *n=xn+nxn; char c[24]; memset(n,0,sizeof *n); p=cell(p,c,24); n->id=xnum(c); p=cell(p,c,24); n->app=-1; { u32 h=xhex(c); for(int i=0;i<XN;i++) if(h&&xr()->h[i]==h) n->app=XB+i; } p=cell(p,c,24); n->t=xnum(c); p=cell(p,c,24); n->fl=(u8)xnum(c); p=cell(p,n->ap,32); p=cell(p,n->a,80); p=cell(p,n->b,200); while(*p&&*p!='\n') p++; if(*p) p++; for(int i=0;i<m;i++) if(o[i].id==n->id){ n->dx=o[i].dx; n->gone=o[i].gone; } nxn++; } }
  else if(k==4){ for(int i=0;i<12&&*p;i++){ char c[16]; p=cell(p,c,16); xst[i]=xnum(c); } char c[16]; p=cell(p,c,16); u32 h=xhex(c); xdef=-1; for(int i=0;i<XN;i++) if(h&&xr()->h[i]==h) xdef=XB+i; }
  else if(k==5){ nxe=0; while(*p&&nxe<300){ Xe *e=xe+nxe; char c[24]; memset(e,0,sizeof *e); p=cell(p,c,24); e->day=xnum(c); p=cell(p,c,24); e->min=xnum(c); p=cell(p,c,24); e->col=xhex(c)&0xffffff; p=cell(p,e->id,24); p=cell(p,e->t,60); while(*p&&*p!='\n') p++; if(*p) p++; nxe++; } }
  else if(k==6){ int i=xnum(d); if(i>=0&&i<sv.nal&&!sv.al[i].days&&sv.al[i].on){ sv.al[i].on=0; changed(); } }                 /* an alarm for one day has rung */
  else if(k==7){ int a=xnum(d); authId=a; if(hasapp(a)) switch_app(a); }
  else if(k==8){ if(fBuf&&kbSys){ char c[12]; p=cell(p,c,12); int n=slen(p); if(n>=fCap) { n=fCap-1; while(n&&((u8)p[n]&0xc0)==0x80) n--; } int cr=xnum(c); if(!seq(fBuf,p)){ memcpy(fBuf,p,n); fBuf[n]=0; changed(); edits++; } fCar=cr>n?n:cr; fT0=now; } }
  else if(k==9){ for(int i=0;i<3;i++) p=cell(p,sugg[i],40); }
  else if(k==10){ char c[16]; p=cell(p,c,16); camOn=xnum(c); p=cell(p,c,16); int r=xnum(c); if(r&&!camRec) camF=now; camRec=r; cell(p,camQ,500); }
  else if(k==11){ int c=xnum(d); if(c==1) md_step(1); else if(c==2) md_step(-1); }
  else if(k==12){ char c[12]; p=cell(p,c,12); if(xnum(c)==0){ int q=note_new(p); if(q>=0){ nOpen=q; switch_app(A_NOTES); } } else if(xnum(c)==1) switch_app(A_FILES); else switch_app(A_GALLERY); unlocked=unlocked; }
  else if(k==13){ while(*p){ int c=utf8(&p); typecp(c); } }                                                                    /* spoken words */
  else if(k==14){ char c[12]; p=cell(p,c,12); int a=xnum(c); p=cell(p,c,12); int f=xnum(c); XR *r=xr(); if(a>=XB&&a<XB+XN){ if(f) r->fl[a-XB]|=2; else r->fl[a-XB]&=~2; } else if(a>=0&&a<32){ if(f) r->lockd|=1u<<a; else r->lockd&=~(1u<<a); } changed(); }
  else if(k==15){ char c[12]; p=cell(p,c,12); int w=xnum(c); p=cell(p,c,12); int v=xnum(c); if(w==0) xr()->kb=(u8)v; if(w==1) xr()->noSug=(u8)!v; if(w==2) a11y=v; changed(); }
  else if(k==16){ char c[12]; p=cell(p,c,12); int s=xnum(c); p=cell(p,c,12); int id=xnum(c); if(s<0||s>7) return; xr()->wid[s]=id; int x,y,pg; int hh=xnum(p); if(hh<1) hh=2; if(hh>4) hh=4; if(freecell(rt,nrt,pageT,cols(),hh,&pg,&x,&y)&&nrt<72){ rt[nrt++]=(HI){3,(u8)(NWG+s),(u8)cols(),(u8)hh,(signed char)pg,(signed char)x,(signed char)y,0}; layout_save(); pageT=pg; } }
  else if(k==17){ /* which widgets are on the screens, so Android knows what to draw */ char b[200]={0}; for(int i=0;i<sv.nhome;i++) if(sv.home[i].type==3&&sv.home[i].id>=NWG){ int s=sv.home[i].id-NWG; cati(b,s); cat(b,"\t"); cati(b,xr()->wid[s]); cat(b,"\t"); cati(b,sv.home[i].h); cat(b,"\n"); } h_java(253,(int)(cellh()*2),0,b); }
  else if(k==18){ int v=xnum(d); kbIme=v>0?v/S:280; }
  else if(k==19){ char c[16]; p=cell(p,c,16); int ok=xnum(c),*q=(int*)qbuf; memset(qbuf,0,600); if(ok){ for(int i=0;i<34;i++){ p=cell(p,c,16); q[i]=xnum(c); } int n=slen(p); if(n>80)n=80; memcpy(qbuf+512,p,n); } os_wx(ok); }
  else if(k==27){ char c[16]; p=cell(p,c,16); callSt=xnum(c); callAt=now-(u32)xnum(p)*1000; } else if(k==23) fp_said(xnum(d)); else if(k==24) torch=xnum(d); else if(k==25){ static int first=1; aSec=xnum(d); if(first&&aSec&&!sv.pinlen&&!setupOn){ unlocked=1; lockA=1; } first=0; } else if(k==26){ if(!setupOn&&unlocked) lock_now(); }
  else if(k==20){ if(kbSys) blur(); }
  else if(k==21){ char c[12]; p=cell(p,c,12); notify(xnum(c),tr(p),"",0); }
  else if(k==22){ if(app>=0) nextApp=xnum(d); else switch_app(xnum(d)); }
}
/* the two halves of a backup, looked at before anything is replaced. 0 when they are not whole */
static int save_ok(const u8 *a,int n){ const Save *s=(const Save*)a; return n>=1000&&n<=(int)sizeof(Save)&&s->magic==MAGIC&&s->ver==2&&s->nn>=0&&s->nn<=NOTES&&s->nhome>=0&&s->nhome<=72; }
int os_clean(u8 *a,int n){ if(!save_ok(a,n)) return 0; Save *s=(Save*)a; s->pinlen=0; s->pinh=s->pins=0; return 1; }
int os_checked(u8 *a,int n,u8 *d,int m){ if(!save_ok(a,n)||(m>=0&&!diskw_ok((DiskW*)d,m)&&!disk_oldok(d,m))) return 0; Save *s=(Save*)a; s->pinlen=sv.pinlen; s->pinh=sv.pinh; s->pins=sv.pins; return 1; }
/* the words and buttons on the screen, for a screen reader: x y w h, 1 when it can be tapped, the words */
int os_nodes(char *o,int max){ int n=0; o[0]=0;
#ifdef DTEST
  if(!unlocked){ cat(o,"LOCK\n"); n=5; }
#endif
  static u8 used_[400]; memset(used_,0,sizeof used_);
  #define NODE(X,Y,W_,H_,B) { char b[80]={0}; cati(b,(int)(X)); cat(b,"\t"); cati(b,(int)(Y)); cat(b,"\t"); cati(b,(int)(W_)); cat(b,"\t"); cati(b,(int)(H_)); cat(b,B?"\t1\t":"\t0\t"); int k=slen(b); if(n+k+2>=max) return n; memcpy(o+n,b,k); n+=k; }
  for(int i=0;i<natp;i++){ int any=0; for(int j=0;j<natx;j++){ float cx=atx[j].x+atx[j].w/2,cy=atx[j].y+atx[j].h/2; if(used_[j]||cx<atp[i].x||cx>atp[i].x+atp[i].w||cy<atp[i].y||cy>atp[i].y+atp[i].h) continue; if(!any){ NODE(atp[i].x,atp[i].y,atp[i].w,atp[i].h,1) any=1; } else o[n++]=' '; used_[j]=1; const char *s=abuf+atx[j].s; int k=slen(s); if(n+k+2>=max) break; memcpy(o+n,s,k); n+=k; } if(!any){ NODE(atp[i].x,atp[i].y,atp[i].w,atp[i].h,1) const char *s="Button"; memcpy(o+n,s,6); n+=6; } o[n++]='\n'; }
  for(int j=0;j<natx;j++) if(!used_[j]){ NODE(atx[j].x,atx[j].y,atx[j].w,atx[j].h,0) const char *s=abuf+atx[j].s; int k=slen(s); if(n+k+2>=max) break; memcpy(o+n,s,k); n+=k; o[n++]='\n'; } o[n]=0; return n; }
