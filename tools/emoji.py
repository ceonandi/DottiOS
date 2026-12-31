# Makes the emoji data: android/app/src/main/assets/dottimoji.{bin,txt} from Nandi's own SVG files (art/dottimoji) and src/emodata.h,
# the list with the search words. The words come from GTK's emoji data (emojibase, MIT; Unicode CLDR, Unicode licence).
# usage: python3 tools/emoji.py <folder with svg> <hu.json> <de.json>
import sys,os,io,json,subprocess,unicodedata
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
svg,hu,de=sys.argv[1:4]; A='android/app/src/main/assets'; os.makedirs(A,exist_ok=True)
def one(x):
    p=subprocess.run(['rsvg-convert','-w','112','-h','112',svg+'/'+x],capture_output=True,check=True).stdout; o=io.BytesIO(); Image.open(io.BytesIO(p)).convert('RGBA').save(o,'WEBP',quality=88,method=6); return x[:-4],o.getvalue()
f=sorted(os.listdir(svg)); R=list(ThreadPoolExecutor(8).map(one,f)); off=0
with open(A+'/dottimoji.bin','wb') as b,open(A+'/dottimoji.txt','w') as t:
    for k,d in R: b.write(d); t.write(f'{k} {off} {len(d)}\n'); off+=len(d)
own={k for k,_ in R}
def fold(s): return ''.join(c for c in unicodedata.normalize('NFKD',s.lower().replace('ß','ss')) if not unicodedata.combining(c) and c not in '"\\').encode('ascii','ignore').decode()
H=json.load(open(hu)); D=json.load(open(de)); out=[]; seen=set(); G={0:0,1:1,3:2,4:3,5:4,6:5,7:6,8:7,9:8}; hit=set()
for h,d in zip(H,D):
    if h[5] not in G or h[5]==2: continue
    c=[x for x in h[0] if x and not 0x1f3fb<=x<=0x1f3ff]; k='-'.join('%x'%x for x in c if x!=0xfe0f)
    if not c or k in seen: continue
    seen.add(k)
    if k in own: hit.add(k)
    w=[]
    for s in [h[2],*h[4],h[1],*h[3],d[2],*d[4]]:
        for q in fold(s).replace(',',' ').replace(':',' ').split():
            if q not in w and len(q)>1: w.append(q)
    out.append((G[h[5]],''.join(chr(x) for x in c),' '.join(w)))
print(len(out),'emoji,',len(hit),'drawn by Nandi; own without a list entry:',sorted(own-hit),'; size',off)
with open('src/emodata.h','w',encoding='utf8') as o:
    o.write('/* made by tools/emoji.py. Words: emojibase (MIT), Unicode CLDR (Unicode licence) */\nstatic const struct { const char *e,*k; u8 g; } EM[]={\n'); [o.write('{"%s","%s",%d},\n'%(e,k,g)) for g,e,k in out]; o.write('};\n')
