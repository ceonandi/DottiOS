package com.ceonandi.dottios;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.SystemClock;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

/** The two screens that may appear over the lock screen, an alarm and a call, in DottiOS's look. */
final class Look {
    static final int TEAL = 0xff0b5351, ORANGE = 0xffff6b4a, RED = 0xffe5472d, GREEN = 0xff2bb673;
    static int dp(Context c, float v) { return Math.round(v * c.getResources().getDisplayMetrics().density); }

    static LinearLayout screen(Activity a, int back) {
        a.setShowWhenLocked(true); a.setTurnScreenOn(true);
        a.getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        a.getWindow().setDecorFitsSystemWindows(false);
        final FrameLayout f = new FrameLayout(a);
        f.setBackgroundColor(back);
        f.addView(new Dots(a), new FrameLayout.LayoutParams(-1, -1));
        final LinearLayout l = new LinearLayout(a);
        l.setOrientation(LinearLayout.VERTICAL); l.setGravity(Gravity.CENTER_HORIZONTAL); l.setPadding(dp(a, 24), dp(a, 90), dp(a, 24), dp(a, 48));
        f.addView(l, new FrameLayout.LayoutParams(-1, -1));
        a.setContentView(f);
        final WindowInsetsController c = a.getWindow().getInsetsController();
        if (c != null) { c.hide(WindowInsets.Type.systemBars()); c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); }
        return l;
    }
    static TextView text(LinearLayout l, String s, float z, boolean bold) {
        final TextView t = new TextView(l.getContext());
        t.setText(s); t.setTextSize(z); t.setTextColor(0xffffffff); t.setGravity(Gravity.CENTER); if (bold) t.setTypeface(Typeface.create("sans-serif", Typeface.BOLD));
        l.addView(t, new LinearLayout.LayoutParams(-1, -2));
        return t;
    }
    static void space(LinearLayout l) { l.addView(new View(l.getContext()), new LinearLayout.LayoutParams(1, 0, 1)); }
    static TextView pill(LinearLayout l, String s, int back, int fore, float w, Runnable r) {
        final TextView t = new TextView(l.getContext());
        final GradientDrawable g = new GradientDrawable();
        g.setColor(back); g.setCornerRadius(dp(l.getContext(), 40));
        t.setBackground(g); t.setText(s); t.setTextColor(fore); t.setTextSize(18); t.setTypeface(Typeface.create("sans-serif", Typeface.BOLD)); t.setGravity(Gravity.CENTER); t.setContentDescription(s);
        final LinearLayout.LayoutParams p = l.getOrientation() == LinearLayout.VERTICAL ? new LinearLayout.LayoutParams(-1, dp(l.getContext(), 64)) : new LinearLayout.LayoutParams(0, dp(l.getContext(), 64), w);
        p.setMargins(dp(l.getContext(), 6), dp(l.getContext(), 6), dp(l.getContext(), 6), dp(l.getContext(), 6));
        t.setOnClickListener(v -> r.run());
        l.addView(t, p);
        return t;
    }
    static LinearLayout line(LinearLayout l) { final LinearLayout r = new LinearLayout(l.getContext()); l.addView(r, new LinearLayout.LayoutParams(-1, -2)); return r; }

    /** rings that grow out of one dot */
    private static final class Dots extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        Dots(Context c) { super(c); }
        @Override protected void onDraw(Canvas c) {
            final float x = getWidth() / 2f, y = getHeight() * .4f, t = SystemClock.uptimeMillis() % 2400 / 2400f;
            for (int i = 0; i < 3; i++) { final float q = (t + i / 3f) % 1; p.setColor(0xffffff | (int) ((1 - q) * 46) << 24); c.drawCircle(x, y, getWidth() * (.12f + q * .5f), p); }
            postInvalidateDelayed(33);
        }
    }
}
