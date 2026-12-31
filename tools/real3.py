# Real files in a real browser: add, view, play, copy, bin, zip, unzip, folder, web page, reload
from playwright.sync_api import sync_playwright
import time,http.server,threading,functools,sys
R='/tmp/real/'
with sync_playwright() as p:
    b=p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); c=b.new_context(viewport={'width':412,'height':780},device_scale_factor=2,has_touch=True,is_mobile=True,timezone_id='Europe/Budapest'); g=c.new_page(); err=[]
    g.on('console',lambda m:err.append(m.text)); g.on('pageerror',lambda e:err.append(str(e)))
    s=http.server.ThreadingHTTPServer(('127.0.0.1',8766),functools.partial(http.server.SimpleHTTPRequestHandler,directory='build')); s.RequestHandlerClass.log_message=lambda *a:None; threading.Thread(target=s.serve_forever,daemon=True).start()
    g.goto('http://127.0.0.1:8766/index.html'); time.sleep(3.6); k=412/360; H=780/k; cdp=c.new_cdp_session(g); n=[0]
    def drag(x0,y0,x1,y1,m=8):
        cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[{'x':x0*k,'y':y0*k}]})
        for i in range(1,m+1): cdp.send('Input.dispatchTouchEvent',{'type':'touchMove','touchPoints':[{'x':(x0+(x1-x0)*i/m)*k,'y':(y0+(y1-y0)*i/m)*k}]}); time.sleep(.016)
        cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]}); time.sleep(.9)
    def tap(x,y,w=.7): g.touchscreen.tap(x*k,y*k); time.sleep(w)
    def shot(): n[0]+=1; g.screenshot(path='shots/t%d.png'%n[0])
    def home(): drag(180,H-6,180,H-300)
    def op(t): drag(180,300,180,500); g.keyboard.type(t); time.sleep(.2); g.keyboard.press('Enter'); time.sleep(1.1)
    tap(180,H-128,1.2)
    for i in range(4): tap(180,H-52)
    tap(180,H-290,1.2); tap(180,H-44,1.2); tap(180,H-33,1.2); tap(180,H-74,1.3)
    op('files'); tap(318,62)                                     # + menu: 3 rows of 50 from the bottom
    with g.expect_file_chooser() as f: tap(180,H-75)
    f.value.set_files([R+x for x in ('dog.png','song.wav','clip.webm','page.html','notes.txt','pack.zip')]); time.sleep(2.5); shot(); time.sleep(3)
    tap(318,62)
    with g.expect_file_chooser() as f: tap(180,H-45)
    f.value.set_files(R+'Trip'); time.sleep(2.5); time.sleep(4); shot(); home()
    R_=(lambda r:134+6+66*r+29)
    op('files'); tap(180,545); tap(150,R_(3),1); tap(255,H-84,3); shot(); time.sleep(3)      # unpack
    tap(150,R_(0),1.2); shot(); tap(34,62)                                                     # the new folder comes first
    tap(150,R_(5),1.5); shot(); tap(320,H-34,.8); home()                                      # page.html in DottiSearch
    op('files'); tap(318,R_(2)); tap(318,R_(3)); shot(); tap(42+69*3,H-60); tap(180,H-145,2.5); shot(); time.sleep(3)   # select two, zip
    tap(318,R_(2)); tap(42+69*4,H-60,1); tap(34,62); tap(300,265); shot(); tap(150,R_(0)); tap(95,H-54,1); shot(); tap(34,62)   # delete, bin, restore
    g.reload(); time.sleep(4); drag(180,600,180,250); op('pics'); time.sleep(3); shot(); home(); op('music'); tap(150,200,1.5); shot(); home()
    drag(180,H-6,180,H-200,30); time.sleep(.2); shot()
    L=lambda:0
    print('SHOTS',n[0]); print('errors',[e for e in err if 'AudioContext' not in e and 'favicon' not in e][:8])
    c.storage_state(); b.close()
