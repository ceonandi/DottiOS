package com.ceonandi.dottios;

final class BuildNumber {
    static long of(android.content.Context c) { try { return c.getPackageManager().getPackageInfo(c.getPackageName(), 0).getLongVersionCode(); } catch (Exception e) { return 0; } }
}
