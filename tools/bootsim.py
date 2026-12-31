# Steps through the boot loader one instruction at a time, with a pretend BIOS.
import subprocess,re,struct,sys
img=open('build/dottios.img','rb').read(); M=bytearray(1<<20); M[0x7c00:0x7e00]=img[:512]
R=dict(eax=0,ebx=0,ecx=0,edx=0x80,esi=0,edi=0,esp=0,ebp=0,cr0=0,cr4=0); Sg=dict(cs=0,ds=0x55,es=0x66,ss=0,fs=0,gs=0); F=dict(c=0,z=0); ip=0x7c00; modes=[0x112,0x115,0x118]; dims={0x112:(640,480),0x115:(800,600),0x118:(1024,768)}; reads=[]; log=[]
lo={'ax':'eax','bx':'ebx','cx':'ecx','dx':'edx','si':'esi','di':'edi','sp':'esp'}; b8={'al':('eax',0),'ah':('eax',8),'bl':('ebx',0),'bh':('ebx',8),'ch':('ecx',8),'dh':('edx',8),'dl':('edx',0),'cl':('ecx',0)}
def get(r):
    if r in R: return R[r]
    if r in lo: return R[lo[r]]&0xffff
    if r in Sg: return Sg[r]
    q,s=b8[r]; return R[q]>>s&255
def setr(r,v):
    if r in R: R[r]=v&0xffffffff
    elif r in lo: R[lo[r]]=R[lo[r]]&~0xffff|v&0xffff
    elif r in Sg: Sg[r]=v&0xffff
    else: q,s=b8[r]; R[q]=R[q]&~(255<<s)|(v&255)<<s
def size(o): return 4 if o in R or 'dword' in o else 1 if o in b8 or 'byte' in o else 2 if o in lo or o in Sg or 'word' in o else None
def addr(o):
    a=re.search(r'\[(.*)\]',o)[1]; seg='ds'
    if ':' in a: seg,a=a.split(':')
    a=a.replace('word ','').replace('dword ',''); t=0
    for p in re.findall(r'[+-]?[^+-]+',a): s=-1 if p[0]=='-' else 1; p=p.lstrip('+-'); t+=s*(int(p,16) if p[0].isdigit() else get(p))
    return Sg[seg]*16+(t&0xffff)
def val(o,n):
    if '[' in o: a=addr(o); return int.from_bytes(M[a:a+n],'little')
    o=o.split()[-1]
    if re.match(r'^[+-]?(0x|\d)',o): return int(o,0)
    return get(o)
def store(o,v,n):
    if '[' in o: a=addr(o); M[a:a+n]=(v&(1<<8*n)-1).to_bytes(n,'little')
    else: setr(o,v)
def push(v): setr('sp',get('sp')-2); M[get('sp'):get('sp')+2]=struct.pack('<H',v)
def pop(): v=struct.unpack('<H',M[get('sp'):get('sp')+2])[0]; setr('sp',get('sp')+2); return v
def bios(n):
    F['c']=0
    if n==0x13:
        a=Sg['ds']*16+get('si'); _,cnt,off,seg,lba=struct.unpack('<HHHHQ',M[a:a+16]); d=seg*16+off; assert get('ah')==0x42 and get('dl')==0x80 and (off&0xffff)+cnt*512<=0x10000; M[d:d+cnt*512]=img[lba*512:(lba+cnt)*512]; reads.append((lba,cnt,hex(d))); setr('ah',0)
    elif n==0x10:
        f=get('ax'); d=Sg['es']*16+get('di')
        if f==0x4f00: assert M[d:d+4]==b'VBE2'; M[d:d+4]=b'VESA'; struct.pack_into('<HH',M,d+14,0,0x9200) if False else struct.pack_into('<HH',M,d+14,0x100,0xC000); struct.pack_into('<%dH'%(len(modes)+1),M,0xC0100,*modes,0xffff)
        elif f==0x4f01: w,h=dims[get('cx')]; struct.pack_into('<H',M,d,0x9b); struct.pack_into('<HHH',M,d+16,w*4,w,h); M[d+25]=32; struct.pack_into('<I',M,d+40,0xfd000000)
        elif f==0x4f02: log.append('mode %x'%get('bx'))
        else: raise SystemExit('BIOS printed an error')
        setr('ax',0x4f)
cache={}; steps=0
while True:
    pc=Sg['cs']*16+ip
    if pc not in cache:
        t=subprocess.run(['ndisasm','-b16','-o',str(ip),'-'],input=bytes(M[pc:pc+12]),capture_output=True).stdout.decode().split('\n'); w=t[1].strip() if t[1].strip().startswith('-') else ''; t=t[0].split(None,2); cache[pc]=(len(t[1]+w[1:])//2,t[2])
    n,t=cache[pc]; ip+=n; steps+=1; mn,_,ar=t.partition(' '); ar=ar.strip(); o=[x.strip() for x in ar.split(',')] if ar else []; sz=next((size(x) for x in o if size(x)),2)
    if steps>20000: raise SystemExit('stuck at %x %s'%(ip,t))
    if mn in('cli','sti','cld','hlt'): pass
    elif mn=='mov': store(o[0],val(o[1],sz),sz)
    elif mn=='movzx': setr(o[0],val(o[1],2))
    elif mn in('xor','or','and','add','sub','cmp','test'):
        a,b=val(o[0],sz),val(o[1],sz); r={'xor':a^b,'or':a|b,'and':a&b,'test':a&b,'add':a+b,'sub':a-b,'cmp':a-b}[mn]; F['z']=(r&(1<<8*sz)-1)==0; F['c']=(r<0) if mn in('sub','cmp') else r>>(8*sz)&1
        if mn not in('cmp','test'): store(o[0],r,sz)
    elif mn=='shl': setr(o[0],get(o[0])<<int(o[1].split()[-1],0))
    elif mn=='push': push(get(o[0]))
    elif mn=='pop': setr(o[0],pop())
    elif mn=='int': bios(int(ar,0))
    elif mn=='in': setr('al',0)
    elif mn=='out': pass
    elif mn=='lgdt': a=addr(ar); lim,base=struct.unpack('<HI',M[a:a+6]); print('gdt',lim,[M[base+i*8:base+i*8+8].hex() for i in range(3)])
    elif mn[0]=='j':
        c={'jc':F['c'],'jz':F['z'],'jnz':not F['z'],'jna':F['c'] or F['z'],'jnc':not F['c'],'jmp':True}[mn]
        if c:
            tg=ar.split()[-1]
            if ':' in tg:
                s,q=[int(x,16) for x in tg.split(':')]
                if R['cr0']&1: print('enters 32-bit code at',hex(q),'selector',s); break
                Sg['cs']=s; ip=q
            else: ip=int(tg,16)
    else: raise SystemExit('unknown '+t)
print('steps',steps,'reads',reads[:3],'...',len(reads),log); k=open('build/kernel.bin','rb').read(); print('kernel in memory matches:',bytes(M[0x10000:0x10000+len(k)])==k)
d=subprocess.run(['ndisasm','-b32','-o',str(q),'-'],input=bytes(M[q:q+90]),capture_output=True).stdout.decode(); print('\n'.join(d.split('\n')[:22])); i=int(re.search(r'push dword (0x\w+)',d)[1],16); print('screen info',[hex(x) for x in struct.unpack('<4I',M[i:i+16])])
