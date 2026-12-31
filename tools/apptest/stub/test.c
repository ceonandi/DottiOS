#include <jni.h>
#include "android/native_window_jni.h"
ANativeWindow tw; unsigned tpx[720*1700];
void gl_shot(void);
JNIEXPORT void JNICALL Java_com_ceonandi_dottios_Core_shot(JNIEnv *e,jclass c,jintArray a){ gl_shot(); (*e)->SetIntArrayRegion(e,a,0,tw.w*tw.h,(jint*)tpx); }
