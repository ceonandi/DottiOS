// Runs build/init-x86, the same source as the phone version, as if it were on a Galaxy A13.
// Every system call is watched: mounts, reboots and driver calls are answered here instead of by the real kernel.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <linux/fb.h>
#include <linux/input.h>
#define RT "/tmp/fp"
static pid_t pid; static int fbfd=-1,isev[64],pans,blanks,modes,mounts,bad; static char rebooted[40];
static void poke(unsigned long a,const void *p,int n){ char path[40]; sprintf(path,"/proc/%d/mem",pid); static int f=-1; if(f<0) f=open(path,O_RDWR); pwrite(f,p,n,a); }
static void peeks(unsigned long a,char *o,int n){ char path[40]; sprintf(path,"/proc/%d/mem",pid); static int f=-1; if(f<0) f=open(path,O_RDONLY); int r=pread(f,o,n-1,a); o[r<0?0:r]=0; }
static int run_script(void);
int main(int c,char**v){
  int card=!getenv("NOCARD"); system("rm -rf " RT ".run; mkdir -p " RT "/dev/input " RT "/proc/sys/kernel " RT "/sys/class/block/mmcblk0/device " RT "/sys/class/block/mmcblk2/device " RT "/sys/class/backlight/panel " RT "/sys/class/power_supply/battery " RT "/sys/class/sec/tsp/input " RT "/sys/class/timed_output/vibrator " RT "/sd " RT "/usb; if [ -n \"$USB\" ]; then mkdir -p " RT "/sys/class/block/sda1; echo 15000 > " RT "/sys/class/block/sda1/size; fi; echo 4.19.198-fake > " RT "/proc/sys/kernel/osrelease; echo MMC > " RT "/sys/class/block/mmcblk0/device/type; echo 200 > " RT "/sys/class/backlight/panel/brightness; echo 73 > " RT "/sys/class/power_supply/battery/capacity; echo Charging > " RT "/sys/class/power_supply/battery/status; echo 0 > " RT "/sys/class/sec/tsp/input/enabled; echo 0 > " RT "/sys/class/timed_output/vibrator/enable; rm -f " RT "/dev/input/*; cp build/init-x86 " RT "/init");
  system(card?"echo SD > " RT "/sys/class/block/mmcblk2/device/type":"rm -f " RT "/sys/class/block/mmcblk2/device/type"); int f=open(RT "/dev/fb0",O_CREAT|O_RDWR|O_TRUNC,0644); ftruncate(f,1088*4*2408*2); unsigned char *fb=mmap(0,1088*4*2408*2,PROT_READ,MAP_SHARED,f,0); mkfifo(RT "/dev/input/event0",0600); mkfifo(RT "/dev/input/event3",0600); int k0=open(RT "/dev/input/event0",O_RDWR),t0=open(RT "/dev/input/event3",O_RDWR);
  pid=fork(); if(!pid){ ptrace(PTRACE_TRACEME,0,0,0); chroot(RT); chdir("/"); execl("/init","/init",(char*)0); _exit(9); }
  if(!fork()){ /* the finger: reads "d x y", "m x y", "u", "p ms", "v", "w ms", "s file" */
    char l[200]; struct input_event e; memset(&e,0,sizeof e); static int id=1;
    #define EV(fd,T,C,V) e.type=T,e.code=C,e.value=V,write(fd,&e,sizeof e)
    while(fgets(l,200,stdin)){ float x,y; int ms; char n[100]; if(sscanf(l,"d %f %f",&x,&y)==2){ EV(t0,3,47,0); EV(t0,3,57,id++); EV(t0,3,53,(int)(x*3)); EV(t0,3,54,(int)(y*3)); EV(t0,1,330,1); EV(t0,0,0,0); } else if(sscanf(l,"m %f %f",&x,&y)==2){ EV(t0,3,53,(int)(x*3)); EV(t0,3,54,(int)(y*3)); EV(t0,0,0,0); usleep(14000); } else if(l[0]=='u'){ EV(t0,3,57,-1); EV(t0,1,330,0); EV(t0,0,0,0); } else if(sscanf(l,"p %d",&ms)==1){ EV(k0,1,116,1); EV(k0,0,0,0); usleep(ms*1000); EV(k0,1,116,0); EV(k0,0,0,0); } else if(l[0]=='v'){ EV(k0,1,115,1); EV(k0,0,0,0); EV(k0,1,115,0); EV(k0,0,0,0); } else if(sscanf(l,"w %d",&ms)==1) usleep(ms*1000); else if(sscanf(l,"s %99s",n)==1){ int o=open(n,O_CREAT|O_TRUNC|O_WRONLY,0644); for(int i=0;i<2408;i++) write(o,fb+i*1088*4,1080*4); close(o); } }
    kill(pid,SIGTERM); _exit(0); }
  int st; waitpid(pid,&st,0); ptrace(PTRACE_SETOPTIONS,pid,0,PTRACE_O_TRACESYSGOOD|PTRACE_O_EXITKILL); int in=0; long nr=0,force=0; int fk=0; struct user_regs_struct r; long calls=0;
  for(;;){ ptrace(PTRACE_SYSCALL,pid,0,0); if(waitpid(pid,&st,0)<0) break; if(WIFEXITED(st)||WIFSIGNALED(st)){ printf("ended: exit %d signal %d\n",WIFEXITED(st)?WEXITSTATUS(st):-1,WIFSIGNALED(st)?WTERMSIG(st):0); break; } if(WSTOPSIG(st)!=(SIGTRAP|0x80)){ if(WSTOPSIG(st)==SIGTERM){ printf("stopped by the test\n"); kill(pid,SIGKILL); break; } if(WSTOPSIG(st)==SIGSEGV||WSTOPSIG(st)==SIGILL){ ptrace(PTRACE_GETREGS,pid,0,&r); printf("CRASH at %llx\n",r.rip); kill(pid,SIGKILL); break; } continue; }
    ptrace(PTRACE_GETREGS,pid,0,&r); if(!in){ in=1; nr=r.orig_rax; fk=0; calls++;
      if(nr==165){ char a[60],b[60],t[60]; peeks(r.rdi,a,60); peeks(r.rsi,b,60); peeks(r.rdx,t,60); printf("mount %s on %s as %s\n",a,b,t); mounts++; fk=1; force=0; if(!strncmp(a,"/dev/mm",7)&&strncmp(a,"/dev/mmcblk2",12)){ printf("BAD: tried to mount something that is not the SD card\n"); bad=1; } if(!strcmp(a,"/dev/mmcblk2p1")&&!strcmp(t,"vfat")&&getenv("EXFAT")) force=-EINVAL; }
      else if(nr==166) fk=1,force=0; else if(nr==169){ sprintf(rebooted,"%llx",r.rdx); printf("reboot call %s\n",rebooted); kill(pid,SIGKILL); break; }
      else if(nr==103){ fk=1; const char *m="<5>[0.0] Linux androidboot.serialno=R58T1234567 androidboot.em.did=20A1B2 ok\n"; poke(r.rsi,m,strlen(m)); force=strlen(m); }
      else if(nr==257){ char p[120]; peeks(r.rsi,p,120); if(strstr(p,"mmcblk")&&strncmp(p,"/sys/",5)){ printf("BAD: opened %s\n",p); bad=1; } if((r.rdx&3)&&strncmp(p,"/sd/",4)&&strncmp(p,"/usb/",5)&&strncmp(p,"/sys/",5)&&strncmp(p,"/proc/",6)&&strncmp(p,"/dev/fb",7)&&strncmp(p,"/dev/gr",7)){ printf("BAD: opened for writing %s\n",p); bad=1; } }
      else if(nr==263||nr==258||nr==264){ char p[300],q[300]="/sd/"; peeks(r.rsi,p,300); if(nr==264) peeks(r.r10,q,300); int ok1=!strncmp(p,"/sd/",4)||!strncmp(p,"/usb/",5)||nr==258&&(!strcmp(p,"/dev")||!strcmp(p,"/proc")||!strcmp(p,"/sys")||!strcmp(p,"/sd")||!strcmp(p,"/usb")),ok2=!strncmp(q,"/sd/",4)||!strncmp(q,"/usb/",5); if(!ok1||!ok2||strstr(p,"/../")||strstr(q,"/../")){ printf("BAD: changed %s %s\n",p,q); bad=1; } if(nr!=258) printf("%s %s %s\n",nr==263?"unlink":"rename",p,nr==264?q:""); }
      else if(nr==16){ unsigned q=r.rsi; int fd=r.rdi; char ln[64],tg[200]; sprintf(ln,"/proc/%d/fd/%d",pid,fd); int n=readlink(ln,tg,199); tg[n<0?0:n]=0; int e=strstr(tg,"event0")?1:strstr(tg,"event3")?2:0; fk=1; force=0;
        if(q==0x4600){ struct fb_var_screeninfo s; memset(&s,0,sizeof s); s.xres=s.xres_virtual=1080; s.yres=2408; s.yres_virtual=4816; s.bits_per_pixel=32; s.red.offset=0; s.green.offset=8; s.blue.offset=16; s.transp.offset=24; s.red.length=s.green.length=s.blue.length=s.transp.length=8; poke(r.rdx,&s,sizeof s); }
        else if(q==0x4602){ struct fb_fix_screeninfo s; memset(&s,0,sizeof s); strcpy(s.id,"exynos-fb"); s.smem_len=1088*4*2408*2; s.line_length=1088*4; poke(r.rdx,&s,sizeof s); } else if(q==0x4601) modes++; else if(q==0x4606) pans++; else if(q==0x4611) blanks++;
        else if(q>>8==0x806045&&e){ unsigned char k[96]={0}; int c=e==1?116:330; k[c/8]|=1<<(c%8); if(e==1) k[115/8]|=1<<(115%8),k[114/8]|=1<<(114%8); poke(r.rdx,k,96); } else if(q==0x80084523&&e==2){ unsigned char k[8]={0}; k[53/8]|=1<<(53%8); k[54/8]|=1<<(54%8); k[57/8]|=1<<(57%8); poke(r.rdx,k,8); } else if(q==0x80404506&&e){ const char *n=e==1?"gpio_keys":"sec_touchscreen"; poke(r.rdx,n,strlen(n)+1); }
        else if(q==0x80184575||q==0x80184576){ int a[6]={0,0,q==0x80184575?1079:2407,0,0,0}; poke(r.rdx,a,24); } else if(!e) force=-ENOTTY; }
      if(fk){ r.orig_rax=-1; ptrace(PTRACE_SETREGS,pid,0,&r); }
    } else { in=0; if(fk){ ptrace(PTRACE_GETREGS,pid,0,&r); r.rax=force; ptrace(PTRACE_SETREGS,pid,0,&r); } } }
  printf("calls %ld, mode set %d, shown %d, blank %d, bad %d\n",calls,modes,pans,blanks,bad); return bad;
}
