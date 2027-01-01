/* DottiOS's own glass, drawn by the graphics chip (OpenGL ES 3.0). Part of host.c.
   The core paints flat layers and says where glass lies between them. Here each piece of glass becomes a lens:
   shape (distance to a rounded rectangle, near ones flow together) > height of a convex rim > surface normal >
   the light ray bent by Snell's law, a little differently for red, green and blue > tint that keeps words readable > rim light that follows the tilt. */
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "gl.h"
static EGLDisplay eD; static EGLContext eC; static EGLSurface eS; static EGLConfig eF; static int glUp,glBad; static float tiltx,tilty;
static GLuint tLay[GLAY],tA[2],fA[2],tB[5],fB[5],pCopy,pDown,pUp,pGlass,vao; static int tw_,th_,glQ=3; static float glMs=-1; static int glSlow,glLast; static int glSm,glFr,glFresh=1;
#define VS "#version 300 es\nvoid main(){ vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(p*2.-1.,0.,1.); }"
#define HD "#version 300 es\nprecision highp float; precision highp int; out vec4 o; uniform sampler2D t; uniform vec2 sz;\n"
/* mode 0: into a texture, 1: to the screen, 2: video shows through black, 3: camera shows through black. sw: 1 the core's blue-first pixels, 2 the same with see-through parts */
static const char F_COPY[]=HD "uniform int mode; uniform float sw; uniform vec3 mul; void main(){ vec2 p=gl_FragCoord.xy; if(mode>0) p.y=sz.y-p.y; vec4 c=texelFetch(t,ivec2(p),0); if(sw>.5) c.rgb=c.bgr; o=vec4(c.rgb*mul,1.); if(sw>1.5) o.a=c.a; if(mode>1){ float a=max(o.r,max(o.g,o.b)); o.a=mode==3?min(1.,a*8.):a; } }";
static const char F_DOWN[]=HD "uniform float r; void main(){ vec2 u=gl_FragCoord.xy/sz,h=r*.5/sz; vec3 s=texture(t,u).rgb*4.; s+=texture(t,u-h).rgb+texture(t,u+h).rgb+texture(t,u+vec2(h.x,-h.y)).rgb+texture(t,u-vec2(h.x,-h.y)).rgb; o=vec4(s/8.,1.); }";
static const char F_UP[]=HD "uniform float r; void main(){ vec2 u=gl_FragCoord.xy/sz,h=r*.5/sz; vec3 s=texture(t,u+vec2(-h.x*2.,0.)).rgb+texture(t,u+vec2(h.x*2.,0.)).rgb+texture(t,u+vec2(0.,h.y*2.)).rgb+texture(t,u-vec2(0.,h.y*2.)).rgb+2.*(texture(t,u+vec2(-h.x,h.y)).rgb+texture(t,u+h).rgb+texture(t,u+vec2(h.x,-h.y)).rgb+texture(t,u-h).rgb); o=vec4(s/12.,1.); }";
static const char F_GLASS[]=HD
/* k: how strongly it bends, how far the colours part, tint, shine. k2: -, scale, quality. q: corner, opacity, light words */
"uniform int n,ns; uniform vec4 sg[64]; uniform vec4 b[6]; uniform vec4 q[6]; uniform vec4 k; uniform vec4 k2; uniform vec2 tilt; uniform float melt;\n"
"float box(vec2 p,vec4 a,float r){ vec2 d=abs(p-a.xy)-a.zw+r; return min(max(d.x,d.y),0.)+length(max(d,0.))-r; }\n"
"float shape(vec2 p){ if(ns>0){ float d=1e9; for(int i=0;i<ns;i++){ vec2 a=sg[i].xy,v=sg[i].zw-a,w=p-a; float z=clamp(dot(w,v)/max(dot(v,v),.001),0.,1.); w-=v*z; d=min(d,dot(w,w)); } return sqrt(d)-q[0].x; }\n"
" float d=box(p,b[0],q[0].x); for(int i=1;i<n;i++){ float e=box(p,b[i],q[i].x); if(melt<1.) d=min(d,e); else { float h=max(melt-abs(d-e),0.)/melt; d=min(d,e)-h*h*melt*.25; } } return d; }\n"
"vec2 lens(vec3 N,float eta,float deep){ vec3 R=refract(vec3(0.,0.,-1.),N,1./eta); return R.xy/max(-R.z,.05)*deep; }\n"
"void main(){ vec2 p=gl_FragCoord.xy; float d=shape(p); float al=q[0].y,cover=clamp(.5-d,0.,1.);\n"
" if(cover<=0.){ float s=max(0.,1.-d/(14.*k2.y)); o=vec4(0.,0.,0.,s*s*.16*al); return; }\n"
" vec2 e=vec2(.75,0.); vec2 g=vec2(shape(p+e.xy)-shape(p-e.xy),shape(p+e.yx)-shape(p-e.yx)); float gl=length(g); g=gl>.001?g/gl:vec2(0.);\n"
" float m=ns>0?q[0].x*1.5:min(b[0].z,b[0].w); float wide=min(m*.62,17.*k2.y),z=clamp(-d/wide,0.,1.),u=1.-z; float ht=pow(max(1.-u*u*u*u,0.),.25); float sl=min(u*u*u/max(ht*ht*ht,.02),6.);\n"
" vec3 N=normalize(vec3(g*sl*k.x*1.1,1.)); float dd=wide*1.15*(.35+.65*ht)*k.x*1.75; vec2 gd=lens(N,1.5,dd); vec3 c;\n"
" if(k.y>.01&&k2.z>1.5){ vec2 rd=lens(N,1.5-.09*k.y,dd),bd=lens(N,1.5+.11*k.y,dd); c=vec3(texture(t,(p+rd)/sz).r,texture(t,(p+gd)/sz).g,texture(t,(p+bd)/sz).b); } else c=texture(t,(p+gd)/sz).rgb;\n"
" float lite=q[0].z; float L=sqrt(dot(c*c,vec3(.2126,.7152,.0722))); vec3 tc=lite>.5?vec3(.055,.06,.075):vec3(1.); float a=k.z*(lite>.5?.62:.5);\n"
" if(lite>.5) a=max(a,clamp((L-.31)/max(L-.06,.01),0.,1.)); else a=max(a,clamp((.76-L)/max(1.-L,.01),0.,1.));\n"
" float sat=dot(c,vec3(.3,.59,.11)); c=mix(vec3(sat),c,1.12); c=mix(c,tc,a);\n"
" vec2 ld=normalize(vec2(-.55,-.83)+tilt*1.6); float f=dot(g,ld); float rim=smoothstep(1.6*k2.y+.8,0.,-d-.4); float lit=pow(abs(f),2.2)*(f>0.?1.:.62)+.12;\n"
" vec3 H=normalize(vec3(ld*.72,1.)); float glint=pow(max(dot(N,H),0.),42.)*u*.34; c+=(rim*lit*.85+glint)*k.w; c-=smoothstep(wide*.5,0.,-d)*max(-f,0.)*.07*k.w;\n"
" o=vec4(clamp(c,0.,1.)*cover,cover)*al; }";
static GLuint shd(GLenum k,const char *s){ GLuint h=glCreateShader(k); glShaderSource(h,1,&s,0); glCompileShader(h); GLint ok=0; glGetShaderiv(h,GL_COMPILE_STATUS,&ok); if(!ok){ char b[600]; b[0]=0; glGetShaderInfoLog(h,600,0,b); LOG("glass shader: %s",b); return 0; } return h; }
static GLuint prg(const char *f){ GLuint a=shd(GL_VERTEX_SHADER,VS),b=shd(GL_FRAGMENT_SHADER,f); if(!a||!b) return 0; GLuint p=glCreateProgram(); glAttachShader(p,a); glAttachShader(p,b); glLinkProgram(p); GLint ok=0; glGetProgramiv(p,GL_LINK_STATUS,&ok); return ok?p:0; }
static void texs(GLuint *t,int w,int h,int lin){ glGenTextures(1,t); glBindTexture(GL_TEXTURE_2D,*t); glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,w,h); int f=lin?GL_LINEAR:GL_NEAREST; glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,f); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,f); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_MIRRORED_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_MIRRORED_REPEAT); }
static void fbo(GLuint *f,GLuint t){ glGenFramebuffers(1,f); glBindFramebuffer(GL_FRAMEBUFFER,*f); glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0); }
static void gl_size(int w,int h){ if(tw_==w&&th_==h) return; if(tw_){ glDeleteTextures(GLAY,tLay); glDeleteTextures(2,tA); glDeleteTextures(5,tB); glDeleteFramebuffers(2,fA); glDeleteFramebuffers(5,fB); } tw_=w; th_=h; for(int i=0;i<GLAY;i++) texs(tLay+i,w,h,0); for(int i=0;i<2;i++){ texs(tA+i,w,h,1); fbo(fA+i,tA[i]); } for(int i=0;i<5;i++){ texs(tB+i,w>>i,h>>i,1); fbo(fB+i,tB[i]); } glFresh=1; }
static char glMark[440],glSl[440]; static int glOkFr;
static void gl_close(void){ if(eD){ eglMakeCurrent(eD,0,0,0); if(eS) eglDestroySurface(eD,eS); if(eC) eglDestroyContext(eD,eC); } eS=0; eC=0; glUp=0; tw_=0; }
/* returns 1 when the chip draws. Any trouble: DottiOS goes on without it, as before */
static int gl_open(ANativeWindow *w){
  if(glUp) return 1; if(glBad||!w) return 0; if(!glMark[0]) snprintf(glMark,sizeof glMark,"%s/gl.try",h_cache()); if(!glSl[0]) snprintf(glSl,sizeof glSl,"%s/gl.slow",h_cache()); { char b[40]={0}; int f=open(glSl,O_RDONLY); if(f>=0){ int n=(int)read(f,b,39); close(f); if(n>0&&!strcmp(b,__DATE__ __TIME__)){ glBad=1; return 0; } } }      /* this version was too slow here before */
  if(access(glMark,0)==0){ unlink(glMark); glBad=1; LOG("glass: the last start did not finish, drawing without it"); return 0; } int mf=open(glMark,O_CREAT|O_WRONLY,0600); if(mf>=0) close(mf); glOkFr=0;
  const EGLint ca[]={EGL_RENDERABLE_TYPE,0x40,EGL_SURFACE_TYPE,GSURF,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE},cx[]={0x3098,3,EGL_NONE}; EGLint n=0;
  if(!eD){ eD=GDISPLAY; if(!eD||!eglInitialize(eD,0,0)||!eglChooseConfig(eD,ca,&eF,1,&n)||n<1) goto bad; }
  eC=eglCreateContext(eD,eF,0,cx); if(!eC) goto bad; eS=GSURFACE(w); if(!eS||!eglMakeCurrent(eD,eS,eS,eC)) goto bad;
  pCopy=prg(F_COPY); pDown=prg(F_DOWN); pUp=prg(F_UP); pGlass=prg(F_GLASS); if(!pCopy||!pDown||!pUp||!pGlass) goto bad; glGenVertexArrays(1,&vao); glBindVertexArray(vao); glDisable(GL_DEPTH_TEST); glUp=1; glFresh=1; LOG("glass: %s",(const char*)glGetString(GL_RENDERER)); return 1;
bad: LOG("glass: not available here (%x)",eglGetError()); gl_close(); glBad=1; unlink(glMark); return 0;
}
static GLint ul(GLuint p,const char *n){ return glGetUniformLocation(p,n); }
static void full(GLuint p,GLuint t,GLuint f,int w,int h){ glUseProgram(p); glBindFramebuffer(GL_FRAMEBUFFER,f); glViewport(0,0,w,h); glBindTexture(GL_TEXTURE_2D,t); glUniform2f(ul(p,"sz"),(float)w,(float)h); }
static void copy(GLuint t,GLuint f,int w,int h,int mode,float sw,const float *mul){ full(pCopy,t,f,w,h); glUniform1i(ul(pCopy,"mode"),mode); glUniform1f(ul(pCopy,"sw"),sw); glUniform3f(ul(pCopy,"mul"),mul[0],mul[1],mul[2]); glDrawArrays(GL_TRIANGLES,0,3); }
static float gapof(const GGlass *a,const GGlass *b){ float x=a->x>b->x?a->x-b->x-b->w:b->x-a->x-a->w,y=a->y>b->y?a->y-b->y-b->h:b->y-a->y-a->h; return x>y?x:y; }
static GLuint blurred(int s,float amt,int w,int h){                         /* amt 0..1: into smaller and smaller copies, then back up */
  if(amt<.02f) return tA[s]; float v=amt*4.2f; int n=(int)v+1; if(n>4) n=4; if(glQ<2&&n<3) n=3; float r=.8f+1.5f*(v-(n-1)); if(r<.8f) r=.8f; GLuint src=tA[s]; int lo=n>2||glQ<2;
  for(int i=1;i<=n;i++){ full(pDown,src,fB[i],w>>i,h>>i); glUniform1f(ul(pDown,"r"),r); glDrawArrays(GL_TRIANGLES,0,3); src=tB[i]; }
  for(int i=n-1;i>=lo;i--){ full(pUp,src,fB[i],w>>i,h>>i); glUniform1f(ul(pUp,"r"),r); glDrawArrays(GL_TRIANGLES,0,3); src=tB[i]; } return src; }
/* panels that cover other panels and words are blurred more: pass 1 */
static int thick(const GGlass *g,float U){ return g->lv>1&&g->w>100*U&&g->h>50*U; }
static void lenses1(const GFrame *f,int lv,int s,int pass){
  int w=f->w,h=f->h; float U=w/360.f; int any=0; for(int i=0;i<f->ng;i++) any|=f->g[i].lv==lv&&thick(f->g+i,U)==pass; if(!any) return; float bl=f->mode==2?f->set[2]*.7f+.3f:f->set[2]; if(pass&&bl<.62f) bl=.62f; GLuint src=blurred(s,bl,w,h),P=pGlass; full(P,src,fA[!s],w,h); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA); glEnable(GL_SCISSOR_TEST);
  float re=f->mode==2||glQ<1?0:f->set[1],melt=10*U*f->set[5]; unsigned char done[GMAX]={0}; glUniform4f(ul(P,"k"),re,re>0?f->set[6]:0,f->set[3],f->set[4]); glUniform4f(ul(P,"k2"),1,U,(float)glQ,0); glUniform2f(ul(P,"tilt"),tiltx,tilty); glUniform1f(ul(P,"melt"),melt);
  for(int i=0;i<f->ng;i++){ if(done[i]||f->g[i].lv!=lv||thick(f->g+i,U)!=pass) continue; int id[6],n=1,ns=f->g[i].ns; if(ns>64) ns=64; id[0]=i; done[i]=1; for(int k=0;k<n&&melt>1&&!ns;k++) for(int j=0;j<f->ng&&n<6;j++) if(!done[j]&&!f->g[j].ns&&thick(f->g+j,U)==pass&&f->g[j].lv==lv&&f->g[j].light==f->g[i].light&&f->g[j].al==f->g[i].al&&gapof(f->g+id[k],f->g+j)<melt){ done[j]=1; id[n++]=j; }
    float b[24],q[24]={0},m=15*U; int a=w,c=h,d=0,e=0; for(int k=0;k<n;k++){ const GGlass *g=f->g+id[k]; b[k*4]=g->x+g->w/2; b[k*4+1]=g->y+g->h/2; b[k*4+2]=g->w/2; b[k*4+3]=g->h/2; q[k*4]=g->r; q[k*4+1]=g->al; q[k*4+2]=(float)g->light; int x0=(int)(g->x-m),y0=(int)(g->y-m),x1=(int)(g->x+g->w+m),y1=(int)(g->y+g->h+m); if(x0<g->c[0]) x0=g->c[0]; if(y0<g->c[1]) y0=g->c[1]; if(x1>g->c[2]) x1=g->c[2]; if(y1>g->c[3]) y1=g->c[3]; if(x0<a) a=x0; if(y0<c) c=y0; if(x1>d) d=x1; if(y1>e) e=y1; }
    if(a<0) a=0; if(c<0) c=0; if(d>w) d=w; if(e>h) e=h; if(d<=a||e<=c) continue; glScissor(a,c,d-a,e-c); glUniform1i(ul(P,"n"),n); glUniform1i(ul(P,"ns"),ns);
    if(ns){ float s4[256]; const GGlass *g=f->g+i; for(int k=0;k<ns*2;k++){ s4[k*2]=(g->seg[k*2]+g->sx)*g->sk; s4[k*2+1]=(g->seg[k*2+1]+g->sy)*g->sk; } glUniform4fv(ul(P,"sg"),ns,s4); }
    glUniform4fv(ul(P,"b"),n,b); glUniform4fv(ul(P,"q"),n,q); glDrawArrays(GL_TRIANGLES,0,3); }
  glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND);
}
static void lenses(const GFrame *f,int lv,int s){ lenses1(f,lv,s,0); lenses1(f,lv,s,1); }
static void upl(int k,const GFrame *f,int all){ glBindTexture(GL_TEXTURE_2D,tLay[k]); glPixelStorei(GL_UNPACK_ROW_LENGTH,f->w); if(all) glTexSubImage2D(GL_TEXTURE_2D,0,0,0,f->w,f->h,GL_RGBA,GL_UNSIGNED_BYTE,f->px[k]); else for(int i=0;i<f->nr;i++){ const int *r=f->rc+i*4; glTexSubImage2D(GL_TEXTURE_2D,0,r[0],r[1],r[2]-r[0],r[3]-r[1],GL_RGBA,GL_UNSIGNED_BYTE,f->px[k]+r[1]*f->w+r[0]); } }
static double msnow(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e3+t.tv_nsec/1e6; }
/* again: nothing was painted, only the light moved */
static int gl_draw(const GFrame *f,int video,int again){
  if(f->w<2) return 0; int probe=!again&&(glFr++&15)==0; if(probe) glFinish(); double t0=msnow(); static int ln; int w=f->w,h=f->h; gl_size(w,h); if(!again){ for(int k=0;k<f->n;k++) upl(k,f,glFresh||k>=ln); ln=f->n; glFresh=0; }
#ifdef GTEST
  if(!again){ unlink(glMark); return 1; }          /* the desktop test draws only the frames it looks at */
#endif
  static const float one[3]={1,1,1},WG[3][2]={{225/256.f,165/256.f},{238/256.f,205/256.f},{205/256.f,115/256.f}}; float mul[3]={f->bright,f->bright,f->bright}; if(f->warm){ mul[1]*=WG[(f->warm-1)%3][0]; mul[2]*=WG[(f->warm-1)%3][1]; }
  int fm=video?video+1:1; if(f->n<2) copy(tLay[0],0,w,h,fm,1,mul);
  else { int s=0; copy(tLay[0],fA[0],w,h,0,1,one); for(int k=1;k<f->n;k++){ copy(tA[s],fA[!s],w,h,0,0,one); lenses(f,k,s); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA); copy(tLay[k],fA[!s],w,h,0,2,one); glDisable(GL_BLEND); s=!s; } glLast=s; copy(tA[s],0,w,h,fm,0,mul); }
  if(probe||(f->n>1&&glSm<4&&!again)){ if(!probe) glFinish(); glFinish(); glMs=(float)(msnow()-t0); if(f->n>1){ static float av; av=glSm?av*.7f+glMs*.3f:glMs; glSm++; if(glSm>=3&&av>GLIM*9){ glSlow=1; int f=open(glSl,O_CREAT|O_TRUNC|O_WRONLY,0600); if(f>=0){ if(write(f,__DATE__ __TIME__,strlen(__DATE__ __TIME__))<0) { } close(f); } LOG("glass: %.0f ms a frame, too slow here",av); } if(glSm>=5&&av>GLIM&&glQ>0){ glQ--; glSm=0; LOG("glass: %.1f ms a frame, quality %d",av,glQ); } } }
  int ok=GSWAP; if(ok&&++glOkFr==3) unlink(glMark); return ok;
}
/* somebody chose glass again in Settings: give the chip another chance */
void h_glretry(void){ if(glBad){ unlink(glSl); glBad=glSlow=0; glSm=0; glQ=3; } }
/* the picture with its glass, for a screenshot. 0 when the last frame had none */
int h_grab(unsigned *o,int w,int h){ if(!glUp||gfr.n<2||gfr.w!=w||h>gfr.h) return 0; gl_draw(&gfr,wasV>0?wasV:0,1); glBindFramebuffer(GL_FRAMEBUFFER,fA[glLast]); glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,o); glBindFramebuffer(GL_FRAMEBUFFER,0); for(int i=0;i<w*h;i++){ unsigned c=o[i]; o[i]=(c&0xff00)|(c&255)<<16|(c>>16&255); } return 1; }
