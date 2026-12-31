import sys;from PIL import Image
f=sys.argv[2:];im=[Image.open('shots/%s.png'%n).convert('RGB') for n in f];im=[i.resize((360,i.height*360//i.width),1) for i in im]
s=Image.new('RGB',(370*len(f),max(i.height for i in im)),'#888');[s.paste(i,(370*k,0)) for k,i in enumerate(im)];s.save(sys.argv[1])
