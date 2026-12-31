// Runs build/kernel.bin on the real CPU as an ordinary program and fakes the PC around it:
// every port access traps, and this file answers as the timer, keyboard, mouse, disk, clock chip and display.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <ucontext.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
typedef unsigned char u8; typedef unsigned u32; typedef unsigned short u16;
static u8 *disk; static int IF,pend12,pend1; static long t0,given; static u32 idtb; static u16 bg[16]={0xb0c5}; static int bi;
static u8 kq[8192],kk[8192]; static int kh,kt; static int cmd64=-1; static u8 cmosi;
static u8 tf[8]; static int dpos=-1,dwr; static long dlba; static u8 dbuf[512]; static int saves,irqs,spk; static u16 mask=0xffff;
static long ms(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1000+t.tv_nsec/1000000; }
static void put(int k,int b){ kk[kh%8192]=k; kq[kh%8192]=b; kh++; }
static void die(const char*m,ucontext_t*c){ fprintf(stderr,"FAIL %s eip=%llx cr2=%llx\n",m,(long long)c->uc_mcontext.gregs[REG_RIP],(long long)c->uc_mcontext.gregs[REG_CR2]); _exit(1); }
static u8 bcd(int v){ return v/10*16+v%10; }
static u32 in(int p,int sz){
  if(p==0x64) return (kh!=kt)|(kh!=kt&&kk[kt%8192]?0x20:0); if(p==0x60) return kh!=kt?kq[kt++%8192]:0;
  if(p==0x71){ time_t t=time(0); struct tm*g=gmtime(&t); switch(cmosi){case 0:return bcd(g->tm_sec);case 2:return bcd(g->tm_min);case 4:return bcd(g->tm_hour);case 7:return bcd(g->tm_mday);case 8:return bcd(g->tm_mon+1);case 9:return bcd(g->tm_year%100);case 11:return 2;}return 0; }
  if(p==0x1cf) return bg[bi]; if(p==0x1f7||p==0x3f6) return 0x50|(dpos>=0?8:0);
  if(p==0x1f0){ u16 v=0; if(dpos>=0){ memcpy(&v,dbuf+dpos,2); dpos+=2; if(dpos>=512) dpos=-1; } return v; } return 0;
}
static void out(int p,u32 v,int sz,ucontext_t*c){
  if(p==0x20) IF=1; else if(p==0x70) cmosi=v&127; else if(p==0x1ce) bi=v&15; else if(p==0x1cf){ if(bi) bg[bi]=v; } else if(p==0x61) spk+=(v&3)==3;
  else if(p==0x64){ if(v==0x20) put(0,0x45); cmd64=v; } else if(p==0x60){ if(cmd64==0xd4) put(1,0xfa); cmd64=-1; }
  else if(p>=0x1f2&&p<=0x1f6) tf[p-0x1f0]=v;
  else if(p==0x1f7){ dlba=tf[3]|tf[4]<<8|tf[5]<<16|(tf[6]&15)<<24; if(v==0x20){ memcpy(dbuf,disk+dlba*512,512); dpos=0; dwr=0; } if(v==0x30){ dpos=0; dwr=1; if(dlba<2048) die("write outside the save area",c);} }
  else if(p==0x1f0&&dpos>=0){ memcpy(dbuf+dpos,&v,2); dpos+=2; if(dpos>=512){ memcpy(disk+dlba*512,dbuf,512); dpos=-1; saves++; } }
}
static void inject(ucontext_t*c){ greg_t*g=c->uc_mcontext.gregs; if(!IF||!idtb) return; int n=-1; long due=ms()-t0; if(kh!=kt&&kk[kt%8192]) n=44; else if(kh!=kt) n=33; else if(given<due){ n=32; given++; } if(n<0) return;
  u32 lo=*(u32*)(long)(idtb+n*8),hi=*(u32*)(long)(idtb+n*8+4); u32 sp=g[REG_RSP]; sp-=4; *(u32*)(long)sp=g[REG_EFL]; sp-=4; *(u32*)(long)sp=0x23; sp-=4; *(u32*)(long)sp=g[REG_RIP]; g[REG_RSP]=sp; g[REG_RIP]=(lo&0xffff)|(hi&0xffff0000); IF=0; irqs++; }
static int started;
static void onsig(int s,siginfo_t*si,void*u){ ucontext_t*c=u; greg_t*g=c->uc_mcontext.gregs;
  if(s==SIGUSR1){ g[REG_RIP]=0x10000; g[REG_RSP]=0x9eff8; *(u32*)0x9effcL=0x9f800; u16 sg[4]; memcpy(sg,&g[REG_CSGSFS],8); sg[0]=0x23; sg[3]=0x2b; memcpy(&g[REG_CSGSFS],sg,8); started=1; return; }
  int cs=g[REG_CSGSFS]&0xffff; if(cs!=0x23){ if(s==SIGALRM) return; die("host crash",c); }
  if(s==SIGALRM){ inject(c); return; } if(s!=SIGSEGV) die(strsignal(s),c);
  u8*i=(u8*)(long)(u32)g[REG_RIP]; int n=0,sz=4; if(i[0]==0x66){ sz=2; n=1; } u8 op=i[n++]; int dx=g[REG_RDX]&0xffff; greg_t*a=&g[REG_RAX];
  switch(op){
    case 0xe4: *a=(*a&~255u)|in(i[n++],1); break; case 0xec: *a=(*a&~255u)|in(dx,1); break; case 0xed: *a=(*a&~0xffffu)|(in(dx,2)&0xffff); break;
    case 0xe6: out(i[n++],*a&255,1,c); break; case 0xee: out(dx,*a&255,1,c); break; case 0xef: out(dx,*a&0xffff,2,c); break;
    case 0xfa: IF=0; break; case 0xfb: IF=1; break; case 0xf4: g[REG_RIP]+=1; if(!IF) die("halted: CPU exception",c); { struct timespec z={0,300000}; nanosleep(&z,0); } inject(c); return;
    case 0x0f: if(i[n]==1&&(i[n+1]&0x38)==0x18){ u8 m=i[n+1]; u32 ad=0; n+=2; if((m&7)==4&&(m>>6)==1){ ad=g[REG_RSP]+(signed char)i[n+1]; n+=2; } else if((m&7)==4&&(m>>6)==2){ ad=g[REG_RSP]+*(int*)(i+n+1); n+=5; } else if((m>>6)==1){ ad=((m&7)==5?g[REG_RBP]:0)+(signed char)i[n]; n+=1; } else if((m>>6)==2){ ad=((m&7)==5?g[REG_RBP]:0)+*(int*)(i+n); n+=4; } else die("lidt form",c); idtb=*(u32*)(long)(ad+2); break; }
    default: die("bad memory access",c);
  } g[REG_RIP]+=n; inject(c);
}
static void nap(int m){ long e=ms()+m; while(ms()<e){ struct timespec z={0,2000000}; nanosleep(&z,0);} }
static int px=240,py=624;
static void mouse(int dx,int dy,int b){ dy=-dy; put(1,8|b|(dx<0?0x10:0)|(dy<0?0x20:0)); put(1,dx&255); put(1,dy&255); }
static int MF; static void mv(int x,int y,int b){ while(px!=x||py!=y){ int dx=x-px,dy=y-py; if(dx>30)dx=30; if(dx<-30)dx=-30; if(dy>30)dy=30; if(dy<-30)dy=-30; px+=dx;py+=dy; dprintf(MF,"m %d %d %d\n",dx,dy,b); nap(12);} }
static void btn(int b){ dprintf(MF,"m 0 0 %d\n",b); nap(60); }
static int rf=-1; static void feed(void){ static char b[256]; static int n; char ch; while(read(rf,&ch,1)==1){ if(ch!='\n'){ b[n++]=ch; continue; } b[n]=0; n=0; int x,y,z; if(sscanf(b,"m %d %d %d",&x,&y,&z)==3) mouse(x,y,z); else if(sscanf(b,"k %d",&x)==1){ put(0,x); put(0,x|0x80);} else if(b[0]=='s'){ int f=open(b+2,O_CREAT|O_TRUNC|O_WRONLY,0644); u32 w=bg[1]?bg[1]:1024,h=bg[1]?bg[2]:768; dprintf(f,"%u %u\n",w,h); for(u32 r=0;r<h;r++) write(f,(void*)(0xe0000000L+r*w*4L),w*4); close(f);} else if(b[0]=='q'){ int f=open("build/fake.img",O_CREAT|O_TRUNC|O_WRONLY,0644); write(f,disk,8<<20); fprintf(stderr,"ok irqs=%d disk sectors written=%d speaker=%d\n",irqs,saves,spk); _exit(0);} } }
static void tick(int s,siginfo_t*si,void*u){ feed(); onsig(s,si,u); }
int main(int ac,char**av){
  int noBga=ac>2; if(noBga) bg[0]=0;
  disk=mmap(0,8<<20,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); int f=open(av[1],O_RDONLY); read(f,disk,8<<20);
  if(mmap((void*)0x10000,0x4000000,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0)==MAP_FAILED||mmap((void*)0xe0000000L,16<<20,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0)==MAP_FAILED){ perror("mmap"); return 1; }
  memcpy((void*)0x10000,disk+4096,1110*512); u32*nf=(u32*)0x9f800L; nf[0]=0xe0000000; nf[1]=4096; nf[2]=1024; nf[3]=768;
  memset((void*)0x100000L,0xcc,0x3f00000-0x100000);
  int p[2]; pipe2(p,O_NONBLOCK); rf=p[0]; MF=p[1]; fcntl(MF,F_SETFL,0); int W=noBga?368:480,HH=noBga?768:1040,OXX=0;
  if(!fork()){ close(p[0]);
    #define SHOT(n) dprintf(MF,"s /tmp/pc_" n ".raw\n"); nap(60)
    px=W/2; py=(int)(HH*.6f); float s=W/360.f; int H=HH/s; nap(4000); SHOT("lock");
    #define TAP(X,Y,N) mv((int)((X)*s),(int)((Y)*s),0); btn(1); btn(0); nap(N)
    TAP(180,H-128,2500); for(int i=0;i<4;i++){ TAP(180,H-52,1800); } TAP(180,H-290,2000); TAP(180,H-44,2000); TAP(180,H-33,2500); TAP(180,H-74,2500); SHOT("home");
    TAP(57,H-115,1200); TAP(300,H-86,900); static const int sc[]={0x23,0x12,0x26,0x26,0x18}; for(int i=0;i<5;i++){ dprintf(MF,"k %d\n",sc[i]); nap(60);} nap(1500); SHOT("note");
    TAP(180,H-8,1200); TAP(139,H-219,1200); for(int i=0;i<4;i++){ static const int q[]={0x08,0x37,0x09,0x1c}; dprintf(MF,"k %d\n",q[i]); nap(60);} nap(300); SHOT("calc"); nap(1500); dprintf(MF,"q\n"); nap(500); _exit(0); }
  stack_t st={malloc(1<<16),0,1<<16}; sigaltstack(&st,0); struct sigaction a; memset(&a,0,sizeof a); a.sa_flags=SA_SIGINFO|SA_ONSTACK; sigfillset(&a.sa_mask); a.sa_sigaction=onsig;
  sigaction(SIGSEGV,&a,0);sigaction(SIGILL,&a,0);sigaction(SIGFPE,&a,0);sigaction(SIGBUS,&a,0);sigaction(SIGTRAP,&a,0);sigaction(SIGUSR1,&a,0); a.sa_sigaction=tick; sigaction(SIGALRM,&a,0);
  __asm__ volatile("mov %0,%%ds; mov %0,%%es"::"r"(0x2b)); t0=ms(); struct itimerval iv={{0,1000},{0,1000}}; setitimer(ITIMER_REAL,&iv,0); raise(SIGUSR1); return 1;
}
