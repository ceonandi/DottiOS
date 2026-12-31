# Makes the word lists for DottiOS's keyboard from the open data of "wordfreq" (Robyn Speer), CC BY-SA 4.0.
import os,re,sys; from wordfreq import top_n_list
out=sys.argv[1]; os.makedirs(out,exist_ok=True)
for l,n in (('en',30000),('hu',40000),('de',30000)):
    w=[x for x in top_n_list(l,n*2) if re.fullmatch(r"[^\W\d_]+('[^\W\d_]+)?",x) and (len(x)>1 or x in 'aioöő')][:n]
    open(f'{out}/{l}.txt','w',encoding='utf-8').write('\n'.join(w)); print(l,len(w))
