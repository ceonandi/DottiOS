# the big buttons on empty screens, pressed by touch in real Chromium with real files
from playwright.sync_api import sync_playwright
import time,http.server,threading,functools
R='/tmp/real/'
with sync_playwright() as p:
    b=p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); 
    s=http.server.ThreadingHTTPServer(('127.0.0.1',8767),functools.partial(http.server.SimpleHTTPRequestHandler,directory='build')); s.RequestHandlerClass.log_message=lambda *a:None; threading.Thread(target=s.serve_forever,daemon=True).start()
    k=412/360; H=780/k; n=0
    for app,y,files,acc in [('pics',H*.42+113,'dog.png','image/*,video/*'),('music',H*.45+51,'song.wav','audio/*'),('video',H*.45+51,'clip.webm','video/*'),('files',197,'dog.png','image/*,video/*')]:
        for folder in (0,1):
            c=b.new_context(viewport={'width':412,'height':780},device_scale_factor=2,has_touch=True,is_mobile=True); g=c.new_page(); err=[]; g.on('pageerror',lambda e:err.append(str(e))); g.goto('http://127.0.0.1:8767/index.html'); time.sleep(3.6); cdp=c.new_cdp_session(g)
            def tap(x,y,w=.7): g.touchscreen.tap(x*k,y*k); time.sleep(w)
            def drag(x0,y0,x1,y1,m=8):
                cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[{'x':x0*k,'y':y0*k}]})
                for i in range(1,m+1): cdp.send('Input.dispatchTouchEvent',{'type':'touchMove','touchPoints':[{'x':(x0+(x1-x0)*i/m)*k,'y':(y0+(y1-y0)*i/m)*k}]}); time.sleep(.016)
                cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]}); time.sleep(.9)
            tap(180,H-128,1.2)
            for i in range(4): tap(180,H-52)
            tap(180,H-290,1.2); tap(180,H-44,1.2); tap(180,H-33,1.2); tap(180,H-74,1.3)
            drag(180,300,180,500); g.keyboard.type(app); time.sleep(.2); g.keyboard.press('Enter'); time.sleep(1.1)
            with g.expect_file_chooser(timeout=6000) as f: tap(180,y+66*folder)
            a=f.value.element.get_attribute('accept'); d=f.value.element.evaluate('e=>e.webkitdirectory'); assert d==bool(folder),(app,d)
            if not folder: assert a==acc,(app,a)
            f.value.set_files(R+('Trip' if folder else files)); time.sleep(3.5); g.screenshot(path='shots/r%d.png'%n); n+=1; print(app,'folder' if folder else 'files','ok',err); c.close()
