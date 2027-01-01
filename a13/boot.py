# The start animation: the ribbon of the letter D is drawn, then it breathes. Drawn here, nothing borrowed.
import io,math,sys,zipfile; from PIL import Image,ImageDraw
W,H=720,1600; B=(8,9,11)
def mix(a,b,t): return tuple(int(a[i]+(b[i]-a[i])*t) for i in range(3))
def ease(t): t=max(0,min(1,t)); return t*t*(3-2*t)
def tile(r):                                   # the smooth square, x^5+y^5=1, blue to violet
    n=int(r*2); m=Image.new('RGBA',(n,n)); q=m.load()
    for y in range(n):
        c=mix((111,141,255),(51,32,196),y/n); v=abs(y+.5-r)/r; w=(1-v**5)**.2*r
        for x in range(n):
            a=w-abs(x+.5-r)
            if a>0: q[x,y]=c+(int(255*min(1,a)),)
    return m
R=230; TILE=tile(R)
def logo(m,t,g=1):
    l=TILE.copy(); d=ImageDraw.Draw(l); u=R/46; th=10.5*u; x0=R-15*u; cx=x0+1.5*u
    def dot(x,y,c): d.ellipse((x-th/2,y-th/2,x+th/2,y+th/2),fill=c+(255,))
    for i in range(61):
        if i/60<=t*3: dot(x0,R+22*u-44*u*i/60,(191,208,255))
    for i in range(181):
        p=i/180
        if p<=t*1.5-.5: a=-math.pi/2+p*math.pi; dot(cx+math.cos(a)*27.5*u,R+math.sin(a)*22*u,mix((255,255,255),(255,158,196),p))
    n=int(R*2*(.9+.1*ease(t))*g); l=l.resize((n,n),Image.LANCZOS); l.putalpha(l.getchannel('A').point(lambda v:int(v*ease(t*3)))); m.paste(l,(W//2-n//2,H//2-n//2),l)
def frame(p,i,n):
    m=Image.new('RGB',(W,H),B); logo(m,i/(n-1) if p==0 else 1,1 if p==0 else 1+.02*math.sin(i/n*2*math.pi)); return m
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_STORED) as z:
    z.writestr('desc.txt','%d %d 30\np 1 0 part0\np 0 0 part1\n'%(W,H))
    for p,n in ((0,36),(1,45)):
        for i in range(n): b=io.BytesIO(); frame(p,i,n).save(b,'PNG'); z.writestr('part%d/%03d.png'%(p,i),b.getvalue())
