# a made-up phone folder with sample pictures, never anyone's own files
import os,shutil,sys,random; from PIL import Image,ImageDraw
R=sys.argv[1]; shutil.rmtree(R,ignore_errors=True); random.seed(4); C=['#ff6b4a','#ffd166','#3a63f0','#2bb673','#8a5bd6','#ffb3c7','#0b5351']
def pic(p,w,h,t):
    os.makedirs(os.path.dirname(R+p),exist_ok=True); i=Image.new('RGB',(w,h),random.choice(C)); d=ImageDraw.Draw(i)
    for _ in range(5): r=random.randint(h//8,h//3); x=random.randint(0,w); y=random.randint(0,h); d.ellipse((x-r,y-r,x+r,y+r),fill=random.choice(C))
    i.save(R+p); os.utime(R+p,(t,t))
T=1798600000
for k in range(int(sys.argv[2]) if len(sys.argv)>2 else 14): pic('/DCIM/Camera/20261230_%06d.jpg'%k,800,600,T-k*3600)
for k in range(5): pic('/DCIM/Screenshots/Screenshot_20261228_%06d_One UI Home with a rather long name that phones really make.jpg'%k,360,800,T-90000-k*50)
pic('/Download/poster.png',500,700,T-200000); pic('/Pictures/Instagram/insta.jpg',500,500,T-400000); pic('/Android/media/com.whatsapp/WhatsApp/Media/WhatsApp Images/IMG-1.jpg',600,600,T-500000)
for p,s in (('/Download/holiday.txt','pack the bags\n'),('/Documents/plan.md','# plan\n'),('/Download/ticket.pdf','%PDF-1.4'),('/Music/song.mp3','x'*3000),('/Android/data/secret/x.txt','no'),('/.hidden/y.jpg','no'),('/Download/é ő ű 😀.txt','hi')):
    os.makedirs(os.path.dirname(R+p),exist_ok=True); open(R+p,'w').write(s)
