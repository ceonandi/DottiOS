package com.ceonandi.dottios;

import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.pm.LauncherActivityInfo;
import android.content.pm.LauncherApps;
import android.content.pm.ResolveInfo;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.drawable.AdaptiveIconDrawable;
import android.graphics.drawable.Drawable;
import android.net.Uri;
import android.os.Process;
import android.os.UserHandle;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

/** The Android apps on this phone, for DottiOS's home screen, library and search. */
final class Apps {
    private static final int SIZE = 96;
    /** DottiOS's number of an app, and the app */
    static final Map<Integer, String> keys = new ConcurrentHashMap<>();
    private static final Map<String, LauncherActivityInfo> infos = new ConcurrentHashMap<>();
    private static boolean on;

    static LauncherApps la() { return App.it.getSystemService(LauncherApps.class); }

    static void start() {
        list(null);
        if (on) return;
        on = true;
        la().registerCallback(new LauncherApps.Callback() {
            @Override public void onPackageRemoved(String p, UserHandle u) { list(null); }
            @Override public void onPackageAdded(String p, UserHandle u) { list(p); }
            @Override public void onPackageChanged(String p, UserHandle u) { list(p); }
            @Override public void onPackagesAvailable(String[] p, UserHandle u, boolean r) { list(null); }
            @Override public void onPackagesUnavailable(String[] p, UserHandle u, boolean r) { list(null); }
        }, App.main);
    }

    /** a star in front of the name asks for a fresh icon */
    static void list(String changed) {
        App.run(App.bg, () -> {
            final StringBuilder s = new StringBuilder();
            infos.clear();
            for (LauncherActivityInfo i : la().getActivityList(null, Process.myUserHandle())) {
                final String p = i.getComponentName().getPackageName();
                if (p.equals(App.it.getPackageName())) continue;
                final String k = i.getComponentName().flattenToShortString();
                infos.put(k, i);
                s.append(p.equals(changed) ? "*" : "").append(k).append('\t').append(Math.max(0, i.getApplicationInfo().category)).append('\t').append(P.clean(i.getLabel().toString())).append('\n');
            }
            Core.tell(2, s.toString());
            stats();
        });
    }

    static void icon(int n, String key) {
        keys.put(n, key);
        App.run(App.bg, () -> {
            final LauncherActivityInfo i = infos.get(key);
            if (i == null) return;
            final int[] p = draw(i.getIcon(480));
            Core.post(() -> Core.icon(n, p));
        });
    }
    static void again() { for (Map.Entry<Integer, String> e : keys.entrySet()) icon(e.getKey(), e.getValue()); }

    /** the whole square is filled, because DottiOS cuts its own shape out of it */
    static int[] draw(Drawable d) {
        final Bitmap b = Bitmap.createBitmap(SIZE, SIZE, Bitmap.Config.ARGB_8888);
        final Canvas c = new Canvas(b);
        if (d instanceof AdaptiveIconDrawable) {
            final AdaptiveIconDrawable a = (AdaptiveIconDrawable) d;
            c.drawColor(0xffffffff);
            // the layers are 108 units with 72 in sight. A little more is shown, since a circle hides the corners
            final int o = -Math.round(SIZE * .22f), e = SIZE - o;
            for (Drawable l : new Drawable[]{a.getBackground(), a.getForeground()}) if (l != null) { l.setBounds(o, o, e, e); l.draw(c); }
        } else {
            c.drawColor(0xfff2f3f2);
            final int o = Math.round(SIZE * .17f);
            d.setBounds(o, o, SIZE - o, SIZE - o);
            d.draw(c);
        }
        final int[] p = new int[SIZE * SIZE];
        b.getPixels(p, 0, SIZE, 0, 0, SIZE, SIZE);
        return p;
    }

    static void open(int n) { open(n, null, null); }
    /** the app grows out of its icon */
    static void open(int n, android.graphics.Rect r, android.view.View v) {
        final String k = keys.get(n);
        if (k == null) return;
        try { la().startMainActivity(ComponentName.unflattenFromString(k), Process.myUserHandle(), r, r == null || v == null ? null : android.app.ActivityOptions.makeScaleUpAnimation(v, r.left, r.top, r.width(), r.height()).toBundle()); } catch (Exception e) { Core.post(() -> Core.say(6, 0)); }
    }
    static String pkg(int n) { final String k = keys.get(n); return k == null ? null : ComponentName.unflattenFromString(k).getPackageName(); }
    static void info(int n) { final String k = keys.get(n); if (k != null) try { la().startAppDetailsActivity(ComponentName.unflattenFromString(k), Process.myUserHandle(), null, null); } catch (Exception ignored) { } }
    static void remove(Host h, int n) { final String p = pkg(n); if (p != null) h.go(new Intent(Intent.ACTION_DELETE, Uri.parse("package:" + p)), true); }

    /** the hash DottiOS uses for an app */
    static String hash(String key) { int h = 0x811c9dc5; for (byte b : Core.b(key)) h = (h ^ (b & 255)) * 16777619; return Integer.toHexString(h | 1); }
    static String keyOf(String pkg) { for (String k : infos.keySet()) if (k.startsWith(pkg + "/")) return k; return null; }

    /* ---------- the browser the person chose ---------- */
    static String browser() {
        final ResolveInfo r = App.it.getPackageManager().resolveActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("https://example.com")).addCategory(Intent.CATEGORY_BROWSABLE), android.content.pm.PackageManager.MATCH_DEFAULT_ONLY);
        return r == null || r.activityInfo == null || r.activityInfo.packageName.equals("android") ? null : r.activityInfo.packageName;
    }
    /** searches with the browser's own search engine where the browser offers that */
    static void search(Host h, String q) {
        final String b = browser();
        if (b != null) {
            final Intent i = new Intent(Intent.ACTION_WEB_SEARCH).setPackage(b).putExtra(android.app.SearchManager.QUERY, q);
            if (i.resolveActivity(App.it.getPackageManager()) != null) try { h.startActivity(i); return; } catch (Exception ignored) { }
        }
        h.go(new Intent(Intent.ACTION_VIEW, Uri.parse("https://www.google.com/search?q=" + Uri.encode(q))), true);
    }

    /* ---------- what the panel at the top shows ---------- */
    static void stats() {
        final Context c = App.it;
        int wifi = 0, data = 0;
        final android.net.ConnectivityManager m = c.getSystemService(android.net.ConnectivityManager.class);
        final android.net.NetworkCapabilities n = m.getNetworkCapabilities(m.getActiveNetwork());
        if (n != null) { if (n.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI)) wifi = 1; if (n.hasTransport(android.net.NetworkCapabilities.TRANSPORT_CELLULAR)) data = 1; }
        try { if (c.getSystemService(android.net.wifi.WifiManager.class).isWifiEnabled()) wifi = 1; } catch (Exception ignored) { }
        final android.bluetooth.BluetoothManager bm = c.getSystemService(android.bluetooth.BluetoothManager.class);
        final int bt = android.provider.Settings.Global.getInt(c.getContentResolver(), "bluetooth_on", 0) != 0 && bm != null ? 1 : 0;
        final android.media.AudioManager a = c.getSystemService(android.media.AudioManager.class);
        final int vol = Math.round(a.getStreamVolume(android.media.AudioManager.STREAM_MUSIC) * 100f / Math.max(1, a.getStreamMaxVolume(android.media.AudioManager.STREAM_MUSIC)));
        final int save = c.getSystemService(android.os.PowerManager.class).isPowerSaveMode() ? 1 : 0;
        final int dnd = c.getSystemService(android.app.NotificationManager.class).getCurrentInterruptionFilter() > 1 ? 1 : 0;
        final String b = browser(), k = b == null ? null : keyOf(b);
        Core.tell(4, wifi + "\t" + bt + "\t" + data + "\t" + vol + "\t" + save + "\t" + dnd + "\t" + (Notes.allowed() ? 1 : 0) + "\t" + (App.has("android.permission.READ_CALENDAR") ? 1 : 0) + "\t" + (App.has("android.permission.READ_CONTACTS") ? 1 : 0) + "\t" + light() + "\t" + Texts.unread() + "\t0\t" + (k == null ? "0" : hash(k)));
    }

    /* ---------- the light of the screen ---------- */
    private static volatile int own = -1, before = -1;                                     // what was set for DottiOS alone, and what the phone's own value was then
    private static int phone() { return android.provider.Settings.System.getInt(App.it.getContentResolver(), android.provider.Settings.System.SCREEN_BRIGHTNESS, 128); }
    private static boolean everywhere() { return android.provider.Settings.System.canWrite(App.it); }
    /** percent the way an eye sees it, and 1000 more when DottiOS may set it for the whole phone */
    private static int light() { final int p = own >= 0 ? own : (int) Math.round(Math.sqrt(Math.min(1, phone() / 255.0)) * 100); return p + (everywhere() ? 1000 : 0); }
    static void light(Host h, int p, boolean end) {
        final boolean all = everywhere(); final float v = Math.max(.01f, p * p / 10000f);
        final android.view.WindowManager.LayoutParams a = h.getWindow().getAttributes();
        if (all && end) { own = -1; try { android.provider.Settings.System.putInt(App.it.getContentResolver(), android.provider.Settings.System.SCREEN_BRIGHTNESS, Math.max(1, Math.round(v * 255))); } catch (Exception ignored) { } a.screenBrightness = -1; }
        else { own = p; before = phone(); a.screenBrightness = v; }
        h.getWindow().setAttributes(a);
    }
    /** somebody changed the phone's own brightness meanwhile: that counts again */
    static void dawn(Host h) { if (own < 0 || phone() == before) return; own = -1; final android.view.WindowManager.LayoutParams a = h.getWindow().getAttributes(); a.screenBrightness = -1; h.getWindow().setAttributes(a); }
    static void volume(int p) { final android.media.AudioManager a = App.it.getSystemService(android.media.AudioManager.class); final int m = a.getStreamMaxVolume(android.media.AudioManager.STREAM_MUSIC), v = Math.round(p * m / 100f); if (v != a.getStreamVolume(android.media.AudioManager.STREAM_MUSIC)) try { a.setStreamVolume(android.media.AudioManager.STREAM_MUSIC, v, 0); } catch (SecurityException ignored) { } }
    /** the switches Android lets an app flip are flipped here, the others open Android's own panel */
    static void flip(Host h, int k, int on) {
        final android.app.NotificationManager nm = h.getSystemService(android.app.NotificationManager.class);
        switch (k) {
            case 0: h.go(new Intent(android.provider.Settings.Panel.ACTION_WIFI), true); break;
            case 1: h.go(new Intent(android.provider.Settings.ACTION_BLUETOOTH_SETTINGS), true); break;
            case 2: h.go(new Intent(android.provider.Settings.Panel.ACTION_INTERNET_CONNECTIVITY), true); break;
            case 3: h.go(new Intent(android.provider.Settings.Panel.ACTION_VOLUME), true); break;
            case 4: h.go(new Intent(android.provider.Settings.ACTION_BATTERY_SAVER_SETTINGS), true); break;
            default:
                if (!nm.isNotificationPolicyAccessGranted()) { h.go(new Intent(android.provider.Settings.ACTION_NOTIFICATION_POLICY_ACCESS_SETTINGS), true); return; }
                nm.setInterruptionFilter(on != 0 ? android.app.NotificationManager.INTERRUPTION_FILTER_ALL : android.app.NotificationManager.INTERRUPTION_FILTER_PRIORITY);
                App.main.postDelayed(() -> App.run(App.bg, Apps::stats), 400);
        }
    }
}
