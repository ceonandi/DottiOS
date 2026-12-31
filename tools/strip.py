import sys
from PIL import Image
o,pre,a,b=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); f=[Image.open('shots/%s%d.png'%(pre,i)).convert('RGB').resize((250,542)) for i in range(a,b+1)]
n=min(8,len(f)); r=(len(f)+n-1)//n; s=Image.new('RGB',(n*256,r*548),(255,0,255)); [s.paste(m,((i%n)*256,(i//n)*548)) for i,m in enumerate(f)]; s.save(o)
