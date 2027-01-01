/* DottiOS files. One table holds every file and folder:
   source 0  kept inside DottiOS (notes, drawings, recordings), saved as one block
   source 1  real files the person added in the browser; the page keeps their contents
   source 2  the SD card, source 3 a USB drive, source 4 the phone's own storage (Android app): read from the place itself at every start */
#define NVOL 5
#ifdef BARE
#define DSZ (3<<20)
#define FN 700
#else
#define DSZ (10<<20)
#ifdef PHONEAPP
#define FN 30000
#define FNL 160
#else
#define FN 4000
#endif
#endif
#ifndef FNL
#define FNL 60
#endif
typedef struct { char name[FNL]; short parent; u8 type,fl; int off,len,time; short org; u8 src,big; } Node;   /* type 0 free, 1 folder, 2 file. len is in bytes, or in KB when big */
enum { FL_FAV=1, FL_ROOT=2, FL_BAD=4, FL_SYS=8, FL_WAIT=16 };
typedef struct { char name[40]; short parent; u8 type,kind; int off,len,time; } Node1;                         /* the 0.1 and 0.2 layout */
typedef struct { u32 magic; int ver,used,rsv; Node nd[FN]; u8 data[DSZ]; } Disk;
static int scanOn;                                                     /* the phone is being looked through right now */
static Disk dk; static u32 diskAt; static int dkgen=1;
#define DMAGIC 0x4b534444
enum { D_ROOT, D_DOCS, D_PICS, D_RECS, D_DOWN, D_BIN };
/* work on real files is done by the page or the phone, and answered later through the os_x functions */
enum { XADD=1, XDEL, XCOPY, XPIC, XTEXT, XPUT, XOPENM, XPLAY, XSEEK, XCLOSEM, XVOL, XEXPORT, XZIP, XUNZIP, XHTML, XHTMLBOX, XTAB, XGEO, XWX, XSHARE, XSPEED, XASK, XPERM, XVIEW };
enum { FO_MKDIR=1, FO_RENAME, FO_UNLINK, FO_RMDIR };
void hal_x(int op,int a,int b,const void *p,int n);
int  hal_fs(int op,const char *a,const char *b);
static void notify(int ap,const char *a,const char *b,int arg);
static int disk_size(void){ return (int)(sizeof(Disk)-DSZ)+dk.used; }
static void fchanged(void){ dirty=1; dkgen++; } static void dchanged(void){ diskAt=now+900; if(!diskAt) diskAt=1; fchanged(); }
static float fbytes(int i){ return dk.nd[i].big?dk.nd[i].len*1024.f:dk.nd[i].len; }
static int fs_find(int parent,const char *name){ for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].parent==parent&&seq(dk.nd[i].name,name)) return i; return -1; }
static int fs_under(int i,int dir){ for(int k=0;i>0&&k<64;k++){ if(i==dir) return 1; i=dk.nd[i].parent; } return dir==0; }
/* where a file really is on the card */
static const char *MNT[8]={"","","/sd","/usb","","","",""}; static const char *VNM[NVOL]={"Inside DottiOS","","SD card","USB drive","Phone storage"};
#ifdef PHONEAPP
static const u8 VORD[4]={4,2,3,0};
#else
static const u8 VORD[4]={0,2,3,4};
#endif
static int frov;                                                       /* the last path did not fit: nothing may be done with it */
static void fs_real(int i,char *o,int max){ if(i<=0){ frov=1; return; } if(dk.nd[i].fl&FL_ROOT){ frov=0; cat(o,MNT[dk.nd[i].src&7]); return; } if(dk.nd[i].parent==D_BIN&&dk.nd[i].src>=2){ frov=0; cat(o,MNT[dk.nd[i].src&7]); cat(o,"/DottiOS/Trash/"); cat(o,dk.nd[i].name); return; } fs_real(dk.nd[i].parent,o,max); if(!frov&&slen(o)+slen(dk.nd[i].name)+2<max){ cat(o,"/"); cat(o,dk.nd[i].name); } else { frov=1; o[0]=0; } }
static int fs_op(int op,int i,const char *b){ char p[700]={0}; fs_real(i,p,690); return frov?0:hal_fs(op,p,b); }
/* DottiOS's own folder and Android's folder on a card are read-only unless the person says otherwise */
static int fs_sys(int i){ if(i>=0&&i<=D_BIN) return 1; for(int k=0;i>0&&k<64;k++){ if(dk.nd[i].fl&(FL_ROOT|FL_SYS)) return !(dk.nd[i].fl&FL_SYS)||!sv.x.adv; i=dk.nd[i].parent; if(!(i>0&&(dk.nd[i].fl&FL_SYS))) { if(i<=0||!(dk.nd[i].fl&FL_SYS)) { int q=i,s=0; while(q>0){ s|=dk.nd[q].fl&FL_SYS; q=dk.nd[q].parent; } return s&&!sv.x.adv; } } } return 0; }
static int fs_new(int parent,const char *name,int type,int src){
  static int hint=1; for(int z=1;z<FN;z++){ int i=hint; hint=hint+1<FN?hint+1:1; if(dk.nd[i].type) continue; Node *n=dk.nd+i; memset(n,0,sizeof *n); int k=slen(name); if(k>(src<2?59:FNL-1)) k=src<2?59:FNL-1; while(k<slen(name)&&k>0&&((u8)name[k]&0xc0)==0x80) k--; memcpy(n->name,name,k); n->parent=parent; n->type=type; n->src=src; n->time=lt; n->off=dk.used; n->org=-1; if(src<2) dchanged(); else fchanged(); return i; } return -1; }
static int fs_mk(int parent,const char *name,int type){ int e=fs_find(parent,name); if(e>0) return e; int s=dk.nd[parent].src; if(parent<=0||s<2) s=0; int i=fs_new(parent,name,type,s); if(i>0&&s>=2&&type==1&&!fs_op(FO_MKDIR,i,0)){ dk.nd[i].type=0; return -1; } return i; }
static int fs_write(int i,const void *p,int len){                       /* replaces the whole file */
  if(i<=0||len<0) return 0; Node *n=dk.nd+i; if(n->src){ if(len){ hal_x(XPUT,i,0,p,len); } n->len=len; n->big=0; n->time=lt; if(n->src<2) dchanged(); else fchanged(); return 1; }
  if(dk.used-n->len+len>DSZ) return 0;
  if(n->len){ memmove(dk.data+n->off,dk.data+n->off+n->len,dk.used-n->off-n->len); dk.used-=n->len; for(int j=1;j<FN;j++) if(dk.nd[j].type&&!dk.nd[j].src&&j!=i&&dk.nd[j].off>n->off) dk.nd[j].off-=n->len; }
  n->off=dk.used; n->len=len; memcpy(dk.data+n->off,p,len); dk.used+=len; n->time=lt; dchanged(); return 1;
}
static u8 *fs_data(int i){ static u8 nil[64]; return dk.nd[i].src?nil:dk.data+dk.nd[i].off; }
static void fs_del(int i){ if(i<=D_BIN) return; Node *n=dk.nd+i; int s=n->src; if(n->fl&FL_ROOT) return; if(n->type==1) for(int j=1;j<FN;j++) if(dk.nd[j].type&&dk.nd[j].parent==i) fs_del(j);
  if(s==0){ if(n->type==2) fs_write(i,0,0); } else if(s==1) hal_x(XDEL,i,0,0,0); else if(!fs_op(n->type==1?FO_RMDIR:FO_UNLINK,i,0)){ return; } n->type=0; if(s<2) dchanged(); else fchanged(); }
static const char *ext(const char *s){ const char *e=""; for(;*s;s++) if(*s=='.') e=s; return e; }
static void fs_uniq(int dir,const char *base,const char *ex,char *o){ for(int k=1;;k++){ o[0]=0; char b[FNL]; int n=slen(base),m=FNL-14; if(n>m){ n=m; while(n>0&&((u8)base[n]&0xc0)==0x80) n--; } memcpy(b,base,n); b[n]=0; cat(o,b); if(k>1){ cat(o," "); cati(o,k); } cat(o,ex); if(fs_find(dir,o)<0) return; } }
static void fs_uniqn(int dir,const char *name,char *o){ char b[FNL+4],x[12]; const char *e=ext(name); int n=slen(name),l=slen(e),k=n-l; if(l>9||k<=0){ k=n; l=0; } memcpy(x,e,l); x[l]=0; if(k>FNL-1){ k=FNL-1; while(k>0&&((u8)name[k]&0xc0)==0x80) k--; } memcpy(b,name,k); b[k]=0; fs_uniq(dir,b,x,o); }          /* the ending is copied first: o may be the same place as name */
static void fs_path(int i,char *o){ if(i<=0){ cat(o,"/"); return; } fs_path(dk.nd[i].parent,o); if(slen(o)>1) cat(o,"/"); if(slen(o)<150) cat(o,dk.nd[i].name); }
static int fs_vol(int i){ return i<=0?0:dk.nd[i].src>=2?dk.nd[i].src:0; }
static int fs_ren(int i,const char *nm){ if(!nm[0]||fs_find(dk.nd[i].parent,nm)>=0) return 0; for(const char *c=nm;*c;c++) if(*c=='/') return 0; if(dk.nd[i].src>=2){ char p[700]={0}; if(slen(nm)>=FNL-1) return 0; fs_real(dk.nd[i].parent,p,500); if(frov) return 0; cat(p,"/"); cat(p,nm); if(!fs_op(FO_RENAME,i,p)) return 0; } int k=slen(nm); if(k>FNL-1)k=FNL-1; memset(dk.nd[i].name,0,FNL); memcpy(dk.nd[i].name,nm,k); if(dk.nd[i].src<2) dchanged(); else fchanged(); return 1; }
/* move inside one place. Between places it is a copy first, see job_add */
static int fs_move(int i,int dir){ if(i<=D_BIN||dir<0||(fs_under(dir,i)&&dir)||dk.nd[i].fl&FL_ROOT) return 0; char n[FNL+8]; int s=dk.nd[i].src; if(s>=2&&dir!=D_BIN&&fs_vol(dir)!=s) return 0; if(s<2&&fs_vol(dir)) return 0; memset(n,0,sizeof n); memcpy(n,dk.nd[i].name,FNL);
  if(fs_find(dir,n)>=0||(s>=2&&dir==D_BIN)) fs_uniqn(dir,dk.nd[i].name,n); if(s>=2){ char p[700]={0}; if(dir==D_BIN){ cat(p,MNT[s]); cat(p,"/DottiOS"); hal_fs(FO_MKDIR,p,0); cat(p,"/Trash"); hal_fs(FO_MKDIR,p,0); } else { fs_real(dir,p,500); if(frov) return 0; } cat(p,"/"); cat(p,n); if(!fs_op(FO_RENAME,i,p)) return 0; }
  dk.nd[i].org=dir==D_BIN?dk.nd[i].parent:-1; memset(dk.nd[i].name,0,FNL); memcpy(dk.nd[i].name,n,FNL-1); dk.nd[i].parent=dir; if(s<2) dchanged(); else fchanged(); return 1; }
static int fs_restore(int i){ int o=dk.nd[i].org; if(o<0||o>=FN||(o&&dk.nd[o].type!=1)||fs_under(o,D_BIN)&&o){ o=D_DOCS; if(dk.nd[i].src>=2){ o=-1; for(int k=1;k<FN;k++) if(dk.nd[k].type==1&&dk.nd[k].fl&FL_ROOT&&dk.nd[k].src==dk.nd[i].src) o=k; } } return o>=0&&fs_move(i,o); }
#ifdef PHONEAPP
#define HEICX " heic heif"
#else
#define HEICX
#endif
enum { K_DIR, K_TEXT, K_PIC, K_REC, K_OTHER, K_VID, K_MUS, K_DOC, K_ZIP, K_WEB, NKIND };
static int extin(const char *e,const char *l){ char b[12]; int n=0; if(*e=='.') e++; while(*e&&n<9){ char c=*e++; b[n++]=c>='A'&&c<='Z'?c+32:c; } if(!n||*e) return 0; b[n]=0; while(*l){ int i=0; while(b[i]&&l[i]==b[i]) i++; if(!b[i]&&(l[i]==' '||!l[i])) return 1; while(*l&&*l!=' ') l++; while(*l==' ') l++; } return 0; }
static int nkind(const char *name,int src){ const char *e=ext(name); if(!e[0]) return K_OTHER; if(extin(e,"txt md log csv json ini xml srt")) return K_TEXT; if(src?extin(e,"jpg jpeg png gif webp bmp avif jfif" HEICX):extin(e,"qoi")) return K_PIC; if(!src&&extin(e,"rec")) return K_REC; if(extin(e,"mp4 webm mkv mov m4v 3gp avi mpg mpeg")) return K_VID; if(extin(e,"mp3 m4a ogg oga opus wav flac aac amr mid")) return K_MUS; if(extin(e,"pdf doc docx odt rtf xls xlsx ods ppt pptx epub")) return K_DOC; if(extin(e,"zip")) return K_ZIP; if(extin(e,"html htm svg")) return K_WEB; return K_OTHER; }
static int fkind(int i){ return dk.nd[i].type==1?K_DIR:nkind(dk.nd[i].name,dk.nd[i].src); }
static void fsizef(char *o,float n){ o[0]=0; static const char *U[4]={" KB"," MB"," GB"," TB"}; if(n<1024){ cati(o,(int)n); cat(o," B"); return; } int k=0; n/=1024; while(n>=1000&&k<3){ n/=1024; k++; } if(k==0||n>=100) cati(o,(int)(n+.5f)); else { cati(o,(int)n); cat(o,LANG?",":"."); cati(o,(int)(n*10)%10); } cat(o,U[k]); }
static void fsize(char *o,int n){ fsizef(o,n); }
static void disk_format(void){ for(int i=1;i<FN;i++) if(dk.nd[i].type==2&&dk.nd[i].src==1) hal_x(XDEL,i,0,0,0); static Node keep[2]; int nk=0; (void)keep; (void)nk;
  Node *v=dk.nd; int sdn=0; for(int i=1;i<FN;i++) if(v[i].type&&v[i].src>=2) sdn=1; if(sdn){ for(int i=D_BIN+1;i<FN;i++) if(v[i].type&&v[i].src<2) v[i].type=0; dk.used=0; for(int i=1;i<=D_BIN;i++) v[i].len=0; dchanged(); return; }        /* a card is never erased from here */
  memset(&dk,0,sizeof(Disk)-DSZ); dk.magic=DMAGIC; dk.ver=2; static const char *D[]={"","Documents","Pictures","Recordings","Downloads","Bin"}; for(int i=1;i<6;i++) fs_mk(0,D[i],1); }
#define HDR ((int)(sizeof(Disk)-DSZ))
#define HDR1 (16+400*(int)sizeof(Node1))
static int disk_ok(const Disk *q,int n){ int ok=n>=HDR&&q->magic==DMAGIC&&q->ver==2&&q->used>=0&&q->used<=DSZ&&n>=HDR+q->used; if(ok) for(int i=1;i<FN;i++) if(q->nd[i].type&&((!q->nd[i].src&&(q->nd[i].off<0||q->nd[i].len<0||q->nd[i].len>q->used||q->nd[i].off>q->used-q->nd[i].len))||q->nd[i].parent<0||q->nd[i].parent>=FN||q->nd[i].name[FNL-1]||q->nd[i].src>4)) ok=0; return ok; }
/* reads the old layout, also from old backups. src may be the disk itself */
static int disk_old(const void *src,int n){
  const u32 *h=src; int used=(int)h[2]; if(n<HDR1||h[0]!=DMAGIC||h[1]!=1||used<0||used>DSZ||n<HDR1+used) return 0; static Node1 o[400]; memcpy(o,(const u8*)src+16,sizeof o);
  for(int i=1;i<400;i++) if(o[i].type&&(o[i].off<0||o[i].len<0||o[i].len>used||o[i].off>used-o[i].len||o[i].parent<0||o[i].parent>=400||o[i].name[39])) return 0;
  memmove(dk.data,(const u8*)src+HDR1,used); memset(&dk,0,HDR); dk.magic=DMAGIC; dk.ver=2; dk.used=used; for(int i=0;i<400;i++) if(o[i].type){ Node *q=dk.nd+i; memcpy(q->name,o[i].name,40); q->parent=o[i].parent; q->type=o[i].type; q->off=o[i].off; q->len=o[i].len; q->time=o[i].time; q->org=-1; }
  return 1; }
#ifdef PHONEAPP
/* the browser's layout: what the app saves and puts in a backup, so a backup moves between the two */
#define WFN 4000
typedef struct { char name[60]; short parent; u8 type,fl; int off,len,time; short org; u8 src,big; } NodeW; typedef struct { u32 magic; int ver,used,rsv; NodeW nd[WFN]; u8 data[DSZ]; } DiskW;
#define HDRW ((int)(sizeof(DiskW)-DSZ))
static int disk_pack(u8 *o){ static short to[FN]; DiskW *w=(DiskW*)o; memset(w,0,HDRW); w->magic=DMAGIC; w->ver=2; w->used=dk.used; int k=D_BIN+1; for(int i=0;i<FN;i++){ to[i]=i<=D_BIN?i:0; if(i>D_BIN&&dk.nd[i].type&&!dk.nd[i].src&&k<WFN) to[i]=k++; }
  for(int i=1;i<FN;i++) if(to[i]&&dk.nd[i].type){ Node *n=dk.nd+i; NodeW *q=w->nd+to[i]; memcpy(q->name,n->name,59); q->parent=n->parent>0?to[n->parent]:0; if(n->parent>0&&!q->parent) q->parent=D_DOCS; q->type=n->type; q->fl=n->fl; q->off=n->off; q->len=n->len; q->time=n->time; q->org=n->org>0?to[n->org]:n->org; q->big=n->big; } memcpy(o+HDRW,dk.data,dk.used); return HDRW+dk.used; }
static int diskw_ok(const DiskW *q,int n){ if(n<HDRW||q->magic!=DMAGIC||q->ver!=2||q->used<0||q->used>DSZ||n<HDRW+q->used) return 0; for(int i=1;i<WFN;i++) if(q->nd[i].type&&((!q->nd[i].src&&(q->nd[i].off<0||q->nd[i].len<0||q->nd[i].len>q->used||q->nd[i].off>q->used-q->nd[i].len))||q->nd[i].parent<0||q->nd[i].parent>=WFN||q->nd[i].name[59])) return 0; return 1; }
static void disk_unpack(const DiskW *w){ memset(&dk,0,sizeof(Disk)-DSZ); dk.magic=DMAGIC; dk.ver=2; dk.used=w->used; for(int i=1;i<WFN;i++) if(w->nd[i].type&&!w->nd[i].src){ const NodeW *q=w->nd+i; Node *n=dk.nd+i; memcpy(n->name,q->name,59); n->parent=q->parent; n->type=q->type; n->fl=q->fl; n->off=q->off; n->len=q->len; n->time=q->time; n->org=q->org; n->big=q->big; } memmove(dk.data,(const u8*)w+HDRW,w->used); }
#endif
static int disk_oldok(const void *src,int n){ const u32 *h=src; return n>=HDR1&&h[0]==DMAGIC&&h[1]==1&&n>=HDR1+(int)h[2]; }
static void disk_clean(void){ for(int i=1;i<FN;i++) if(dk.nd[i].type&&(dk.nd[i].src>=2||dk.nd[i].fl&FL_WAIT)) dk.nd[i].type=0; for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].parent&&!dk.nd[dk.nd[i].parent].type) dk.nd[i].parent=D_DOCS; }
#ifdef PHONEAPP
static DiskW dkw; static void disk_put(void){ hal_save(1,&dkw,disk_pack((u8*)&dkw)); }
static void disk_load(void){ int n=hal_load(1,&dkw,sizeof dkw); if(diskw_ok(&dkw,n)) disk_unpack(&dkw); else { for(int i=1;i<FN;i++) dk.nd[i].type=0; disk_format(); } disk_clean(); diskAt=0; dkgen++; }
#else
static void disk_put(void){ hal_save(1,&dk,disk_size()); }
static void disk_load(void){ int n=hal_load(1,&dk,sizeof dk); if(!disk_ok(&dk,n)){ if(!disk_old(&dk,n)){ for(int i=1;i<FN;i++) dk.nd[i].type=0; disk_format(); } } disk_clean(); diskAt=0; dkgen++; }
#endif

/* a file's name as people see it, without the ending */
static const char *fnm(int i){ static char r[4][FNL]; static int k; char *o=r[k++&3]; int q=fkind(i),n=slen(dk.nd[i].name),e=q==K_DIR||q==K_OTHER||q==K_DOC||q==K_ZIP?0:slen(ext(dk.nd[i].name)); if(e<n) n-=e; memcpy(o,dk.nd[i].name,n); o[n]=0; return o; }

/* ---------- pictures: the QOI format, written from its public specification ---------- */
static u8 qbuf[3<<20];
static int qoi_enc(const u32 *px,int w,int h,u8 *o,int max){
  static const u8 hd[4]={'q','o','i','f'}; memcpy(o,hd,4); int p=4; for(int k=0;k<2;k++){ int v=k?h:w; o[p++]=v>>24; o[p++]=v>>16; o[p++]=v>>8; o[p++]=v; } o[p++]=3; o[p++]=0;
  u32 ix[64]; memset(ix,0xff,sizeof ix); u32 pr=0; int run=0,n=w*h; 
  for(int i=0;i<n;i++){ if(p>max-16) return 0; u32 c=px[i]&0xffffff; if(c==pr){ if(++run==62||i==n-1){ o[p++]=0xc0|(run-1); run=0; } continue; }
    if(run){ o[p++]=0xc0|(run-1); run=0; } int r=c>>16,g=c>>8&255,b=c&255,q=(r*3+g*5+b*7+255*11)&63;
    if(ix[q]==c) o[p++]=q; else { ix[q]=c; int dr=(signed char)(r-(int)(pr>>16)),dg=(signed char)(g-(int)(pr>>8&255)),db=(signed char)(b-(int)(pr&255)),a=dr-dg,e=db-dg;
      if(dr>=-2&&dr<=1&&dg>=-2&&dg<=1&&db>=-2&&db<=1) o[p++]=0x40|(dr+2)<<4|(dg+2)<<2|(db+2); else if(dg>=-32&&dg<=31&&a>=-8&&a<=7&&e>=-8&&e<=7){ o[p++]=0x80|(dg+32); o[p++]=(a+8)<<4|(e+8); } else { o[p++]=0xfe; o[p++]=r; o[p++]=g; o[p++]=b; } } pr=c; }
  for(int i=0;i<7;i++) o[p++]=0; o[p++]=1; return p;
}
static int qoi_size(const u8 *d,int len,int *w,int *h){ if(len<22||d[0]!='q'||d[1]!='o'||d[2]!='i'||d[3]!='f') return 0; *w=d[4]<<24|d[5]<<16|d[6]<<8|d[7]; *h=d[8]<<24|d[9]<<16|d[10]<<8|d[11]; return *w>0&&*h>0&&*w<=4000&&*h<=4000; }
static int qoi_dec(const u8 *d,int len,u32 *o,int maxpx){
  int w,h; if(!qoi_size(d,len,&w,&h)||w*h>maxpx) return 0; u32 ix[64]; memset(ix,0,sizeof ix); u32 c=0; int p=14,run=0;
  for(int i=0;i<w*h;i++){ if(run) run--; else if(p<len-8){ int b=d[p++]; if(b==0xfe){ c=d[p]<<16|d[p+1]<<8|d[p+2]; p+=3; } else if(b==0xff){ c=d[p]<<16|d[p+1]<<8|d[p+2]; p+=4; } else if(b>>6==0) c=ix[b]; else if(b>>6==1) c=((c>>16)+(b>>4&3)-2&255)<<16|((c>>8&255)+(b>>2&3)-2&255)<<8|((c&255)+(b&3)-2&255); else if(b>>6==2){ int e=d[p++],g=(b&63)-32; c=((c>>16)+g-8+(e>>4)&255)<<16|((c>>8&255)+g&255)<<8|((c&255)+g-8+(e&15)&255); } else run=b&63;
      int r=c>>16,g=c>>8&255,bl=c&255; ix[(r*3+g*5+bl*7+255*11)&63]=c; } o[i]=c; }
  return 1;
}
/* decoded picture cache: 0 home wallpaper, 1 lock wallpaper, 2 viewer, 3 widget */
#ifdef BARE
#define PICMAX (480*1040)
#else
#define PICMAX (720*1700)
#endif
static u32 picb[4][PICMAX]; static Surf pic[4]={{picb[0],0,0},{picb[1],0,0},{picb[2],0,0},{picb[3],0,0}}; static int picId[4]={-1,-1,-1,-1},picT[4],picL_[4];
static int picBad[4];
static Surf *picture(int slot,int node){
  if(node<=0||dk.nd[node].type!=2) return 0; Node *n=dk.nd+node; if(picId[slot]==node&&picT[slot]==n->time&&picL_[slot]==n->len) return pic[slot].w?pic+slot:0;
  picId[slot]=node; picT[slot]=n->time; picL_[slot]=n->len; int w,h; pic[slot].w=0; picBad[slot]=0; if(n->src){ hal_x(XPIC,node,slot,0,0); return 0; } if(qoi_size(fs_data(node),n->len,&w,&h)&&qoi_dec(fs_data(node),n->len,picb[slot],PICMAX)){ pic[slot].w=w; pic[slot].h=h; pic[slot].gen=++sgen; return pic+slot; } return 0;
}
/* fill the box with the picture, cropping what does not fit */
static void cover(Surf *s,float x,float y,float w,float h,float r){
  float k=fmx(w/s->w,h/s->h),pw=s->w*k,ph=s->h*k; Clip c=clip(x,y,w,h); if(r<=0){ blit(s,x+(w-pw)/2,y+(h-ph)/2,pw,ph,0); unclip(c); return; }
  /* rounded crop: draw a view of the middle part */
  Surf v=*s; int cw_=(int)(w/k),ch=(int)(h/k),ox=(s->w-cw_)/2,oy=(s->h-ch)/2; if(ox<0)ox=0; if(oy<0)oy=0; if(cw_>s->w)cw_=s->w; if(ch>s->h)ch=s->h; if(cw_<1||ch<1){ unclip(c); return; }
  v.px=s->px+oy*s->w+ox; v.w=cw_; v.h=ch; blitStride=s->w; blit(&v,x,y,w,h,r); blitStride=0; unclip(c);
}
static int save_picture(Surf *s,const char *base0){ char base[28]={0}; int bl=slen(base0); if(bl>26){ bl=26; while(bl&&((u8)base0[bl]&0xc0)==0x80) bl--; } memcpy(base,base0,bl); int n=qoi_enc(s->px,s->w,s->h,qbuf,sizeof qbuf); if(!n) return -1; char nm[FNL+12]; fs_uniq(D_PICS,base,".qoi",nm); int i=fs_mk(D_PICS,nm,2); if(i<0) return -1; if(!fs_write(i,qbuf,n)){ fs_del(i); return -1; } return i; }

/* small square previews, made once and kept */
#ifdef BARE
#define TN 24
#else
#ifdef PHONEAPP
#define TN 160
#define TS 208
#define XQ 8
#else
#define TN 60
#endif
#endif
#ifndef TS
#define TS 144
#define XQ 1
#endif
static u32 tb[TN][TS*TS]; static Surf tsf[TN]; static int tId[TN],tTm[TN],tLen[TN]; static u32 tUse[TN]; static int tBudget;
static int xtN[XQ]; static u32 xtT[XQ],xtb[TS*TS];            /* previews of real files are made outside, a few at a time */
static Surf *thumb(int node){
  int o=0; for(int i=0;i<TN;i++){ if(tId[i]==node&&tTm[i]==dk.nd[node].time&&tLen[i]==dk.nd[node].len&&tUse[i]){ tUse[i]=now|1; return tsf[i].w?tsf+i:0; } if(tUse[i]<tUse[o]) o=i; }
  if(dk.nd[node].src){ if(dk.nd[node].fl&FL_BAD) return 0; int f=-1; for(int q=0;q<XQ;q++){ if(xtN[q]&&now-xtT[q]>=15000) xtN[q]=0; if(xtN[q]==node) return 0; if(!xtN[q]) f=q; } if(f<0) return 0; xtN[f]=node; xtT[f]=now; hal_x(XPIC,node,4,0,0); return 0; }
  if(fkind(node)!=K_PIC) return 0; if(tBudget<=0){ anim=1; return 0; } tBudget--; tId[o]=node; tTm[o]=dk.nd[node].time; tLen[o]=dk.nd[node].len; tUse[o]=now|1; tsf[o]=(Surf){tb[o],0,0,++sgen};
  Node *n=dk.nd+node; int w,h; picId[2]=-1; if(!qoi_size(fs_data(node),n->len,&w,&h)||!qoi_dec(fs_data(node),n->len,picb[2],PICMAX)) return 0;
  int q=w<h?w:h,ox=(w-q)/2,oy=(h-q)/2; for(int y=0;y<TS;y++) for(int x=0;x<TS;x++){ int x0=ox+x*q/TS,x1=ox+(x+1)*q/TS,y0=oy+y*q/TS,y1=oy+(y+1)*q/TS; if(x1<=x0)x1=x0+1; if(y1<=y0)y1=y0+1; u32 r=0,g=0,b=0,c=0; for(int j=y0;j<y1;j++) for(int i=x0;i<x1;i++){ u32 v=picb[2][j*w+i]; r+=v>>16&255; g+=v>>8&255; b+=v&255; c++; } tb[o][y*TS+x]=(r/c)<<16|(g/c)<<8|(b/c); }
  tsf[o].w=tsf[o].h=TS; return tsf+o;
}

/* where the page or the phone puts decoded pixels, and the call when they are ready */
u32 *os_xbuf(int slot){ return slot==4?xtb:slot>=0&&slot<4?picb[slot]:0; } int os_xmax(void){ return PICMAX; }
static int wallDirty;
void os_xpic(int node,int slot,int w,int h){
  dirty=1; if(slot==4){ int f=-1,o=0; for(int q=0;q<XQ;q++) if(xtN[q]==node&&node) f=q; if(f<0||!dk.nd[node].type) return; xtN[f]=0; for(int i=0;i<TN;i++){ if(tId[i]==node&&tUse[i]){ o=i; break; } if(tUse[i]<tUse[o]) o=i; } if(w!=TS||h!=TS){ dk.nd[node].fl|=FL_BAD; return; } memcpy(tb[o],xtb,sizeof xtb); tId[o]=node; tTm[o]=dk.nd[node].time; tLen[o]=dk.nd[node].len; tUse[o]=now|1; tsf[o]=(Surf){tb[o],TS,TS,++sgen}; return; }
  if(slot<0||slot>3||picId[slot]!=node) return; if(w<1||h<1||w*h>PICMAX){ picBad[slot]=1; return; } pic[slot].w=w; pic[slot].h=h; pic[slot].gen=++sgen; if(slot<2) wallDirty=1;
}

/* called from outside when files are added. The name is in the shared buffer */
int os_xnew(int dir,int type,int len,int big,int time){ if(dir<0||dir>=FN||(dir&&dk.nd[dir].type!=1)) dir=D_DOWN; char nm[260]; memcpy(nm,qbuf,259); nm[259]=0; for(char *c=nm;*c;c++) if(*c=='/') *c='-'; if(type==1) return fs_mk(dir,nm,1); char u[FNL+12]; fs_uniqn(dir,nm,u); int i=fs_new(dir,u,2,1); if(i>0){ dk.nd[i].len=len; dk.nd[i].big=big; if(time>0) dk.nd[i].time=time; } return i; }
u8 *os_xptr(int i){ return fs_data(i); } int os_xlen(int i){ return i>0&&i<FN&&dk.nd[i].type==2?dk.nd[i].len:0; } const char *os_xname(int i){ return dk.nd[i].name; } int os_xsrc(int i){ return i>0&&i<FN&&dk.nd[i].type?dk.nd[i].src:-1; }
