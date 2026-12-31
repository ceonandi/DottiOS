package com.ceonandi.dottios;

import android.content.Context;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.hardware.fingerprint.FingerprintManager;
import android.os.CancellationSignal;
import android.provider.Settings;

/** The fingerprint reader for DottiOS's own lock screen, listening by itself while the lock screen is in front, and the tilt that moves the light on glass. */
@SuppressWarnings("deprecation")
final class Finger {
    private static boolean want, front;
    private static CancellationSignal stop;
    private static int turn;

    private static int boots() { return Settings.Global.getInt(App.it.getContentResolver(), Settings.Global.BOOT_COUNT, 0); }

    /** the PIN was right: fingers count again until the next restart */
    static void pinned() { App.prefs().edit().putInt("pinboot", boots()).apply(); }

    static void want(boolean on) { want = on; go(); }
    static void front(boolean on) { front = on; go(); light(); }

    private static void go() {
        if (!want || !front) { if (stop != null) { stop.cancel(); stop = null; } turn++; return; }
        if (stop != null) return;
        final FingerprintManager m;
        try {
            m = App.it.getSystemService(FingerprintManager.class);
            if (m == null || !m.isHardwareDetected() || !m.hasEnrolledFingerprints()) { say(4); return; }
            if (App.prefs().getInt("pinboot", -1) != boots()) { say(5); return; }
            final int my = ++turn;
            stop = new CancellationSignal();
            say(0);
            m.authenticate(null, stop, 0, new FingerprintManager.AuthenticationCallback() {
                @Override public void onAuthenticationSucceeded(FingerprintManager.AuthenticationResult r) { if (my != turn) return; stop = null; turn++; say(1); }
                @Override public void onAuthenticationFailed() { if (my == turn) say(2); }
                @Override public void onAuthenticationError(int code, CharSequence s) {
                    if (my != turn) return;
                    stop = null; turn++;
                    if (code == FingerprintManager.FINGERPRINT_ERROR_LOCKOUT || code == FingerprintManager.FINGERPRINT_ERROR_LOCKOUT_PERMANENT) say(3);
                    else App.main.postDelayed(Finger::go, 900);          // Android took the reader away for a moment
                }
            }, App.main);
        } catch (RuntimeException e) { stop = null; say(4); }
    }
    private static void say(int k) { Core.tell(23, "" + k); }

    /* ---------- the light on glass ---------- */
    private static boolean lit;
    private static float lx, ly;
    private static long last;
    private static final SensorEventListener ear = new SensorEventListener() {
        @Override public void onAccuracyChanged(Sensor s, int a) { }
        @Override public void onSensorChanged(SensorEvent e) {
            final long now = android.os.SystemClock.uptimeMillis();
            final float x = Math.max(-1, Math.min(1, e.values[0] / 9.8f)), y = Math.max(-1, Math.min(1, (e.values[1] - 6) / 9.8f));
            if (now - last < 33 || Math.abs(x - lx) + Math.abs(y - ly) < .035f) return;      // a phone at rest redraws nothing
            last = now; lx += (x - lx) * .5f; ly += (y - ly) * .5f;
            final float a = lx, b = ly;
            Core.post(() -> Core.tilt(a, b));
        }
    };
    private static void light() {
        if (front == lit) return;
        final SensorManager m = (SensorManager) App.it.getSystemService(Context.SENSOR_SERVICE);
        final Sensor s = m == null ? null : m.getDefaultSensor(Sensor.TYPE_ACCELEROMETER);
        if (s == null) return;
        lit = front;
        if (lit) m.registerListener(ear, s, SensorManager.SENSOR_DELAY_UI); else m.unregisterListener(ear);
    }
}
