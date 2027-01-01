package com.ceonandi.dottios;

import android.graphics.Rect;
import android.os.Bundle;
import android.view.View;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.accessibility.AccessibilityNodeProvider;

/** Tells a screen reader such as TalkBack what DottiOS has drawn, and passes its taps on. */
final class Reader extends View.AccessibilityDelegate {
    private final View v; private String[] nodes = {}; private String last = ""; private int focus = -1; private boolean on;
    Reader(View v) {
        this.v = v; v.setAccessibilityDelegate(this); v.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_YES);
        final AccessibilityManager m = v.getContext().getSystemService(AccessibilityManager.class);
        m.addTouchExplorationStateChangeListener(this::set); set(m.isTouchExplorationEnabled() || android.provider.Settings.Global.getInt(v.getContext().getContentResolver(), "dottios_reader", 0) == 1);      // the setting is for the emulator test
        v.setOnHoverListener((x, e) -> { if (!on) return false; final int i = at(e.getX(), e.getY()); if (i >= 0 && i != focus) say(i, AccessibilityEvent.TYPE_VIEW_HOVER_ENTER); return true; });
    }
    private void set(boolean b) { on = b; Core.tell(15, "2\t" + (b ? 1 : 0)); App.main.removeCallbacks(look); if (b) App.main.post(look); }
    private final Runnable look = new Runnable() { public void run() { if (!on) return; if (Core.visible) Core.post(() -> { final String s = Core.s(Core.nodes()); App.main.post(() -> { if (!s.equals(last)) { last = s; nodes = s.isEmpty() ? new String[0] : s.split("\n"); v.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED); } }); }); App.main.postDelayed(this, 500); } };
    private String[] f(int i) { final String[] f = nodes[i].split("\t", 6); return f.length == 6 ? f : new String[]{"0", "0", "2", "2", "0", ""}; }
    private Rect rect(int i) { final String[] f = f(i); final float k = v.getWidth() / 720f; final int x = Integer.parseInt(f[0]), y = Integer.parseInt(f[1]); return new Rect((int) (x * k), (int) (y * k), (int) ((x + Integer.parseInt(f[2])) * k), (int) ((y + Integer.parseInt(f[3])) * k)); }
    /** the smallest one under the finger */
    private int at(float x, float y) { int b = -1; long s = Long.MAX_VALUE; for (int i = 0; i < nodes.length; i++) { final Rect r = rect(i); if (r.contains((int) x, (int) y) && (long) r.width() * r.height() < s) { s = (long) r.width() * r.height(); b = i; } } return b; }
    private void say(int i, int type) { final AccessibilityEvent e = AccessibilityEvent.obtain(type); e.setPackageName(v.getContext().getPackageName()); e.setClassName("android.view.View"); e.setSource(v, i); if (i < nodes.length) e.getText().add(f(i)[5]); if (v.getParent() != null) v.getParent().requestSendAccessibilityEvent(v, e); }
    @Override public AccessibilityNodeProvider getAccessibilityNodeProvider(View host) {
        return new AccessibilityNodeProvider() {
            @Override public AccessibilityNodeInfo createAccessibilityNodeInfo(int id) {
                if (id == HOST_VIEW_ID) { final AccessibilityNodeInfo n = AccessibilityNodeInfo.obtain(v); v.onInitializeAccessibilityNodeInfo(n); for (int i = 0; i < nodes.length; i++) n.addChild(v, i); return n; }
                if (id < 0 || id >= nodes.length) return null;
                final AccessibilityNodeInfo n = AccessibilityNodeInfo.obtain(v, id); final String[] f = f(id); final Rect r = rect(id);
                n.setParent(v); n.setPackageName(v.getContext().getPackageName()); n.setClassName(f[4].equals("1") ? "android.widget.Button" : "android.widget.TextView"); n.setText(f[5]); n.setEnabled(true); n.setVisibleToUser(true); n.setImportantForAccessibility(true);
                n.setBoundsInParent(r); final int[] o = new int[2]; v.getLocationOnScreen(o); r.offset(o[0], o[1]); n.setBoundsInScreen(r);
                n.setAccessibilityFocused(focus == id); n.addAction(focus == id ? AccessibilityNodeInfo.AccessibilityAction.ACTION_CLEAR_ACCESSIBILITY_FOCUS : AccessibilityNodeInfo.AccessibilityAction.ACTION_ACCESSIBILITY_FOCUS);
                if (f[4].equals("1")) { n.setClickable(true); n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_CLICK); }
                return n;
            }
            @Override public boolean performAction(int id, int act, Bundle b) {
                if (id < 0 || id >= nodes.length) return v.performAccessibilityAction(act, b);
                if (act == AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS) { focus = id; say(id, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUSED); return true; }
                if (act == AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS) { focus = -1; say(id, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED); return true; }
                if (act == AccessibilityNodeInfo.ACTION_CLICK) { final String[] f = f(id); final float x = Integer.parseInt(f[0]) + Integer.parseInt(f[2]) / 2f, y = Integer.parseInt(f[1]) + Integer.parseInt(f[3]) / 2f; Core.post(() -> { Core.touch(0, x, y); Core.touch(2, x, y); }); say(id, AccessibilityEvent.TYPE_VIEW_CLICKED); return true; }
                return false;
            }
        };
    }
}
