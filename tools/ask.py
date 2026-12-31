# DottiSearch and DottiWeather with a stand-in for Claude's web search
from playwright.sync_api import sync_playwright
import time,http.server,threading,functools
with sync_playwright() as p:
    b=p.chromium.launch(); c=b.new_context(viewport={'width':412,'height':780},device_scale_factor=2,has_touch=True,is_mobile=True,timezone_id='Europe/Budapest'); g=c.new_page(); err=[]; g.on('pageerror',lambda e:err.append(str(e)))
    g.add_init_script("""(()=>{const s=async(q,o)=>{window.asked=q;o.onText&&o.onText({text:'Kékes is...'});await new Promise(r=>setTimeout(r,300));return{text:'**Kékes** is 1,014 m high.',sources:[{title:'Kékes – Wikipedia',url:'https://en.wikipedia.org/wiki/Kekes'},{title:'bad',url:'javascript:alert(1)'}]}};
    s.limits=async()=>({webSearch:true});s.json=async(q,o)=>({found:true,place:'Szeged',now:{temp:2.4,feels:-1,humidity:80,wind_kmh:12,code:2,is_day:false},days:[{high:4,low:-1,code:4,rain_chance:60},{high:3,low:-2,code:6,rain_chance:null},{high:'x',low:0}]});window.claude={use:async n=>n==='sample'?s:null}})()""")
    s=http.server.ThreadingHTTPServer(('127.0.0.1',8767),functools.partial(http.server.SimpleHTTPRequestHandler,directory='build')); s.RequestHandlerClass.log_message=lambda *a:None; threading.Thread(target=s.serve_forever,daemon=True).start()
    g.goto('http://127.0.0.1:8767/index.html'); time.sleep(3.6); k=412/360; H=780/k; cdp=c.new_cdp_session(g)
    def drag(x0,y0,x1,y1,m=8):
        cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[{'x':x0*k,'y':y0*k}]})
        for i in range(1,m+1): cdp.send('Input.dispatchTouchEvent',{'type':'touchMove','touchPoints':[{'x':(x0+(x1-x0)*i/m)*k,'y':(y0+(y1-y0)*i/m)*k}]}); time.sleep(.016)
        cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]}); time.sleep(.9)
    def tap(x,y,w=.7): g.touchscreen.tap(x*k,y*k); time.sleep(w)
    def op(t): drag(180,300,180,500); g.keyboard.type(t); time.sleep(.2); g.keyboard.press('Enter'); time.sleep(1.1)
    tap(180,H-128,1.2)
    for i in range(4): tap(180,H-52)
    tap(180,H-290,1.2); tap(180,H-44,1.2); tap(180,H-33,1.2); tap(180,H-74,1.3)
    op('dottisearch'); tap(130,63); g.keyboard.type('height of kekes'); g.keyboard.press('Enter'); time.sleep(1.2); g.screenshot(path='shots/k1.png')
    with c.expect_page() as n: tap(150,235)
    print('opened',n.value.url); n.value.close(); drag(180,H-6,180,H-300)
    op('dottiweather'); tap(180,175); g.keyboard.type('Szeged'); g.keyboard.press('Enter'); time.sleep(1.2); g.screenshot(path='shots/k2.png'); print(err)
    b.close()
