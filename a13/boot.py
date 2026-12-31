# The start animation: one dot becomes many, then the DottiOS logo. Drawn here, nothing borrowed.
import io,math,sys,zipfile; from PIL import Image,ImageDraw
W,H=720,1600; T=(11,83,81); C=[(255,107,74),(255,255,255),(255,209,102),(255,179,199),(43,182,115),(58,99,240)]
def disc(d,x,y,r,c): d.ellipse((x-r,y-r,x+r,y+r),fill=c)
def ease(t): t=max(0,min(1,t)); return t*t*(3-2*t)
def logo(d,x,y,s,k):
    disc(d,x-7*s,y+9*s,19*s*min(1,k*2),(255,255,255)); disc(d,x-7*s,y+9*s,7.3*s*min(1,k*2),T)
    for i,(yy,c) in enumerate(((-8.5,(255,255,255)),(-19.5,(255,255,255)),(-30.5,(255,107,74)))): disc(d,x+7*s,y+yy*s,4.8*s*ease(k*3-i*.6-.4),c)
def frame(p,i,n):
    m=Image.new('RGB',(W*2,H*2),T); d=ImageDraw.Draw(m); t=i/n
    if p==0:
        for k in range(60):
            a=k*2.39996; r=math.sqrt(k)*70*ease(t*1.8); s=1-ease((t-.62)/.3); q=26*(1.4 if k==0 else .7+k%3*.2)*(ease(t*6) if k==0 else ease(t*3-.3))*s
            if q>.5: disc(d,W+math.cos(a)*r*2*s,H+math.sin(a)*r*2*s,q*2,C[k%6])
        if t>.7: logo(d,W,H,9,(t-.7)/.3)
    else:
        for k in range(3): q=(t+k/3)%1; disc(d,W,H,0,T); v=tuple(int(T[z]+(255-T[z])*.16*(1-q)) for z in range(3)); d.ellipse((W-q*900,H-q*900,W+q*900,H+q*900),outline=v,width=10)
        logo(d,W,H,9,1)
    return m.resize((W,H),Image.LANCZOS)
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_STORED) as z:
    z.writestr('desc.txt','%d %d 30\np 1 0 part0\np 0 0 part1\n'%(W,H))
    for p,n in ((0,54),(1,45)):
        for i in range(n): b=io.BytesIO(); frame(p,i,n).save(b,'PNG'); z.writestr('part%d/%03d.png'%(p,i),b.getvalue())
