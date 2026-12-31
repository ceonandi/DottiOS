package com.ceonandi.dottios;

import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.os.Build;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

/** Writes down why DottiOS stopped, on this phone only. Nothing is sent unless the person shares it. */
final class Reports {
    static File file() { return new File(App.it.getFilesDir(), "report.txt"); }
    static void watch() {
        final Thread.UncaughtExceptionHandler d = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((t, e) -> { try { write("DottiOS stopped\n" + android.util.Log.getStackTraceString(e)); } catch (Exception ignored) { } if (d != null) d.uncaughtException(t, e); });
        App.run(App.bg, () -> {
            final java.util.List<ApplicationExitInfo> l = App.it.getSystemService(ActivityManager.class).getHistoricalProcessExitReasons(null, 0, 3);
            for (ApplicationExitInfo i : l) {
                final int r = i.getReason();
                if (i.getTimestamp() <= App.prefs().getLong("exit", 0) || r != ApplicationExitInfo.REASON_CRASH_NATIVE && r != ApplicationExitInfo.REASON_ANR) continue;
                App.prefs().edit().putLong("exit", i.getTimestamp()).apply();
                String s = (r == ApplicationExitInfo.REASON_ANR ? "DottiOS did not answer\n" : "DottiOS stopped in its own code\n") + i.getDescription() + "\n";
                try (InputStream in = i.getTraceInputStream()) { if (in != null) { final byte[] b = in.readNBytes(60000); s += r == ApplicationExitInfo.REASON_ANR ? new String(b, StandardCharsets.UTF_8) : new String(b, StandardCharsets.ISO_8859_1).replaceAll("[^\\x20-\\x7e\\n]+", "\n"); } }
                write(s); Core.tell(21, "7\tDottiOS stopped last time. See This phone"); break;
            }
        });
    }
    private static void write(String s) throws Exception { try (FileOutputStream o = new FileOutputStream(file())) { o.write(("DottiOS build " + BuildNumber.of(App.it) + ", Android " + Build.VERSION.RELEASE + ", " + Build.MANUFACTURER + " " + Build.MODEL + ", " + new java.util.Date() + "\n\n" + s).getBytes(StandardCharsets.UTF_8)); } }
}
