import base64,re
v=re.search('VER "([^"]+)"',open('src/version.h').read())[1]                 # the version is only written there
b=base64.b64encode(open('build/dotti.wasm','rb').read()).decode()
open('build/index.html','w').write(open('web/index.html').read().replace('@@WASM@@',b).replace('@@VER@@',v))
