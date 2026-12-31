/* the same drawing code on this computer: the  libraries of Mesa, and a picture instead of a screen */
#define GTEST
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#define GDISPLAY eglGetPlatformDisplay(0x31DD,0,0)
#define GSURF 1
static int gpb[]={0x3057,720,0x3056,1612,0x3038};
#define GSURFACE(w) (gpb[1]=gw_,gpb[3]=gh_,(w)->w=gw_,(w)->h=gh_,eglCreatePbufferSurface(eD,eF,gpb))
static int gback(int w,int h){ static unsigned b[720*1700]; glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,b); for(int y=0;y<h;y++) memcpy(tpx+y*w,b+(h-1-y)*w,w*4); return 1; }
#define GSWAP gback(w,h)
#define GLIM 1e9
