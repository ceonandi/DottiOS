/* pictures leave as PNG and recordings as WAV, so Android can open them later */
static u32 crct[256]; static u32 crc(u32 c,const u8 *p,int n){ if(!crct[1]) for(u32 i=0;i<256;i++){ u32 k=i; for(int j=0;j<8;j++) k=k&1?0xedb88320u^k>>1:k>>1; crct[i]=k; } while(n-->0) c=crct[(c^*p++)&255]^c>>8; return c; }
static u8 *be(u8 *o,u32 v){ o[0]=v>>24; o[1]=v>>16; o[2]=v>>8; o[3]=v; return o+4; }
static int png(const u8 *q,int len,u8 *o,int max){ int w,h; if(!qoi_size(q,len,&w,&h)||w*h>PICMAX) return 0; int row=w*3+1; if(h*(row+5)+100>max) return 0; picId[2]=-1; if(!qoi_dec(q,len,picb[2],PICMAX)) return 0;
  static const u8 sg[8]={0x89,'P','N','G',13,10,26,10}; u8 *s=o; memcpy(o,sg,8); o+=8; u8 *c=be(o,13); memcpy(c,"IHDR",4); be(c+4,w); be(c+8,h); c[12]=8; c[13]=2; c[14]=c[15]=c[16]=0; o=be(c+17,~crc(~0u,c,17)); u8 *z=o; o+=8; memcpy(z+4,"IDAT",4); *o++=0x78; *o++=1; u32 a=1,b=0;
  for(int y=0;y<h;y++){ *o++=y==h-1; *o++=row&255; *o++=row>>8; *o++=~row&255; *o++=(~row>>8)&255; u8 *r=o; *o++=0; for(int x=0;x<w;x++){ u32 v=picb[2][y*w+x]; *o++=v>>16; *o++=v>>8; *o++=v; } for(int i=0;i<row;i++){ a=(a+r[i])%65521; b=(b+a)%65521; } }
  o=be(o,b<<16|a); int n=(int)(o-z)-8; be(z,n); o=be(o,~crc(~0u,z+4,n+4)); u8 *e=be(o,0); memcpy(e,"IEND",4); o=be(e+4,~crc(~0u,e,4)); return (int)(o-s); }
