import sys,os,io,struct,tarfile,hashlib,importlib.util,random,shutil
s=importlib.util.spec_from_file_location('mk','build/DottiOS-A13-image-maker.py'); m=importlib.util.module_from_spec(s); s.loader.exec_module(m)
def lz4(d,flg=0x68):   # simple compressor with real matches; independent 4 MB blocks, content size
    o=bytearray(b'\x04\x22\x4d\x18'+bytes([flg,0x70])+struct.pack('<Q',len(d))+b'\0')
    def ln(b,n):
        while n>=255: b.append(255); n-=255
        b.append(n)
    for q in range(0,len(d),4<<20):
        c=d[q:q+(4<<20)]; b=bytearray(); t={}; i=a=0; N=len(c)
        while i<N-12:
            k=c[i:i+4]; j=t.get(k,-1); t[k]=i
            if j>=0 and i-j<65536:
                n=4
                while i+n<N-5 and c[j+n]==c[i+n]: n+=1
                L=i-a; b.append(min(L,15)<<4|min(n-4,15)); 
                if L>=15: ln(b,L-15)
                b+=c[a:i]; b+=struct.pack('<H',i-j)
                if n-4>=15: ln(b,n-19)
                i+=n; a=i
            else: i+=1
        L=N-a; b.append(min(L,15)<<4)
        if L>=15: ln(b,L-15)
        b+=c[a:]
        if len(b)<N: o+=struct.pack('<I',len(b))+b
        else: o+=struct.pack('<I',N|1<<31)+c
    return bytes(o+b'\0\0\0\0')
W='/tmp/mkt'; shutil.rmtree(W,ignore_errors=True); os.makedirs(W); R=random.Random(1)
stock=bytearray(open('build/recovery.img','rb').read()); k,p=m.parse(stock); p=dict(p); p['ramdisk']=b'STOCK RAMDISK '*90000; k['cmd']=b'androidboot.hardware=exynos850 stock'; stock=m.build(k,p,'SEANDROIDENFORCE')+b'\0'*4096+b'SignerVer02'
vb=b'AVB0'+bytes(R.randrange(256) for _ in range(116))+b'\0\0\0\0'+bytes(4000)+b'SignerVer02'
def ap(path,files):
    with tarfile.open(path,'w',format=tarfile.USTAR_FORMAT) as t:
        for n,d in files: i=tarfile.TarInfo(n); i.size=len(d); t.addfile(i,io.BytesIO(d))
    h=hashlib.md5(open(path,'rb').read()).hexdigest(); open(path,'ab').write((h+'  AP.tar\n').encode())
ap(W+'/AP_A135FXXU_user_low.tar.md5',[('boot.img.lz4',b'x'*5000),('recovery.img.lz4',lz4(stock)),('super.img.lz4',bytes(3000000)),('vbmeta.img.lz4',lz4(vb))])
a,b=m.make(W+'/AP_A135FXXU_user_low.tar.md5',W); T=tarfile.open(a); r=T.extractfile('recovery.img').read(); v=T.extractfile('vbmeta.img').read(); S=tarfile.open(b)
assert S.extractfile('recovery.img').read()==stock and S.extractfile('vbmeta.img').read()==vb
assert v[:120]==vb[:120] and v[124:]==vb[124:] and v[120:124]==b'\0\0\0\3'
k2,p2=m.parse(r); assert p2['kernel']==p['kernel'] and p2['dtb']==p['dtb'] and p2['dtbo']==p['dtbo'] and k2['cmd'].rstrip(b'\0')==k['cmd'] and p2['ramdisk']==m.ramdisk(); print('image from a stock firmware file: ok')
import gzip; g=gzip.decompress(p2['ramdisk']); open(W+'/r.cpio','wb').write(g); assert open('build/init-samsung-a13','rb').read() in g
def no(name,f):
    try: f(); print('NOT REFUSED:',name); sys.exit(1)
    except m.Stop as e: print('refused',name,'->',str(e).split('\n')[0])
bad=stock.replace(b'A135F',b'A137F'); no('other phone',lambda:m.dotti_recovery(bad)); no('cut-off image',lambda:m.dotti_recovery(stock[:9000000])); no('not an image',lambda:m.dotti_recovery(b'hello'*9999)); q=bytearray(stock); q[40]=1; no('other header',lambda:m.dotti_recovery(bytes(q))); z=lz4(stock); no('cut-off lz4',lambda:m.unlz4(z[:len(z)//2]))
os.makedirs(W+'/b'); ap(W+'/b/AP_A135FXXSEEZB2_x.tar.md5',[('recovery.img.lz4',z)]); no('missing vbmeta',lambda:m.make(W+'/b/AP_A135FXXSEEZB2_x.tar.md5',W+'/b',lambda s:0)); assert len(os.listdir(W+'/b'))==1
ap(W+'/b/BL_A135FXXSDEYJ1_x.tar.md5',[('vbmeta.img.lz4',lz4(vb))]); no('vbmeta of another version',lambda:m.make(W+'/b/AP_A135FXXSEEZB2_x.tar.md5',W+'/b',lambda s:0))
ap(W+'/b/BL_A135FXXSEEZB2_x.tar.md5',[('sboot.bin.lz4',b'0'*999),('vbmeta.img.lz4',lz4(vb))]); a,b=m.make(W+'/b/AP_A135FXXSEEZB2_x.tar.md5',W+'/b',lambda s:0); assert sorted(tarfile.open(a).getnames())==['recovery.img','vbmeta.img']; print('vbmeta from the BL file: ok'); shutil.rmtree(W+'/b')
assert sorted(os.listdir(W))==['AP_A135FXXU_user_low.tar.md5','DottiOS-A13-recovery.tar','r.cpio','stock-A13-recovery.tar']
