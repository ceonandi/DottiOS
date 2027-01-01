/* App icons: a shape, a symbol and colours. Packs set all three, and each app can override them. */
enum { Y_CLOCK, Y_CALC, Y_SNAKE, Y_BEATS, Y_NOTES, Y_CAL, Y_PAINT, Y_SET, Y_FILES, Y_GALLERY, Y_PERSON, Y_TODO, Y_MIC, Y_TEXT, Y_TERM, Y_PULSE, Y_MINE, Y_MERGE,
  Y_HEART, Y_STAR, Y_MOON, Y_SUN, Y_BOLT, Y_HOUSE, Y_MUSIC, Y_SMILE, Y_CROWN, Y_CAT, Y_LEAF, Y_CUP, Y_KEY, Y_GEM, Y_FLAG, Y_GHOST, Y_PLANET, Y_DOTS, Y_SWAP, Y_HABIT, Y_STACK, Y_PAIRS, Y_HELP, Y_PLAY, Y_BAG, Y_GLOBE, Y_CLOUD, Y_PIN, Y_CALL, Y_CHAT, Y_CAM, NSYM };
#define NSHAPE 7
static const char *SHN[NSHAPE]={"Circle","Squircle","Square","Flower","Hexagon","Drop","Leaf"};

static void shape(int k,float cx,float cy,float r,u32 c){
  if(k==0){ disc(cx,cy,r,c); return; } if(k==2){ float q=r*.92f; rrect(cx-q,cy-q,q*2,q*2,q*.44f,c); return; }
  if(RECORDING){ float q=r+2/S; Cmd *m=rec(C_SHAPE,ifl((cx-q+OX)*S),ifl((cy-q+OY)*S),ifl((cx+q+OX)*S+1),ifl((cy+q+OY)*S+1)); if(m){ m->c=c; m->i=k; m->a[0]=cx; m->a[1]=cy; m->a[2]=r; } return; }
  float x0=(cx+OX)*S,y0=(cy+OY)*S,R=r*S; int al=(int)(ALPHA*255); if(R<1) return;
  int iy0=(int)fmx(CY0,ifl(y0-R-1)),iy1=(int)fmn(CY1,ifl(y0+R+2)),ix0=(int)fmx(CX0,ifl(x0-R-1)),ix1=(int)fmn(CX1,ifl(x0+R+2));
  for(int iy=iy0;iy<iy1;iy++) for(int ix=ix0;ix<ix1;ix++){
    float dx=ix+.5f-x0,dy=iy+.5f-y0,d;
    if(k==1){ float a=dx*dx/(R*R),b=dy*dy/(R*R); d=(sq(sq(a*a+b*b))-.97f)*R; }
    else if(k==3){ float m=sq(dx*dx+dy*dy)+1e-4f,a=dx/m,b=dy/m,t; for(int i=0;i<3;i++){ t=a*a-b*b; b=2*a*b; a=t; } d=m-R*(.93f+.07f*a); }
    else if(k==4){ float q=R*.2f,h=R*.95f-q,a=fab(dx),b=fab(dy),t=fmn(-.8660254f*b+.5f*a,0)*2; b-=t*-.8660254f; a-=t*.5f; b-=clampf(b,-.5773503f*h,.5773503f*h); a-=h; d=sq(a*a+b*b)*(a<0?-1:1)-q; }
    else if(k==5){ float c0=sq(dx*dx+dy*dy)-R; if(dx>0&&dy>0){ float q=R*.26f,ax=dx-(R-q),ay=dy-(R-q); d=(ax>0&&ay>0?sq(ax*ax+ay*ay):fmx(ax,ay))-q; } else d=c0; }
    else { float q=(dx>0)==(dy>0)?R*.22f:R*.93f,a=fab(dx),b=fab(dy),ax=a-(R*.93f-q),ay=b-(R*.93f-q); d=(ax>0&&ay>0?sq(ax*ax+ay*ay):fmx(ax,ay))-q; }
    float cv=.5f-d; if(cv>0) blend(T->px+iy*T->w+ix,c,cv>=1?al:(int)(cv*al));
  }
}
static void starp(float x,float y,float R,float r,int n,u32 c){ float p[40]; for(int i=0;i<n*2;i++){ float a=i*3.14159265f/n,q=i&1?r:R; p[i*2]=x+fsin(a)*q; p[i*2+1]=y-fcos(a)*q; } poly(p,n*2,c); }
static void sym(int id,float x,float y,float u,u32 f,u32 h,u32 bg){
  #define P(...) { float p_[]={__VA_ARGS__}; int n_=sizeof p_/sizeof *p_; for(int i_=0;i_<n_;i_+=2){ p_[i_]=x+p_[i_]*u; p_[i_+1]=y+p_[i_+1]*u; } poly(p_,n_/2,f); }
  switch(id){
    case Y_CLOCK:{ for(int i=0;i<12;i++) disc(x+fsin(i*.5236f)*21*u,y-fcos(i*.5236f)*21*u,(i%3?1.2f:2.3f)*u,f); int s=lt%86400; float a=s/43200.f*6.28318f,m=(s%3600)/3600.f*6.28318f; line(x,y,x+fsin(a)*9*u,y-fcos(a)*9*u,4*u,f); line(x,y,x+fsin(m)*14.5f*u,y-fcos(m)*14.5f*u,3*u,f); disc(x,y,3.6f*u,h); break; }
    case Y_CALC: disc(x-8.5f*u,y-8.5f*u,6.6f*u,f); disc(x+8.5f*u,y-8.5f*u,6.6f*u,f); disc(x-8.5f*u,y+8.5f*u,6.6f*u,f); disc(x+8.5f*u,y+8.5f*u,6.6f*u,h); break;
    case Y_SNAKE:{ static const signed char p[]={-13,12,3,12,3,1,-8,1,-8,-10,6,-10}; for(int i=0;i<10;i+=2) line(x+p[i]*u,y+p[i+1]*u,x+p[i+2]*u,y+p[i+3]*u,6.4f*u,f); disc(x+7*u,y-10*u,5.4f*u,f); disc(x+8.5f*u,y-11*u,1.7f*u,bg); disc(x+14*u,y+4*u,3.8f*u,h); break; }
    case Y_BEATS:{ static const u8 q[4]={12,24,16,8}; for(int i=0;i<4;i++) line(x+(i*9.2f-13.8f)*u,y-(q[i]/2)*u,x+(i*9.2f-13.8f)*u,y+(q[i]/2)*u,5.6f*u,i==1?h:f); break; }
    case Y_NOTES: line(x-11*u,y-9*u,x+11*u,y-9*u,4.4f*u,f); line(x-11*u,y,x+11*u,y,4.4f*u,f); line(x-11*u,y+9*u,x+2*u,y+9*u,4.4f*u,f); disc(x+11*u,y+9*u,3.2f*u,h); break;
    case Y_CAL:{ char b[4]={0}; cati(b,civil(lt/86400).d); utext(x,y+16*u,25*u,1,f,1,b); break; }
    case Y_PAINT: line(x-12*u,y+9*u,x-3*u,y-8*u,7*u,f); line(x-3*u,y-8*u,x+3*u,y+8*u,7*u,f); line(x+3*u,y+8*u,x+12*u,y-9*u,7*u,f); break;
    case Y_SET: line(x-12*u,y-7*u,x+12*u,y-7*u,3.6f*u,f); line(x-12*u,y+7*u,x+12*u,y+7*u,3.6f*u,f); disc(x+5*u,y-7*u,6.4f*u,f); disc(x-5*u,y+7*u,6.4f*u,f); disc(x+5*u,y-7*u,2.6f*u,bg); disc(x-5*u,y+7*u,2.6f*u,bg); break;
    case Y_FILES: rrect(x-15*u,y-12*u,14*u,12*u,3.4f*u,h); rrect(x-15*u,y-7*u,30*u,20*u,4.4f*u,f); break;
    case Y_GALLERY: disc(x+8*u,y-8*u,4.6f*u,h); P(-16,12,-5,-6,4,8,8,3,15,12) line(x-15*u,y+11.4f*u,x+14*u,y+11.4f*u,2.4f*u,f); break;
    case Y_PERSON:{ disc(x,y-6.5f*u,7*u,f); Clip c=clip(x-15*u,y+2.5f*u,30*u,12*u); disc(x,y+15*u,12.4f*u,h==f?f:f); unclip(c); break; }
    case Y_TODO: disc(x-9.5f*u,y-7*u,4.4f*u,h); line(x-.5f*u,y-7*u,x+12*u,y-7*u,4.2f*u,f); ring(x-9.5f*u,y+7*u,3.4f*u,2.2f*u,f); line(x-.5f*u,y+7*u,x+12*u,y+7*u,4.2f*u,f); break;
    case Y_MIC: rrect(x-5*u,y-15*u,10*u,18*u,5*u,f); { Clip c=clip(x-13*u,y-3*u,26*u,14*u); ring(x,y-3*u,10*u,2.8f*u,f); unclip(c); } line(x,y+8*u,x,y+13*u,2.8f*u,f); disc(x+11*u,y-12*u,3.4f*u,h); break;
    case Y_TEXT: line(x-9*u,y-10*u,x+9*u,y-10*u,4.6f*u,f); line(x,y-10*u,x,y+11*u,4.6f*u,f); disc(x+10*u,y+10*u,3.4f*u,h); break;
    case Y_TERM: line(x-12*u,y-8*u,x-4*u,y,4.2f*u,f); line(x-4*u,y,x-12*u,y+8*u,4.2f*u,f); line(x+1*u,y+9*u,x+12*u,y+9*u,4.2f*u,h); break;
    case Y_PULSE:{ static const signed char p[]={-16,1,-8,1,-3,-11,3,11,8,1,16,1}; for(int i=0;i<10;i+=2) line(x+p[i]*u,y+p[i+1]*u,x+p[i+2]*u,y+p[i+3]*u,3.8f*u,f); disc(x+15*u,y+1*u,3.4f*u,h); break; }
    case Y_MINE: for(int i=0;i<8;i++) line(x,y,x+fsin(i*.7854f)*14*u,y+fcos(i*.7854f)*14*u,3.2f*u,f); disc(x,y,10*u,f); disc(x-3.4f*u,y-3.4f*u,2.8f*u,h); break;
    case Y_MERGE: disc(x-7*u,y+3*u,9*u,f); disc(x+7*u,y+3*u,9*u,f); disc(x,y-7*u,7.2f*u,h); break;
    case Y_HEART: disc(x-6.4f*u,y-4*u,7.6f*u,f); disc(x+6.4f*u,y-4*u,7.6f*u,f); P(-12.7f,.2f,0,14,12.7f,.2f,0,-6) break;
    case Y_STAR: starp(x,y+1*u,16*u,7.4f*u,5,f); break;
    case Y_MOON: disc(x,y,14*u,f); disc(x+7*u,y-5*u,11.5f*u,bg); break;
    case Y_SUN: disc(x,y,7.6f*u,f); for(int i=0;i<8;i++) disc(x+fsin(i*.7854f)*14*u,y+fcos(i*.7854f)*14*u,2.4f*u,h); break;
    case Y_BOLT: P(3,-16,-10,3,-1,3,-4,16,10,-4,1,-4) break;
    case Y_HOUSE: P(0,-15,16,0,-16,0) rrect(x-10.5f*u,y-2*u,21*u,15*u,2.4f*u,f); rrect(x-3.4f*u,y+4*u,6.8f*u,9*u,2*u,h==f?bg:h); break;
    case Y_MUSIC: disc(x-7*u,y+9*u,5.4f*u,f); disc(x+8*u,y+6*u,5.4f*u,f); line(x-3*u,y+9*u,x-3*u,y-11*u,3*u,f); line(x+12*u,y+6*u,x+12*u,y-14*u,3*u,f); line(x-3*u,y-11*u,x+12*u,y-14*u,4.4f*u,f); break;
    case Y_SMILE:{ disc(x-6.5f*u,y-6*u,3*u,f); disc(x+6.5f*u,y-6*u,3*u,f); Clip c=clip(x-14*u,y+1*u,28*u,14*u); ring(x,y-1*u,10.5f*u,3.6f*u,f); unclip(c); break; }
    case Y_CROWN: P(-15,-8,-8,1,0,-12,8,1,15,-8,12,11,-12,11) disc(x-15*u,y-9*u,2.6f*u,h); disc(x,y-13*u,2.6f*u,h); disc(x+15*u,y-9*u,2.6f*u,h); break;
    case Y_CAT: P(-13,-14,-3,-8,-13,2) P(13,-14,3,-8,13,2) disc(x,y+1*u,12.4f*u,f); disc(x-4.6f*u,y,2*u,bg); disc(x+4.6f*u,y,2*u,bg); disc(x,y+5*u,1.6f*u,h==f?bg:h); break;
    case Y_LEAF: shape(6,x,y,14*u,f); line(x-9*u,y+9*u,x+5*u,y-5*u,2.2f*u,bg); break;
    case Y_CUP: rrect(x-13*u,y-5*u,20*u,17*u,6*u,f); rect(x-13*u,y-5*u,20*u,6*u,f); ring(x+8*u,y+2*u,5*u,2.8f*u,f); disc(x-7*u,y-11*u,1.9f*u,h); disc(x-1*u,y-13*u,1.9f*u,h); break;
    case Y_KEY: ring(x-7*u,y-3*u,6.4f*u,4*u,f); line(x-1*u,y+1*u,x+12*u,y+10*u,4*u,f); line(x+7*u,y+7*u,x+10*u,y+2.6f*u,3.6f*u,f); break;
    case Y_GEM: P(-14,-4,-7,-12,7,-12,14,-4,0,14) line(x-13*u,y-4*u,x+13*u,y-4*u,1.8f*u,bg); break;
    case Y_FLAG: line(x-10*u,y-13*u,x-10*u,y+14*u,3.4f*u,f); P(-9,-13,13,-8,-9,0) break;
    case Y_GHOST:{ disc(x,y-3*u,12*u,f); rect(x-12*u,y-3*u,24*u,12*u,f); for(int i=0;i<3;i++) disc(x+(i*8-8)*u,y+9.4f*u,4*u,f); disc(x-4.4f*u,y-3*u,2.3f*u,bg); disc(x+4.4f*u,y-3*u,2.3f*u,bg); break; }
    case Y_PLANET: disc(x,y,9.4f*u,f); line(x-15.5f*u,y+7*u,x+15.5f*u,y-7*u,3*u,h==f?bg:h); break;
    case Y_SWAP: line(x-12*u,y-6*u,x+11*u,y-6*u,4*u,f); line(x+5*u,y-12*u,x+12*u,y-6*u,4*u,f); line(x+12*u,y+7*u,x-11*u,y+7*u,4*u,h); line(x-5*u,y+13*u,x-12*u,y+7*u,4*u,h); break;
    case Y_HABIT: for(int i=0;i<9;i++) disc(x+(i%3-1)*10*u,y+(i/3-1)*10*u,(i<7?4.4f:2.4f)*u,i<7?f:h); break;
    case Y_STACK:{ static const signed char p[]={0,-11,-9.f,8,0,8,9,8,9,-1}; for(int i=0;i<10;i+=2) disc(x+p[i]*u,y+p[i+1]*u,4.7f*u,i?f:h); break; }
    case Y_PAIRS: disc(x-7*u,y,9.4f*u,f); disc(x+7*u,y,9.4f*u,bg); disc(x+7*u,y,7.6f*u,h); break;
    case Y_HELP:{ Clip c=clip(x-13*u,y-15*u,26*u,12*u); ring(x,y-5*u,7*u,4.2f*u,f); unclip(c); line(x+6.6f*u,y-3.4f*u,x,y+3*u,4.2f*u,f); disc(x,y+11*u,3*u,h); break; }
    case Y_PLAY:{ rrect(x-14*u,y-11*u,28*u,22*u,7*u,f); float p[6]={x-4*u,y-6*u,x-4*u,y+6*u,x+7*u,y}; poly(p,3,h==f?bg:h); break; }
    case Y_BAG:{ ring(x,y-7*u,6*u,3*u,h); rrect(x-13*u,y-6*u,26*u,20*u,6*u,f); disc(x-5*u,y+1*u,2.2f*u,bg); disc(x+5*u,y+1*u,2.2f*u,bg); break; }
    case Y_GLOBE:{ disc(x,y,14*u,f); disc(x-4*u,y-3*u,5.6f*u,h==f?bg:h); disc(x+5.5f*u,y+4.5f*u,4*u,h==f?bg:h); disc(x+5*u,y-7*u,2.4f*u,h==f?bg:h); break; }
    case Y_CLOUD:{ disc(x+7*u,y-6*u,7*u,h); disc(x-6*u,y+4*u,7.6f*u,f); disc(x+2*u,y,8.6f*u,f); disc(x+9*u,y+5*u,6.4f*u,f); rrect(x-10*u,y+3*u,23*u,8.4f*u,4.2f*u,f); break; }
    case Y_CALL:{ line(x-7.5f*u,y-7*u,x-1*u,y+3.6f*u,5.4f*u,f); line(x-1*u,y+3.6f*u,x+8*u,y+7.6f*u,5.4f*u,f); line(x-8.4f*u,y-9.6f*u,x-5.4f*u,y-4.4f*u,8.6f*u,f); line(x+4.6f*u,y+6.8f*u,x+9.6f*u,y+9.6f*u,8.6f*u,f); disc(x+7*u,y-7.4f*u,3.4f*u,h); break; }
    case Y_CHAT:{ rrect(x-14*u,y-12*u,28*u,20*u,9*u,f); float p[6]={x-8*u,y+5*u,x+1*u,y+7*u,x-9*u,y+14*u}; poly(p,3,f); for(int i=0;i<3;i++) disc(x+(i-1)*7*u,y-2*u,2.2f*u,i==1?h:bg); break; }
    case Y_CAM:{ rrect(x-14.5f*u,y-8*u,29*u,20*u,6*u,f); rrect(x-6*u,y-12.4f*u,12*u,8*u,3*u,f); disc(x,y+2*u,7*u,bg); disc(x,y+2*u,4*u,h); break; }
    case Y_PIN:{ disc(x,y-4*u,10.4f*u,f); float p[6]={x-8.6f*u,y+1.6f*u,x+8.6f*u,y+1.6f*u,x,y+15*u}; poly(p,3,f); disc(x,y-4*u,4.2f*u,h==f?bg:h); break; }
    default: for(int i=0;i<9;i++) disc(x+(i%3-1)*10*u,y+(i/3-1)*10*u,(i==4?4.6f:3.2f)*u,i==4?h:f); break;
  }
  #undef P
}

/* app index = its default symbol, for the first apps */
#define NAPP 32
static const u8 ASYM[NAPP]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,Y_SWAP,Y_HABIT,Y_STACK,Y_PAIRS,Y_HELP,Y_MUSIC,Y_PLAY,Y_GLOBE,Y_CLOUD,Y_PIN,Y_BAG,Y_CALL,Y_CHAT,Y_CAM};
static const u32 ACOL[NAPP]={0x24302e,0xff8a1f,0x2bb673,0x3a63f0,0xffcf33,0xffffff,0xff6f9c,0x7e8b94, 0x2b8fe0,0x8a5bd6,0x12a594,0xe5472d,0xd13b66,0xf4efe4,0x101614,0x0f766e,0x5b6673,0xf2b705, 0x0891b2,0x15803d,0x6d28d9,0xdb2777,0xea580c, 0xbe185d,0xc2410c,0x0f9d94,0x2f7bff,0x2bb673,0xf2b705,0x2bb673,0x3a63f0,0x24302e};
static const u32 AFG[NAPP]={0xffffff,0xffffff,0xffffff,0xffffff,0x4a3500,0x1b1e1d,0xffffff,0xffffff, 0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0x24302e,0xeafff4,0xffffff,0xffffff,0xffffff, 0xffffff,0xffffff,0xffffff,0xffffff,0xffffff, 0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0x3a2c00,0xffffff,0xffffff,0xffffff};
static const u32 AHI[NAPP]={0xff6b4a,0x5a2a00,0xffd23f,0xffd23f,0xe5472d,0xe5472d,0xffffff,0xffffff, 0xbfe0ff,0xffd23f,0xffffff,0xffd9c2,0xffd23f,0xff6b4a,0x2bb673,0xffd23f,0xff6b4a,0xe5472d, 0xffd23f,0xbbf7d0,0xffd23f,0xffd23f,0xffe2b8, 0xffffff,0xc2410c,0xffd23f,0xffd23f,0x0b5351,0xe5472d,0xffd23f,0xffd23f,0xff6b4a};
#define NPACK 6
static const char *PKN[NPACK]={"Dotti","Mono","Paper","Accent","Pastel","Glow"};
typedef struct { int shape,sym; u32 bg,fg,hi; } Look;
static Look look(int id);
static int glassico; static void icon_draw(Look k,float x,float y,float r){
  if(glassico&&sv.x.y.gico&&r>12&&k.sym!=Y_CAL){ float q=k.shape==0?r:k.shape==1?r*.62f:r*.8f; if(glass(x-r,y-r,r*2,r*2,q,cFg,cCard)){ sym(k.sym,x,y,r/29,cFg,mix(cFg,k.bg,.55f),cCard); return; } }
  float rk0=RK; RK=1;
  shape(k.shape,x,y,r,k.bg);
  if(k.sym==Y_CAL&&k.hi!=k.fg&&k.shape==0){ Clip c=clip(x-r,y-r,r*2,r*.72f); disc(x,y,r,k.hi); unclip(c); }
  else if(k.sym==Y_CAL){ rrect(x-r*.42f,y-r*.62f,r*.84f,r*.16f,r*.08f,k.hi); }
  sym(k.sym,x,y,r/29,k.fg,k.hi,k.bg); RK=rk0;
}
static void icon(int id,float x,float y,float r);
