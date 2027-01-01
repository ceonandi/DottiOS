# measures the pictures of the desktop test: do lines bend at the rim of the glass, and can words be read on it
from PIL import Image; import numpy as np, sys
bad=0
def ok(v,t):
    global bad; print('ok   ' if v else 'FAIL ',t); bad|=not v
a=np.asarray(Image.open('shots/s_glass2.png').convert('RGB')).astype(int)
# the second stripe from the left inside the glass: where its left edge is at the middle and near the bottom of the pane
g=a[395:640]; dark=lambda y:[x for x in range(200,700) if a[y,x].sum()<140]
# outside the glass every stripe is straight; inside, near the round end, the same stripe moves
def left(y,x0,x1): r=a[y,x0:x1]; p=(r[:,0]-r[:,1]>60); i=np.where(p)[0]; return x0+i[0] if len(i) else None
o=[left(y,250,275) for y in (405,415,632)]; i=[left(y,222,300) for y in (470,500,520,560,585)]; print('stripe outside',o,'inside',i)
ok(len({q for q in o if q})==1,'the stripe is straight outside the glass'); v=[q for q in i if q is not None]; ok(len(v)>2 and max(v)-min(v)>=6,'and bends by %d pixels at the rim'%(max(v)-min(v)))
L=lambda p:(lambda c:.2126*c[...,0]+.7152*c[...,1]+.0722*c[...,2])(np.where(p/255<=.04045,p/255/12.92,((p/255+.055)/1.055)**2.4))
def con(f,box,fg):
    p=np.asarray(Image.open(f).convert('RGB')).astype(float); x0,y0,x1,y1=box; l=L(p[y0:y1,x0:x1]).ravel(); t=float(L(np.array([[fg]],float))[0,0]); b=np.percentile(l,3) if t<.2 else np.percentile(l,97); return (max(t,b)+.05)/(min(t,b)+.05)
# a strip of the dock without icons or words, on the busiest wallpaper
for f,fg,n in (('shots/s_home.png',(22,26,25),'light'),('shots/s_dark.png',(243,245,244),'dark')): c=con(f,(60,1068,660,1096),fg); ok(c>=4.5,'words on %s glass: contrast %.1f'%(n,c))
h=np.asarray(Image.open('shots/s_home.png').convert('RGB')).astype(int)[1068:1096,60:660]; ok(h.reshape(-1,3).std(0).max()>12,'the wallpaper can be seen through the dock')
sys.exit(bad)
