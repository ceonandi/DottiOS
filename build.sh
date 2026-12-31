#!/bin/sh
# Builds the browser version (build/index.html)
set -e
python3 tools/mklang.py
clang --target=wasm32 -O3 -msimd128 -ffast-math -fno-builtin-memcpy -fno-builtin-memset -nostdlib -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-missing-braces -Wno-misleading-indentation -Wno-logical-op-parentheses -Wno-parentheses -Wno-dangling-else $DFLAGS \
  -Wl,--no-entry -Wl,--allow-undefined -Wl,-z,stack-size=524288 \
  -Wl,--export=os_init,--export=os_resize,--export=os_frame,--export=os_touch,--export=os_key,--export=os_fb,--export=os_rgba,--export=os_battery,--export=os_button,--export=os_buf,--export=os_bufsize,--export=os_nrect,--export=os_rects,--export=os_big,--export=os_bigsize,--export=os_flush,--export=os_setcaps,--export-if-defined=os_rec,--export-if-defined=os_import,--export-if-defined=os_micfail,--export=os_xbuf,--export=os_xmax,--export=os_xpic,--export=os_xnew,--export=os_xptr,--export=os_xlen,--export=os_xname,--export=os_xsrc,--export=os_xdone,--export=os_xmade,--export=os_xsay,--export=os_xtext,--export=os_space,--export=os_media,--export=os_mtag,--export=os_ans,--export=os_wx,--export=os_lang \
  -o build/dotti.wasm src/web.c
python3 tools/page.py
ls -l build/dotti.wasm build/index.html
