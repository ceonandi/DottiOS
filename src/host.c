/* The Android half of DottiOS: files, sound, the screen surface and the calls to and from Java. */
#define _GNU_SOURCE
#include <jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <aaudio/AAudio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdatomic.h>
#include <math.h>
#include <time.h>
#include <errno.h>
#include "host.h"
#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"DottiOS",__VA_ARGS__)

/* ---------- files ---------- */
int h_open(const char *p,int fl){ return open(p,fl|O_CLOEXEC|O_LARGEFILE,0664); } long h_read(int f,void *b,long n){ return read(f,b,n); } long h_write(int f,const void *b,long n){ return write(f,b,n); } void h_close(int f){ close(f); } int h_fsync(int f){ return fsync(f)==0||errno==EINVAL; }
int h_there(const char *p){ struct stat s; return lstat(p,&s)==0; } int h_mkdir(const char *p){ return mkdir(p,0775)==0||errno==EEXIST; } int h_unlink(const char *p,int dir){ return (dir?rmdir(p):unlink(p))==0; }
/* a file that goes to the bin leaves a line behind that says where it came from */
int h_rename(const char *a,const char *b){ static const char T[]="/DottiOS/Trash/"; const char *t=strstr(b,T); if(rename(a,b)) return 0; if(t&&!strstr(a,T)){ char p[900]; int n=(int)(t-b)+(int)sizeof T-1; snprintf(p,sizeof p,"%.*s.origins",n,b); FILE *f=fopen(p,"a"); if(f){ const char *s=strrchr(a,'/'); fprintf(f,"%s\t%.*s\n",b+n,(int)(s-a),a); fclose(f); } snprintf(p,sizeof p,"%.*s.nomedia",n,b); int k=open(p,O_CREAT|O_WRONLY|O_CLOEXEC,0664); if(k>=0) close(k); } return 1; }
void *h_map(long n){ void *m=mmap(0,n>0?n:1,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); return m==MAP_FAILED?0:m; } void h_unmap(void *p,long n){ if(p) munmap(p,n>0?n:1); }
unsigned h_us(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (unsigned)(t.tv_sec*1000000ull+t.tv_nsec/1000); }
void h_space(const char *p,float *t,float *f){ struct statvfs s; if(statvfs(p,&s)) return; *t=(float)((double)s.f_blocks*s.f_frsize/1024); *f=(float)((double)s.f_bavail*s.f_frsize/1024); }
static char home_[400],cache_[400]; const char *h_cache(void){ return cache_; }
void h_save(int s,const void *p,int n){ char a[440],b[440]; snprintf(a,sizeof a,"%s/slot%d.dat",home_,s); snprintf(b,sizeof b,"%s/slot%d.new",home_,s); int f=open(b,O_CREAT|O_TRUNC|O_WRONLY|O_CLOEXEC,0600); if(f<0) return; const char *q=p; int k=n; while(k>0){ long r=write(f,q,k); if(r<=0) break; q+=r; k-=(int)r; } fsync(f); close(f); if(k>0||rename(b,a)) unlink(b); }
int h_load(int s,void *p,int max){ char a[440]; snprintf(a,sizeof a,"%s/slot%d.dat",home_,s); int f=open(a,O_RDONLY|O_CLOEXEC); if(f<0) return 0; int n=0; long r; while(n<max&&(r=read(f,(char*)p+n,max-n))>0) n+=(int)r; close(f); return n; }

/* ---------- looking through the storage. Runs on its own thread and touches nothing in DottiOS ---------- */
#define SMAXF 28000
typedef struct { Scan s; int cap,nn,ncap; char root[200]; int rl; } Walk;
static int addn(Walk *w,const char *s){ int n=(int)strlen(s)+1; if(w->nn+n>w->ncap){ w->ncap=w->ncap*2+n+65536; w->s.names=realloc(w->s.names,w->ncap); } memcpy(w->s.names+w->nn,s,n); w->nn+=n; return w->nn-n; }
static int adde(Walk *w,int par,const char *nm,int type,long long size,time_t t){ if(w->s.n>=SMAXF){ w->s.over=1; return -1; } if(w->s.n==w->cap){ w->cap=w->cap*2+1024; w->s.e=realloc(w->s.e,w->cap*sizeof(Ent)); } struct tm l; localtime_r(&t,&l); Ent *e=w->s.e+w->s.n; e->parent=par; e->name=addn(w,nm); e->org=0; e->type=type; e->size=size; e->time=(int)(t+l.tm_gmtoff); return w->s.n++; }
static void walk(Walk *w,const char *path,int par,int depth,const char *only);
static void one(Walk *w,const char *path,int par,int depth,const char *nm){
  if(nm[0]=='.'||strlen(nm)>150||strchr(nm,'\n')) return; char p[720]; if(snprintf(p,sizeof p,"%s/%s",path,nm)>640) return; int L=(int)strlen(p)-(int)strlen(nm)-1-w->rl; if(L==8&&!strcmp(path+w->rl,"/Android")&&(!strcmp(nm,"data")||!strcmp(nm,"obb"))) return;
  struct stat s; if(lstat(p,&s)) return; int d=S_ISDIR(s.st_mode); if(!d&&!S_ISREG(s.st_mode)) return; if(!d&&strlen(nm)>5&&!strcmp(nm+strlen(nm)-5,".part")) return; int trash=d&&!strcmp(p+w->rl,"/DottiOS/Trash"); int i=adde(w,par,nm,trash?3:d?1:2,s.st_size,s.st_mtime); if(d&&i>=0) walk(w,p,i,depth+1,0);
  if(trash&&i>=0){ char o[760]; snprintf(o,sizeof o,"%s/.origins",p); FILE *f=fopen(o,"r"); if(f){ char l[1000]; while(fgets(l,sizeof l,f)){ char *t=strchr(l,'\t'); if(!t) continue; *t++=0; t[strcspn(t,"\n")]=0; for(int k=i+1;k<w->s.n;k++) if(w->s.e[k].parent==i&&!strcmp(w->s.names+w->s.e[k].name,l)){ int q=addn(w,t); w->s.e[k].org=q; } } fclose(f); } } }
static void walk(Walk *w,const char *path,int par,int depth,const char *only){ if(depth>16||w->s.over) return; DIR *d=opendir(path); if(!d) return; struct dirent *e; while((e=readdir(d))) if(!only||!strstr(only,e->d_name)) one(w,path,par,depth,e->d_name); closedir(d); }
static Scan *look(const char *root,int first){ Walk *w=calloc(1,sizeof *w); snprintf(w->root,sizeof w->root,"%s",root); w->rl=(int)strlen(root); addn(w,""); static const char *P[]={"DCIM","Pictures","Movies","Download","Music","Documents","Recordings"}; for(int i=0;i<(first?2:7);i++){ char p[300]; snprintf(p,sizeof p,"%s/%s",root,P[i]); if(h_there(p)) one(w,root,-1,0,P[i]); }
  if(!first){ DIR *d=opendir(root); struct dirent *e; if(d){ for(int pass=0;pass<2;pass++){ rewinddir(d); while((e=readdir(d))){ int k=0; for(int i=0;i<7;i++) k|=!strcmp(e->d_name,P[i]); if(!k&&(strcmp(e->d_name,"Android")==0)==pass) one(w,root,-1,0,e->d_name); } } closedir(d); } } return &w->s; }

/* ---------- Java ---------- */
static JavaVM *vm; static jclass core; static jmethodID mOp,mDec,mGly,mPic; static JNIEnv *env(void){ JNIEnv *e=0; (*vm)->GetEnv(vm,(void**)&e,JNI_VERSION_1_6); return e; }
static jbyteArray bytes(JNIEnv *e,const char *s){ int n=(int)strlen(s); jbyteArray a=(*e)->NewByteArray(e,n); if(a) (*e)->SetByteArrayRegion(e,a,0,n,(const jbyte*)s); return a; } static void oops(JNIEnv *e){ if((*e)->ExceptionCheck(e)){ (*e)->ExceptionDescribe(e); (*e)->ExceptionClear(e); } }
int h_shot(const unsigned *px,int w,int h){ JNIEnv *e=env(); if(!e||!mPic) return 0; jintArray a=(*e)->NewIntArray(e,w*h); if(!a){ oops(e); return 0; } (*e)->SetIntArrayRegion(e,a,0,w*h,(const jint*)px); (*e)->CallStaticVoidMethod(e,core,mPic,a,w,h); oops(e); (*e)->DeleteLocalRef(e,a); return 1; }
void h_java(int op,int a,int b,const char *s){ JNIEnv *e=env(); if(!e) return; jbyteArray x=bytes(e,s?s:""); (*e)->CallStaticVoidMethod(e,core,mOp,op,a,b,x); oops(e); (*e)->DeleteLocalRef(e,x); }
int h_decode(const char *path,int slot,int max,unsigned *out,int *w,int *h){ JNIEnv *e=env(); if(!e) return 0; jbyteArray x=bytes(e,path); jintArray r=(*e)->CallStaticObjectMethod(e,core,mDec,x,slot,max); oops(e); (*e)->DeleteLocalRef(e,x); if(!r) return 0; int n=(*e)->GetArrayLength(e,r),d[2]; (*e)->GetIntArrayRegion(e,r,0,2,d); int ok=d[0]>0&&d[1]>0&&d[0]*d[1]<=max&&n==d[0]*d[1]+2; if(ok){ (*e)->GetIntArrayRegion(e,r,2,n-2,(jint*)out); *w=d[0]; *h=d[1]; } (*e)->DeleteLocalRef(e,r); return ok; }
JNIEXPORT jint JNI_OnLoad(JavaVM *v,void *r){ (void)r; vm=v; JNIEnv *e=env(); jclass c=(*e)->FindClass(e,"com/ceonandi/dottios/Core"); if(!c) return -1; core=(*e)->NewGlobalRef(e,c); mOp=(*e)->GetStaticMethodID(e,core,"op","(III[B)V"); mPic=(*e)->GetStaticMethodID(e,core,"picture","([III)V"); mDec=(*e)->GetStaticMethodID(e,core,"decodeNow","([BII)[I"); mGly=(*e)->GetStaticMethodID(e,core,"glyph","(I)[I"); return JNI_VERSION_1_6; }

static void str(JNIEnv *e,jbyteArray a,char *o,int max){ int n=a?(*e)->GetArrayLength(e,a):0; if(n>max-1) n=max-1; if(n>0) (*e)->GetByteArrayRegion(e,a,0,n,(jbyte*)o); o[n>0?n:0]=0; }
#define J(r,n,...) JNIEXPORT r JNICALL Java_com_ceonandi_dottios_Core_##n(JNIEnv *e,jclass c,##__VA_ARGS__)

/* ---------- the screen ---------- */
static ANativeWindow *win; static int wasV=-1;
#ifndef GTEST
#define GLIM 11
#define GDISPLAY eglGetDisplay(EGL_DEFAULT_DISPLAY)
#define GSURF EGL_WINDOW_BIT
#define GSURFACE(w) (ANativeWindow_setBuffersGeometry(w,gw_,gh_,1),eglCreateWindowSurface(eD,eF,w,0))
#define GSWAP eglSwapBuffers(eD,eS)
#endif
static int gw_,gh_; static GFrame gfr;
#include "glass.c"
J(void,tilt,jfloat x,jfloat y){ tiltx=x; tilty=y; if(glUp&&win&&gfr.n>1) gl_draw(&gfr,wasV>0?wasV:0,1); }
#ifdef GTEST
__attribute__((visibility("default"))) void gl_shot(void){ if(glUp) gl_draw(&gfr,wasV>0?wasV:0,1); }
#endif
J(jfloat,gpu){ return glUp?glMs:-1; }
J(void,surface,jobject s){ gl_close(); if(win) ANativeWindow_release(win); win=s?ANativeWindow_fromSurface(e,s):0; wasV=-1; a_redraw(); }
static inline unsigned cv(unsigned c){ return 0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255); } static inline unsigned kv(unsigned c){ unsigned r=c>>16&255,g=c>>8&255,b=c&255,a=r>g?r:g; if(b>a) a=b; return a<<24|b<<16|g<<8|r; }
/* over the camera only pure black lets the picture through, so the buttons stay solid */
static inline unsigned kc(unsigned c){ unsigned q=kv(c),a=(q>>24)*8; return (q&0xffffff)|(a>255?255:a)<<24; }
/* returns 1 when the video layer below should show */
J(jint,present){ if(!win) return 0; int v=a_video(); { int w,h; a_pixels(&w,&h); if(glUp&&(gw_!=w||gh_!=h)) gl_close(); gw_=w; gh_=h; int was=glUp; if(gl_open(win)){ if(!was) a_gl(1); a_gframe(&gfr); wasV=v; if(gl_draw(&gfr,v,0)&&!glSlow){ a_glms(glMs,glQ); return v; } gl_close(); glBad=1; } a_gl(0); } int *r,n=a_nrect(&r),w,h; unsigned *px=a_pixels(&w,&h); int x0=w,y0=h,x1=0,y1=0; for(int i=0;i<n;i++){ if(r[i*4]<x0) x0=r[i*4]; if(r[i*4+1]<y0) y0=r[i*4+1]; if(r[i*4+2]>x1) x1=r[i*4+2]; if(r[i*4+3]>y1) y1=r[i*4+3]; } if(v!=wasV){ wasV=v; x0=y0=0; x1=w; y1=h; } if(x1<=x0||y1<=y0) return v;
  if(ANativeWindow_getWidth(win)!=w||ANativeWindow_getHeight(win)!=h||ANativeWindow_getFormat(win)!=1) ANativeWindow_setBuffersGeometry(win,w,h,1); ARect d={x0,y0,x1,y1}; ANativeWindow_Buffer b; if(ANativeWindow_lock(win,&b,&d)) return v; if(d.left<0) d.left=0; if(d.top<0) d.top=0; if(d.right>w) d.right=w; if(d.bottom>h) d.bottom=h; if(d.right>b.width) d.right=b.width; if(d.bottom>b.height) d.bottom=b.height;
  for(int y=d.top;y<d.bottom;y++){ unsigned *o=(unsigned*)b.bits+y*b.stride,*s=px+y*w; if(v==2) for(int x=d.left;x<d.right;x++) o[x]=kc(s[x]); else if(v) for(int x=d.left;x<d.right;x++) o[x]=kv(s[x]); else for(int x=d.left;x<d.right;x++) o[x]=cv(s[x]); } ANativeWindow_unlockAndPost(win); return v; }

/* ---------- sound: a small mixer, the same sounds as in the browser ---------- */
typedef struct { _Atomic int on; int k; float f0,f1,v,len,t,ph,z,pz; } Vo; static Vo vo[32]; static AAudioStream *as; static _Atomic int asBad; static int asRun; static unsigned lastSnd,seed=7;
static short *vb,*vbOld; static _Atomic int vbOn; static int vbN; static double vbP;
static aaudio_data_callback_result_t mix(AAudioStream *s,void *u,void *data,int32_t n){ (void)u; float *o=data; float R=(float)AAudioStream_getSampleRate(s); memset(o,0,n*sizeof(float)); for(int q=0;q<32;q++){ Vo *v=vo+q; if(!atomic_load(&v->on)) continue; for(int i=0;i<n;i++){ float p=v->t/v->len; if(p>=1){ atomic_store(&v->on,0); break; } float a=v->v*powf(1e-4f/v->v,p),f=v->f1>0?v->f0*powf(v->f1/v->f0,p):v->f0,x; if(v->k==2){ seed=seed*1103515245u+12345u; float r=((seed>>16)&0x7fff)/16384.f-1,c=expf(-6.2832f*v->f0/R); v->z=c*(v->z+r-v->pz); v->pz=r; x=v->z; } else { v->ph+=f/R; if(v->ph>=1) v->ph-=1; x=v->k?4*fabsf(v->ph-.5f)-1:sinf(6.2831853f*v->ph); } float in=v->t*R/48; o[i]+=x*a*(in<1?in:1); v->t+=1/R; } }
  if(atomic_load(&vbOn)) for(int i=0;i<n;i++){ int k=(int)vbP; if(k>=vbN-1){ atomic_store(&vbOn,0); break; } float fr=(float)(vbP-k); o[i]+=(vb[k]*(1-fr)+vb[k+1]*fr)/32768.f; vbP+=16000.0/R; } for(int i=0;i<n;i++) o[i]=o[i]>1?1:o[i]<-1?-1:o[i]; return AAUDIO_CALLBACK_RESULT_CONTINUE; }
static void aerr(AAudioStream *s,void *u,aaudio_result_t r){ (void)s; (void)u; (void)r; atomic_store(&asBad,1); }
static void audio(void){ lastSnd=h_us(); if(atomic_load(&asBad)){ if(as) AAudioStream_close(as); as=0; asRun=0; atomic_store(&asBad,0); } if(!as){ AAudioStreamBuilder *b; if(AAudio_createStreamBuilder(&b)) return; AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT); AAudioStreamBuilder_setChannelCount(b,1); AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY); AAudioStreamBuilder_setDataCallback(b,mix,0); AAudioStreamBuilder_setErrorCallback(b,aerr,0); if(AAudioStreamBuilder_openStream(b,&as)) as=0; AAudioStreamBuilder_delete(b); asRun=0; } if(as&&!asRun){ AAudioStream_requestStart(as); asRun=1; } }
static void quiet(void){ if(as&&asRun&&h_us()-lastSnd>4000000u&&!atomic_load(&vbOn)){ AAudioStream_requestPause(as); asRun=0; } }
static void voice(int k,float f0,float f1,float v,float len){ for(int i=0;i<32;i++) if(!atomic_load(&vo[i].on)){ Vo *o=vo+i; o->k=k; o->f0=f0; o->f1=f1; o->v=v; o->len=len; o->t=o->ph=o->z=o->pz=0; atomic_store(&o->on,1); return; } }
void h_sound(int k,float f,int ms){ float s=ms/1000.f; audio(); if(k==0) voice(0,1500,900,.05f,.03f); else if(k==1) voice(1,f,0,.28f,s*1.6f); else if(k==2) voice(0,150,42,.7f,.22f); else if(k==3){ voice(2,1400,0,.28f,.14f); voice(1,190,120,.2f,.09f); } else if(k==5) voice(0,f,f*1.9f,ms>100?.22f:.09f,s*1.3f); else if(k==6) voice(1,f,f*.55f,ms>100?.3f:.13f,s*1.2f); else if(k==7){ voice(0,f,0,ms>100?.16f:.05f,s*2); voice(0,f*2.76f,0,ms>100?.05f:.02f,s); } else voice(2,7000,0,.14f,.05f); }
void h_voice(const void *mulaw,int n){ if(atomic_exchange(&vbOn,0)) usleep(12000); if(n<2) return; free(vbOld); vbOld=vb; vb=malloc(n*2L); const unsigned char *q=mulaw; for(int i=0;i<n;i++){ int u=~q[i]&255,x=u>>4&7,v=(((u&15)<<3)+132)<<x; vb[i]=(short)(u&128?132-v:v-132); } vbN=n; vbP=0; audio(); atomic_store(&vbOn,1); }
static unsigned char enc(int x){ int s=x<0?0x80:0,v=abs(x),e=7; if(v>32635) v=32635; v+=132; for(int m=0x4000;e>0&&!(v&m);m>>=1) e--; return (unsigned char)~(s|e<<4|(v>>(e+3)&15)); }

/* ---------- everything Java can ask for. All of these run on the one DottiOS thread, except look() ---------- */
J(void,start,jbyteArray d,jbyteArray k,jbyteArray name,jint w,jint h,jint caps,jint sd){ str(e,d,home_,400); str(e,k,cache_,400); char n[40]; str(e,name,n,40); a_name(n); a_caps(caps); os_init(w,h,(unsigned)sd); }
J(jint,frame,jint ms,jint local){ int r=a_frame((unsigned)ms,local); quiet(); return r; } J(jint,idle,jint used){ return a_idle(used); }
J(void,resize,jint w,jint h){ os_resize(w,h); } J(void,touch,jint t,jfloat x,jfloat y){ os_touch(t,x,y); } J(void,key,jint k){ os_key(k); } J(void,button,jint k){ os_button(k); } J(void,battery,jfloat l,jint on){ os_battery(l,on); } J(void,caps,jint k){ a_caps(k); } J(void,flush){ os_flush(); }
J(void,pic,jint node,jint slot,jintArray r){ int d[2]={0,0},n=r?(*e)->GetArrayLength(e,r):0; if(n>2) (*e)->GetIntArrayRegion(e,r,0,2,d); if(n<3||d[0]*d[1]!=n-2||(slot==4?d[0]!=a_thumb()||d[1]!=a_thumb():d[0]*d[1]>os_xmax())){ os_xpic(node,slot,0,0); return; } (*e)->GetIntArrayRegion(e,r,2,n-2,(jint*)os_xbuf(slot)); os_xpic(node,slot,d[0],d[1]); }
J(void,done,jint d,jint ok,jlong len){ int big=len>2000000000ll; os_xdone(d,ok,(int)(big?len/1024:len),big); } J(void,say,jint k,jint n){ os_xsay(k,n); } J(void,media,jint st,jint pos,jint dur){ a_media(st,pos,dur); }
J(void,tag,jbyteArray t,jbyteArray a){ char x[200],y[200]; str(e,t,x,200); str(e,a,y,200); unsigned char *b=os_buf(); int n=(int)strlen(x)+1; memcpy(b,x,n); memcpy(b+n,y,strlen(y)+1); os_mtag(0,0); }
J(void,root,jint v,jbyteArray p){ char x[256]; str(e,p,x,256); a_root(v,x); } J(void,gone,jint v){ a_gone(v); } J(jint,gen){ return a_gen(); } J(void,scanning,jint on){ a_scanning(on); }
J(jlong,look,jbyteArray p,jint first){ char x[256]; str(e,p,x,256); unsigned t=h_us(); Scan *s=look(x,first); LOG("looked through %s: %d entries in %u ms",x,s->n,(h_us()-t)/1000); return (jlong)(intptr_t)s; }
J(jint,merge,jint v,jlong p,jint gen,jint last){ Scan *s=(Scan*)(intptr_t)p; int r=a_merge(v,s,gen,last); free(s->e); free(s->names); free(s); return r; }
J(void,mic,jshortArray a,jint n){ if(!a){ os_micfail(); return; } static short t[8192]; if(n>8192) n=8192; (*e)->GetShortArrayRegion(e,a,0,n,t); unsigned char *b=os_buf(); for(int i=0;i<n;i++) b[i]=enc(t[i]); os_rec(n); }
/* a file picked in Android's own picker: 0 text or a theme, 1 a picture as w*h*3 bytes, 2 it could not be read, 3 a backup */
J(void,picked,jint kind,jint w,jint h,jbyteArray d,jbyteArray name){ int n=d?(*e)->GetArrayLength(e,d):0; if(kind==3){ if(n>os_bigsize()){ os_import(4,0,0,0); return; } if(n) (*e)->GetByteArrayRegion(e,d,0,n,(jbyte*)os_big()); os_import(3,0,0,n); return; } int room=os_bufsize(); if(n>room-64) kind=2; else if(n) (*e)->GetByteArrayRegion(e,d,0,n,(jbyte*)os_buf()); char x[41]; str(e,name,x,41); memset(os_buf()+room-64,0,64); memcpy(os_buf()+room-64,x,strlen(x)); os_import(kind,w,h,n); }
int h_glyph(int cp,unsigned *o){ JNIEnv *e=env(); const int N=cp&0x40000000?128*128:64*64; memset(o,0,N*4); if(!e) return 24; jintArray r=(*e)->CallStaticObjectMethod(e,core,mGly,cp); oops(e); int adv=24; if(r){ if((*e)->GetArrayLength(e,r)==N+1){ (*e)->GetIntArrayRegion(e,r,0,1,&adv); (*e)->GetIntArrayRegion(e,r,1,N,(jint*)o); } (*e)->DeleteLocalRef(e,r); } return adv; }
void os_feed(int k,char *d); void os_icon(int i,const unsigned *p); void os_wpic(int k,int w,int h,const unsigned *p); int os_nodes(char *o,int max);
J(void,feed,jint k,jbyteArray a){ int n=a?(*e)->GetArrayLength(e,a):0; char *b=malloc(n+2); if(!b) return; if(n) (*e)->GetByteArrayRegion(e,a,0,n,(jbyte*)b); b[n]=b[n+1]=0; os_feed(k,b); free(b); }
J(void,icon,jint i,jintArray a){ if(!a||(*e)->GetArrayLength(e,a)!=96*96) return; static unsigned p[96*96]; (*e)->GetIntArrayRegion(e,a,0,96*96,(jint*)p); for(int q=0;q<96*96;q++) p[q]&=0xffffff; os_icon(i,p); }
J(void,wpic,jint k,jint w,jint h,jintArray a){ int n=a?(*e)->GetArrayLength(e,a):0; if(n<w*h||n<1){ os_wpic(k,0,0,0); return; } unsigned *p=malloc(n*4L); if(!p) return; (*e)->GetIntArrayRegion(e,a,0,n,(jint*)p); for(int q=0;q<n;q++) p[q]&=0xffffff; os_wpic(k,w,h,p); free(p); }
int os_clean(unsigned char *a,int n); int os_checked(unsigned char *a,int n,unsigned char *d,int m);
J(jbyteArray,clean,jbyteArray a){ int n=a?(*e)->GetArrayLength(e,a):0; unsigned char *b=malloc((size_t)n+8); jbyteArray r=0; if(!b) return 0; if(n) (*e)->GetByteArrayRegion(e,a,0,n,(jbyte*)b); if(os_clean(b,n)){ r=(*e)->NewByteArray(e,n); if(r) (*e)->SetByteArrayRegion(e,r,0,n,(jbyte*)b); } free(b); return r; }
J(jbyteArray,checked,jbyteArray a,jbyteArray d){ int n=a?(*e)->GetArrayLength(e,a):0,m=d?(*e)->GetArrayLength(e,d):0; unsigned char *b=malloc((size_t)n+8),*q=malloc((size_t)m+8); jbyteArray r=0; if(b&&q){ if(n) (*e)->GetByteArrayRegion(e,a,0,n,(jbyte*)b); if(m) (*e)->GetByteArrayRegion(e,d,0,m,(jbyte*)q); if(os_checked(b,n,q,d?m:-1)){ r=(*e)->NewByteArray(e,n); if(r) (*e)->SetByteArrayRegion(e,r,0,n,(jbyte*)b); } } free(b); free(q); return r; }
J(jbyteArray,nodes){ static char b[60000]; int n=os_nodes(b,sizeof b); jbyteArray r=(*e)->NewByteArray(e,n); if(r) (*e)->SetByteArrayRegion(e,r,0,n,(jbyte*)b); return r; }
