package com.ceonandi.dottios;

import android.app.Activity;
import android.appwidget.AppWidgetHost;
import android.appwidget.AppWidgetHostView;
import android.appwidget.AppWidgetManager;
import android.appwidget.AppWidgetProviderInfo;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;
import android.widget.FrameLayout;
import java.util.HashMap;
import java.util.Map;

/** Widgets of other apps. Android draws them out of sight, DottiOS shows the picture and passes taps back. */
final class Widgets {
    private final Host a; private final FrameLayout room; private final AppWidgetHost host; private final AppWidgetManager man;
    private final Map<Integer, Box> all = new HashMap<>();
    private int slot, cell = 200;

    /** tells when something inside it has changed */
    private final class Box extends AppWidgetHostView {
        int slot; boolean due;
        Box(Context c) { super(c); }
        @Override public void onDescendantInvalidated(View c, View t) { super.onDescendantInvalidated(c, t); soon(); }
        @Override protected void onLayout(boolean c, int l, int t, int r, int b) { super.onLayout(c, l, t, r, b); soon(); }
        void soon() { if (due) return; due = true; App.main.postDelayed(() -> { due = false; shot(this); }, 120); }
    }

    Widgets(Host a, FrameLayout room) {
        this.a = a; this.room = room; man = AppWidgetManager.getInstance(a);
        host = new AppWidgetHost(a.getApplicationContext(), 77) { @Override protected AppWidgetHostView onCreateView(Context c, int id, AppWidgetProviderInfo i) { return new Box(c); } };
    }
    void listen(boolean on) { try { if (on) host.startListening(); else host.stopListening(); } catch (Exception ignored) { } }

    private int asked = -1;
    void add(int slot) { this.slot = slot; try { asked = host.allocateAppWidgetId(); a.startActivityForResult(new Intent(AppWidgetManager.ACTION_APPWIDGET_PICK).putExtra(AppWidgetManager.EXTRA_APPWIDGET_ID, asked), Host.WIDGET); } catch (Exception e) { Core.post(() -> Core.say(6, 0)); } }
    void result(int req, int res, Intent d) {
        final int id = d == null ? -1 : d.getIntExtra(AppWidgetManager.EXTRA_APPWIDGET_ID, -1); if (id < 0 && asked >= 0) host.deleteAppWidgetId(asked); asked = -1;
        if (res != Activity.RESULT_OK || id < 0) { if (id >= 0) host.deleteAppWidgetId(id); return; }
        final AppWidgetProviderInfo i = man.getAppWidgetInfo(id);
        if (i == null) return;
        if (req == Host.WIDGET && i.configure != null) try { host.startAppWidgetConfigureActivityForResult(a, id, 0, Host.WIDGET2, null); return; } catch (Exception ignored) { }
        final float dp = a.getResources().getDisplayMetrics().density;
        final int h = Math.max(1, Math.min(4, (int) Math.ceil(i.minHeight / dp / 100)));
        Core.tell(16, slot + "\t" + id + "\t" + h); Core.tell(17, "");
    }
    void remove(int slot, int id) { final Box b = all.remove(slot); if (b != null) room.removeView(b); if (id > 0) host.deleteAppWidgetId(id); }

    /** the widgets on the home screens, one line each: slot, Android's number, height in rows */
    void show(int cellPx, String list) {
        if (cellPx > 60) cell = cellPx;
        for (String l : list.split("\n")) {
            final String[] f = l.split("\t"); if (f.length < 3) continue;
            final int s = Integer.parseInt(f[0]), id = Integer.parseInt(f[1]), h = Integer.parseInt(f[2]);
            Box b = all.get(s);
            if (b != null && b.getAppWidgetId() != id) { room.removeView(b); all.remove(s); b = null; }
            final int w = 640, g = Math.min(630, Math.max(100, h * cell - 16));
            if (b == null) {
                final AppWidgetProviderInfo i = man.getAppWidgetInfo(id);
                if (i == null) { Core.post(() -> Core.wpic(s, 0, 0, null)); continue; }
                b = (Box) host.createView(a.getApplicationContext(), id, i); b.slot = s; b.setPadding(0, 0, 0, 0);
                all.put(s, b); room.addView(b, 0);
            }
            // drawn at double size, like everything in DottiOS: 640 pixels stand for 320 units
            final float k = a.getResources().getDisplayMetrics().widthPixels / 720f;
            final FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(Math.round(w * k), Math.round(g * k)); b.setLayoutParams(p);
            final float dp = a.getResources().getDisplayMetrics().density; b.updateAppWidgetSize(null, (int) (p.width / dp), (int) (p.height / dp), (int) (p.width / dp), (int) (p.height / dp));
            b.soon();
        }
    }
    private void shot(Box b) {
        if (b.getWidth() < 2 || b.getHeight() < 2 || !all.containsValue(b)) return;
        final float k = a.getResources().getDisplayMetrics().widthPixels / 720f; final int w = Math.round(b.getWidth() / k), h = Math.round(b.getHeight() / k);
        final Bitmap m = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888); final Canvas c = new Canvas(m); c.drawColor(0xfff2f3f2); c.scale(1 / k, 1 / k);
        try { b.draw(c); } catch (Exception e) { return; }
        final int[] p = new int[w * h]; m.getPixels(p, 0, w, 0, 0, w, h); final int s = b.slot; Core.post(() -> Core.wpic(s, w, h, p));
    }
    void tap(int slot, int xy) {
        final Box b = all.get(slot); if (b == null) return;
        final float x = (xy >> 16) / 1000f * b.getWidth(), y = (xy & 0xffff) / 1000f * b.getHeight(); final long t = SystemClock.uptimeMillis();
        for (int i = 0; i < 2; i++) { final MotionEvent e = MotionEvent.obtain(t, t + i * 60, i == 0 ? MotionEvent.ACTION_DOWN : MotionEvent.ACTION_UP, x, y, 0); b.dispatchTouchEvent(e); e.recycle(); }
    }
}
