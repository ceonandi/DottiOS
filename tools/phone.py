# Uses the phone version with a pretend finger and saves what the screen shows
import subprocess,sys,os,shutil
from PIL import Image
def run(steps,env={}):
    p=subprocess.run(['./build/fakephone'],input='\n'.join(steps)+'\n',capture_output=True,text=True,env={**os.environ,**env}); print(p.stdout,p.stderr); return p.stdout
def tap(x,y,w=900): return ['d %g %g'%(x,y),'w 50','u','w %d'%w]
def drag(x0,y0,x1,y1,w=900,n=9): return ['d %g %g'%(x0,y0)]+['m %g %g'%(x0+(x1-x0)*i/n,y0+(y1-y0)*i/n) for i in range(1,n+1)]+['u','w %d'%w]
def shot(n): return ['s /tmp/ph_%s.raw'%n]
def sheet(names,out):
    im=[Image.frombytes('RGB',(1080,2408),open('/tmp/ph_%s.raw'%n,'rb').read(),'raw','RGBX').resize((360,802)) for n in names]; s=Image.new('RGB',(370*len(im),802),'#888')
    for i,m in enumerate(im): s.paste(m,(370*i,0))
    s.save(out)
H=802
if __name__=='__main__':
    shutil.rmtree('/tmp/fp',ignore_errors=True)
    s=['w 5200']+shot('1')+tap(180,H-128,1300)
    for i in range(4): s+=tap(180,H-52,900)
    s+=tap(180,H-290,1200)+tap(180,H-44,1200)+tap(180,H-33,1200)+tap(180,H-74,1300)+shot('2')+drag(180,300,180,520)+tap(60,150)+shot('3')+drag(180,H-4,180,H-300)+tap(57,H-115,1200)+shot('4')+drag(180,H-4,180,H-300)+['p 100','w 600']+shot('5')+['p 100','w 700']+shot('6')+drag(180,600,180,250)+['p 1100','w 700']+shot('7')+['w 1500']
    run(s); sheet('1234567','/tmp/ph.png'); print(subprocess.run('ls -lR /tmp/fp/sd; cat /tmp/fp/sd/DottiOS/log.txt /tmp/fp/sd/DottiOS/kernel-log.txt; cat /tmp/fp/sys/class/backlight/panel/brightness /tmp/fp/sys/class/sec/tsp/input/enabled',shell=True,capture_output=True,text=True).stdout)
