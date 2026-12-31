/* DottiOS as an Android app. The same drawing and app code as in the browser and on the flashed A13; Android supplies
   the screen, touch, sound, pictures and access to the phone's own files. host.c is the other half. */
#define PHONEAPP
static char kname[40]="Android";
#define KNAME kname
#define APPCOUNT NAPP
void h_java(int op,int a,int b,const char *s);
#include "gfx.c"
#include "lang.c"
#include "core.c"
#include "icons.c"
#include "fs.c"
static int dim(int y,int m); static int hasev(int day);
#include "look.c"
#include "apps.c"
#include "settings.c"
#include "apps2.c"
#include "shell.c"
#include "setup.c"
#include "host.h"
typedef long L_; typedef unsigned long long u64;
enum { N_fsync=1, N_renameat, N_unlinkat };
#define P_(x) ((L_)(x))
static int xopen(const char *p,int fl){ return h_open(p,fl); } static L_ xread(int f,void *b,L_ n){ return h_read(f,b,n); } static L_ xwrite(int f,const void *b,L_ n){ return h_write(f,b,n); } static void xclose(int f){ h_close(f); }
static L_ sc(int n,L_ a,L_ b,L_ c,L_ d,L_ e,L_ f){ (void)e; (void)f; (void)c; if(n==N_fsync) return h_fsync((int)a)?0:-1; if(n==N_renameat) return h_rename((const char*)b,(const char*)d)?0:-1; if(n==N_unlinkat) return h_unlink((const char*)b,0)?0:-1; return -1; }
static void *big_(L_ n){ return h_map(n); } static void unbig(void *p,L_ n){ h_unmap(p,n); }

/* ---------- where files may be touched: only inside the places Android gave us ---------- */
static char mnt[NVOL][200]; static int opgen=1;
static const char *rofs(const char *p){ for(int v=2;v<NVOL;v++) if(mnt[v][0]){ int j=0; while(mnt[v][j]&&p[j]==mnt[v][j]) j++; if(!mnt[v][j]&&p[j]=='/'&&p[j+1]) return p; } return 0; }
static int dotdot(const char *p){ for(;*p;p++) if(p[0]=='/'&&((p[1]=='.'&&p[2]=='.'&&(p[3]=='/'||!p[3]))||p[1]=='/')) return 1; return 0; }
int hal_fs(int op,const char *a,const char *b){ opgen++; if(!rofs(a)||dotdot(a)) return 0; if(op==FO_MKDIR) return h_mkdir(a); if(op==FO_RENAME) return b&&rofs(b)&&!dotdot(b)&&!h_there(b)&&h_rename(a,b); if(op==FO_UNLINK) return h_unlink(a,0); if(op==FO_RMDIR) return h_unlink(a,1); return 0; }
static int wfile(const char *path,const char *tmp,const void *p,int n){ int f=xopen(tmp,1|0x40|0x200); if(f<0) return 0; const u8 *q=p; int left=n; while(left>0){ L_ r=xwrite(f,q,left); if(r<=0){ xclose(f); h_unlink(tmp,0); return 0; } q+=r; left-=(int)r; } h_fsync(f); xclose(f); if(!h_rename(tmp,path)){ h_unlink(tmp,0); return 0; } return 1; }

static int num(const char *s){ int v=0; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; return v; }
#include "png.c"
#define OWN_PIC
static void lx_pic(int node,int slot);
#include "real.c"
static void lx_pic(int node,int slot){ char p[700]; realp(node,p); int w=0,h=0; if(!p[0]||!h_decode(p,slot,PICMAX,os_xbuf(slot),&w,&h)) w=h=0; os_xpic(node,slot,w,h); }

static void spaceof(int v){ if(v<2||!mnt[v][0]) return; float t=0,f=0; h_space(mnt[v],&t,&f); if(t>0) os_space(v,t,f); }

/* ---------- hearts on real files are kept by path, because the list of files is read again at every start ---------- */
static u32 fav[4000]; static u8 favSeen[4000]; static int favN; static u32 phash(const char *s){ u32 h=2166136261u; while(*s) h=(h^(u8)*s++)*16777619u; return h|1; }
static void fav_save(void){ static u32 o[4000]; int n=0; for(int k=0;k<favN;k++) if(!favSeen[k]) o[n++]=fav[k]; for(int i=1;i<FN&&n<4000;i++) if(dk.nd[i].type&&dk.nd[i].src>=2&&dk.nd[i].fl&FL_FAV){ char p[700]; realp(i,p); if(p[0]) o[n++]=phash(p); } if(n||favN) h_save(2,o,n*4); }
static void fav_load(void){ static int on; if(on) return; on=1; favN=h_load(2,fav,sizeof fav)/4; }

/* ---------- storage ---------- */
static void xsync(int force);
void hal_save(int s,const void *p,int n){ if(s==0) xsync(1); h_save(s,p,n); if(s==1) fav_save(); }
int hal_load(int s,void *p,int max){ return h_load(s,p,max); }
static int mkdirs(char *d){ for(int i=(int)slen(mnt[4])+1;d[i];i++) if(d[i]=='/'){ d[i]=0; h_mkdir(d); d[i]='/'; } return h_mkdir(d); }
/* what DottiOS made itself leaves as an ordinary file: drawings as PNG, recordings as WAV */
static int turnout(const char *name,const void *p,int n,char *dir,char *full){
  char nm[FNL+8]={0}; int k=slen(name); if(k>FNL-6) k=FNL-6; memcpy(nm,name,k); for(char *c=nm;*c;c++) if(*c=='/'||*c==':'||*c=='?'||*c=='*'||*c=='"'||*c=='<'||*c=='>'||*c=='|'||*c=='\\') *c='-'; char ex[12]={0}; const char *e=ext(nm); int kind=seq(e,".qoi")?1:seq(e,".rec")?2:0; if(slen(e)<10) cat(ex,e); nm[slen(nm)-slen(ex)]=0; const u8 *w=p; u8 *z=0; L_ zn=0;
  if(kind==1){ ex[0]=0; cat(ex,".png"); zn=PICMAX*4L+100000; z=big_(zn); n=z?png(p,n,z,(int)zn):0; w=z; } else if(kind==2){ ex[0]=0; cat(ex,".wav"); zn=44+n*2L; z=big_(zn); if(!z) return 0; memcpy(z,"RIFF",4); int f[10]={36+n*2,0x45564157,0x20746d66,16,0x10001,16000,32000,0x100002,0x61746164,n*2}; memcpy(z+4,f,40); const u8 *q=p; short *t=(short*)(z+44); for(int i=0;i<n;i++) t[i]=(short)mu(q[i]); n=(int)zn; w=z; }
  int ok=0; if(n>0) for(int i=1;i<500;i++){ full[0]=0; cat(full,dir); cat(full,"/"); cat(full,nm); if(i>1){ cat(full," "); cati(full,i); } cat(full,ex); if(h_there(full)) continue; char t[760]={0}; cat(t,full); cat(t,".part"); ok=wfile(full,t,w,n); break; } unbig(z,zn); return ok; }
void hal_export(const char *name,const void *p,int n){ const char *e=ext(name); if(!mnt[4][0]||caps&(CAP_LOCKED|CAP_PART)){ notify(A_FILES,tr("Allow file access first"),tr("Settings"),0); return; } char d[260]={0},f[700]; cat(d,mnt[4]); cat(d,seq(e,".qoi")?"/Pictures/DottiOS":seq(e,".rec")?"/Recordings/DottiOS":"/Download"); mkdirs(d); opgen++; if(turnout(name,p,n,d,f)){ h_java(101,0,0,f); notify(A_FILES,tr("Saved to this phone"),f+slen(mnt[4])+1,0); } else notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0); }

/* ---------- slow work: one job between two frames ---------- */
static struct { int op,a,b; } dq[8]; static int dqn; static char dqs[60000];
void hal_x(int op,int a,int b,const void *p,int n){
  char t[700],u[1420]; t[0]=u[0]=0;
  if(op==XPUT){ realp(a,t); if(!rofs(t)||dotdot(t)) return; opgen++; cat(u,t); cat(u,".part"); if(!wfile(t,u,p,n)) notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0); return; }
  if(op==XTEXT){ realp(a,t); os_xtext(a,t[0]?xread_all(t,qbuf,b):-1); return; }
  if(op==XPIC||op==XOPENM||op==XVIEW||(op==XHTML&&a>0)){ if(dk.nd[a].src>=2) realp(a,t); h_java(op,a,b,t); return; }
  if(op==XCOPY&&dk.nd[a].src>=2&&dk.nd[b].src>=2){ realp(a,u); realp(b,t); if(!rofs(u)||!rofs(t)||dotdot(t)){ os_xdone(b,0,0,0); return; } opgen++; cat(u,"\n"); cat(u,t); h_java(op,a,b,u); return; }
  if(op==XSHARE&&a>0){ if(dk.nd[a].src>=2) realp(a,t); else { char d[260]={0}; cat(d,h_cache()); if(!turnout(dk.nd[a].name,fs_data(a),dk.nd[a].len,d,t)) return; } h_java(op,a,b,t); return; }
  if(op==XCOPY||op==XZIP||op==XUNZIP){ if(dqn<8){ dq[dqn].op=op; dq[dqn].a=a; dq[dqn++].b=b; if(op==XZIP){ int k=n<59999?n:59999; memcpy(dqs,p,k); dqs[k]=0; } } else if(op==XCOPY) os_xdone(b,0,0,0); else os_xmade(a,0,0,0); return; }
  if(op==XHTMLBOX){ if(a&&p){ const float *f=p; for(int i=0;i<4;i++){ cati(t,(int)(f[i]*S)); cat(t," "); } } h_java(op,a,b,t); return; }
  if(op==XEXPORT||op==XDEL||op==XADD) return;
  if(p&&n>0){ int k=n<1400?n:1400; memcpy(u,p,k); u[k]=0; } h_java(op,a,b,u);
}
static void lx_work(void){ if(!dqn) return; int op=dq[0].op,a=dq[0].a,b=dq[0].b; dqn--; for(int i=0;i<dqn;i++) dq[i]=dq[i+1]; opgen++; if(op==XCOPY){ lx_copy(a,b); spaceof(fs_vol(b)); } else if(op==XZIP){ lx_zip(a,dqs); spaceof(fs_vol(a)); } else { lx_unzip(a,b); spaceof(fs_vol(b)); } opgen++; dirty=1; }

/* ---------- small things ---------- */
u32 hal_us(void){ return h_us(); } static int acaps; int hal_caps(void){ return acaps; } int hal_power(int w){ (void)w; return 0; } void hal_light(int p){ (void)p; }
void hal_vib(int ms){ h_java(100,ms,0,""); } void hal_import(int k){ h_java(102,k,0,""); } void hal_rec(int on){ h_java(103,on,0,""); } void hal_torch(int on){ h_java(104,on,0,""); }
void hal_sound(int k,float f,int ms){ h_sound(k,f,ms); } void hal_play(const void *p,int n){ h_voice(p,n); }

/* ---------- the list of real files. Android looks through the storage in the background and hands over what it found;
   files that were there before keep their place, so an open picture stays open ---------- */
static int hh_[65536],hn_[FN]; static u32 hkey(int par,const char *s){ u32 h=(u32)par*2654435761u; while(*s) h=(h^(u8)*s++)*16777619u; return (h^h>>16)&65535; }
void a_root(int v,const char *p){ int k=slen(p); if(v<2||v>=NVOL||k>199) return; memset(mnt[v],0,200); memcpy(mnt[v],p,k); MNT[v]=mnt[v]; } int a_gen(void){ return opgen; } void a_scanning(int on){ if(scanOn!=on){ scanOn=on; dirty=1; } }
void a_gone(int v){ for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].src==v) dk.nd[i].type=0; spT[v]=spF[v]=0; mnt[v][0]=0; MNT[v]=""; fchanged(); }
int a_merge(int v,Scan *s,int gen,int last){
  if(gen!=opgen||jn>jh||dqn) return 0; fav_load(); int root=0,chg=0; static u8 seen[FN]; memset(seen,0,sizeof seen); memset(hh_,0,sizeof hh_); for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].src==v){ if(dk.nd[i].fl&FL_ROOT){ root=i; continue; } u32 h=hkey(dk.nd[i].parent,dk.nd[i].name); hn_[i]=hh_[h]; hh_[h]=i; }
  int g0=dkgen; if(!root){ root=fs_new(0,VNM[v],1,v); if(root<0) return 1; dk.nd[root].fl|=FL_ROOT; chg=1; } seen[root]=1; int *map=big_(sizeof(int)*(L_)(s->n+1)); if(!map) return 1; int full=0;
  for(int k=0;k<s->n;k++){ Ent *e=s->e+k; int par=e->parent<0?root:map[e->parent]; map[k]=-1; if(par<0) continue; if(e->type==3){ map[k]=D_BIN; continue; } const char *nm=s->names+e->name; int i=hh_[hkey(par,nm)]; while(i&&!(dk.nd[i].parent==par&&seq(dk.nd[i].name,nm))) i=hn_[i]; if(i&&dk.nd[i].type!=e->type){ dk.nd[i].type=0; i=0; chg=1; }
    if(!i){ i=fs_new(par,nm,e->type,v); if(i<0){ full=1; continue; } chg=1; u32 h=hkey(par,nm); hn_[i]=hh_[h]; hh_[h]=i; dk.nd[i].time=0; dk.nd[i].len=-1; if(par==root&&e->type==1&&(seq(nm,"Android")||seq(nm,"DottiOS"))) dk.nd[i].fl|=FL_SYS; if(favN&&e->type==2){ char p[700]; realp(i,p); u32 q=phash(p); for(int z=0;z<favN;z++) if(fav[z]==q){ dk.nd[i].fl|=FL_FAV; favSeen[z]=1; } } }
    map[k]=i; seen[i]=1; Node *n=dk.nd+i; int big=e->size>2000000000ll,len=(int)(big?e->size/1024:e->size); if(n->time!=e->time||n->len!=len||n->big!=big){ n->time=e->time; n->len=len; n->big=big; n->fl&=~FL_BAD; chg=1; } if(par==D_BIN&&e->org&&n->org<0) n->org=-2-k; }
  if(last) for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].src==v&&!seen[i]&&!(dk.nd[i].fl&FL_WAIT)){ dk.nd[i].type=0; chg=1; }
  /* files in the bin: find the folder they came from again */
  for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].src==v&&dk.nd[i].org<=-2){ const char *q=s->names+s->e[-2-dk.nd[i].org].org; int at=root,j=0; while(mnt[v][j]&&q[j]==mnt[v][j]) j++; if(mnt[v][j]) at=-1; else q+=j; while(at>0&&*q){ while(*q=='/') q++; char c[FNL]={0}; int m=0; while(*q&&*q!='/'){ if(m<FNL-1) c[m++]=*q; q++; } if(m) at=fs_find(at,c); } dk.nd[i].org=at>0?at:-1; }
  unbig(map,sizeof(int)*(L_)(s->n+1)); dkgen=g0; if(chg) fchanged(); if(last){ spaceof(v); if(full||s->over){ static int told; if(!told++) notify(A_FILES,tr("Too many files to show"),tr("The Android app shows the first 28000 files"),0); } } return 1; }

/* ---------- called by host.c ---------- */
void a_caps(int c){ acaps=c; if(scr.w) os_setcaps(c); } void a_name(const char *k){ kname[0]=0; int n=slen(k); if(n<40) cat(kname,k); }
#include "feed.c"
int a_frame(u32 ms,int local){ lx_work(); if(scr.w) xsync(0); return os_frame(ms,local); }
int a_idle(int used){ if(anim||dirty||dqn) return used<15?15-used:0; int w=1000-(int)(now%1000); if(alarmN&&w>40) w=40; if((saveAt||diskAt)&&w>200) w=200; return w; }
/* ---------- glass ---------- */
void a_gl(int on){ if(glOK==on) return; glOK=on; theme(); allDirty=1; dirty=1; } void a_glms(float ms,int q){ gperf=ms; sv.x.y.glq=(u8)q; }
static int a_glass_on(void){ return glOK&&sv.x.y.gl<2&&!sv.x.y.grm&&!a_video()&&glmem(); }
static float gs01(int i){ static const float D[6]={.62f,.62f,.16f,.30f,.62f,.6f}; int v=sv.x.y.gset[i]; return v?(v-1)/100.f:D[i]; }
void a_gframe(GFrame *f){ static GGlass keep; (void)keep; memset(f,0,sizeof *f); f->w=scr.w; f->h=scr.h; f->px[0]=scr.px; f->nr=nR; f->rc=&dR[0].x0; f->bright=bright_()/256.f; f->warm=warmOn?1+sv.x.nlS%3:0; f->mode=sv.x.y.gl==1?2:1; f->n=1; if(!glassOn||nlv<2) return; f->n=nlv; for(int i=1;i<nlv;i++) f->px[i]=layp[i];
  f->set[0]=gs01(0); f->set[1]=gs01(1)*1.6f; f->set[2]=gs01(2); f->set[3]=gs01(3)*(1.6f-gs01(0)); f->set[4]=gs01(4)*1.5f; f->set[5]=sv.x.rm?0:gs01(5)*1.6f; f->set[6]=.55f;
  for(int i=0;i<ncmd&&f->ng<GMAX;i++){ Cmd *m=cmds+i; if(m->k!=C_GLASS) continue; GGlass *g=f->g+f->ng++; g->x=(m->a[0]+m->ox)*m->S; g->y=(m->a[1]+m->oy)*m->S; g->w=m->a[2]*m->S; g->h=m->a[3]*m->S; g->r=m->a[4]*m->S; g->al=m->al; g->light=m->i; g->lv=lvOf[i]; g->ns=m->j; g->seg=farena+m->s.w; g->sx=m->ox; g->sy=m->oy; g->sk=m->S; g->c[0]=m->x0; g->c[1]=m->y0; g->c[2]=m->x1; g->c[3]=m->y1; } }
int a_nrect(int **r){ *r=&dR[0].x0; return nR; } u32 *a_pixels(int *w,int *h){ *w=scr.w; *h=scr.h; return scr.px; } void a_redraw(void){ allDirty=1; dirty=1; } int a_thumb(void){ return TS; }
int a_video(void){ if(app==A_CAM&&apSt==2&&camOn==2&&spA<0) return 2; return md.node&&md.vid&&vOpen==md.node&&app==A_VIDEO&&apSt==2&&spA<0&&md.st>=2&&md.st<=4; }
/* Android plays the video on a layer below; DottiOS leaves that part black and the app makes black see-through */
void a_media(int st,int pos,int dur){ if(md.vid&&st>=2&&st<=4){ for(int i=0;i<4;i++) picb[2][i]=0; os_media(st,pos,dur,2,2); } else os_media(st,pos,dur,0,0); }
u8 *os_big(void){ return (u8*)picb; } int os_bigsize(void){ return sizeof picb; } u8 *os_buf(void){ return qbuf; } int os_bufsize(void){ return sizeof qbuf; }
void os_flush(void){ if(!scr.w) return; if(app==A_PAINT&&apSt==2) paint_keep(); if(edDirty) ed_save(); restart(); }
void os_setcaps(int c){ if(c!=caps){ caps=c; layout_fix(); dirty=1; } }
