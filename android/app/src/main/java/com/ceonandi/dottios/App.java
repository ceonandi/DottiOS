package com.ceonandi.dottios;

import android.app.Application;
import android.content.Context;
import android.content.SharedPreferences;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Things every part of the app needs, also when no screen is open. */
public final class App extends Application {
    static App it;
    static final ExecutorService bg = Executors.newSingleThreadExecutor(), net = Executors.newFixedThreadPool(2);
    static final android.os.Handler main = new android.os.Handler(android.os.Looper.getMainLooper());

    @Override public void onCreate() { super.onCreate(); it = this; Reports.watch(); }

    /** settings of the Android half. Alarms have their own, which can be read before the first unlock */
    static SharedPreferences prefs() { return it.getSharedPreferences("phone", MODE_PRIVATE); }
    static boolean has(String p) { return it.checkSelfPermission(p) == android.content.pm.PackageManager.PERMISSION_GRANTED; }
    static void run(ExecutorService e, Work w) { e.execute(() -> { try { w.run(); } catch (Throwable x) { android.util.Log.w("DottiOS", "work", x); } }); }
    interface Work { void run() throws Exception; }

    static void channel(Context c, String id, String name, int level) {
        final android.app.NotificationManager n = c.getSystemService(android.app.NotificationManager.class);
        final android.app.NotificationChannel h = new android.app.NotificationChannel(id, name, level);
        if (id.equals("alarm") || id.equals("call")) h.setSound(null, null);
        n.createNotificationChannel(h);
    }
}
