/* App icons: a shape, a symbol and colours. Packs set all three, and each app can override them. */
enum { Y_CLOCK, Y_CALC, Y_SNAKE, Y_BEATS, Y_NOTES, Y_CAL, Y_PAINT, Y_SET, Y_FILES, Y_GALLERY, Y_PERSON, Y_TODO, Y_MIC, Y_TEXT, Y_TERM, Y_PULSE, Y_MINE, Y_MERGE,
  Y_HEART, Y_STAR, Y_MOON, Y_SUN, Y_BOLT, Y_HOUSE, Y_MUSIC, Y_SMILE, Y_CROWN, Y_CAT, Y_LEAF, Y_CUP, Y_KEY, Y_GEM, Y_FLAG, Y_GHOST, Y_PLANET, Y_DOTS, Y_SWAP, Y_HABIT, Y_STACK, Y_PAIRS, Y_HELP, Y_PLAY, Y_BAG, Y_GLOBE, Y_CLOUD, Y_PIN, Y_CALL, Y_CHAT, Y_CAM, NSYM };
#define NSHAPE 8
static const char *SHN[NSHAPE]={"Smooth","Squircle","Square","Flower","Hexagon","Drop","Leaf","Circle"};

/* 0 is a square whose sides flow into the corners: x^5 + y^5 = 1 */
static void shape(int k,float cx,float cy,float r,u32 c){
  if(k==7){ disc(cx,cy,r,c); return; } if(k==2){ float q=r*.92f; rrect(cx-q,cy-q,q*2,q*2,q*.44f,c); return; }
  if(RECORDING){ float q=r+2/S; Cmd *m=rec(C_SHAPE,ifl((cx-q+OX)*S),ifl((cy-q+OY)*S),ifl((cx+q+OX)*S+1),ifl((cy+q+OY)*S+1)); if(m){ m->c=c; m->i=k; m->a[0]=cx; m->a[1]=cy; m->a[2]=r; if(GR){ m->j=1; m->s.w=(int)GC2; } } return; }
  u32 c0=c; float x0=(cx+OX)*S,y0=(cy+OY)*S,R=r*S; int al=(int)(ALPHA*255); if(R<1) return;
  int iy0=(int)fmx(CY0,ifl(y0-R-1)),iy1=(int)fmn(CY1,ifl(y0+R+2)),ix0=(int)fmx(CX0,ifl(x0-R-1)),ix1=(int)fmn(CX1,ifl(x0+R+2));
  for(int iy=iy0;iy<iy1;iy++){ if(GR) c=mix(c0,GC2,clampf((iy+.5f-y0+R)/(2*R),0,1)); for(int ix=ix0;ix<ix1;ix++){
    float dx=ix+.5f-x0,dy=iy+.5f-y0,d;
    if(k==0){ float a=fab(dx)/R,b=fab(dy)/R,a2=a*a,b2=b*b,s=a2*a2*a+b2*b2*b; if(s<.55f) d=-9; else { float t=sq(sq(s)); for(int q=0;q<2;q++){ float t2=t*t; t=.8f*t+.2f*s/(t2*t2); } d=(t-1)*R; } } else
    if(k==1){ float a=dx*dx/(R*R),b=dy*dy/(R*R); d=(sq(sq(a*a+b*b))-.97f)*R; }
    else if(k==3){ float m=sq(dx*dx+dy*dy)+1e-4f,a=dx/m,b=dy/m,t; for(int i=0;i<3;i++){ t=a*a-b*b; b=2*a*b; a=t; } d=m-R*(.93f+.07f*a); }
    else if(k==4){ float q=R*.2f,h=R*.95f-q,a=fab(dx),b=fab(dy),t=fmn(-.8660254f*b+.5f*a,0)*2; b-=t*-.8660254f; a-=t*.5f; b-=clampf(b,-.5773503f*h,.5773503f*h); a-=h; d=sq(a*a+b*b)*(a<0?-1:1)-q; }
    else if(k==5){ float c0=sq(dx*dx+dy*dy)-R; if(dx>0&&dy>0){ float q=R*.26f,ax=dx-(R-q),ay=dy-(R-q); d=(ax>0&&ay>0?sq(ax*ax+ay*ay):fmx(ax,ay))-q; } else d=c0; }
    else { float q=(dx>0)==(dy>0)?R*.22f:R*.93f,a=fab(dx),b=fab(dy),ax=a-(R*.93f-q),ay=b-(R*.93f-q); d=(ax>0&&ay>0?sq(ax*ax+ay*ay):fmx(ax,ay))-q; }
    float cv=.5f-d; if(cv>0) blend(T->px+iy*T->w+ix,c,cv>=1?al:(int)(cv*al));
  } }
}
static void starp(float x,float y,float R,float r,int n,u32 c){ float p[40]; for(int i=0;i<n*2;i++){ float a=i*3.14159265f/n,q=i&1?r:R; p[i*2]=x+fsin(a)*q; p[i*2+1]=y-fcos(a)*q; } poly(p,n*2,c); }
static void sym(int id,float x,float y,float u,u32 f,u32 h,u32 bg){
  #define P(...) { float p_[]={__VA_ARGS__}; int n_=sizeof p_/sizeof *p_; for(int i_=0;i_<n_;i_+=2){ p_[i_]=x+p_[i_]*u; p_[i_+1]=y+p_[i_+1]*u; } poly(p_,n_/2,f); }
  switch(id){
    case Y_CLOCK:{ disc(x,y,18.5f*u,f); u32 k=mix(bg,0,.25f); for(int i=0;i<12;i++) if(i%3==0) line(x+fsin(i*.5236f)*13.6f*u,y-fcos(i*.5236f)*13.6f*u,x+fsin(i*.5236f)*15*u,y-fcos(i*.5236f)*15*u,2*u,mix(k,f,.45f)); int s=lt%86400; float a=s/43200.f*6.28318f,m=(s%3600)/3600.f*6.28318f; line(x,y,x+fsin(a)*7.6f*u,y-fcos(a)*7.6f*u,3.2f*u,k); line(x,y,x+fsin(m)*12*u,y-fcos(m)*12*u,2.4f*u,k); disc(x,y,2.4f*u,h); break; }
    case Y_CALC:{ line(x-13*u,y-8.5f*u,x-4*u,y-8.5f*u,3.6f*u,f); line(x-8.5f*u,y-13*u,x-8.5f*u,y-4*u,3.6f*u,f); line(x+4*u,y-8.5f*u,x+13*u,y-8.5f*u,3.6f*u,f); line(x-12*u,y+5*u,x-5*u,y+12*u,3.6f*u,f); line(x-12*u,y+12*u,x-5*u,y+5*u,3.6f*u,f); line(x+4*u,y+6*u,x+13*u,y+6*u,3.6f*u,h); line(x+4*u,y+12*u,x+13*u,y+12*u,3.6f*u,h); break; }
    case Y_SNAKE:{ static const signed char p[]={-14,11,-4,11,0,7,0,-3,4,-8,10,-8}; for(int i=0;i<10;i+=2) line(x+p[i]*u,y+p[i+1]*u,x+p[i+2]*u,y+p[i+3]*u,7.4f*u,f); disc(x+11.5f*u,y-9.5f*u,1.5f*u,bg); rrect(x+9*u,y+5*u,7*u,7*u,2.6f*u,h); break; }
    case Y_BEATS:{ static const u8 q[5]={8,20,28,16,10}; for(int i=0;i<5;i++) line(x+(i-2)*6.8f*u,y-q[i]*.5f*u,x+(i-2)*6.8f*u,y+q[i]*.5f*u,3.9f*u,i==2?h:f); break; }
    case Y_NOTES:{ rrect(x-13*u,y-15*u,26*u,30*u,5*u,f); u32 k=mix(bg,f,.25f); line(x-7.5f*u,y-7.5f*u,x+7.5f*u,y-7.5f*u,2.5f*u,k); line(x-7.5f*u,y-1*u,x+7.5f*u,y-1*u,2.5f*u,k); line(x-7.5f*u,y+5.5f*u,x+1*u,y+5.5f*u,2.5f*u,k); line(x+4*u,y+10*u,x+14*u,y,4.4f*u,h); break; }
    case Y_CAL:{ char b[4]={0}; cati(b,civil(lt/86400).d); Date d_=civil(lt/86400); char w_[24]={0}; cat(w_,DAYS[LANG][d_.wd]); cap1(w_); float z_=8.6f*u; while(z_>3&&utextw(z_,1,w_)>38*u) z_-=.3f; utext(x,y-13*u,z_,1,h,1,w_); utext(x,y+16.5f*u,31*u,0,f,1,b); break; }
    case Y_PAINT:{ line(x-10*u,y+10*u,x+9*u,y-10*u,6.4f*u,f); line(x+6*u,y-7*u,x+12.5f*u,y-13.6f*u,6.4f*u,h); P(-15,15.5f,-12.8f,7,-7,12.8f) break; }
    case Y_SET: { static const signed char v[3]={6,-6,3}; for(int i=0;i<3;i++){ float yy=y+(i-1)*9.4f*u; line(x-13*u,yy,x+13*u,yy,2.6f*u,mix(f,bg,.35f)); disc(x+v[i]*u,yy,4.7f*u,f); } break; }
    case Y_FILES: rrect(x-16*u,y-12.5f*u,15*u,12*u,3.6f*u,h); rrect(x-16*u,y-8.5f*u,32*u,21.5f*u,4.6f*u,f); rrect(x-16*u,y-3.5f*u,32*u,1.6f*u,0,mix(bg,f,.6f)); break;
    case Y_GALLERY:{ rrect(x-16*u,y-13*u,32*u,26*u,6*u,f); disc(x-7*u,y-5.5f*u,3.2f*u,h); u32 f0=f; f=mix(bg,f,.18f); P(-12.5f,9.4f,-4.5f,.2f,.4f,5.2f,5,-1.4f,12.6f,9.4f) f=f0; break; }
    case Y_PERSON:{ disc(x,y-7*u,6.6f*u,f); Clip c=clip(x-15*u,y+2*u,30*u,12.4f*u); rrect(x-12.6f*u,y+2.4f*u,25.2f*u,26*u,12.4f*u,f); unclip(c); break; }
    case Y_TODO:{ ring(x,y,12.6f*u,3.4f*u,f); line(x-5*u,y+.4f*u,x-1.2f*u,y+4.4f*u,3.4f*u,f); line(x-1.2f*u,y+4.4f*u,x+12*u,y-10*u,7.4f*u,bg); line(x-1.2f*u,y+4.4f*u,x+12*u,y-10*u,3.4f*u,h); break; }
    case Y_MIC:{ static const u8 q[7]={5,13,24,30,18,10,4}; for(int i=0;i<7;i++) line(x+(i-3)*4.8f*u,y-q[i]*.5f*u,x+(i-3)*4.8f*u,y+q[i]*.5f*u,2.6f*u,i==3?h:f); break; }
    case Y_TEXT: line(x-9.5f*u,y-11*u,x+9.5f*u,y-11*u,4*u,f); line(x,y-11*u,x,y+12*u,4*u,f); line(x-4*u,y+12*u,x+4*u,y+12*u,3*u,f); line(x+13*u,y+1*u,x+13*u,y+12*u,2.4f*u,h); break;
    case Y_TERM: line(x-12*u,y-8*u,x-4*u,y,3.8f*u,f); line(x-4*u,y,x-12*u,y+8*u,3.8f*u,f); line(x+1*u,y+8.6f*u,x+12*u,y+8.6f*u,3.8f*u,h); break;
    case Y_PULSE:{ static const signed char p[]={-16,2,-8,2,-3,-11,3,12,7,2,16,2}; for(int i=0;i<10;i+=2) line(x+p[i]*u,y+p[i+1]*u,x+p[i+2]*u,y+p[i+3]*u,3.2f*u,f); break; }
    case Y_MINE: line(x-10*u,y-13*u,x-10*u,y+14*u,3.2f*u,f); P(-9,-13,14,-6.5f,-9,1) line(x-15*u,y+14*u,x-3*u,y+14*u,3.2f*u,f); disc(x+9*u,y+9.5f*u,5*u,h); break;
    case Y_MERGE: rrect(x-15*u,y-15*u,18*u,18*u,5*u,mix(f,bg,.38f)); rrect(x-4*u,y-4*u,19*u,19*u,5*u,bg); rrect(x-2.4f*u,y-2.4f*u,17.4f*u,17.4f*u,5*u,f); break;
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
static const u32 ACOL[NAPP]={0x3b4256,0xff9f2e,0x3ccf7a,0x7a6bff,0xffcc3d,0xffffff,0xff7fb0,0x8d97a6, 0x49b0ff,0xa77bff,0x35c8c0,0x4f8dff,0xff6b6b,0xf7f4ee,0x3a3f4a,0x39c7d8,0x6c7bff,0xffb03a, 0x2fb7e8,0x4ecb71,0x9b6bff,0xff6fa5,0x5ea0ff, 0xff5f7e,0xff8a4c,0x35c8c0,0x5cb8ff,0x56d06f,0x3aa0ff,0x4bd867,0x4f8dff,0x5b6475};
static const u32 ACO2[NAPP]={0x171a24,0xf26b0f,0x0f9d58,0x4a33d6,0xf59f0b,0xeceef3,0xe83e83,0x59626f, 0x1470e0,0x6a35d9,0x0f8f9c,0x2355e0,0xd92645,0xe2dccf,0x14161b,0x0f7f9c,0x3a3fd0,0xf06a1a, 0x0f6fc4,0x178a44,0x5b2fc4,0xd62f74,0x2a63d8, 0xd91f54,0xe2501a,0x0f8f9c,0x1f78e6,0x16a04a,0x1559d6,0x12a53c,0x2355e0,0x262b36};        /* the lower end of each icon's colour */
static const u32 AFG[NAPP]={0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0x16181d,0xffffff,0xffffff, 0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0x3b3f4a,0xffffff,0xffffff,0xffffff,0xffffff, 0xffffff,0xffffff,0xffffff,0xffffff,0xffffff, 0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0xffffff,0xffffff};
static const u32 AHI[NAPP]={0xff8a3d,0xffe6c2,0xc9ffdd,0xffe08a,0xff8f3d,0xe5404f,0xffd9e8,0xffffff, 0xbfe3ff,0xffc94d,0xffffff,0xffffff,0xffd9c9,0x3a7bff,0x7ef0a8,0xffffff,0xffc14d,0xffffff, 0xbdefff,0xd6ffdf,0xffe08a,0xffe3ee,0xffffff, 0xffffff,0xff8a4c,0xffffff,0xffe08a,0x16a04a,0xffffff,0xffffff,0xffffff,0x8fd0ff};
#define NPACK 6
static const char *PKN[NPACK]={"Light","Dark","Paper","Tinted","Pastel","Glow"};
typedef struct { int shape,sym; u32 bg,fg,hi,b2; } Look;                 /* b2: the lower colour, 0 when it is made from bg */
static Look look(int id);
static void shape2(int k,float x,float y,float r,u32 a,u32 b){ GR=1; GC2=b; shape(k,x,y,r,a); GR=0; }
static void rrect2(float x,float y,float w,float h,float r,u32 a,u32 b){ GR=1; GC2=b; rrect(x,y,w,h,r,a); GR=0; }
/* a small round sign in a list, in the same style as the icons */
static void chip(float x,float y,float r,u32 c){ shape2(0,x,y,r,mix(c,0xffffff,.14f),mix(c,0,.12f)); }
static u32 low(Look k){ return k.b2?k.b2:mix(k.bg,0,.16f); }
static int glassico; static void icon_draw(Look k,float x,float y,float r){
  if(glassico&&sv.x.y.gico&&r>12&&k.sym!=Y_CAL){ float q=k.shape==0?r*.5f:k.shape==7?r:k.shape==1?r*.62f:r*.8f; if(glass(x-r,y-r,r*2,r*2,q,cFg,cCard)){ sym(k.sym,x,y,r/29,cFg,mix(cFg,k.bg,.35f),cCard); return; } }
  float rk0=RK; RK=1; shape2(k.shape,x,y,r,k.bg,low(k)); if(r>14&&lum8(k.bg)<235){ float a=ALPHA; ALPHA=a*.22f; shape(k.shape,x,y-.5f,r,0xffffff); ALPHA=a; shape2(k.shape,x,y+.25f,r-.75f,k.bg,low(k)); }      /* a thin edge of light */
  sym(k.sym,x,y,r/29,k.fg,k.hi,mix(k.bg,low(k),.5f)); RK=rk0;
}
static void icon(int id,float x,float y,float r);
