import sys;from PIL import Image
o=[]
for n in ['lock','home','note','calc']:
    d=open('/tmp/pc_%s.raw'%n,'rb').read(); i=d.index(b'\n'); w,h=map(int,d[:i].split()); m=Image.frombytes('RGB',(w,h),d[i+1:i+1+w*h*4],'raw','BGRX'); o.append(m)
s=Image.new('RGB',(sum(m.width+10 for m in o),o[0].height),'#888'); x=0
for m in o: s.paste(m,(x,0)); x+=m.width+10
s.save(sys.argv[1])
