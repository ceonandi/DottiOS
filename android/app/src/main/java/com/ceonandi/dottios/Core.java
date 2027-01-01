package com.ceonandi.dottios;

import java.nio.charset.StandardCharsets;
import java.util.TimeZone;
import java.util.concurrent.ConcurrentLinkedQueue;

/** DottiOS itself runs on one thread. Everything from Android is queued here and handled between two frames. */
final class Core {
    static { System.loadLibrary("dottios"); }

    static native void start(byte[] files, byte[] cache, byte[] name, int w, int h, int caps, int seed);
    static native int frame(int ms, int local);
    static native int idle(int used);
    static native int present();
    static native void tilt(float x, float y);
    static native float gpu();
    static native void surface(android.view.Surface s);
    static native void resize(int w, int h);
    static native void touch(int t, float x, float y);
    static native void key(int k);
    static native void button(int k);
    static native void battery(float level, int charging);
    static native void caps(int c);
    static native void flush();
    static native void pic(int node, int slot, int[] px);
    static native void done(int node, int ok, long len);
    static native void say(int k, int n);
    static native void media(int st, int pos, int dur);
    static native void tag(byte[] title, byte[] artist);
    static native void root(int v, byte[] path);
    static native void gone(int v);
    static native int gen();
    static native void scanning(int on);
    static native long look(byte[] path, int first);
    static native int merge(int v, long found, int gen, int last);
    static native void mic(short[] a, int n);
    static native void picked(int kind, int w, int h, byte[] data, byte[] name);

    private static final ConcurrentLinkedQueue<Runnable> todo = new ConcurrentLinkedQueue<>();
    private static final Object bell = new Object();
    private static Thread thread;
    static volatile boolean visible;
    private static volatile int video;

    static void post(Runnable r) { todo.add(r); synchronized (bell) { bell.notify(); } }
    static native void feed(int k, byte[] d);
    /** the settings without the PIN, or null when that is not a settings file */
    static native byte[] clean(byte[] a);
    /** checks both halves of a backup and puts the PIN of today into the settings. Only on the DottiOS thread */
    static native byte[] checked(byte[] a, byte[] d);
    static native void icon(int i, int[] p);
    static native void wpic(int k, int w, int h, int[] p);
    static native byte[] nodes();
    /** hands a piece of text from Android to DottiOS. What the numbers mean is in src/feed.c */
    static void tell(int k, String s) { final byte[] d = b(s); post(() -> feed(k, d)); }

    private static android.graphics.Paint pen;
    private static final android.graphics.Paint soft = new android.graphics.Paint(android.graphics.Paint.FILTER_BITMAP_FLAG | android.graphics.Paint.ANTI_ALIAS_FLAG);
    private static final android.graphics.Bitmap[] slate = new android.graphics.Bitmap[2];
    /** one letter or emoji that DottiOS's own fonts lack: the width, then 64 x 64 pixels, or 128 x 128 when bit 30 is set */
    static int[] glyph(int code) {
        final int big = code >> 30 & 1, cp = code & 0x3fffffff, k = 1 + big, n = 64 * k;
        final String s = Emoji.text(cp);
        if (pen == null) { pen = new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG); pen.setColor(0xffffffff); }
        if (slate[big] == null) slate[big] = android.graphics.Bitmap.createBitmap(n, n, android.graphics.Bitmap.Config.ARGB_8888);
        pen.setTextSize(48 * k);
        slate[big].eraseColor(0);
        final android.graphics.Canvas c = new android.graphics.Canvas(slate[big]);
        final int[] o = new int[n * n + 1];
        if (Emoji.draw(s, c, 4 * k, 5 * k, 54 * k, soft)) { slate[big].getPixels(o, 1, n, 0, 0, n, n); o[0] = 56 | 65536; return o; }
        final int w = Math.max(1, Math.min(56, Math.round(pen.measureText(s) / k)));
        c.drawText(s, 4 * k, 48 * k, pen);
        slate[big].getPixels(o, 1, n, 0, 0, n, n);
        boolean col = false;
        for (int i = 1; i < o.length && !col; i++) { final int q = o[i]; if (q >>> 24 > 128) { final int r = q >> 16 & 255, g = q >> 8 & 255, b = q & 255; col = Math.abs(r - g) > 12 || Math.abs(g - b) > 12 || r < 200; } }
        o[0] = w | (col ? 65536 : 0);
        return o;
    }

    static byte[] b(String s) { return s.getBytes(StandardCharsets.UTF_8); }
    static String s(byte[] b) { return new String(b, StandardCharsets.UTF_8); }

    static synchronized boolean running() { return thread != null; }

    static synchronized void begin(final Host host, final int w, final int h, final int caps) {
        if (thread != null) return;
        final String name = "Android " + android.os.Build.VERSION.RELEASE;
        thread = new Thread(() -> {
            start(b(host.files()), b(host.cache()), b(name), w, h, caps, (int) System.nanoTime());
            final long t0 = android.os.SystemClock.uptimeMillis();
            boolean was = true;
            for (;;) {
                Runnable r;
                while ((r = todo.poll()) != null) r.run();
                final long a = android.os.SystemClock.uptimeMillis();
                if (!visible && was) { flush(); was = false; }
                if (visible) was = true;
                long wait;
                if (visible || Media.sounding()) {
                    final long now = System.currentTimeMillis();
                    final int local = (int) ((now + TimeZone.getDefault().getOffset(now)) / 1000);
                    if (frame((int) (a - t0) + 1, local) != 0 && visible) {
                        final int v = present();
                        if (v != video) { video = v; host.video(v != 0); }
                    }
                    wait = idle((int) (android.os.SystemClock.uptimeMillis() - a));
                    if (!visible && wait < 400) wait = 400;
                } else wait = 60000;
                synchronized (bell) {
                    if (todo.isEmpty() && wait > 0) try { bell.wait(wait); } catch (InterruptedException e) { return; }
                }
            }
        }, "DottiOS");
        thread.setPriority(Thread.MAX_PRIORITY - 1);
        thread.start();
    }

    /** What DottiOS asks of Android. Called on the DottiOS thread. */
    static void op(int op, int a, int b, byte[] s) { if (op == 280) { Emoji.seq[a & 255] = s(s); return; } if (op == 225) { Ring.set(App.it, s(s)); return; } Host h = Host.it; if (h != null) h.op(op, a, b, s(s)); }
    /** a screenshot, every pixel of it */
    static void picture(int[] p, int w, int h) { App.run(App.bg, () -> Pictures.shot(p, w, h)); }
    static int[] decodeNow(byte[] path, int slot, int max) { try { return Pictures.decode(s(path), slot, max); } catch (Throwable e) { return null; } }
}
