package com.ceonandi.dottios;

import android.os.Environment;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

/** One copy a day of what DottiOS keeps itself, in DottiOS/Backups on the phone. The newest seven stay. */
final class Backups {
    static File dir() { return new File(Environment.getExternalStorageDirectory(), "DottiOS/Backups"); }
    static File[] list() { final File[] l = dir().listFiles((d, n) -> n.startsWith("DottiOS-") && n.endsWith(".zip")); if (l == null) return new File[0]; Arrays.sort(l, (a, b) -> b.getName().compareTo(a.getName())); return l; }
    static void daily() { if (App.prefs().getBoolean("autoback", true) && Environment.isExternalStorageManager() && System.currentTimeMillis() - App.prefs().getLong("backed", 0) > 86400000L) make(false); }
    static void make(boolean tell) {
        Core.post(() -> { Core.flush(); App.run(App.bg, () -> {
            dir().mkdirs();
            final File to = new File(dir(), "DottiOS-" + new SimpleDateFormat("yyyy-MM-dd-HHmm", Locale.ROOT).format(new Date()) + ".zip"), part = new File(to.getPath() + ".part");
            try (ZipOutputStream z = new ZipOutputStream(new FileOutputStream(part))) { final File[] l = App.it.getFilesDir().listFiles((d, n) -> n.matches("slot\\d\\.dat")); if (l == null || l.length == 0) return; for (File f : l) { z.putNextEntry(new ZipEntry(f.getName())); try (InputStream i = new FileInputStream(f)) { final byte[] b = new byte[65536]; int k; while ((k = i.read(b)) > 0) z.write(b, 0, k); } z.closeEntry(); } }
            part.renameTo(to); App.prefs().edit().putLong("backed", System.currentTimeMillis()).apply();
            final File[] all = list(); for (int i = 7; i < all.length; i++) all[i].delete();
            if (tell) Pages.fresh(7);
        }); });
    }
    /** everything in the copy is checked before anything is replaced. DottiOS starts again afterwards */
    static void restore(Host h, String name) {
        App.run(App.bg, () -> {
            final File f = new File(dir(), new File(name).getName()), t = new File(App.it.getCacheDir(), "restore"); t.mkdirs(); final File[] old = t.listFiles(); if (old != null) for (File o : old) o.delete();
            int n = 0;
            try (ZipInputStream z = new ZipInputStream(new FileInputStream(f))) { ZipEntry e; while ((e = z.getNextEntry()) != null) { if (!e.getName().matches("slot\\d\\.dat")) continue; try (FileOutputStream o = new FileOutputStream(new File(t, e.getName()))) { final byte[] b = new byte[65536]; int k; while ((k = z.read(b)) > 0) o.write(b, 0, k); } n++; } }
            if (n == 0 || new File(t, "slot0.dat").length() < 1000) { Core.tell(21, "7\tThat backup is damaged. Nothing was changed"); return; }
            Core.post(() -> { for (File x : t.listFiles()) { final File to = new File(App.it.getFilesDir(), x.getName()); to.delete(); x.renameTo(to); } final android.content.Intent i = new android.content.Intent(App.it, Host.class).addFlags(android.content.Intent.FLAG_ACTIVITY_NEW_TASK | android.content.Intent.FLAG_ACTIVITY_CLEAR_TASK); App.it.startActivity(i); Runtime.getRuntime().exit(0); });
        });
    }
}
