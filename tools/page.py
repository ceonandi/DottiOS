import base64
b=base64.b64encode(open('build/dotti.wasm','rb').read()).decode()
open('build/index.html','w').write(open('web/index.html').read().replace('@@WASM@@',b))
