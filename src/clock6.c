/* The lock screen's clock that can be stretched. The digits are strokes, so they grow taller while the strokes keep their width.
   A digit is at most 64 strokes; glass takes the same strokes. Part of look.c. */
typedef struct { float s[260]; int n; float px,py; int on; } Pen;
static void pmove(Pen *p,float x,float y){ p->px=x; p->py=y; p->on=1; } static void pline(Pen *p,float x,float y){ if(p->n<64&&fab(x-p->px)+fab(y-p->py)>.01f){ float *s=p->s+p->n++*4; s[0]=p->px; s[1]=p->py; s[2]=x; s[3]=y; } p->px=x; p->py=y; }
/* part of an ellipse, angles in degrees, 0 right, 90 down */
static void parc(Pen *p,float cx,float cy,float rx,float ry,float a,float b,int n){ for(int i=0;i<=n;i++){ float t=(a+(b-a)*i/n)*.0174533f,x=cx+fcos(t)*rx,y=cy+fsin(t)*ry; if(!i&&!p->on) pmove(p,x,y); else pline(p,x,y); } }
static void digit(Pen *p,int d,float x,float y,float w,float h){
  float r=w/2,cx=x+r,b=y+h,R=x+w,q=fmn(r*1.04f,h*.25f),m=y+h*.475f,qt=fmn(r,(m-y)/2),qb=fmn(r*1.04f,(b-m)/2); p->n=0; p->on=0;
  if(d==0){ float k=fmn(r*1.08f,h/2); parc(p,cx,y+k,r,k,180,360,18); parc(p,cx,b-k,r,k,0,180,18); pline(p,x,y+k); }
  else if(d==1){ pmove(p,x+w*.14f,y+fmn(h*.2f,w*.42f)); pline(p,x+w*.62f,y); pline(p,x+w*.62f,b); }
  else if(d==2){ float k=fmn(r*1.04f,h*.3f); parc(p,cx,y+k,r,k,190,375,20); parc(p,cx-w*.05f,b-h*.30f,r*.98f,h*.02f,0,1,1); p->n--; p->px=p->s[p->n*4]; p->py=p->s[p->n*4+1]; pline(p,x+w*.02f,b); pline(p,R,b); }
  else if(d==3){ parc(p,cx,y+qt,r*.94f,qt,200,360,14); parc(p,cx,m-qt,r*.94f,qt,0,90,9); pline(p,cx-r*.3f,m); p->px=cx; p->py=m; parc(p,cx,m+qb,r,qb,270,360,9); parc(p,cx,b-qb,r,qb,0,160,15); }
  else if(d==4){ pmove(p,x+w*.68f,y); pline(p,x,y+h*.7f); pline(p,R,y+h*.7f); pmove(p,x+w*.74f,y+h*.42f); pline(p,x+w*.74f,b); }
  else if(d==5){ float t=y+h*.40f,k=fmn(r*1.04f,(b-t)/2); pmove(p,x+w*.92f,y); pline(p,x+w*.12f,y); pline(p,x+w*.05f,t+k*.62f); parc(p,cx,t+k,r,k,212,360,16); parc(p,cx,b-k,r,k,0,160,17); }
  else if(d==6||d==9){ float t=y+h*.40f,k=fmn(r*1.04f,(b-t)/2),j=fmn(r*1.06f,h*.3f); parc(p,cx,y+j,r,j,335,180,16); pline(p,x,b-k); parc(p,cx,b-k,r,k,180,0,17); parc(p,cx,t+k,r,k,360,180,17); if(d==9) for(int i=0;i<p->n*2;i++){ p->s[i*2]=2*x+w-p->s[i*2]; p->s[i*2+1]=2*y+h-p->s[i*2+1]; } }
  else if(d==7){ pmove(p,x,y); pline(p,R,y); pline(p,x+w*.34f,b); }
  else { float rt=r*.92f; parc(p,cx,y+qt,rt,qt,180,360,14); parc(p,cx,m-qt,rt,qt,0,180,14); pline(p,cx-rt,y+qt); p->on=0; parc(p,cx,m+qb,r,qb,180,360,14); parc(p,cx,b-qb,r,qb,0,180,14); pline(p,x,m+qb); }
}
static float ckbx,ckby,ckbw,ckbh;                                      /* where the clock is, for the frame of the editor */
static float ckhNow(void){ return sv.x.y.clkh>0?sv.x.y.clkh:sv.clk==1?74:sv.clk==0?190:100; }
static void bigclock(float y,float h,u32 c,int gl){
  char b[16]; clockstr(b,lt%86400); int dg[5],n=0,co=-1; for(int i=0;b[i]&&n<5;i++){ if(b[i]>='0'&&b[i]<='9') dg[n++]=b[i]-'0'; else if(b[i]==':') co=n; }
  float full=n==4?61:74,w=fmn(full,h*.60f),gap=w*.24f,cg=w*.62f,tot=n*w+(n-2)*gap+cg,x=180-tot/2; static const float TH[4]={.082f,.052f,.115f,.15f}; float th=fmn(w*1.15f,h*.75f)*TH[sv.x.y.clkf&3]; if(th<1.3f) th=1.3f;
  ckbx=x-th; ckby=y-th; ckbw=tot+2*th; ckbh=h+2*th; Pen p; int dark=(((c>>16&255)*3+(c>>8&255)*6+(c&255))/10)<128;
  for(int i=0;i<n;i++){ if(i==co){ float r=th*1.25f,cx=x+cg/2; x+=cg; for(int k=0;k<2;k++){ float cy=y+h*(k?.68f:.32f); if(!gl||!glass(cx-r,cy-r,r*2,r*2,r,dark?0:0xffffff,c)) disc(cx,cy,r,c); } }
    digit(&p,dg[i],x,y,w,h); if(!gl||!glass_strokes(p.s,p.n,th,dark?0:0xffffff,c)) for(int k=0;k<p.n;k++) line(p.s[k*4],p.s[k*4+1],p.s[k*4+2],p.s[k*4+3],th*2,c); x+=w+(i+1==co?0:gap); }
}
