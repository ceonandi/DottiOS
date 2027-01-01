package com.ceonandi.dottios;

import android.os.Environment;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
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
            try (ZipOutputStream z = new ZipOutputStream(new FileOutputStream(part))) { final File[] l = App.it.getFilesDir().listFiles((d, n) -> n.matches("slot\\d\\.dat")); if (l == null || l.length == 0) throw new java.io.IOException("nothing saved yet"); for (File f : l) { byte[] b = java.nio.file.Files.readAllBytes(f.toPath()); if (f.getName().equals("slot0.dat")) { b = Core.clean(b); if (b == null) throw new java.io.IOException("settings"); } z.putNextEntry(new ZipEntry(f.getName())); z.write(b); z.closeEntry(); } z.putNextEntry(new ZipEntry("phone.txt")); z.write(Core.b(prefs())); z.closeEntry(); }
            catch (Exception e) { part.delete(); if (tell) Core.tell(21, "7\tThe backup could not be written"); return; }
            if (!part.renameTo(to)) { part.delete(); return; }
            App.prefs().edit().putLong("backed", System.currentTimeMillis()).apply();
            final File[] all = list(); for (int i = 7; i < all.length; i++) all[i].delete();
            if (tell) Pages.fresh(7);
        }); });
    }
    /** choices made in "This phone". Things about this one installation (what was asked, when it was looked for) stay out */
    private static final String SKIP = "asked\\d+|pinboot|newest|newurl|backed|looked|scrubbed|exit";
    private static String prefs() { final StringBuilder s = new StringBuilder(); for (java.util.Map.Entry<String, ?> e : App.prefs().getAll().entrySet()) { final Object v = e.getValue(); if (e.getKey().matches(SKIP) || !(v instanceof Boolean || v instanceof Integer || v instanceof Long || v instanceof String)) continue; s.append(v instanceof Boolean ? 'b' : v instanceof Integer ? 'i' : v instanceof Long ? 'l' : 's').append('\t').append(e.getKey()).append('\t').append(String.valueOf(v).replace('\n', ' ')).append('\n'); } return s.toString(); }
    private static void prefs(String t) { final android.content.SharedPreferences.Editor e = App.prefs().edit(); for (String l : t.split("\n")) { final String[] f = l.split("\t", 3); if (f.length < 3 || f[1].matches(SKIP)) continue; try { if (f[0].equals("b")) e.putBoolean(f[1], f[2].equals("true")); else if (f[0].equals("i")) e.putInt(f[1], Integer.parseInt(f[2])); else if (f[0].equals("l")) e.putLong(f[1], Long.parseLong(f[2])); else e.putString(f[1], f[2]); } catch (NumberFormatException ignored) { } } e.commit(); }

    /** backups made by 0.5 and 0.6 still held the PIN as a number: it is taken out of them once */
    static void scrub() {
        if (App.prefs().getBoolean("scrubbed", false) || !Environment.isExternalStorageManager()) return;
        App.run(App.bg, () -> {
            boolean all = true;
            for (File f : list()) { final File part = new File(f.getPath() + ".part");
                try (ZipInputStream z = new ZipInputStream(new FileInputStream(f)); ZipOutputStream o = new ZipOutputStream(new FileOutputStream(part))) { ZipEntry e; while ((e = z.getNextEntry()) != null) { byte[] b = z.readAllBytes(); if (e.getName().equals("slot0.dat")) { b = Core.clean(b); if (b == null) throw new java.io.IOException("settings"); } o.putNextEntry(new ZipEntry(e.getName())); o.write(b); o.closeEntry(); } }
                catch (Exception e) { part.delete(); all = false; continue; }
                final long t = f.lastModified(); if (part.renameTo(f)) f.setLastModified(t); else { part.delete(); all = false; } }
            if (all) App.prefs().edit().putBoolean("scrubbed", true).apply();
        });
    }

    /** the whole copy is read and checked first. Only then the old data steps aside, and it comes back if anything goes wrong. DottiOS starts again afterwards */
    static void restore(Host h, String name) {
        App.run(App.bg, () -> {
            final File f = new File(dir(), new File(name).getName()), home = App.it.getFilesDir(); final java.util.Map<String, byte[]> in = new java.util.HashMap<>(); String phone = null;
            try (ZipInputStream z = new ZipInputStream(new FileInputStream(f))) { ZipEntry e; while ((e = z.getNextEntry()) != null) { if (e.getName().matches("slot[01]\\.dat")) in.put(e.getName(), z.readAllBytes()); else if (e.getName().equals("phone.txt")) phone = Core.s(z.readAllBytes()); } } catch (Exception e) { in.clear(); }
            final byte[] a = in.get("slot0.dat"), d = in.get("slot1.dat"); final String ph = phone;
            Core.post(() -> {
                Core.flush();
                final byte[] s = a == null ? null : Core.checked(a, d);                        // null when it is not a whole DottiOS backup. Your PIN of today stays
                if (s == null) { Core.tell(21, "7\tThat backup is damaged. Nothing was changed"); return; }
                in.put("slot0.dat", s); final java.util.List<File> done = new java.util.ArrayList<>(); boolean ok = true;
                try {
                    for (java.util.Map.Entry<String, byte[]> e : in.entrySet()) { try (FileOutputStream o = new FileOutputStream(new File(home, e.getKey() + ".in"))) { o.write(e.getValue()); o.getFD().sync(); } }
                    for (String k : in.keySet()) { final File now = new File(home, k), old = new File(home, k + ".old"); old.delete(); if (now.exists() && !now.renameTo(old)) throw new java.io.IOException(k); done.add(now); if (!new File(home, k + ".in").renameTo(now)) throw new java.io.IOException(k); }
                } catch (Exception e) { ok = false; android.util.Log.w("DottiOS", "restore", e); for (File now : done) { final File old = new File(now.getPath() + ".old"); if (old.exists()) { now.delete(); old.renameTo(now); } } }
                for (String k : in.keySet()) { new File(home, k + ".in").delete(); if (ok) new File(home, k + ".old").delete(); }
                if (!ok) { Core.tell(21, "7\tThe backup could not be put back. Nothing was changed"); return; }
                if (ph != null) prefs(ph);
                final android.content.Intent i = new android.content.Intent(App.it, Host.class).addFlags(android.content.Intent.FLAG_ACTIVITY_NEW_TASK | android.content.Intent.FLAG_ACTIVITY_CLEAR_TASK); App.it.startActivity(i); Runtime.getRuntime().exit(0);
            });
        });
    }
}
