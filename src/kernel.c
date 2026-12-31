/* dotkern: the DottiOS kernel for 32-bit PCs.
   Interrupts, timer, clock chip, PS/2 keyboard and mouse, IDE disk, PC speaker and screen. */
#define BARE
#define LITE
#define FONTS1                              /* the kernel has to fit in low memory, so only two fonts here */
#define KNAME "dotkern 0.3, 32-bit PC"
#define APPCOUNT NAPP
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

static inline void outb(u16 p,u8 v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static inline u8 inb(u16 p){ u8 v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p)); return v; }
static inline void outw(u16 p,u16 v){ __asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p)); }
static inline u16 inw(u16 p){ u16 v; __asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p)); return v; }

/* ---------- interrupts ---------- */
typedef struct { u16 lo,sel; u8 z,fl; u16 hi; } __attribute__((packed)) Gate;
static Gate idt[256]; static volatile u32 ticks;
typedef struct Frame Frame;
#define IRQ __attribute__((interrupt,target("general-regs-only"))) static void
static void gate(int n,void *f){ u32 a=(u32)f; idt[n]=(Gate){(u16)a,8,0,0x8e,(u16)(a>>16)}; }

#define QN 512
static volatile u8 rq[QN]; static volatile u8 rk[QN]; static volatile u32 qh,qt;   /* raw bytes: kind 0 keyboard, 1 mouse */
IRQ irq0(Frame *f){ ticks++; outb(0x20,0x20); }
__attribute__((target("general-regs-only"))) static inline void take(void){ for(int i=0;i<8;i++){ u8 s=inb(0x64); if(!(s&1)) break; u8 b=inb(0x60); if(qh-qt<QN){ rk[qh%QN]=s>>5&1; rq[qh%QN]=b; qh++; } } }
IRQ irq1(Frame *f){ take(); outb(0x20,0x20); }
IRQ irq12(Frame *f){ take(); outb(0xa0,0x20); outb(0x20,0x20); }
IRQ spur(Frame *f){ outb(0xa0,0x20); outb(0x20,0x20); }
__attribute__((interrupt,target("general-regs-only"))) static void trap(Frame *f){ for(;;) __asm__ volatile("cli; hlt"); }
__attribute__((interrupt,target("general-regs-only"))) static void trape(Frame *f,u32 e){ for(;;) __asm__ volatile("cli; hlt"); }

/* ---------- PC speaker ---------- */
static u32 spkOff;
void hal_sound(int k,float f,int ms){
  if(k==0){ f=1400; ms=6; } else if(k==2){ f=90; ms=50; } else if(k==3){ f=240; ms=30; } else if(k==4){ f=3200; ms=8; }
  int d=(int)(1193182/f); outb(0x43,0xb6); outb(0x42,(u8)d); outb(0x42,(u8)(d>>8)); outb(0x61,inb(0x61)|3); spkOff=ticks+ms; if(!spkOff) spkOff=1;
}

/* ---------- IDE disk: settings and notes live in a reserved area ---------- */
#define SAVE_LBA 2048                     /* settings: 2048.., files: 4096.. Each area starts with a sector that says how long it is */
static const int slotLba[2]={2048,4096},slotMax[2]={2000,9200};
static int ata_wait(int drq){ for(int i=0;i<2000000;i++){ u8 s=inb(0x1f7); if(s==0xff) return 0; if(s&0x80) continue; if(s&0x21) return 0; if(!drq||(s&8)) return 1; } return 0; }
static int ata(int lba,u8 *b,int wr){
  if(!ata_wait(0)) return 0; outb(0x1f6,0xe0|(lba>>24&15)); for(int i=0;i<15;i++) inb(0x3f6); if(!ata_wait(0)) return 0;
  outb(0x1f2,1); outb(0x1f3,(u8)lba); outb(0x1f4,(u8)(lba>>8)); outb(0x1f5,(u8)(lba>>16)); outb(0x1f7,wr?0x30:0x20); for(int i=0;i<4;i++) inb(0x3f6);
  if(!ata_wait(1)) return 0; u16 *w=(u16*)b; for(int i=0;i<256;i++) if(wr) outw(0x1f0,w[i]); else w[i]=inw(0x1f0);
  if(wr){ outb(0x1f7,0xe7); return ata_wait(0); } return 1;
}
static u8 sec[512] __attribute__((aligned(4)));
static int diskok(void){ return ata(0,sec,0)&&sec[510]==0x55&&sec[511]==0xaa&&ata(2047,sec,0)&&*(u32*)sec==0x49544f44; }  /* only ever write to our own disk */
static int haveDisk; static u32 hs[2][9216];                       /* fingerprint of every sector on disk, so only changed ones are written */
static u32 shash_(const u8 *p){ u32 h=2166136261u; const u32 *w=(const u32*)p; for(int i=0;i<128;i++) h=(h^w[i])*16777619u; return h|1; }
void hal_save(int slot,const void *p,int n){
  int c=(n+511)/512; if(!haveDisk||c+1>slotMax[slot]) return; const u8 *s=p; for(int i=0;i<c;i++){ int k=n-i*512; if(k>512) k=512; memset(sec,0,512); memcpy(sec,s+i*512,k); u32 h=shash_(sec); if(hs[slot][i]==h) continue; hs[slot][i]=0; if(!ata(slotLba[slot]+1+i,sec,1)) return; hs[slot][i]=h; }
  memset(sec,0,512); ((u32*)sec)[0]=0x32534f44; ((u32*)sec)[1]=n; ata(slotLba[slot],sec,1);
}
int hal_load(int slot,void *p,int max){
  if(slot==0) haveDisk=diskok(); if(!haveDisk||!ata(slotLba[slot],sec,0)||((u32*)sec)[0]!=0x32534f44) return 0; int n=((int*)sec)[1]; if(n<=0||n>max||(n+511)/512+1>slotMax[slot]) return 0;
  u8 *d=p; for(int i=0;i*512<n;i++){ int k=n-i*512; if(k>512) k=512; if(!ata(slotLba[slot]+1+i,sec,0)) return 0; memcpy(d+i*512,sec,k); hs[slot][i]=shash_(sec); } return n;
}

/* ---------- small things ---------- */
static inline void rdtsc(u32 *lo,u32 *hi){ __asm__ volatile("rdtsc":"=a"(*lo),"=d"(*hi)); } static u32 mhz=1000;
u32 hal_us(void){ static u32 last,acc_,rem; u32 a,b; rdtsc(&a,&b); u32 d=a-last+rem; last=a; acc_+=d/mhz; rem=d%mhz; return acc_; }
void hal_vib(int ms){} int hal_caps(void){ return CAP_POWER|CAP_TZ; } void hal_rec(int on){} void hal_play(const void *p,int n){} void hal_export(const char *a,const void *p,int n){} void hal_import(int k){} void hal_light(int v){} void hal_torch(int v){}
/* power off through ACPI: find the tables the firmware left in memory and read the sleep value from them */
static int same(const u8 *a,const char *b,int n){ while(n--) if(*a++!=(u8)*b++) return 0; return 1; }
static int acpi_off(void){
  u8 *r=0; for(u32 a=0xe0000;a<0x100000;a+=16) if(same((u8*)a,"RSD PTR ",8)){ r=(u8*)a; break; } if(!r) return 0; u8 *rs=*(u8**)(r+16); if(!same(rs,"RSDT",4)) return 0; int n=(*(int*)(rs+4)-36)/4; u8 *f=0; for(int i=0;i<n&&i<64;i++){ u8 *t=((u8**)(rs+36))[i]; if(same(t,"FACP",4)) f=t; } if(!f) return 0;
  u8 *d=*(u8**)(f+40); if(!same(d,"DSDT",4)) return 0; int len=*(int*)(d+4),a=-1,b=0; for(int i=36;i<len-16&&i<1000000;i++) if(same(d+i,"_S5_",4)&&d[i+4]==0x12){ u8 *q=d+i+5; q+=((*q&0xc0)>>6)+2; if(*q==0x0a) q++; a=*q++; if(*q==0x0a) q++; b=*q; break; } if(a<0) return 0;
  u32 smi=*(u32*)(f+48),p1=*(u32*)(f+64),p2=*(u32*)(f+68); if(!(inw(p1)&1)&&smi&&f[52]){ outb(smi,f[52]); for(int i=0;i<3000000&&!(inw(p1)&1);i++); } outw(p1,(u16)(a<<10|1<<13)); if(p2) outw(p2,(u16)(b<<10|1<<13)); return 1;
}
int hal_power(int what){
  if(what==1){ for(int i=0;i<100000&&(inb(0x64)&2);i++); outb(0x64,0xfe); for(volatile int i=0;i<20000000;i++); return 0; }
  acpi_off(); for(volatile int i=0;i<20000000;i++); return 0;
}

/* ---------- clock chip ---------- */
static int cmos(int r){ outb(0x70,r); return inb(0x71); }
static int rtc(void){
  int s,m,h,d,mo,y,s2,t=100000; do{ while((cmos(10)&0x80)&&--t>0); s=cmos(0);m=cmos(2);h=cmos(4);d=cmos(7);mo=cmos(8);y=cmos(9); s2=cmos(0); }while(s!=s2&&--t>0);
  int b=cmos(11),pm=h&0x80; h&=0x7f; if(!(b&4)){ s=(s&15)+(s>>4)*10;m=(m&15)+(m>>4)*10;h=(h&15)+(h>>4)*10;d=(d&15)+(d>>4)*10;mo=(mo&15)+(mo>>4)*10;y=(y&15)+(y>>4)*10; }
  if(!(b&2)){ h%=12; if(pm) h+=12; } if(mo<1||mo>12) mo=1; return todays(2000+y,mo,d)*86400+h*3600+m*60+s;
}

/* ---------- keyboard and mouse ---------- */
static void ps2w(int v){ for(int i=0;i<100000&&(inb(0x64)&2);i++); outb(0x60,v); }
static void ps2c(int v){ for(int i=0;i<100000&&(inb(0x64)&2);i++); outb(0x64,v); }
static int ps2r(void){ for(int i=0;i<100000;i++) if(inb(0x64)&1) return inb(0x60); return -1; }
static void ps2_init(void){
  ps2c(0xad); ps2c(0xa7); for(int i=0;i<16&&(inb(0x64)&1);i++) inb(0x60);
  ps2c(0x20); int c=ps2r(); if(c<0) c=0x45; c=(c|0x43)&~0x30; ps2c(0x60); ps2w(c); ps2c(0xae); ps2c(0xa8);
  ps2c(0xd4); ps2w(0xf6); ps2r(); ps2c(0xd4); ps2w(0xf4); ps2r();
}
static const char KM[2][58]={"\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ","\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 "};
static float mx_,my_; static int mb,curT; static int pw_,ph_;
static void input(void){
  static int sh,ext,mi; static u8 pk[3];
  while(qt!=qh){ int k=rk[qt%QN]; u8 b=rq[qt%QN]; qt++;
    if(!k){ if(b==0xe0){ ext=1; continue; } if(b==0x2a||b==0x36) sh=1; else if(b==0xaa||b==0xb6) sh=0; else if(b<58){ int c=ext?(b==0x1c?'\n':b==0x35?'/':0):KM[sh][b]; if(c&&c!=27&&c!='\t') os_key(c); } ext=0; }
    else { if(mi==0&&!(b&8)) continue; pk[mi++]=b; if(mi<3) continue; mi=0; if(pk[0]&0xc0) continue;
      int dx=pk[1]-((pk[0]&0x10)?256:0),dy=pk[2]-((pk[0]&0x20)?256:0); mx_=clampf(mx_+dx,0,pw_-1); my_=clampf(my_-dy,0,ph_-1); curT=ticks+4000;
      int nb=pk[0]&1; if(nb!=mb){ os_touch(nb?0:2,mx_,my_); mb=nb; } else if(nb) os_touch(1,mx_,my_); } }
}

/* ---------- screen ---------- */
typedef struct { u32 fb,pitch,w,h; } Info;
static void bga(int i,int v){ outw(0x1ce,i); outw(0x1cf,v); }
static int bgr(int i){ outw(0x1ce,i); return inw(0x1cf); }

extern u8 bss_start[],bss_end[];
__attribute__((section(".entry"))) void kmain(Info *bi){
  for(u8 *p=bss_start;p<bss_end;p+=4) *(volatile u32*)p=0;
  Info v=*bi;
  /* Emulators have a display that can take any size: ask it for a real phone shape. */
  int id=bgr(0); pw_=480; ph_=1040;
  if(id>=0xb0c0&&id<=0xb0cf){ bga(4,0); bga(1,480); bga(2,1040); bga(3,32); bga(6,480); bga(7,1040); bga(8,0); bga(9,0); bga(4,0x41);
    if(bgr(1)==480&&bgr(2)==1040){ v.w=480; v.h=1040; v.pitch=bgr(6)*4; if(v.pitch<1920) v.pitch=1920; } else { bga(4,0); bga(1,v.w); bga(2,v.h); bga(3,32); bga(6,v.w); bga(4,0x41); } }
  if(v.h!=1040){ ph_=v.h; pw_=(int)(v.h*.48f)&~1; for(u32 y=0;y<v.h;y++) memset((u8*)v.fb+y*v.pitch,0,v.w*4); }
  int ox=(v.w-pw_)/2; mx_=pw_/2; my_=ph_*.6f;

  for(int i=0;i<32;i++) gate(i,i==8||(i>=10&&i<=14)||i==17?(void*)trape:(void*)trap); for(int i=32;i<48;i++) gate(i,spur); gate(32,irq0); gate(33,irq1); gate(44,irq12);
  struct { u16 n; u32 a; } __attribute__((packed)) ir={sizeof idt-1,(u32)idt}; __asm__ volatile("lidt %0"::"m"(ir));
  outb(0x20,0x11);outb(0xa0,0x11);outb(0x21,32);outb(0xa1,40);outb(0x21,4);outb(0xa1,2);outb(0x21,1);outb(0xa1,1);
  ps2_init(); outb(0x43,0x36); outb(0x40,1193&255); outb(0x40,1193>>8);         /* 1000 ticks a second */
  outb(0x21,0xf8); outb(0xa1,0xef); __asm__ volatile("sti");

  { u32 a,b,c; rdtsc(&a,&b); u32 e=ticks+50; while((int)(ticks-e)<0) __asm__ volatile("hlt"); rdtsc(&c,&b); mhz=(c-a)/50000; if(mhz<50) mhz=1000; }
  os_init(pw_,ph_,cmos(0)*7919+cmos(2)*104729+1); int base=rtc(); u32 t0=ticks; int cshow=0; float lx=-1,ly=-1;
  for(;;){
    input(); u32 t=ticks; int d=os_frame(t-t0,base+(t-t0)/1000+sv.tz*1800);
    if(spkOff&&(int)(ticks-spkOff)>=0){ outb(0x61,inb(0x61)&~3); spkOff=0; }
    int cs=(int)(curT-ticks)>0;
    if(d||cs!=cshow||(cs&&(mx_!=lx||my_!=ly))){ cshow=cs; lx=mx_; ly=my_;
      u8 *f=(u8*)v.fb+ox*4; static int cy0=-1; if(d) for(int i=0;i<nR;i++) for(int y=dR[i].y0;y<dR[i].y1;y++) memcpy(f+y*v.pitch+dR[i].x0*4,scr.px+y*pw_+dR[i].x0,(dR[i].x1-dR[i].x0)*4);
      if(cy0>=0){ int a=cy0<0?0:cy0,b=cy0+28>ph_?ph_:cy0+28; for(int y=a;y<b;y++) memcpy(f+y*v.pitch,scr.px+y*pw_,pw_*4); cy0=-1; }     /* wipe the old pointer */
      if(cs){ cy0=(int)my_-14; if(cy0<0) cy0=0; }
      if(cs){ Surf fs={(u32*)f,v.pitch/4,ph_}; float s=S; RECORD=0; target(&fs); CX1=pw_; S=1; OX=OY=0; ALPHA=1; disc(mx_,my_,mb?8:10,0x161a19); disc(mx_,my_,mb?6:8,0xffffff); S=s; } }
    else __asm__ volatile("hlt");
  }
}
/* no real files, media or web on this build */
int hal_fs(int op,const char *a,const char *b){ return 0; } void hal_x(int op,int a,int b,const void *p,int n){}
