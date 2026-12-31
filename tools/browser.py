# Real-browser check: touch, saving, upgrade from 0.1, no script errors
from playwright.sync_api import sync_playwright
import time,base64,struct,sys
def old_save():
    b=struct.pack('<Ii',0x49544f44,13860)+struct.pack('<8i',1,1,1,0,1,0,42,120)+struct.pack('<f',1.0)+bytes([1]*8)+struct.pack('<i',1); n=['My old note\nfrom 0.1'.encode()]
    b+=b''.join(x.ljust(1000,b'\0') for x in n)+b'\0'*11000+struct.pack('<i',0)+b'\0'*1800; assert len(b)==13860; return base64.b64encode(b).decode()
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-fake-device-for-media-stream','--use-fake-ui-for-media-stream']); err=[]
    c=b.new_context(viewport={'width':412,'height':780},device_scale_factor=2.6,has_touch=True,is_mobile=True,timezone_id='Europe/Budapest',permissions=['microphone']); g=c.new_page()
    g.on('console',lambda m:err.append(m.text)); g.on('pageerror',lambda e:err.append(str(e)))
    import http.server,threading,functools
    s=http.server.ThreadingHTTPServer(('127.0.0.1',8765),functools.partial(http.server.SimpleHTTPRequestHandler,directory='build')); s.RequestHandlerClass.log_message=lambda *a:None; threading.Thread(target=s.serve_forever,daemon=True).start()
    U='http://127.0.0.1:8765/index.html'; g.goto(U); g.evaluate("s=>{localStorage.clear();localStorage.setItem('dottios-save',s)}",old_save()); g.reload(); time.sleep(3.6)
    k=412/360; H=780/k; cdp=c.new_cdp_session(g)
    def drag(x0,y0,x1,y1,n=8):
        cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[{'x':x0*k,'y':y0*k}]})
        for i in range(1,n+1): cdp.send('Input.dispatchTouchEvent',{'type':'touchMove','touchPoints':[{'x':(x0+(x1-x0)*i/n)*k,'y':(y0+(y1-y0)*i/n)*k}]}); time.sleep(.016)
        cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]}); time.sleep(.9)
    def tap(x,y,w=.9): g.touchscreen.tap(x*k,y*k); time.sleep(w)
    g.screenshot(path='/tmp/w1.png'); tap(180,H-128,1.2)
    for i in range(4): tap(180,H-52)
    time.sleep(.6); tap(180,H-290,1.2); tap(180,H-44,1.2); tap(180,H-33,1.2); tap(180,H-74,1.2); g.screenshot(path='/tmp/w2.png')
    tap(57,H-115,1.2); g.screenshot(path='/tmp/w3.png'); g.reload(); time.sleep(3.6); drag(180,600,180,250); tap(57,H-115,1.2); g.screenshot(path='/tmp/w4.png')
    drag(180,H-8,180,H-300); drag(180,300,180,500); time.sleep(.5); g.keyboard.type('recor'); g.keyboard.press('Enter'); time.sleep(1.2); tap(180,H-104,2.5); tap(180,H-104,.8); tap(150,150,.6); g.screenshot(path='/tmp/w1.png')
    print('errors',[e for e in err if 'AudioContext' not in e]); b.close()
from PIL import Image
f=[Image.open('/tmp/w%d.png'%i).convert('RGB').resize((360,682)) for i in (1,2,3,4)]; s=Image.new('RGB',(1480,682))
for i,m in enumerate(f): s.paste(m,(370*i,0))
s.save('/tmp/w.png')
