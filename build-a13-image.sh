#!/bin/sh
# Makes DottiOS-A13-image-maker.py, and, when a kernel is given, a ready image from it:
#   sh build-a13-image.sh <folder with kernel, dtb.img and dtbo.img>
set -e
sh build-phone.sh samsung-a13 >/dev/null
python3 - "$1" <<'P'
import textwrap,base64,hashlib,json,sys,zlib,types,os
i=open('build/init-samsung-a13','rb').read(); t=open('tools/phoneimg_template.py').read()
t=t.replace('@@DEVICE@@',open('devices/samsung-a13.json').read().strip()).replace('@@SHA@@',hashlib.sha256(i).hexdigest()).replace('@@INIT@@','\n'.join(textwrap.wrap(base64.b85encode(zlib.compress(i,9)).decode(),100)))
open('build/DottiOS-A13-image-maker.py','w').write(t); print('image maker',len(t),'bytes')
if sys.argv[1]:
    m=types.ModuleType('m'); m.__file__='x'; exec(compile(t,'maker','exec'),m.__dict__); d=m.DEVICE; r=lambda n:open(os.path.join(sys.argv[1],n),'rb').read()
    p={'kernel':r('kernel'),'ramdisk':m.ramdisk(),'second':b'','dtbo':r('dtbo.img'),'dtb':r('dtb.img')}; m.check_model(p['kernel'])
    k=dict(kaddr=d['kernel_addr'],raddr=d['ramdisk_addr'],saddr=0,tags=d['tags_addr'],page=d['pagesize'],osver=(16<<14|1<<7)<<11|(99<<4|12),name=b'',cmd=d['cmdline'].encode(),extra=b'',daddr=d['dtb_addr'])
    img=m.build(k,p,d['tail']); assert len(img)<=d['partition_size']; m.parse(img); open('build/recovery.img','wb').write(img); m.write_tar('build/DottiOS-A13-recovery-UNTESTED.tar',[('recovery.img',img)]); print('ready image',len(img),'bytes of',d['partition_size'])
P
