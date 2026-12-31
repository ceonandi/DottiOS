# adds lines to lang.txt, skipping texts that are already there
import sys
p='tools/lang.txt'; t=open(p,encoding='utf8').read(); have={l.split('|')[0] for l in t.split('\n')}
n=[]
for l in open(sys.argv[1],encoding='utf8').read().split('\n'):
    if not l.strip(): continue
    assert l.count('|')==2,l
    if l.split('|')[0] in have: continue
    have.add(l.split('|')[0]); n.append(l)
open(p,'w',encoding='utf8').write(t.rstrip('\n')+'\n'+'\n'.join(n)+'\n'); print(len(n),'added')
