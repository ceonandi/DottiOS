/* Work on real files: copying, zip, unzip, pictures. Used by the phone image (linux.c) and the Android app (android.c).
   The file that includes this supplies xopen, xread, xwrite, xclose, sc, big_, unbig and rofs. */
/* ---- JPEG, PNG and zip: stb_image and stb_image_write by Sean Barrett, public domain ---- */
static u8 *apool; static L_ apN,apU; static void *am(L_ n){ n=(n+31)&~15; if(!apool||apU+n>apN) return 0; *(L_*)(apool+apU)=n; void *r=apool+apU+16; apU+=n+16; return r; }
static void *ar(void *p,L_ n){ if(!p) return am(n); L_ o=*(L_*)((u8*)p-16); if(n<=o-16) return p; void *q=am(n); if(q) memcpy(q,p,o-16); return q; }
static void unpool(void); static int pool(L_ n){ if(apool&&apN<n) unpool(); if(!apool){ apN=n; apool=big_(n); } apU=0; return apool!=0; } static void unpool(void){ unbig(apool,apN); apool=0; }
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_FAILURE_STRINGS
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_ONLY_GIF
#define STBI_MAX_DIMENSIONS 12000
#define STBI_ASSERT(x) ((void)0)
#define STBI_MALLOC(n) am(n)
#define STBI_REALLOC(p,n) ar(p,n)
#define STBI_FREE(p) ((void)(p))
static int abs_(int x){ return x<0?-x:x; }
#define abs abs_
#include "stb/stb_image.h"
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#define STBIW_ASSERT(x) ((void)0)
#define STBIW_MALLOC(n) am(n)
#define STBIW_REALLOC(p,n) ar(p,n)
#define STBIW_FREE(p) ((void)(p))
#define STBIW_MEMMOVE memmove
#include "stb/stb_image_write.h"
static int xread_all(const char *p,u8 *o,int n){ int f=xopen(p,0); if(f<0) return -1; int k=0; while(k<n){ L_ r=xread(f,o+k,n-k); if(r<=0) break; k+=(int)r; } xclose(f); return k; }
static void realp(int i,char *o){ o[0]=0; fs_real(i,o,690); if(frov) o[0]=0; }
#ifndef OWN_PIC
/* pixels made smaller straight into the place the core asked for */
static void lx_pic(int node,int slot){ char p[700]; realp(node,p); int n=dk.nd[node].len; if(dk.nd[node].big||n>40000000||n<16){ os_xpic(node,slot,0,0); return; } u8 *f=big_(n); int w=0,h=0,c; u8 *px=0; if(f&&xread_all(p,f,n)==n&&pool(1<<20)&&stbi_info_from_memory(f,n,&w,&h,&c)&&(L_)w*h<=36000000&&pool((L_)w*h*8+(8<<20))) px=stbi_load_from_memory(f,n,&w,&h,&c,3);
  if(!px){ unbig(f,n); unpool(); os_xpic(node,slot,0,0); return; } int tw,th,ox=0,oy=0,sw=w,sh=h; if(slot==4){ tw=th=TS; sw=sh=w<h?w:h; ox=(w-sw)/2; oy=(h-sh)/2; } else { float k=fmn(1,fmn(1080.f/w,1560.f/h)); while(w*k*h*k>PICMAX) k*=.97f; tw=(int)(w*k); th=(int)(h*k); if(tw<1)tw=1; if(th<1)th=1; } u32 *o=os_xbuf(slot);
  for(int y=0;y<th;y++) for(int x=0;x<tw;x++){ int x0=ox+(int)((L_)x*sw/tw),x1=ox+(int)((L_)(x+1)*sw/tw),y0=oy+(int)((L_)y*sh/th),y1=oy+(int)((L_)(y+1)*sh/th); if(x1<=x0)x1=x0+1; if(y1<=y0)y1=y0+1; int sx=(x1-x0+3)/4,sy=(y1-y0+3)/4; u32 r=0,g=0,b=0,q=0; for(int j=y0;j<y1;j+=sy) for(int i=x0;i<x1;i+=sx){ const u8 *z=px+((L_)j*w+i)*3; r+=z[0]; g+=z[1]; b+=z[2]; q++; } o[y*tw+x]=(r/q)<<16|(g/q)<<8|(b/q); } unbig(f,n); unpool(); os_xpic(node,slot,tw,th); }
#endif
static int lx_copy(int s,int d){ char a[700],b[700],t[720];
  if(!dk.nd[d].src){ int ok=0,n=dk.nd[s].len; if(dk.nd[s].src>=2&&!dk.nd[s].big){ if(fkind(s)==K_PIC){ picId[2]=s; lx_pic(s,2); if(picId[2]==s&&pic[2].w){ int q=qoi_enc(pic[2].px,pic[2].w,pic[2].h,qbuf,sizeof qbuf); char nm[FNL+12],bs[FNL]; memcpy(bs,dk.nd[d].name,FNL); bs[slen(bs)-slen(ext(bs))]=0; fs_uniq(dk.nd[d].parent,bs,".qoi",nm); if(q&&fs_write(d,qbuf,q)){ memset(dk.nd[d].name,0,FNL); memcpy(dk.nd[d].name,nm,FNL-1); ok=1; } } picId[2]=-1; } else { realp(s,a); if(n<=(int)sizeof qbuf&&xread_all(a,qbuf,n)==n) ok=fs_write(d,qbuf,n); } } os_xdone(d,ok,dk.nd[d].len,0); return ok; } realp(d,b); t[0]=0; cat(t,b); cat(t,".part"); if(!rofs(b)) return 0; int o=xopen(t,1|0x40|0x200); if(o<0) return 0; int ok=1; u8 *m=(u8*)picb[3]; picId[3]=-1; int M=PICMAX*4; long long tot=0;
  if(!dk.nd[s].src){ const u8 *q=fs_data(s); int n=dk.nd[s].len; if(seq(ext(dk.nd[s].name),".qoi")){ for(int i=0;i<4;i++) picId[i]=-1; wallDirty=1; int w,h; u8 *z=0; L_ zn=PICMAX*4+4096; if(qoi_size(q,n,&w,&h)&&(z=big_(zn))) n=png(q,n,z,(int)zn); else n=0; ok=n>0&&xwrite(o,z,n)==n; tot=n; unbig(z,zn); } else { while(n>0){ L_ r=xwrite(o,q,n); if(r<=0){ ok=0; break; } q+=r; n-=(int)r; tot+=r; } } }
  else { realp(s,a); int f=xopen(a,0); if(f<0) ok=0; else { L_ r; while(ok&&(r=xread(f,m,M))>0){ L_ k=0; while(k<r){ L_ w=xwrite(o,m+k,r-k); if(w<=0){ ok=0; break; } k+=w; } tot+=r; } if(r<0) ok=0; xclose(f); } } if(ok) ok=sc(N_fsync,o,0,0,0,0,0)>=0; xclose(o); if(ok) ok=sc(N_renameat,-100,P_(t),-100,P_(b),0,0)>=0; if(!ok) sc(N_unlinkat,-100,P_(t),0,0,0,0); os_xdone(d,ok,tot>2000000000ll?(int)(tot/1024):(int)tot,tot>2000000000ll); return ok; }
static void w2(u8 **p,int v){ *(*p)++=v; *(*p)++=v>>8; } static void w4(u8 **p,u32 v){ w2(p,v&0xffff); w2(p,v>>16); } static u32 r4(const u8 *p){ return p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24; } static int r2(const u8 *p){ return p[0]|p[1]<<8; }
static void lx_zip(int z,const char *l){ char a[700],b[700]; realp(z,b); static u8 cdir[1<<20]; u8 *c=cdir; int o=xopen(b,1|0x40|0x200),cnt=0,ok=o>=0; u32 at=0; while(ok&&*l){ int i=num(l); while(*l&&*l!='|') l++; for(int k=0;k<2&&*l;k++){ l++; while(*l&&*l!='|') l++; } if(*l) l++; const char *nm=l; int nl=0; while(l[nl]&&l[nl]!='\n') nl++; l+=nl; if(*l) l++; if(c-cdir>(1<<20)-400) break; int n=dk.nd[i].len; if(dk.nd[i].big||n>100000000){ ok=0; break; } u8 *f=0; const u8 *q; if(dk.nd[i].src){ realp(i,a); f=big_(n+16); if(!f||xread_all(a,f,n)!=n){ unbig(f,n+16); ok=0; break; } q=f; } else q=fs_data(i);
    u32 cr=~crc(~0u,q,n); int m=0,dn=n; const u8 *d=q; int packed=extin(ext(dk.nd[i].name),"jpg jpeg png webp mp4 webm mkv mov mp3 m4a ogg opus zip"); if(!packed&&n>60&&n<20000000&&pool((L_)n*3+(24<<20))){ int zl_=0; u8 *zz=stbi_zlib_compress((u8*)q,n,&zl_,6); if(zz&&zl_>6&&zl_-6<n){ m=8; d=zz+2; dn=zl_-6; } }
    u8 h[30],*p=h; w4(&p,0x04034b50); w2(&p,20); w2(&p,0x800); w2(&p,m); w2(&p,0); w2(&p,0x5c21); w4(&p,cr); w4(&p,dn); w4(&p,n); w2(&p,nl); w2(&p,0); ok=xwrite(o,h,30)==30&&xwrite(o,nm,nl)==nl; for(int k=0;ok&&k<dn;){ L_ r=xwrite(o,d+k,dn-k); if(r<=0) ok=0; else k+=(int)r; }
    w4(&c,0x02014b50); w2(&c,20); w2(&c,20); w2(&c,0x800); w2(&c,m); w2(&c,0); w2(&c,0x5c21); w4(&c,cr); w4(&c,dn); w4(&c,n); w2(&c,nl); w2(&c,0); w2(&c,0); w2(&c,0); w2(&c,0); w4(&c,0); w4(&c,at); memcpy(c,nm,nl); c+=nl; at+=30+nl+dn; cnt++; unbig(f,n+16); unpool(); }
  if(ok){ u8 e[22],*p=e; w4(&p,0x06054b50); w4(&p,0); w2(&p,cnt); w2(&p,cnt); w4(&p,(u32)(c-cdir)); w4(&p,at); w2(&p,0); ok=cnt&&xwrite(o,cdir,c-cdir)==c-cdir&&xwrite(o,e,22)==22&&sc(N_fsync,o,0,0,0,0,0)>=0; at+=(u32)(c-cdir)+22; } if(o>=0) xclose(o); if(!ok) sc(N_unlinkat,-100,P_(b),0,0,0,0); os_xmade(z,ok,(int)at,0); }
static void lx_unzip(int zi,int dir){ char a[700]; realp(zi,a); int n=dk.nd[zi].len,made=0; u8 *f=0; if(!dk.nd[zi].big&&n>22&&n<200000000) f=big_(n); if(!f||xread_all(a,f,n)!=n){ unbig(f,n); os_xsay(2,0); return; } int e=n-22; while(e>=0&&e>n-66000&&r4(f+e)!=0x06054b50) e--; if(e<0||r4(f+e)!=0x06054b50){ unbig(f,n); os_xsay(2,0); return; } u32 p=r4(f+e+16); int cnt=r2(f+e+10); long long tot=0;
  for(int k=0;k<cnt&&k<3000&&p+46<=(u32)n&&r4(f+p)==0x02014b50;k++){ int m=r2(f+p+10),fl=r2(f+p+8),nl=r2(f+p+28); u32 cs=r4(f+p+20),us=r4(f+p+24),lo_=r4(f+p+42); const u8 *nm=f+p+46; if(p+46+nl>(u32)n) break; p+=46+nl+r2(f+p+30)+r2(f+p+32); int d=dir,s=0,folder=nl&&nm[nl-1]=='/'; char part[FNL+4]={0}; int bad=0; for(int i=0;i<=nl&&!bad;i++) if(i==nl||nm[i]=='/'||nm[i]=='\\'){ int l=i-s; if(l>FNL-1) l=FNL-1; memcpy(part,nm+s,l); part[l]=0; s=i+1; if(!l||seq(part,".")||seq(part,"..")) { if(i==nl) bad=1; continue; } if(i<nl||folder){ d=fs_mk(d,part,1); if(d<0) bad=1; } } if(bad||folder) continue;
    if(fl&1||(m&&m!=8)||lo_+30>(u32)n||r4(f+lo_)!=0x04034b50||us>150000000){ continue; } u32 st=lo_+30+r2(f+lo_+26)+r2(f+lo_+28); if(st>(u32)n||cs>(u32)n-st) continue; tot+=us; if(tot>1500000000ll) break; u8 *o=0; const u8 *w=f+st; if(m==8){ o=big_(us+16); if(!o||stbi_zlib_decode_noheader_buffer((char*)o,us+16,(char*)f+st,cs)!=(int)us){ unbig(o,us+16); continue; } w=o; } char u[FNL+12]; fs_uniqn(d,part,u); int i=fs_new(d,u,2,fs_vol(d)); if(i>0){ char t[700]; realp(i,t); int q=xopen(t,1|0x40|0x200); int ok=q>=0; for(u32 z=0;ok&&z<us;){ L_ r=xwrite(q,w+z,us-z); if(r<=0) ok=0; else z+=(u32)r; } if(q>=0) xclose(q); if(ok){ dk.nd[i].len=us; made++; } else { sc(N_unlinkat,-100,P_(t),0,0,0,0); dk.nd[i].type=0; } } unbig(o,us+16); }
  unbig(f,n); os_xsay(made?1:2,0); fchanged(); }
