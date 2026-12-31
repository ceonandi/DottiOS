/* DottiOS on a Linux kernel. This program is the whole userland: the kernel starts it as /init and it draws
   to the framebuffer, reads the touchscreen and keys, and talks to the kernel directly, without a C library.
   Nothing here opens the phone's internal storage. Saved data goes to the SD card, in a folder named DottiOS. */
static char kname[28]="Linux";
#define KNAME kname
#define APPCOUNT NAPP
#include DEVICE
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
#undef RW
#undef RH

/* ---------- system calls ---------- */
typedef long L_; typedef unsigned long long u64;
#ifdef __aarch64__
enum { N_read=63,N_write=64,N_openat=56,N_close=57,N_ioctl=29,N_mount=40,N_umount=39,N_mkdirat=34,N_mknodat=33,N_mmap=222,N_ppoll=73,N_clock=113,N_reboot=142,N_fsync=82,N_renameat=38,N_unlinkat=35,N_sync=81,N_syslog=116 };
static inline L_ sc(L_ n,L_ a,L_ b,L_ c,L_ d,L_ e,L_ f){ register L_ x8 __asm__("x8")=n,x0 __asm__("x0")=a,x1 __asm__("x1")=b,x2 __asm__("x2")=c,x3 __asm__("x3")=d,x4 __asm__("x4")=e,x5 __asm__("x5")=f; __asm__ volatile("svc 0":"+r"(x0):"r"(x8),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc"); return x0; }
__asm__(".globl _start\n_start:\n mov x29,#0\n mov x30,#0\n mov x0,sp\n and sp,x0,#-16\n bl lmain\n b .\n");
#else
enum { N_read=0,N_write=1,N_openat=257,N_close=3,N_ioctl=16,N_mount=165,N_umount=166,N_mkdirat=258,N_mknodat=259,N_mmap=9,N_ppoll=271,N_clock=228,N_reboot=169,N_fsync=74,N_renameat=264,N_unlinkat=263,N_sync=162,N_syslog=103 };
static inline L_ sc(L_ n,L_ a,L_ b,L_ c,L_ d,L_ e,L_ f){ register L_ r10 __asm__("r10")=d,r8 __asm__("r8")=e,r9 __asm__("r9")=f; L_ r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory"); return r; }
__asm__(".globl _start\n_start:\n xor %rbp,%rbp\n and $-16,%rsp\n call lmain\n hlt\n");
#endif
#define P_(x) ((L_)(x))
static int xopen(const char *p,int fl){ return (int)sc(N_openat,-100,P_(p),fl|0x80000,0644,0,0); }       /* always close-on-exec */
static L_ xread(int f,void *b,L_ n){ return sc(N_read,f,P_(b),n,0,0,0); } static L_ xwrite(int f,const void *b,L_ n){ return sc(N_write,f,P_(b),n,0,0,0); } static void xclose(int f){ sc(N_close,f,0,0,0,0,0); }
static L_ xioctl(int f,u32 r,void *p){ return sc(N_ioctl,f,r,P_(p),0,0,0); }
static u64 mono(void){ struct { L_ s,n; } t={0,0}; sc(N_clock,1,P_(&t),0,0,0,0); return (u64)t.s*1000000ull+t.n/1000; } static L_ wallclock(void){ struct { L_ s,n; } t={0,0}; sc(N_clock,0,P_(&t),0,0,0,0); return t.s; }
typedef struct { int fd; short ev,re; } Pfd; static void nap(int ms,Pfd *p,int n){ struct { L_ s,ns; } t={ms/1000,ms%1000*1000000L}; sc(N_ppoll,P_(p),n,P_(&t),0,0,0); }
static int put(const char *path,const char *v){ int f=xopen(path,1); if(f<0) return 0; L_ r=xwrite(f,v,slen(v)); xclose(f); return r>0; }
static int geti(const char *path,char *b,int n){ b[0]=0; int f=xopen(path,0); if(f<0) return 0; L_ r=xread(f,b,n-1); xclose(f); if(r<0) r=0; b[r]=0; return (int)r; }
static int num(const char *s){ int v=0; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; return v; }

/* ---------- a log on the SD card: the only way to see what happened when the screen stays black ---------- */
static char lg[12000]; static int lgn; static void lo(const char *s){ int n=slen(s); if(lgn+n<(int)sizeof lg-1){ memcpy(lg+lgn,s,n); lgn+=n; } } static void lod(int v){ char b[14]={0}; cati(b,v); lo(b); } static void lov(const char *s,int v){ lo(s); lod(v); lo("\n"); }
static int sd; 
static int wfile(const char *path,const char *tmp,const void *p,int n){ int f=xopen(tmp,1|0x40|0x200); if(f<0) return 0; const u8 *q=p; int left=n; while(left>0){ L_ r=xwrite(f,q,left); if(r<=0){ xclose(f); sc(N_unlinkat,-100,P_(tmp),0,0,0,0); return 0; } q+=r; left-=(int)r; } sc(N_fsync,f,0,0,0,0,0); xclose(f); return sc(N_renameat,-100,P_(tmp),-100,P_(path),0,0)>=0; }
static void logsave(void){ if(sd) wfile("/sd/DottiOS/log.txt","/sd/DottiOS/log.new",lg,lgn); }

/* ---------- SD card only. A disk is used only when the kernel itself says it is an SD card ---------- */
static void mount_sd(void){
  for(int n=0;n<4&&!sd;n++){ char p[80]="/sys/class/block/mmcblk",t[16]; cati(p,n); cat(p,"/device/type"); if(!geti(p,t,16)||t[0]!='S'||t[1]!='D'||t[2]>' ') continue;
    for(int part=1;part>=0&&!sd;part--){ char d[40]="/dev/mmcblk"; cati(d,n); if(part) cat(d,"p1"); static const char *FT[2]={"vfat","sdfat"}; for(int k=0;k<2&&!sd;k++) if(sc(N_mount,P_(d),P_("/sd"),P_(FT[k]),2|4|8,P_(k?"":"utf8,shortname=mixed"),0)>=0){ sd=1; lo("card: "); lo(d); lo(" "); lo(FT[k]); lo("\n"); } } }
  if(sd){ sc(N_mkdirat,-100,P_("/sd/DottiOS"),0755,0,0,0); sc(N_mkdirat,-100,P_("/sd/DottiOS/Export"),0755,0,0,0); }
}
static const char *SF[2][2]={{"/sd/DottiOS/settings.dat","/sd/DottiOS/settings.new"},{"/sd/DottiOS/files.dat","/sd/DottiOS/files.new"}};
void hal_save(int s,const void *p,int n){ if(sd&&!wfile(SF[s][0],SF[s][1],p,n)) lo("save failed\n"); }
static int rfile(const char *path,void *p,int max){ int f=xopen(path,0); if(f<0) return 0; u8 *d=p; int n=0; for(;;){ if(n==max){ u8 c; if(xread(f,&c,1)==1) n=0; break; } L_ r=xread(f,d+n,max-n); if(r<=0) break; n+=(int)r; } xclose(f); return n; }
int hal_load(int s,void *p,int max){ if(!sd) return 0; int n=rfile(SF[s][0],p,max); lov(s?"files loaded: ":"settings loaded: ",n); return n; }

#include "png.c"
void hal_export(const char *name,const void *p,int n){
  char d[90]="/sd/DottiOS/Export/",nm[44]={0}; if(!sd) return; int k=slen(name); if(k>40) k=40; memcpy(nm,name,k); for(char *c=nm;*c;c++) if(*c=='/'||*c==':'||*c=='?'||*c=='*'||*c=='"'||*c=='<'||*c=='>'||*c=='|'||*c=='\\') *c='-'; const char *e=ext(nm); u8 *o=qbuf; const void *w=p; int kind=seq(e,".qoi")?1:seq(e,".rec")?2:0,bk=seq(nm,"DottiOS-backup.json"); if(kind) nm[slen(nm)-4]=0; 
  if(kind==1){ o=(u8*)picb; n=png(p,n,o,PICMAX*8); for(int i=0;i<4;i++) picId[i]=-1; wallDirty=1; w=o; cat(nm,".png"); } else if(kind==2){ o=(u8*)picb; for(int i=0;i<4;i++) picId[i]=-1; wallDirty=1; if(n>8000000) n=8000000; memcpy(o,"RIFF",4); int f[10]={36+n*2,0x45564157,0x20746d66,16,0x10001,16000,32000,0x100002,0x61746164,n*2}; memcpy(o+4,f,40); const u8 *q=p; short *t=(short*)(o+44); for(int i=0;i<n;i++) t[i]=(short)mu(q[i]); n=44+n*2; w=o; cat(nm,".wav"); }
  if(bk){ d[0]=0; cat(d,"/sd/DottiOS/"); } cat(d,nm); if(n>0&&wfile(d,"/sd/DottiOS/export.new",w,n)) notify(A_FILES,tr("Saved to the SD card"),nm,0); else notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0);
}
static int wantBk; void hal_import(int k){ if(k==2) wantBk=1; }

/* ---------- real files: the SD card and a USB drive. Android's internal storage is never opened ---------- */
#ifdef __aarch64__
enum { N_getdents=61, N_fstatat=79, N_statfs=43, N_lseek=62, N_munmap=215 }; typedef struct { u64 dev,ino; u32 mode,nl,uid,gid; u64 rdev,p1; long long size; int bs,p2; long long blocks; L_ at,atn,mt,mtn,ct,ctn; u32 u[2]; } St;
#else
enum { N_getdents=217, N_fstatat=262, N_statfs=137, N_lseek=8, N_munmap=11 }; typedef struct { u64 dev,ino,nl; u32 mode,uid,gid,p0; u64 rdev; long long size,bs,blocks; L_ at,atn,mt,mtn,ct,ctn; L_ u[3]; } St;
#endif
static int usb; static u32 usbT; static float rem_[4];
static int statx_(const char *p,St *s){ return sc(N_fstatat,-100,P_(p),P_(s),0x100,0,0)>=0; }
static void *big_(L_ n){ L_ m=sc(N_mmap,0,n,3,0x22,-1,0); return m<0&&m>-4096?0:(void*)m; } static void unbig(void *p,L_ n){ if(p) sc(N_munmap,P_(p),n,0,0,0,0); }
static const char *rofs(const char *p){ static const char *K[]={"/sd","/usb"}; for(int i=0;i<2;i++){ int j=0; while(K[i][j]&&p[j]==K[i][j]) j++; if(!K[i][j]&&(p[j]=='/')) return p; } return 0; }     /* nothing outside the card and the drive, ever */
static int dotdot(const char *p){ for(;*p;p++) if(p[0]=='/'&&p[1]=='.'&&p[2]=='.'&&(p[3]=='/'||!p[3])) return 1; return 0; }
int hal_fs(int op,const char *a,const char *b){ if(!rofs(a)||dotdot(a)) return 0; if(op==FO_MKDIR) { L_ r=sc(N_mkdirat,-100,P_(a),0755,0,0,0); return r>=0||r==-17; } if(op==FO_RENAME) { St s; if(!b||!rofs(b)||dotdot(b)||statx_(b,&s)) return 0; return sc(N_renameat,-100,P_(a),-100,P_(b),0,0)>=0; } if(op==FO_UNLINK) return sc(N_unlinkat,-100,P_(a),0,0,0,0)>=0; if(op==FO_RMDIR) return sc(N_unlinkat,-100,P_(a),0x200,0,0,0)>=0; return 0; }
/* read one folder into the table, then the folders in it */
static int scN; static void scandir_(const char *path,int node,int src,int depth){
  if(depth>12) return; int f=xopen(path,0x10000|0); if(f<0){
#ifdef __aarch64__
    f=xopen(path,0x4000);
#endif
    if(f<0) return; } static u8 bufs[13][8192]; u8 *b=bufs[depth]; L_ n; while((n=sc(N_getdents,f,P_(b),8192,0,0,0))>0) for(L_ o=0;o<n;){ u8 *d=b+o; int rl=*(u16*)(d+16); int ty=d[18]; const char *nm=(char*)d+19; o+=rl; if(nm[0]=='.') continue; int nl=slen(nm); if(nl>FNL-1) { scN++; continue; } char p[700]={0}; if(slen(path)+nl>600) continue; cat(p,path); cat(p,"/"); cat(p,nm); St s; if(!statx_(p,&s)) continue; int dir=(s.mode&0xf000)==0x4000; if(!dir&&(s.mode&0xf000)!=0x8000) continue; (void)ty;
      if(!depth&&seq(nm,"System Volume Information")) continue; if(dir&&depth==1&&seq(nm,"Trash")&&seq(path,src==2?"/sd/DottiOS":"/usb/DottiOS")){ scandir_(p,D_BIN,src,depth+1); continue; }
      int i=fs_new(node,nm,dir?1:2,src); if(i<0){ scN=-1; xclose(f); return; } dk.nd[i].time=(int)(s.mt+sv.tz*1800); if(!dir){ if(s.size>2000000000ll){ dk.nd[i].len=(int)(s.size/1024); dk.nd[i].big=1; } else dk.nd[i].len=(int)s.size; } if(!depth&&dir&&(seq(nm,"DottiOS")||seq(nm,"Android"))) dk.nd[i].fl|=FL_SYS; if(dir) scandir_(p,i,src,depth+1); }
  xclose(f); }
static void spaceof(int v){ L_ s[16]={0}; if(sc(N_statfs,P_(MNT[v]),P_(s),0,0,0,0)<0) return; float bs=(float)s[1]/1024; os_space(v,bs*(float)s[2],bs*(float)s[4]); }
static void vol_drop(int v){ for(int i=1;i<FN;i++) if(dk.nd[i].type&&dk.nd[i].src==v) dk.nd[i].type=0; spT[v]=spF[v]=0; fchanged(); }
static void vol_scan(int v){ vol_drop(v); int r=fs_new(0,v==2?"SD card":"USB drive",1,v); if(r<0) return; dk.nd[r].fl|=FL_ROOT; scN=0; scandir_(MNT[v],r,v,0); spaceof(v); int n=0; for(int i=1;i<FN;i++) n+=dk.nd[i].type&&dk.nd[i].src==v; lov(v==2?"files on the card: ":"files on USB: ",n); if(scN<0) notify(A_FILES,tr("Too many files to show"),tr("Only the first 4000 are listed"),0); fchanged(); }
/* a drive on the OTG adapter. Partitions are tried as FAT and exFAT only */
static void usb_poll(void){ char t[24]; int there=0; char dev[24]={0}; for(int d=0;d<4&&!there;d++) for(int p=1;p>=0&&!there;p--){ char s[60]="/sys/class/block/sd"; char c[2]={(char)('a'+d),0}; cat(s,c); if(p) cat(s,"1"); cat(s,"/size"); if(geti(s,t,24)&&num(t)>0){ there=1; cat(dev,"/dev/sd"); cat(dev,c); if(p) cat(dev,"1"); } }
  if(there&&!usb){ static const char *FT[3]={"vfat","sdfat","exfat"}; for(int k=0;k<3&&!usb;k++) if(sc(N_mount,P_(dev),P_("/usb"),P_(FT[k]),2|4|8,P_(k?"":"utf8,shortname=mixed"),0)>=0){ usb=1; lo("usb: "); lo(dev); lo(" "); lo(FT[k]); lo("\n"); } if(usb){ vol_scan(3); notify(A_FILES,tr("USB drive connected"),tr("Open Files to see it"),0); } else usb=-1; } else if(!there&&usb){ if(usb>0){ sc(N_umount,P_("/usb"),2,0,0,0,0); vol_drop(3); notify(A_FILES,tr("USB drive removed"),"",0); } usb=0; } }

#include "real.c"
static struct { int op,a,b; } dq[8]; static int dqn; static char dqs[60000];
void hal_x(int op,int a,int b,const void *p,int n){
  if(op==XPUT){ char t[700],u[720]; realp(a,t); if(!rofs(t)) return; u[0]=0; cat(u,t); cat(u,".part"); if(!wfile(t,u,p,n)) notify(A_FILES,tr("Storage is full"),tr("Delete some files and try again"),0); return; }
  if(op==XTEXT){ char t[700]; realp(a,t); os_xtext(a,xread_all(t,qbuf,b)); return; }
  if(op==XEXPORT){ int d=-1; for(int i=1;i<FN;i++) if(dk.nd[i].type==1&&dk.nd[i].src==2&&seq(dk.nd[i].name,"Export")&&dk.nd[i].fl!=FL_ROOT) d=i; char t[700]="/sd/DottiOS/Export/",s[700]; (void)d; cat(t,dk.nd[a].name); realp(a,s); int f=xopen(s,0),o=xopen(t,1|0x40|0x200); u8 *m=(u8*)picb[3]; picId[3]=-1; L_ r; int ok=f>=0&&o>=0; while(ok&&(r=xread(f,m,PICMAX*4))>0) ok=xwrite(o,m,r)==r; if(f>=0)xclose(f); if(o>=0)xclose(o); os_xsay(ok?4:3,0); return; }
  if(op==XPIC||op==XCOPY||op==XZIP||op==XUNZIP){ if(dqn<8){ dq[dqn].op=op; dq[dqn].a=a; dq[dqn++].b=b; if(op==XZIP){ int k=n<59999?n:59999; memcpy(dqs,p,k); dqs[k]=0; } } else if(op==XPIC) os_xpic(a,b,0,0); else if(op==XCOPY) os_xdone(b,0,0,0); else os_xmade(a,0,0,0); }
}
/* one slow job between two frames, so touches are never lost for long */
static void lx_work(void){ if(!dqn) return; int op=dq[0].op,a=dq[0].a,b=dq[0].b; dqn--; for(int i=0;i<dqn;i++) dq[i]=dq[i+1]; if(op==XPIC) lx_pic(a,b); else if(op==XCOPY){ lx_copy(a,b); spaceof(fs_vol(b)); } else if(op==XZIP){ lx_zip(a,dqs); spaceof(fs_vol(a)); } else { lx_unzip(a,b); spaceof(fs_vol(b)); } dirty=1; }

/* ---------- small hardware ---------- */
u32 hal_us(void){ return (u32)mono(); } static int hcaps=CAP_POWER|CAP_LIGHT|CAP_TZ; int hal_caps(void){ return hcaps; }
static const char *vibp; void hal_vib(int ms){ if(!vibp) return; char b[12]={0}; cati(b,ms); put(vibp,b); }
void hal_light(int pc){ char b[12]={0}; int v=pc<0?0:pc*DEV_BACKLIGHT_MAX/100; if(pc>=0&&v<4) v=4; cati(b,v); put(DEV_BACKLIGHT,b); }
void hal_torch(int on){ put(DEV_TORCH,on?"1":"0"); }
void hal_sound(int k,float f,int ms){} void hal_rec(int on){} void hal_play(const void *p,int n){}
int hal_power(int what){ logsave(); sc(N_sync,0,0,0,0,0,0); if(usb>0) sc(N_umount,P_("/usb"),0,0,0,0,0); if(sd) sc(N_umount,P_("/sd"),0,0,0,0,0); sc(N_reboot,0xfee1deadL,672274793,what?0x01234567:0x4321fedc,0,0,0); return 0; }

/* ---------- framebuffer ---------- */
typedef struct { u32 o,l,r; } Bf; typedef struct { u32 xres,yres,xv,yv,xo,yo,bpp,gray; Bf r,g,b,a; u32 nonstd,activate,hmm,wmm,acc,t[16]; } Vi;
typedef struct { char id[16]; unsigned long start; u32 len,type,aux,vis; u16 xp,yp,yw,_p; u32 line; unsigned long mstart; u32 mlen,accel; u16 cap,res[2]; } Fi;
static int fb=-1; static Vi vi; static Fi fi; static u8 *fbm; static int RW,RH,scale2; static u32 ln[3][4096];
static inline u32 avg(u32 a,u32 b){ return (a&b)+(((a^b)&0xfefefeu)>>1); }
static int fb_open(void){
  static const char *N[2]={"/dev/fb0","/dev/graphics/fb0"}; for(int t=0;t<100&&fb<0;t++){ for(int i=0;i<2&&fb<0;i++) fb=xopen(N[i],2); if(fb<0) nap(50,0,0); } if(fb<0){ lo("no framebuffer\n"); return 0; }
  if(xioctl(fb,0x4600,&vi)<0||xioctl(fb,0x4602,&fi)<0){ lo("framebuffer does not answer\n"); return 0; } lo("screen: "); lo(fi.id); lo(" "); lod(vi.xres); lo("x"); lod(vi.yres); lo(" bits "); lod(vi.bpp); lo(" red at "); lod(vi.r.o); lo(" line "); lod(fi.line); lov(" memory ",fi.len);
  if(vi.bpp!=32||vi.xres<320||vi.xres>2048||vi.yres<480){ lo("screen format not supported\n"); return 0; } if(!fi.line) fi.line=vi.xres*4; vi.xo=vi.yo=0; vi.activate=0;
  L_ m=sc(N_mmap,0,fi.len>=fi.line*vi.yres?fi.len:fi.line*vi.yres,3,1,fb,0); if(m<0&&m>-4096){ lov("no screen memory: ",(int)m); return 0; } fbm=(u8*)m; memset(fbm,0,fi.line*vi.yres);
  lov("set mode: ",(int)xioctl(fb,0x4601,&vi)); lov("show: ",(int)xioctl(fb,0x4606,&vi)); lov("wake: ",(int)sc(N_ioctl,fb,0x4611,0,0,0,0)); return 1;
}
static void setsize(int w){ RW=(int)vi.xres<w?vi.xres:w; RW&=~1; if(vi.xres==1080&&w==720){ scale2=3; RH=(vi.yres*2/3)&~1; } else if(vi.xres==1080&&w==540){ scale2=4; RH=(vi.yres/2)&~1; } else { scale2=0; RH=(int)((float)vi.yres*RW/vi.xres); if(RW*RH>SMAX) RH=SMAX/RW; RH&=~1; } }
static inline u32 cv(u32 c){ return vi.r.o==0?0xff000000u|(c&0xff00)|((c>>16)&255)|((c&255)<<16):0xff000000u|c; }
static void present(void){
  for(int i=0;i<nR;i++){ int x0=dR[i].x0&~1,y0=dR[i].y0&~1,x1=(dR[i].x1+1)&~1,y1=(dR[i].y1+1)&~1; if(x0>=2) x0-=2; if(y0>=2) y0-=2; if(x1>RW) x1=RW; if(y1>RH) y1=RH; int n=x1-x0;
    if(scale2==3) for(int y=y0;y<y1;y+=2){ const u32 *a=scr.px+y*RW+x0,*b=a+RW; for(int k=0;k<n/2;k++){ u32 p=cv(a[k*2]),q=cv(a[k*2+1]),r=cv(b[k*2]),s=cv(b[k*2+1]),m=avg(p,q)|0xff000000u,v=avg(r,s)|0xff000000u; ln[0][k*3]=p; ln[0][k*3+1]=m; ln[0][k*3+2]=q; ln[2][k*3]=r; ln[2][k*3+1]=v; ln[2][k*3+2]=s; } int W3=n/2*3; for(int k=0;k<W3;k++) ln[1][k]=avg(ln[0][k],ln[2][k])|0xff000000u; for(int j=0;j<3;j++) memcpy(fbm+(y/2*3+j)*fi.line+x0/2*3*4,ln[j],W3*4); }
    else if(scale2==4) for(int y=y0;y<y1;y++){ const u32 *a=scr.px+y*RW,*b=y+1<RH?a+RW:a; for(int k=0;k<n;k++){ int x=x0+k,e=x+1<RW?x+1:x; u32 p=cv(a[x]),q=cv(a[e]),r=cv(b[x]),s=cv(b[e]),m=avg(p,q); ln[0][k*2]=p; ln[0][k*2+1]=m|0xff000000u; ln[1][k*2]=avg(p,r)|0xff000000u; ln[1][k*2+1]=avg(m,avg(r,s))|0xff000000u; } for(int j=0;j<2;j++) memcpy(fbm+(y*2+j)*fi.line+x0*8,ln[j],n*8); }
    else { int X0=x0*vi.xres/RW,X1=x1*vi.xres/RW,Y0=y0*vi.yres/RH,Y1=y1*vi.yres/RH; for(int Y=Y0;Y<Y1;Y++){ const u32 *a=scr.px+(Y*RH/vi.yres)*RW; for(int X=X0;X<X1;X++) ln[0][X-X0]=cv(a[X*RW/vi.xres]); memcpy(fbm+Y*fi.line+X0*4,ln[0],(X1-X0)*4); } } }
  xioctl(fb,0x4606,&vi);
}

/* ---------- touch and keys ---------- */
typedef struct { L_ s,us; u16 type,code; int v; } Evt; static struct { int fd,no,touch,mx,my; } dev[16]; static int nd; static u8 tried[32]; static int gotTouch;
static struct { int id; float x,y; int live; } sl[16]; static int cur,act=-1,sdown; static float lx_,ly_;
static void scan(void){
  for(int i=0;i<32&&nd<16;i++){ if(tried[i]) continue; char p[32]="/dev/input/event"; cati(p,i); int f=xopen(p,0|0x800); if(f<0) continue; tried[i]=1; u8 k[96]={0},a[8]={0}; char nm[64]={0}; xioctl(f,0x80604521,k); xioctl(f,0x80084523,a); xioctl(f,0x80404506,nm); int mt=a[53/8]>>(53%8)&1,key=(k[DEV_KEY_POWER/8]>>(DEV_KEY_POWER%8)&1)|(k[DEV_KEY_UP/8]>>(DEV_KEY_UP%8)&1)|(k[DEV_KEY_DOWN/8]>>(DEV_KEY_DOWN%8)&1);
    int ax[6]={0},ay[6]={0}; if(mt){ xioctl(f,0x80184575,ax); xioctl(f,0x80184576,ay); if(ax[2]<100||ay[2]<100) mt=0; } lo("input "); lod(i); lo(": "); lo(nm); lo(mt?" touch ":key?" keys":" unused"); if(mt){ lod(ax[2]); lo("x"); lod(ay[2]); } lo("\n"); if(!mt&&!key){ xclose(f); continue; } dev[nd].fd=f; dev[nd].no=i; dev[nd].touch=mt; dev[nd].mx=ax[2]+1; dev[nd].my=ay[2]+1; nd++; if(mt) gotTouch=1; }
}
static void tsync(void){                                               /* one finger at a time; a new finger takes over, as in the browser version */
  if(act>=0&&!sl[act].live){ os_touch(2,lx_,ly_); act=-1; } for(int i=0;i<16;i++) if(sl[i].live==2){ sl[i].live=1; if(act>=0&&act!=i) os_touch(2,lx_,ly_); act=i; lx_=sl[i].x; ly_=sl[i].y; os_touch(0,lx_,ly_); return; }
  if(act>=0&&(sl[act].x!=lx_||sl[act].y!=ly_)){ lx_=sl[act].x; ly_=sl[act].y; os_touch(1,lx_,ly_); }
}
static u64 pwT; static int pwDown,touched;
static void screen_cycle(void){ lo("display restarted by volume key\n"); sc(N_ioctl,fb,0x4611,4,0,0,0); nap(150,0,0); sc(N_ioctl,fb,0x4611,0,0,0,0); xioctl(fb,0x4606,&vi); put(DEV_TOUCH_ON,"1"); allDirty=1; dirty=1; hal_light((int)(sv.bright*100)); }
static void inputs(void){
  Evt e[64]; for(int d=0;d<nd;d++) for(;;){ L_ r=xread(dev[d].fd,e,sizeof e); if(r<(L_)sizeof(Evt)) break; for(int i=0;i<(int)(r/sizeof(Evt));i++){ Evt *v=e+i;
      if(v->type==1){ if(v->code==DEV_KEY_POWER){ if(v->v==1){ pwDown=1; pwT=mono(); } else if(v->v==0){ if(pwDown==1) os_button(1); pwDown=0; } } else if(v->v==1&&(v->code==DEV_KEY_UP||v->code==DEV_KEY_DOWN)){ if(v->code==DEV_KEY_UP&&!touched) screen_cycle(); else os_button(v->code==DEV_KEY_UP?3:4); } }
      if(!dev[d].touch) continue; if(v->type==3){ if(v->code==47) cur=v->v&15; else if(v->code==57){ if(v->v<0) sl[cur].live=0; else { sl[cur].id=v->v; sl[cur].live=2; } } else if(v->code==53) sl[cur].x=(float)v->v*RW/dev[d].mx; else if(v->code==54) sl[cur].y=(float)v->v*RH/dev[d].my; } else if(v->type==0&&v->code==0){ if(!touched&&sl[cur].live){ touched=1; lo("first touch\n"); } tsync(); } } }
  if(pwDown==1&&mono()-pwT>800000){ pwDown=2; os_button(2); }
}
static void battery(void){ char b[24]; if(geti(DEV_BATTERY "capacity",b,24)){ int v=num(b); geti(DEV_BATTERY "status",b,24); os_battery(v/100.f,b[0]=='C'||b[0]=='F'); } }

/* the kernel's own messages, without the phone's serial numbers */
static void klog(void){ u8 *b=(u8*)picb; int n=(int)sc(N_syslog,3,P_(b),4<<20,0,0,0); if(n<=0||!sd) return; static const char *K[]={"serialno=","em.did=","ap_serial=","did=","imei","IMEI"}; for(int i=0;i<n;i++) for(int k=0;k<6;k++){ int j=0; while(K[k][j]&&i+j<n&&b[i+j]==(u8)K[k][j]) j++; if(!K[k][j]) for(int q=i+j;q<n&&b[q]>' '&&b[q]!=',';q++) b[q]='x'; } wfile("/sd/DottiOS/kernel-log.txt","/sd/DottiOS/kernel-log.new",b,n); }

__attribute__((used)) void lmain(void){
  static const char *DIRS[]={"/dev","/proc","/sys","/sd","/usb"}; for(int i=0;i<5;i++) sc(N_mkdirat,-100,P_(DIRS[i]),0755,0,0,0);
  sc(N_mount,P_("devtmpfs"),P_("/dev"),P_("devtmpfs"),2,0,0); sc(N_mount,P_("proc"),P_("/proc"),P_("proc"),2|4|8,0,0); sc(N_mount,P_("sysfs"),P_("/sys"),P_("sysfs"),2|4|8,0,0);
  put("/proc/sys/kernel/hung_task_timeout_secs","0"); { char r[80]; geti("/proc/sys/kernel/osrelease",r,80); lo("DottiOS 0.4 preview on " DEV_NAME "\nkernel: "); lo(r); int k=0; while(r[k]&&r[k]!='-'&&r[k]>' ') k++; r[k]=0; if(k&&k<18){ cat(kname," "); cat(kname,r); } }
  int ok=fb_open(); if(ok){ hal_light(60); put(DEV_TOUCH_ON,"1"); } for(int t=0;t<25&&!sd;t++){ mount_sd(); if(!sd) nap(100,0,0); } lov("card found: ",sd); if(sd) hcaps|=CAP_EXPORT|CAP_BACKUP|CAP_SD; klog(); logsave();
  if(!ok){ nap(4000,0,0); hal_power(1); for(;;) nap(1000,0,0); }                  /* nothing to show: go back to Android */
  static const char *VP[]={"/sys/class/timed_output/vibrator/enable","/sys/class/leds/vibrator/activate"}; char t_[8]; for(int i=0;i<2&&!vibp;i++) if(geti(VP[i],t_,8)) vibp=VP[i]; if(vibp){ hcaps|=CAP_VIB; lo("vibration: "); lo(vibp); lo("\n"); }
  { int f=xopen(DEV_TORCH,1); if(f>=0){ xclose(f); hcaps|=CAP_TORCH; lo("flashlight found\n"); } } devlog=lg;
  scan(); setsize(DEV_RENDER_W); lov("drawing width: ",RW); u64 t0=mono(); os_init(RW,RH,(u32)(t0^wallclock()*7919)); battery(); if(sd) vol_scan(2); if(!sd) notify(A_SET,tr("No SD card"),tr("Changes are lost when you restart"),0);
  u32 last=0,lb=0,ls=0,cost=0; int nf=0,logged=0; u32 big=(u32)(RW*RH)*6/10;
  for(;;){ inputs(); u64 a=mono(); u32 ms=(u32)((a-t0)/1000); if(ms<=last) ms=last+1; last=ms;
    if(ms-lb>8000){ lb=ms; battery(); } if(ms-usbT>2500&&!scrOff){ usbT=ms; usb_poll(); } lx_work(); if(ms-ls>1500&&ms<60000){ ls=ms; scan(); }
    if(wantBk){ wantBk=0; int n=rfile("/sd/DottiOS/DottiOS-backup.json",picb,sizeof picb); if(n) os_import(3,0,0,n); else notify(A_SET,tr("No backup on the SD card"),tr("Nothing was changed"),0); }
    if(os_frame(ms,(int)wallclock()+sv.tz*1800)){ present(); u32 ar=0; for(int i=0;i<nR;i++) ar+=(dR[i].x1-dR[i].x0)*(dR[i].y1-dR[i].y0); if(ar>big&&nf<60&&ms>2200){ cost+=(u32)(mono()-a); nf++; if(nf==60){ lov("full frame, microseconds: ",cost/60); if(cost/60>26000&&RW>DEV_SLOW_W){ setsize(DEV_SLOW_W); os_resize(RW,RH); for(int i=0;i<16;i++) sl[i].live=0; act=-1; nf=0; cost=0; big=(u32)(RW*RH)*6/10; lov("drawing width: ",RW); if(RW==DEV_SLOW_W) nf=100; } } } }
    if((!logged&&ms>15000)||(logged==1&&ms>60000)){ logged++; lov("frames so far: ",frames); logsave(); }
    u32 used_=(u32)((mono()-a)/1000); int wait=scrOff?1000:anim||dirty||dqn?(used_<14?14-(int)used_:0):1000-(int)(ms%1000); if(pwDown==1) wait=wait>40?40:wait; if(alarmN&&wait>40) wait=40; if(saveAt||diskAt) wait=wait>200?200:wait; if(ms<60000&&!gotTouch&&wait>500) wait=500; if(wait){ Pfd p[16]; for(int i=0;i<nd;i++) p[i]=(Pfd){dev[i].fd,1,0}; nap(wait,p,nd); } }
}
