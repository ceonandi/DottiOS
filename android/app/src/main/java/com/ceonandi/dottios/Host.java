package com.ceonandi.dottios;

import android.Manifest;
import android.app.Activity;
import android.app.role.RoleManager;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.database.ContentObserver;
import android.graphics.Bitmap;
import android.graphics.ImageDecoder;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraManager;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRecord;
import android.media.MediaRecorder;
import android.media.MediaScannerConnection;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.storage.StorageManager;
import android.os.storage.StorageVolume;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.provider.Settings;
import android.util.Log;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.TextureView;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.webkit.WebView;
import android.widget.FrameLayout;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.nio.channels.FileChannel;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.LinkedBlockingDeque;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;

/** The one screen of the app: a surface that DottiOS draws on, with a video layer below it. */
public final class Host extends Activity {
    static Host it;
    private static final int MIC = 1, EXPORT = 2, IMPORT = 4, VIB = 8, TORCH = 256, SHARE = 2048, WEB = 32768, MEDIA = 131072, PHONE = 262144, LOCKED = 524288, PART = 1048576;
    static final int ASK_MEDIA = 1, ASK_MIC = 2, PICK = 3, HOME = 4, WIDGET = 5, WIDGET2 = 6, VOICE = 7, ASK = 20;
    private Cam cam; private Widgets widgets; private Keys keys; private Reader reader;
    private final Handler main = new Handler(Looper.getMainLooper());
    final ExecutorService work = Executors.newSingleThreadExecutor(), scan = Executors.newSingleThreadExecutor();
    /** the newest request first, because that is what is on the screen now */
    private final ThreadPoolExecutor pics = new ThreadPoolExecutor(3, 3, 5, TimeUnit.SECONDS, new LinkedBlockingDeque<Runnable>() { @Override public boolean offer(Runnable r) { return offerFirst(r); } });
    private TextureView view, movie;
    private FrameLayout box;
    private WebView page;
    private int bw, bh, finger = -1, pickKind;
    private boolean askMedia, seen4;
    private String torch;

    String files() { return getFilesDir().getPath(); }
    String cache() { final File f = new File(getCacheDir(), "out"); f.mkdirs(); return f.getPath(); }
    AudioManager audio() { return (AudioManager) getSystemService(AUDIO_SERVICE); }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        final Host old = it;
        it = this;
        if (old != null && old != this) old.finish();                 // as the home screen Android starts a second copy: only the newest one counts
        if (Core.running() && getIntent() != null && getIntent().hasCategory(Intent.CATEGORY_HOME)) Core.post(() -> Core.button(6));
        Pictures.cache = new File(getCacheDir(), "small");
        Pictures.cache.mkdirs();
        work.execute(() -> { Pictures.tidy(); final File[] l = new File(cache()).listFiles(); if (l != null) for (File f : l) f.delete(); });
        getWindow().setDecorFitsSystemWindows(false);
        getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        box = new FrameLayout(this);
        box.setBackgroundColor(0xff000000);
        movie = new TextureView(this);
        movie.setVisibility(View.INVISIBLE);
        movie.setSurfaceTextureListener(new TextureView.SurfaceTextureListener() {
            Surface s;
            @Override public void onSurfaceTextureAvailable(SurfaceTexture t, int w, int h) { s = new Surface(t); if (it == Host.this) Media.surface(s); fit(); }
            @Override public void onSurfaceTextureSizeChanged(SurfaceTexture t, int w, int h) { fit(); }
            @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture t) { if (it == Host.this || it == null) Media.surface(null); s.release(); return true; }
            @Override public void onSurfaceTextureUpdated(SurfaceTexture t) { }
        });
        Media.sized = this::fit;
        view = new TextureView(this);
        view.setOpaque(false);
        view.setSurfaceTextureListener(new TextureView.SurfaceTextureListener() {
            Surface s;
            @Override public void onSurfaceTextureAvailable(SurfaceTexture t, int w, int h) {
                size(w, h);
                t.setDefaultBufferSize(bw, bh);
                final Surface n = s = new Surface(t);
                Core.begin(Host.this, bw, bh, caps());
                final int x = bw, y = bh;
                Core.post(() -> { front = n; Core.resize(x, y); Core.surface(n); });
            }
            @Override public void onSurfaceTextureSizeChanged(SurfaceTexture t, int w, int h) { size(w, h); t.setDefaultBufferSize(bw, bh); final int x = bw, y = bh; Core.post(() -> { Core.resize(x, y); Core.touch(2, 0, 0); }); }
            @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture t) { final Surface o = s; Core.post(() -> { if (front == o) { front = null; Core.surface(null); } o.release(); t.release(); }); return false; }
            @Override public void onSurfaceTextureUpdated(SurfaceTexture t) { }
        });
        final FrameLayout.LayoutParams all = new FrameLayout.LayoutParams(-1, -1);
        box.addView(movie, new FrameLayout.LayoutParams(-1, -1));
        box.addView(view, all);
        view.setOnTouchListener((v, e) -> touched(e));
        widgets = new Widgets(this, box);
        keys = new Keys(this, box);
        reader = new Reader(view);
        setContentView(box);
        incoming(getIntent());
        App.main.postDelayed(() -> { Installer.daily(); Backups.scrub(); Backups.daily(); }, 8000);
        try { final CameraManager c = (CameraManager) getSystemService(CAMERA_SERVICE); for (String id : c.getCameraIdList()) if (Boolean.TRUE.equals(c.getCameraCharacteristics(id).get(CameraCharacteristics.FLASH_INFO_AVAILABLE))) { torch = id; break; } } catch (Exception ignored) { }
        registerReceiver(power, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
        registerReceiver(dark, new IntentFilter(Intent.ACTION_SCREEN_OFF));
        try { ((CameraManager) getSystemService(CAMERA_SERVICE)).registerTorchCallback(lamp, main); } catch (Exception ignored) { }
        getContentResolver().registerContentObserver(MediaStore.Files.getContentUri("external"), true, watch);
        try { ((StorageManager) getSystemService(STORAGE_SERVICE)).registerStorageVolumeCallback(getMainExecutor(), disks); } catch (Exception ignored) { }
    }

    @Override protected void onDestroy() {
        unregisterReceiver(power); unregisterReceiver(dark);
        try { ((CameraManager) getSystemService(CAMERA_SERVICE)).unregisterTorchCallback(lamp); } catch (Exception ignored) { }
        getContentResolver().unregisterContentObserver(watch);
        try { ((StorageManager) getSystemService(STORAGE_SERVICE)).unregisterStorageVolumeCallback(disks); } catch (Exception ignored) { }
        if (it == this) { Media.close(); it = null; }
        work.shutdown(); scan.shutdown(); pics.shutdown();
        super.onDestroy();
    }

    private void size(int w, int h) { bw = Math.min(720, w) & ~1; bh = (int) ((long) h * bw / w) & ~1; if (bw * bh > 720 * 1700) { bh = 1700; bw = (int) ((long) w * bh / h) & ~1; if (bw * bh > 720 * 1700) bw = 720 * 1700 / bh & ~1; } }

    /** Android's Home button, when DottiOS is the home screen */
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); if (i.hasCategory(Intent.CATEGORY_HOME)) Core.post(() -> Core.button(6)); else { setIntent(i); incoming(i); } }

    private final CameraManager.TorchCallback lamp = new CameraManager.TorchCallback() { @Override public void onTorchModeChanged(String id, boolean on) { if (id.equals(torch)) Core.tell(24, on ? "1" : "0"); } };
    private boolean secure() { return getSystemService(android.app.KeyguardManager.class).isDeviceSecure(); }
    /** never two lock screens in a row. When Android has its own PIN or pattern, that one is enough; when it has none, DottiOS's lock screen is the only one and stands in front right away */
    private void locks() { final boolean s = secure(); setShowWhenLocked(!s); Core.tell(25, s ? "1" : "0"); if (!s) { final android.app.KeyguardManager k = getSystemService(android.app.KeyguardManager.class); if (k.isKeyguardLocked()) k.requestDismissKeyguard(this, null); } }
    private final BroadcastReceiver dark = new BroadcastReceiver() { @Override public void onReceive(Context c, Intent i) {
        if (secure() || Calls.now() != null) return;
        Core.tell(26, "");
        final RoleManager r = (RoleManager) getSystemService(ROLE_SERVICE);
        if (!Core.visible && Ring.on == null && r != null && r.isRoleHeld(RoleManager.ROLE_HOME)) try { startActivity(new Intent(Host.this, Host.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_REORDER_TO_FRONT)); } catch (Exception ignored) { }
    } };

    @Override protected void onStart() {
        super.onStart(); locks(); Apps.dawn(this); Calls.bar(true); Core.visible = true; Finger.front(true); Core.post(() -> { }); widgets.listen(true);
        Apps.start(); Notes.again(); Dates.send(); Texts.watch(); Ring.report(this); Core.tell(17, "");
        if (camPaused) { camPaused = false; op(260, 0, camMode, ""); }
    }
    private boolean camPaused; private int camMode;
    /** a number to dial, from another app */
    private void incoming(Intent i) { if (i != null && i.getData() != null && "tel".equals(i.getData().getScheme())) { final String n = i.getData().getSchemeSpecificPart(); App.main.postDelayed(() -> Pages.dial(n), 700); } else if (i != null && Intent.ACTION_DIAL.equals(i.getAction())) App.main.postDelayed(() -> Pages.dial(""), 700); }
    @Override protected void onStop() { if (it == this) { Core.visible = false; Finger.front(false); Media.hidden(this); Core.post(() -> { }); } mic(false); widgets.listen(false); if (cam != null) { camPaused = true; cam.close(); cam = null; } super.onStop(); }
    @Override protected void onResume() {
        super.onResume();
        bars();
        if (askMedia) { askMedia = false; if (!allFiles()) requestPermissions(Build.VERSION.SDK_INT >= 33 ? new String[]{Manifest.permission.READ_MEDIA_IMAGES, Manifest.permission.READ_MEDIA_VIDEO, Manifest.permission.READ_MEDIA_AUDIO} : new String[]{Manifest.permission.READ_EXTERNAL_STORAGE}, ASK_MEDIA); }
        access(); App.run(App.bg, Apps::stats);
    }
    @Override public void onWindowFocusChanged(boolean on) { super.onWindowFocusChanged(on); if (on) bars(); }
    private void bars() { final WindowInsetsController c = getWindow().getInsetsController(); if (c != null) { c.hide(WindowInsets.Type.systemBars()); c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); } }

    /* ---------- access to files ---------- */
    private boolean allFiles() { return Environment.isExternalStorageManager(); }
    private boolean has(String p) { return checkSelfPermission(p) == PackageManager.PERMISSION_GRANTED; }
    private boolean someFiles() { return Build.VERSION.SDK_INT >= 33 ? has(Manifest.permission.READ_MEDIA_IMAGES) || has(Manifest.permission.READ_MEDIA_VIDEO) : has(Manifest.permission.READ_EXTERNAL_STORAGE); }
    private int caps() { return MIC | EXPORT | IMPORT | VIB | SHARE | WEB | MEDIA | PHONE | (torch != null ? TORCH : 0) | (allFiles() ? 0 : someFiles() ? PART : LOCKED); }
    private void access() { final int c = caps(); Core.post(() -> Core.caps(c)); volumes(); }

    private void volumes() {
        final boolean any = allFiles() || someFiles();
        final String[] now = new String[5];
        if (any) for (StorageVolume v : ((StorageManager) getSystemService(STORAGE_SERVICE)).getStorageVolumes()) {
            final File d = v.getDirectory();
            if (d == null || !(Environment.MEDIA_MOUNTED.equals(v.getState()) || Environment.MEDIA_MOUNTED_READ_ONLY.equals(v.getState()))) continue;
            if (!v.isPrimary() && !allFiles()) continue;
            now[v.isPrimary() ? 4 : v.getDescription(this).toLowerCase(Locale.ROOT).contains("usb") ? 3 : 2] = d.getPath();
        }
        for (int v = 2; v < 5; v++) { final int k = v; final String p = now[v]; Core.post(() -> { if (p == null) { if (roots[k] != null) { roots[k] = null; Core.gone(k); } } else if (!p.equals(roots[k])) { if (roots[k] != null) Core.gone(k); roots[k] = p; Core.root(k, Core.b(p)); } }); if (p != null) look(v, p); }
    }
    /** only used on the DottiOS thread */
    private static final String[] roots = new String[5];
    private static Surface front;
    private final boolean[] waiting = new boolean[5];

    /** looks through one place in the background and hands the result to DottiOS */
    private void look(int v, String p) {
        synchronized (waiting) { if (waiting[v]) return; waiting[v] = true; }
        final boolean first = v == 4 && !seen4;
        if (v == 4) seen4 = true;
        scan.execute(() -> {
            if (first) { Core.post(() -> Core.scanning(1)); final int g = Core.gen(); final long f = Core.look(Core.b(p), 1); Core.post(() -> Core.merge(v, f, g, 0)); }
            synchronized (waiting) { waiting[v] = false; }
            final int g = Core.gen();
            final long f = Core.look(Core.b(p), 0);
            Core.post(() -> { final boolean ok = p.equals(roots[v]) && Core.merge(v, f, g, 1) != 0; if (first) Core.scanning(0); if (!ok && p.equals(roots[v])) main.postDelayed(again, 1500); });
        });
    }
    private final Runnable again = () -> { if (!isDestroyed() && (allFiles() || someFiles())) volumes(); };
    private final ContentObserver watch = new ContentObserver(main) { @Override public void onChange(boolean self) { main.removeCallbacks(again); main.postDelayed(again, 1200); } };
    private final StorageManager.StorageVolumeCallback disks = new StorageManager.StorageVolumeCallback() { @Override public void onStateChanged(StorageVolume v) { main.removeCallbacks(again); main.postDelayed(again, 700); } };

    /* ---------- what DottiOS asks for ---------- */
    void op(int op, int a, int b, String s) { try { ask(op, a, b, s); } catch (java.util.concurrent.RejectedExecutionException e) { Log.i("DottiOS", "this screen is closing"); } }
    private void ask(int op, int a, int b, String s) {
        switch (op) {
            case 3: work.execute(() -> copy(b, s)); break;
            case 4: pics.execute(() -> { int[] p = null; try { p = Pictures.decode(s, b, 720 * 1700); } catch (Throwable e) { Log.i("DottiOS", "no picture from a file: " + e.getClass().getSimpleName()); } final int[] q = p; Core.post(() -> Core.pic(a, b, q)); }); break;
            case 7: main.post(() -> Media.open(this, s, b != 0)); break;
            case 8: main.post(() -> Media.play(this, a != 0)); break;
            case 9: main.post(() -> Media.seek(a)); break;
            case 10: main.post(Media::close); break;
            case 11: main.post(() -> Media.mute(a != 0)); break;
            case 21: main.post(() -> Media.speed(a / 100f)); break;
            case 15: main.post(() -> html(a, b, s)); break;
            case 16: main.post(() -> htmlBox(a, s)); break;
            case 17: if (s.startsWith("https://") || s.startsWith("http://")) main.post(() -> go(new Intent(Intent.ACTION_VIEW, Uri.parse(s)), true)); break;
            case 20: main.post(() -> share(a, s)); break;
            case 23: main.post(() -> permission(a)); break;
            case 24: main.post(() -> { final File f = new File(s); go(new Intent(Intent.ACTION_VIEW).setDataAndType(Shared.give(f), Shared.type(f.getName())).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), true); }); break;
            case 100: { final Vibrator v = (Vibrator) getSystemService(VIBRATOR_SERVICE); if (v != null) v.vibrate(VibrationEffect.createOneShot(Math.max(1, a), VibrationEffect.DEFAULT_AMPLITUDE)); break; }
            case 101: MediaScannerConnection.scanFile(this, new String[]{s}, null, null); break;
            case 102: main.post(() -> pick(a)); break;
            case 103: main.post(() -> { if (a != 0 && !has(Manifest.permission.RECORD_AUDIO)) requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, ASK_MIC); else mic(a != 0); }); break;
            case 104: try { if (torch != null) ((CameraManager) getSystemService(CAMERA_SERVICE)).setTorchMode(torch, a != 0); } catch (Exception ignored) { } break;
            case 19: Weather.ask(s); break;
            case 200: Pages.open(a); break;
            case 201: Pages.act(this, a, s); break;
            case 202: Pages.back(a); break;
            case 203: main.post(() -> ask(a)); break;
            case 205: break;
            case 206: main.post(() -> Dates.open(this, s)); break;
            case 207: main.post(() -> Dates.add(this, a)); break;
            case 210: Apps.icon(a, s); break;
            case 211: Apps.again(); break;
            case 212: main.post(() -> { final String[] q = s.split("\n", 2); final android.graphics.Rect r = spot(q.length > 1 ? q[1] : ""); if (b != 0) check(T.f("Open %", q[0]), () -> Apps.open(a, r, view)); else Apps.open(a, r, view); }); break;
            case 213: main.post(() -> Apps.remove(this, a)); break;
            case 214: main.post(() -> Apps.info(a)); break;
            case 215: main.post(() -> Apps.search(this, s)); break;
            case 220: Notes.clear(); break;
            case 221: main.post(() -> Apps.flip(this, a, b)); break;
            case 222: Notes.dismiss(a); break;
            case 223: Notes.answer(a, s); break;
            case 224: main.post(() -> Notes.open(this, a)); break;
            case 230: main.post(() -> keys.show(a, b, s)); break;
            case 231: main.post(() -> keys.hide()); break;
            case 232: Keys.suggest(a, s); break;
            case 233: main.post(() -> keys.voice(a)); break;
            case 240: main.post(() -> check(s, () -> Core.tell(7, "" + a))); break;
            case 241: main.post(() -> lock(a, s)); break;
            case 250: main.post(() -> widgets.add(a)); break;
            case 251: main.post(() -> widgets.tap(a, b)); break;
            case 252: main.post(() -> widgets.remove(a, b)); break;
            case 253: main.post(() -> widgets.show(a, s)); break;
            case 270: main.post(() -> Finger.want(a != 0)); break;
            case 271: Finger.pinned(); break;
            case 272: main.post(() -> go(new Intent(Intent.ACTION_DIAL, Uri.parse("tel:112")), true)); break;
            case 290: Apps.volume(a); break;
            case 291: T.lang(a, b); break;
            case 292: App.run(App.bg, Apps::stats); break;
            case 298: Log.i("DottiOS", "app " + a); break;                                  // only while a screen reader is on, or the test
            case 295: main.post(() -> { if (!Calls.all.isEmpty()) startActivity(new Intent(this, CallScreen.class)); }); break;
            case 293: main.post(() -> Apps.light(this, a, b != 0)); break;
            case 294: go(new Intent(Settings.ACTION_MANAGE_WRITE_SETTINGS, Uri.parse("package:" + getPackageName())), true); break;
            case 260: main.post(() -> { if (a == 0) { if (!has(Manifest.permission.CAMERA)) { Core.tell(10, "3\t0\t"); return; } if (cam != null) cam.close(); camMode = b; cam = new Cam(this, movie, b); } else if (a == 1) { if (cam != null) cam.close(); cam = null; camPaused = false; } else { if (a == 5) camMode = b; if (cam != null) cam.op(a, b); } }); break;
            case 261: main.post(() -> { if (a == 0) ((android.content.ClipboardManager) getSystemService(CLIPBOARD_SERVICE)).setPrimaryClip(android.content.ClipData.newPlainText("QR", s)); else if (s.matches("(?i)https?://.*")) go(new Intent(Intent.ACTION_VIEW, Uri.parse(s)), true); else Apps.search(this, s); }); break;
            default: Log.w("DottiOS", "unknown request " + op);
        }
    }

    /** Android asks, and only when the thing is used for the first time. After two refusals Android stays silent, so its settings open instead */
    void ask(int k) {
        if (k == 3) { go(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS), true); return; }
        final String[] p = k == 4 ? new String[]{Manifest.permission.CAMERA, Manifest.permission.RECORD_AUDIO} : k == 5 ? new String[]{Manifest.permission.READ_CALENDAR} : k == 6 ? new String[]{Manifest.permission.READ_CONTACTS, Manifest.permission.WRITE_CONTACTS} : k == 7 ? new String[]{Manifest.permission.CALL_PHONE} : k == 8 ? new String[]{Manifest.permission.READ_SMS, Manifest.permission.SEND_SMS, Manifest.permission.READ_CONTACTS} : k == 9 ? new String[]{Manifest.permission.READ_CALL_LOG, Manifest.permission.READ_CONTACTS, Manifest.permission.CALL_PHONE} : new String[]{"android.permission.POST_NOTIFICATIONS"};
        final String key = "asked" + k; final int n = App.prefs().getInt(key, 0);
        App.prefs().edit().putInt(key, n + 1).apply();
        main.post(() -> { if (n > 1 && !shouldShowRequestPermissionRationale(p[0])) go(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + getPackageName())), true); else requestPermissions(p, ASK + k); });
    }
    /** the fingerprint, or the phone's own PIN */
    private void check(String what, Runnable ok) {
        try {
            new android.hardware.biometrics.BiometricPrompt.Builder(this).setTitle(T.t(what)).setAllowedAuthenticators(android.hardware.biometrics.BiometricManager.Authenticators.BIOMETRIC_WEAK | android.hardware.biometrics.BiometricManager.Authenticators.DEVICE_CREDENTIAL).build().authenticate(new android.os.CancellationSignal(), getMainExecutor(), new android.hardware.biometrics.BiometricPrompt.AuthenticationCallback() {
                @Override public void onAuthenticationSucceeded(android.hardware.biometrics.BiometricPrompt.AuthenticationResult r) { ok.run(); }
                @Override public void onAuthenticationError(int code, CharSequence s) { if (code == android.hardware.biometrics.BiometricPrompt.BIOMETRIC_ERROR_NO_DEVICE_CREDENTIAL) Core.tell(21, "7\tSet a PIN in Android first"); }
            });
        } catch (Exception e) { Core.tell(21, "7\tSet a PIN in Android first"); }
    }
    /** locking needs the same check as unlocking, so nobody can lock the owner out or in */
    void lock(int id, String name) { final boolean on = App.prefs().getBoolean("lock" + id, false); main.post(() -> check(on ? "Remove the lock" : "Lock this app", () -> { App.prefs().edit().putBoolean("lock" + id, !on).apply(); Core.tell(14, id + "\t" + (on ? 0 : 1)); Core.tell(21, "7\t" + (name.isEmpty() ? T.t(on ? "The lock is off" : "The app is locked now") : T.f(on ? "% is no longer locked" : "% is locked now", P.clean(name)))); })); }

    /** a place on DottiOS's drawing, in the pixels of the screen */
    private android.graphics.Rect spot(String s) { final String[] q = s.split(" "); if (q.length < 4 || bw == 0) return null; final float k = view.getWidth() / (float) bw; try { final int x = Math.round(Integer.parseInt(q[0]) * k), y = Math.round(Integer.parseInt(q[1]) * k); return new android.graphics.Rect(x, y, x + Math.max(1, Math.round(Integer.parseInt(q[2]) * k)), y + Math.max(1, Math.round(Integer.parseInt(q[3]) * k))); } catch (NumberFormatException e) { return null; } }
    void go(Intent i, boolean tell) { if (Looper.myLooper() != Looper.getMainLooper()) { main.post(() -> go(i, tell)); return; } try { startActivity(i); } catch (Exception e) { if (tell) Core.post(() -> Core.say(6, 0)); } }

    private void share(int node, String s) {
        final Intent i = new Intent(Intent.ACTION_SEND);
        if (node > 0) { final File f = new File(s); i.setType(Shared.type(f.getName())); final Uri u = Shared.give(f); i.putExtra(Intent.EXTRA_STREAM, u); i.setClipData(android.content.ClipData.newRawUri("", u)); i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION); }
        else i.setType("text/plain").putExtra(Intent.EXTRA_TEXT, s);
        go(Intent.createChooser(i, null).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), true);
    }

    private void permission(int k) {
        final Uri me = Uri.parse("package:" + getPackageName());
        if (k == 2) {
            final RoleManager r = (RoleManager) getSystemService(ROLE_SERVICE);
            if (r != null && r.isRoleAvailable(RoleManager.ROLE_HOME) && !r.isRoleHeld(RoleManager.ROLE_HOME)) try { startActivityForResult(r.createRequestRoleIntent(RoleManager.ROLE_HOME), HOME); return; } catch (Exception ignored) { }
            go(new Intent(Settings.ACTION_HOME_SETTINGS), true);
            return;
        }
        if (allFiles()) { go(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, me), true); return; }
        askMedia = !someFiles();
        try { startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, me)); } catch (Exception e) { go(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION), true); }
    }
    @Override public void onRequestPermissionsResult(int code, String[] p, int[] r) { if (code >= ASK) { App.run(App.bg, Apps::stats); People.forget(); Dates.send(); if (code == ASK + 4 && has(Manifest.permission.CAMERA)) { if (cam != null) cam.close(); cam = new Cam(this, movie, camMode); } else Pages.fresh(Pages.now); return; } if (code == ASK_MEDIA) access(); if (code == ASK_MIC) { if (has(Manifest.permission.RECORD_AUDIO)) mic(true); else Core.post(() -> Core.mic(null, 0)); } }

    /** copies one real file. The new file appears under its name only when it is complete, and nothing is ever replaced */
    private void copy(int node, String s) {
        final int k = s.indexOf('\n');
        final File from = new File(s.substring(0, k)), to = new File(s.substring(k + 1)), part = new File(to.getPath() + ".part");
        boolean ok = false;
        if (!to.exists()) try {
            try (FileChannel i = new FileInputStream(from).getChannel(); FileOutputStream fo = new FileOutputStream(part); FileChannel o = fo.getChannel()) { final long n = i.size(); long at = 0; while (at < n) { final long q = i.transferTo(at, Math.min(n - at, 8 << 20), o); if (q <= 0) break; at += q; } fo.getFD().sync(); ok = at == n; }
            part.setLastModified(from.lastModified()); ok = ok && !to.exists() && part.renameTo(to);
        } catch (Exception e) { ok = false; }
        if (!ok) part.delete(); else MediaScannerConnection.scanFile(this, new String[]{to.getPath()}, null, null);
        final boolean r = ok; final long n = to.length();
        Core.post(() -> Core.done(node, r ? 1 : 0, n));
    }

    /* ---------- video layer, saved web pages ---------- */
    void video(boolean on) { main.post(() -> movie.setVisibility(on ? View.VISIBLE : View.INVISIBLE)); }
    private void fit() { if (cam != null || Media.vw <= 0 || movie.getWidth() == 0) return; final float w = movie.getWidth(), h = movie.getHeight(), k = Math.min(w / Media.vw, h / Media.vh); final Matrix m = new Matrix(); m.setScale(Media.vw * k / w, Media.vh * k / h, w / 2, h / 2); movie.setTransform(m); }
    private void html(int node, int find, String s) {
        if (find != 0) { if (page != null) page.findAllAsync(s); return; }
        if (page == null) { page = new WebView(this); page.getSettings().setJavaScriptEnabled(false); page.getSettings().setBlockNetworkLoads(true); page.getSettings().setAllowFileAccess(true); page.setVisibility(View.GONE); box.addView(page, new FrameLayout.LayoutParams(1, 1)); }
        page.loadUrl(Uri.fromFile(new File(s)).toString());
    }
    private void htmlBox(int on, String s) {
        if (page == null) return;
        if (on == 0) { page.setVisibility(View.GONE); return; }
        final String[] q = s.trim().split(" ");
        final float k = view.getWidth() / (float) bw;
        final FrameLayout.LayoutParams l = new FrameLayout.LayoutParams((int) (Integer.parseInt(q[2]) * k), (int) (Integer.parseInt(q[3]) * k));
        l.leftMargin = (int) (Integer.parseInt(q[0]) * k); l.topMargin = (int) (Integer.parseInt(q[1]) * k);
        page.setLayoutParams(l); page.setVisibility(View.VISIBLE);
    }

    /* ---------- the microphone ---------- */
    private volatile Thread ear;
    private void mic(boolean on) {
        if (!on) { ear = null; return; }
        if (ear != null) return;
        final Thread t = new Thread(() -> {
            AudioRecord r = null;
            try {
                final int n = Math.max(4096, AudioRecord.getMinBufferSize(16000, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT));
                r = new AudioRecord(MediaRecorder.AudioSource.MIC, 16000, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, n * 2);
                r.startRecording();
                if (r.getRecordingState() != AudioRecord.RECORDSTATE_RECORDING) throw new IllegalStateException();
                while (ear == Thread.currentThread()) { final short[] a = new short[2048]; final int k = r.read(a, 0, a.length); if (k <= 0) break; Core.post(() -> Core.mic(a, k)); }
            } catch (SecurityException | IllegalStateException | IllegalArgumentException e) { Core.post(() -> Core.mic(null, 0)); }
            finally { if (r != null) r.release(); }
        }, "mic");
        ear = t; t.start();
    }

    /* ---------- Android's own file picker, for icons, themes and backups ---------- */
    private void pick(int kind) {
        pickKind = kind;
        try { startActivityForResult(new Intent(Intent.ACTION_GET_CONTENT).setType(kind == 1 ? "image/*" : "*/*").addCategory(Intent.CATEGORY_OPENABLE), PICK); } catch (Exception e) { Core.post(() -> Core.say(6, 0)); }
    }
    @Override protected void onActivityResult(int req, int res, Intent d) {
        if (req == WIDGET || req == WIDGET2) { widgets.result(req, res, d); return; }
        if (req == VOICE) { final java.util.ArrayList<String> l = d == null ? null : d.getStringArrayListExtra(android.speech.RecognizerIntent.EXTRA_RESULTS); if (l != null && !l.isEmpty()) Core.tell(13, l.get(0)); return; }
        if (req == HOME) { Pages.fresh(Pages.SET); return; }
        if (req != PICK || res != RESULT_OK || d == null || d.getData() == null) return;
        final Uri u = d.getData(); final int kind = pickKind;
        work.execute(() -> {
            String name = "Import";
            try (android.database.Cursor c = getContentResolver().query(u, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) { if (c != null && c.moveToFirst() && c.getString(0) != null) name = c.getString(0).replaceAll("\\.[^.]*$", ""); } catch (Exception ignored) { }
            final byte[] nm = Core.b(name.length() > 20 ? name.substring(0, 20) : name);
            try {
                final String t = getContentResolver().getType(u);
                if (kind != 2 && t != null && t.startsWith("image/")) {
                    final Bitmap m = ImageDecoder.decodeBitmap(ImageDecoder.createSource(getContentResolver(), u), (q, i, s) -> { final double k = Math.min(1, Math.min(540.0 / i.getSize().getWidth(), 1200.0 / i.getSize().getHeight())); q.setTargetSize(Math.max(1, (int) (i.getSize().getWidth() * k)), Math.max(1, (int) (i.getSize().getHeight() * k))); q.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE); });
                    final int w = m.getWidth(), h = m.getHeight(); final int[] px = new int[w * h]; m.getPixels(px, 0, w, 0, 0, w, h);
                    final byte[] o = new byte[w * h * 3]; for (int i = 0; i < px.length; i++) { o[i * 3] = (byte) (px[i] >> 16); o[i * 3 + 1] = (byte) (px[i] >> 8); o[i * 3 + 2] = (byte) px[i]; }
                    Core.post(() -> Core.picked(1, w, h, o, nm)); return;
                }
                final byte[] all; try (InputStream i = getContentResolver().openInputStream(u)) { all = i.readNBytes(kind == 2 ? 24 << 20 : 60000); }
                Core.post(() -> Core.picked(kind == 2 ? 3 : 0, 0, 0, all, nm));
            } catch (Throwable e) { Core.post(() -> Core.picked(2, 0, 0, null, nm)); }
        });
    }

    /* ---------- touch, keys, battery ---------- */
    /** positions are measured from the drawing itself, wherever it is on the screen */
    private boolean touched(MotionEvent e) {
        if (view.getWidth() == 0) return true;
        final float k = bw / (float) view.getWidth(); final int i = e.getActionIndex();
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN: case MotionEvent.ACTION_POINTER_DOWN: if (finger >= 0) { final int o = e.findPointerIndex(finger); if (o >= 0) send(2, e.getX(o) * k, e.getY(o) * k); } finger = e.getPointerId(i); send(0, e.getX(i) * k, e.getY(i) * k); break;
            case MotionEvent.ACTION_MOVE: { final int o = e.findPointerIndex(finger); if (o >= 0) send(1, e.getX(o) * k, e.getY(o) * k); break; }
            case MotionEvent.ACTION_UP: case MotionEvent.ACTION_POINTER_UP: case MotionEvent.ACTION_CANCEL: if (e.getActionMasked() == MotionEvent.ACTION_CANCEL || e.getPointerId(i) == finger) { final int o = Math.max(0, e.findPointerIndex(finger)); if (finger >= 0) send(2, e.getX(o) * k, e.getY(o) * k); finger = -1; } break;
            default:
        }
        return true;
    }
    private static void send(int t, float x, float y) { Core.post(() -> Core.touch(t, x, y)); }
    @Override public void onBackPressed() { Core.post(() -> Core.button(5)); }
    @Override public boolean onKeyDown(int code, KeyEvent e) {
        final int c = code == KeyEvent.KEYCODE_DEL ? 8 : code == KeyEvent.KEYCODE_ENTER || code == KeyEvent.KEYCODE_NUMPAD_ENTER ? '\n' : code == KeyEvent.KEYCODE_BACK ? 0 : e.getUnicodeChar();
        if (c == 8 || c == '\n' || c >= 32) { Core.post(() -> Core.key(c)); return true; }
        return super.onKeyDown(code, e);
    }
    private final BroadcastReceiver power = new BroadcastReceiver() { @Override public void onReceive(Context c, Intent i) { final float l = i.getIntExtra(BatteryManager.EXTRA_LEVEL, 0) / (float) Math.max(1, i.getIntExtra(BatteryManager.EXTRA_SCALE, 100)); final int on = i.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0 ? 1 : 0; Core.post(() -> Core.battery(l, on)); } };
}
