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
    static native void icon(int i, int[] p);
    static native void wpic(int k, int w, int h, int[] p);
    static native byte[] nodes();
    /** hands a piece of text from Android to DottiOS. What the numbers mean is in src/feed.c */
    static void tell(int k, String s) { final byte[] d = b(s); post(() -> feed(k, d)); }

    private static android.graphics.Paint pen;
    private static final android.graphics.Bitmap slate = android.graphics.Bitmap.createBitmap(64, 64, android.graphics.Bitmap.Config.ARGB_8888);
    /** one letter or emoji that DottiOS's own fonts lack: the width, then 64 x 64 pixels */
    static int[] glyph(int cp) {
        final String s = new String(Character.toChars(cp));
        if (pen == null) { pen = new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG); pen.setTextSize(48); pen.setColor(0xffffffff); }
        slate.eraseColor(0);
        final int w = Math.max(1, Math.min(56, Math.round(pen.measureText(s))));
        new android.graphics.Canvas(slate).drawText(s, 4, 48, pen);
        final int[] o = new int[64 * 64 + 1];
        slate.getPixels(o, 1, 64, 0, 0, 64, 64);
        boolean col = false;
        for (int i = 1; i < o.length && !col; i++) { final int c = o[i]; if (c >>> 24 > 128) { final int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255; col = Math.abs(r - g) > 12 || Math.abs(g - b) > 12 || r < 200; } }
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
    static void op(int op, int a, int b, byte[] s) { if (op == 225) { Ring.set(App.it, s(s)); return; } Host h = Host.it; if (h != null) h.op(op, a, b, s(s)); }
    static int[] decodeNow(byte[] path, int slot, int max) { try { return Pictures.decode(s(path), slot, max); } catch (Throwable e) { return null; } }
}
