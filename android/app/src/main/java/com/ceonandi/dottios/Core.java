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
    static native void netGot(int id, int kind, byte[] data, int n);

    /** NetSurf has something new to show. Called on NetSurf's thread */
    static void ring() { synchronized (bell) { rung = true; bell.notify(); } }
    private static boolean rung;
    static void net(int id, byte[] url, byte[] body, byte[] type, byte[] headers) { if (url == null) Net.cancel(id); else Net.get(id, s(url), body, type == null ? null : s(type), headers == null ? "" : s(headers)); }
    static int[] webPicture(byte[] d) { try { return Pictures.web(d); } catch (Throwable e) { return null; } }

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
                    final boolean r2 = rung;
                    rung = false;
                    if (!r2 && todo.isEmpty() && wait > 0) try { bell.wait(wait); } catch (InterruptedException e) { return; }
                }
            }
        }, "DottiOS");
        thread.setPriority(Thread.MAX_PRIORITY - 1);
        thread.start();
    }

    /** What DottiOS asks of Android. Called on the DottiOS thread. */
    static void op(int op, int a, int b, byte[] s) { Host h = Host.it; if (h != null) h.op(op, a, b, s(s)); }
    static int[] decodeNow(byte[] path, int slot, int max) { try { return Pictures.decode(s(path), slot, max); } catch (Throwable e) { return null; } }
}
