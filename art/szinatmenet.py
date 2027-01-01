# gives the older flat Dottimoji the same gel light: every solid fill becomes a soft gradient of its own colour
import re,glob,os,colorsys,sys
SRC='/home/claude/ceonandi/dottios/art/dottimoji'; OUT='full'; os.makedirs(OUT,exist_ok=True)
def rgb(h): h=h[1:]; h=''.join(c*2 for c in h) if len(h)==3 else h; return [int(h[i:i+2],16)/255 for i in (0,2,4)]
def hx(c): return '#'+''.join('%02X'%round(max(0,min(1,v))*255) for v in c)
def tone(c,dl,ds,dh=0):
    h,l,s=colorsys.rgb_to_hls(*c); return hx(colorsys.hls_to_rgb((h+dh)%1,max(0,min(1,l+dl)),max(0,min(1,s*ds))))
def grad(i,c):
    h,l,s=colorsys.rgb_to_hls(*c); up=.15 if .18<l<.8 else .05 if l>=.8 else .13; dn=-.14 if l>.18 else -.03
    warm=.012 if .02<h<.17 else 0
    return f'<linearGradient id="{i}" x1=".35" y1="0" x2=".65" y2="1"><stop offset="0" stop-color="{tone(c,up,1,warm)}"/><stop offset=".5" stop-color="{hx(c)}"/><stop offset="1" stop-color="{tone(c,dn,1,-warm)}"/></linearGradient>'
H0='<circle cx="36" cy="36" r="32" fill="#EE8A00"/>'
def newhead():
    g=open('dottimoji-gel/1f636.svg').read(); d=re.search(r'<defs>.*?</defs>',g,re.S).group(0); b=g.split('</defs>',1)[1]; b=b[:b.index('<ellipse cx="42"')]
    return d+f'<g transform="scale(.5625)">{b}</g>'
import collections
N=newhead()
n=0; heads=[]
for f in sorted(glob.glob(SRC+'/*.svg')):
    k=os.path.basename(f)[:-4]; s=open(f).read(); G={}
    if H0 in s:
        i=s.index(H0); t=s[i+len(H0):]; t=re.sub(r'^<circle cx="35" cy="34" r="29"[^>]*/>','',t); t=re.sub(r'^<circle cx="33" cy="32" r="26"[^>]*/>','',t); t=re.sub(r'^<ellipse cx="24" cy="15"[^>]*/>','',t)
        s=s[:i]+'@@HEAD@@'+t; heads.append(k)
    def r(m):
        c=m.group(2); q='u'+k.replace('-','')+c[1:].lower(); G[q]=rgb(c); return f'{m.group(1)}="url(#{q})"'
    s=re.sub(r'\b(fill)="(#[0-9a-fA-F]{3,6})"',r,s)
    def thin(m):                                     # colour outlines around filled shapes: half as heavy, so the light carries the form
        t=m.group(0)
        if 'fill="url' in t and 'stroke="#' in t: t=re.sub(r'stroke-width="([\d.]+)"',lambda w:'stroke-width="%.2g"'%(float(w.group(1))*.8),t)
        return t
    s=re.sub(r'<(path|circle|ellipse|rect|polygon)[^>]*>',thin,s)
    s=re.sub(r'(<svg[^>]*>)',lambda m:m.group(1)+'<defs>'+''.join(grad(i,c) for i,c in G.items())+'</defs>',s,count=1).replace('@@HEAD@@',N.replace('g1f636','h'+k.replace('-',''))); open(f'{OUT}/{k}.svg','w').write(s); n+=1
print(n,'heads swapped',len(heads))
