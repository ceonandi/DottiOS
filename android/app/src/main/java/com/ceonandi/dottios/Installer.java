package com.ceonandi.dottios;

import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.pm.PackageInstaller;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Arrays;
import java.util.HashSet;
import org.json.JSONArray;
import org.json.JSONObject;

/** Installs app files after checking them. Android itself always asks the person first. */
public final class Installer extends BroadcastReceiver {
    static volatile String state = "";
    private static int app = 7;
    private static void say(int page, String s) { app = page; state = s; Pages.fresh(page); }

    static boolean may(Host h) { if (App.it.getPackageManager().canRequestPackageInstalls()) return true; h.go(new Intent(android.provider.Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, android.net.Uri.parse("package:" + App.it.getPackageName())), true); return false; }
    private static HashSet<Signature> keys(PackageInfo p) { final HashSet<Signature> s = new HashSet<>(); if (p != null && p.signingInfo != null) s.addAll(Arrays.asList(p.signingInfo.hasMultipleSigners() ? p.signingInfo.getApkContentsSigners() : p.signingInfo.getSigningCertificateHistory())); return s; }

    /** the newest release on GitHub: number, address, or null when it cannot be reached */
    static String[] newest() throws Exception {
        final JSONObject r = new JSONObject(Web.text("https://api.github.com/repos/ceonandi/DottiOS/releases/latest"));
        final JSONArray a = r.getJSONArray("assets");
        for (int i = 0; i < a.length(); i++) if (a.getJSONObject(i).getString("name").equals("DottiOS.apk")) { final String t = r.getString("tag_name"); return new String[]{t.substring(t.lastIndexOf('.') + 1), a.getJSONObject(i).getString("browser_download_url"), t}; }
        return null;
    }
    static void check(boolean tell) {
        App.run(App.net, () -> {
            try {
                final String[] n = newest(); final boolean is = n != null && Integer.parseInt(n[0]) > BuildNumber.of(App.it);
                App.prefs().edit().putLong("looked", System.currentTimeMillis()).putString("newest", is ? n[0] : "").putString("newurl", is ? n[1] : "").apply();
                state = is ? "" : tell ? "You have the newest version" : "";
                if (is && !tell) Core.tell(21, "7\tA new DottiOS version is ready");
            } catch (Exception e) { if (tell) state = "Could not reach the download page"; }
            if (tell) Pages.fresh(7);
        });
    }
    static void daily() { if (System.currentTimeMillis() - App.prefs().getLong("looked", 0) > 86400000L && App.prefs().getBoolean("autocheck", true)) check(false); }

    /** pkg: what the file has to be */
    static void get(int page, String url, String pkg) {
        App.run(App.net, () -> {
            final File f = new File(App.it.getCacheDir(), "install.apk");
            try {
                say(page, "Downloading");
                Web.file(url, f, p -> say(page, T.f("Downloading %", p + "%")));
                final PackageManager m = App.it.getPackageManager();
                final PackageInfo n = m.getPackageArchiveInfo(f.getPath(), PackageManager.GET_SIGNING_CERTIFICATES);
                if (n == null || !n.packageName.equals(pkg)) { say(page, "That file is not the right app, so it was not installed"); return; }
                PackageInfo old = null; try { old = m.getPackageInfo(pkg, PackageManager.GET_SIGNING_CERTIFICATES); } catch (PackageManager.NameNotFoundException ignored) { }
                if (old != null) { final HashSet<Signature> a = keys(old); a.retainAll(keys(n)); if (a.isEmpty()) { say(page, "This file is signed by someone else, so it was not installed"); return; } }
                say(page, "Android asks you now");
                final PackageInstaller i = m.getPackageInstaller(); final PackageInstaller.SessionParams q = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL); q.setAppPackageName(pkg); q.setSize(f.length());
                final int id = i.createSession(q);
                try (PackageInstaller.Session s = i.openSession(id)) {
                    try (InputStream in = new FileInputStream(f); OutputStream o = s.openWrite("app", 0, f.length())) { final byte[] b = new byte[65536]; int k; while ((k = in.read(b)) > 0) o.write(b, 0, k); s.fsync(o); }
                    s.commit(PendingIntent.getBroadcast(App.it, id, new Intent(App.it, Installer.class), PendingIntent.FLAG_MUTABLE | PendingIntent.FLAG_UPDATE_CURRENT).getIntentSender());
                }
            } catch (Exception e) { android.util.Log.w("DottiOS", "install", e); say(page, "The download did not work. Try again"); }
            finally { f.delete(); }
        });
    }
    @Override public void onReceive(Context c, Intent i) {
        final int s = i.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        if (s == PackageInstaller.STATUS_PENDING_USER_ACTION) { final Intent ask = i.getParcelableExtra(Intent.EXTRA_INTENT); if (ask != null && Host.it != null) Host.it.go(ask, true); return; }
        say(app, s == PackageInstaller.STATUS_SUCCESS ? "Installed" : s == PackageInstaller.STATUS_FAILURE_ABORTED ? "Cancelled" : T.t("Android did not install it") + ": " + P.clean(i.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE)));
    }
}
