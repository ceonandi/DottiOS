package com.ceonandi.dottios;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

/** The two screens that may appear over the lock screen, an alarm and a call, in DottiOS's look. */
final class Look {
    static final int RED = 0xffe5404f, GREEN = 0xff2fbf58, ORANGE = 0xffff9f2e, SOFT = 0x33ffffff;
    static final int PHONE = 0, MIC = 1, LOUD = 2, KEYS = 3, HOLD = 4, END = 5, GO = 6;
    static int dp(Context c, float v) { return Math.round(v * c.getResources().getDisplayMetrics().density); }

    static LinearLayout screen(Activity a) {
        a.setShowWhenLocked(true); a.setTurnScreenOn(true);
        a.getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        a.getWindow().setDecorFitsSystemWindows(false);
        final android.view.WindowManager.LayoutParams q = a.getWindow().getAttributes(); q.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES; a.getWindow().setAttributes(q);      // no black strip beside the camera hole
        final FrameLayout f = new FrameLayout(a);
        f.addView(new Waves(a), new FrameLayout.LayoutParams(-1, -1));
        final LinearLayout l = new LinearLayout(a);
        l.setOrientation(LinearLayout.VERTICAL); l.setGravity(Gravity.CENTER_HORIZONTAL); l.setPadding(dp(a, 24), dp(a, 84), dp(a, 24), dp(a, 44));
        f.addView(l, new FrameLayout.LayoutParams(-1, -1));
        a.setContentView(f);
        final WindowInsetsController c = a.getWindow().getInsetsController();
        if (c != null) { c.hide(WindowInsets.Type.systemBars()); c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); }
        return l;
    }
    static TextView text(LinearLayout l, String s, float z, boolean bold) {
        final TextView t = new TextView(l.getContext());
        t.setText(s); t.setTextSize(z); t.setTextColor(0xffffffff); t.setGravity(Gravity.CENTER); t.setMaxLines(2); t.setEllipsize(android.text.TextUtils.TruncateAt.END); t.setTypeface(Typeface.create(bold ? "sans-serif-medium" : "sans-serif", Typeface.NORMAL));
        l.addView(t, new LinearLayout.LayoutParams(-1, -2));
        return t;
    }
    static void space(LinearLayout l) { l.addView(new View(l.getContext()), new LinearLayout.LayoutParams(1, 0, 1)); }
    static TextView pill(LinearLayout l, String s, int back, int fore, float w, Runnable r) {
        final TextView t = new TextView(l.getContext());
        final GradientDrawable g = new GradientDrawable();
        g.setColor(back); g.setCornerRadius(dp(l.getContext(), 40));
        t.setBackground(g); t.setText(s); t.setTextColor(fore); t.setTextSize(18); t.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL)); t.setGravity(Gravity.CENTER); t.setContentDescription(s);
        final LinearLayout.LayoutParams p = l.getOrientation() == LinearLayout.VERTICAL ? new LinearLayout.LayoutParams(-1, dp(l.getContext(), 62)) : new LinearLayout.LayoutParams(0, dp(l.getContext(), 62), w);
        p.setMargins(dp(l.getContext(), 6), dp(l.getContext(), 6), dp(l.getContext(), 6), dp(l.getContext(), 6));
        t.setOnClickListener(v -> r.run());
        l.addView(t, p);
        return t;
    }
    static LinearLayout line(LinearLayout l) { final LinearLayout r = new LinearLayout(l.getContext()); r.setGravity(Gravity.CENTER); l.addView(r, new LinearLayout.LayoutParams(-1, -2)); return r; }

    /** a round button with a sign in it and its name below */
    static Round round(LinearLayout l, int sign, String name, int back, Runnable r) {
        final Context c = l.getContext();
        final LinearLayout b = new LinearLayout(c); b.setOrientation(LinearLayout.VERTICAL); b.setGravity(Gravity.CENTER_HORIZONTAL); b.setPadding(0, dp(c, 8), 0, dp(c, 8));
        final Round v = new Round(c, sign, back); b.addView(v, new LinearLayout.LayoutParams(dp(c, 72), dp(c, 72)));
        v.label = new TextView(c); v.label.setText(name); v.label.setTextColor(0xffffffff); v.label.setTextSize(14); v.label.setGravity(Gravity.CENTER); v.label.setMaxLines(1); v.label.setEllipsize(android.text.TextUtils.TruncateAt.END); v.label.setPadding(0, dp(c, 7), 0, 0);
        b.addView(v.label, new LinearLayout.LayoutParams(-1, -2));
        b.setContentDescription(name); b.setClickable(true); b.setOnClickListener(x -> r.run());
        l.addView(b, new LinearLayout.LayoutParams(0, -2, 1));
        return v;
    }
    /** one key of the number pad: a round plate with the digit on it */
    static void key(LinearLayout l, char k, Runnable r) {
        final Context c = l.getContext(); final FrameLayout f = new FrameLayout(c); final TextView t = new TextView(c); final GradientDrawable g = new GradientDrawable(); g.setShape(GradientDrawable.OVAL); g.setColor(SOFT);
        t.setBackground(g); t.setText("" + k); t.setTextColor(0xffffffff); t.setTextSize(28); t.setGravity(Gravity.CENTER); t.setOnClickListener(v -> r.run());
        f.addView(t, new FrameLayout.LayoutParams(dp(c, 64), dp(c, 64), Gravity.CENTER)); final LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, dp(c, 74), 1); l.addView(f, p);
    }

    static final class Round extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG); private final int sign, back; private boolean on; TextView label;
        Round(Context c, int sign, int back) { super(c); this.sign = sign; this.back = back; setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO); }
        void state(boolean on, String name) { if (this.on != on) { this.on = on; invalidate(); } label.setText(name); ((View) getParent()).setContentDescription(name); }
        @Override protected void onDraw(Canvas c) {
            final float w = getWidth(), u = w / 72; c.translate(w / 2, w / 2); c.scale(u, u);
            p.setStyle(Paint.Style.FILL); p.setColor(on ? 0xffffffff : back); c.drawCircle(0, 0, 36, p);
            final int ink = on ? 0xff14161b : 0xffffffff; p.setColor(ink); p.setStrokeCap(Paint.Cap.ROUND); p.setStrokeJoin(Paint.Join.ROUND); p.setStrokeWidth(3.4f);
            final Path q = new Path();
            if (sign == PHONE || sign == END) { c.rotate(sign == END ? 135 : 0); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(7.4f); q.moveTo(-9.5f, -9.5f); q.quadTo(-7.5f, 7.5f, 9.5f, 9.5f); c.drawPath(q, p); p.setStyle(Paint.Style.FILL); c.save(); c.translate(-8.5f, -10.5f); c.rotate(-20); c.drawRoundRect(-5.6f, -6, 5, 6, 4, 4, p); c.restore(); c.save(); c.translate(10.5f, 8.5f); c.rotate(-70); c.drawRoundRect(-5.6f, -6, 5, 6, 4, 4, p); c.restore(); }
            else if (sign == MIC) { c.drawRoundRect(-5.5f, -16, 5.5f, 4, 5.5f, 5.5f, p); p.setStyle(Paint.Style.STROKE); c.drawArc(-10.5f, -12.5f, 10.5f, 8.5f, 0, 180, false, p); c.drawLine(0, 8.5f, 0, 14.5f, p); c.drawLine(-5, 14.5f, 5, 14.5f, p); p.setStrokeWidth(7.5f); p.setColor(on ? 0xffffffff : back | 0xff000000); if (on) { c.drawLine(-13, -14, 13, 14, p); p.setStrokeWidth(3.4f); p.setColor(ink); c.drawLine(-13, -14, 13, 14, p); } }
            else if (sign == LOUD) { q.moveTo(-15, -5); q.lineTo(-9, -5); q.lineTo(-1, -12); q.lineTo(-1, 12); q.lineTo(-9, 5); q.lineTo(-15, 5); q.close(); c.drawPath(q, p); p.setStyle(Paint.Style.STROKE); c.drawArc(-6.5f, -6.5f, 6.5f, 6.5f, -42, 84, false, p); c.drawArc(-12.5f, -12.5f, 12.5f, 12.5f, -42, 84, false, p); }
            else if (sign == KEYS) { for (int i = 0; i < 9; i++) c.drawCircle((i % 3 - 1) * 10, (i / 3 - 1) * 10, 3.2f, p); }
            else if (sign == HOLD) { c.drawRoundRect(-9.5f, -12, -3, 12, 2.4f, 2.4f, p); c.drawRoundRect(3, -12, 9.5f, 12, 2.4f, 2.4f, p); }
            else { q.moveTo(-7, -12); q.lineTo(12, 0); q.lineTo(-7, 12); q.close(); c.drawPath(q, p); }
        }
    }

    /** dark folded light, standing still so that it costs no battery */
    private static final class Waves extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        Waves(Context c) { super(c); }
        @Override protected void onDraw(Canvas c) {
            final float w = getWidth(), h = getHeight(); p.setShader(new LinearGradient(0, 0, 0, h, 0xff1b2a6b, 0xff0a0d22, Shader.TileMode.CLAMP)); c.drawRect(0, 0, w, h, p);
            final int[][] k = {{0xff32408f, 0xff141a45}, {0xff4a3596, 0xff1b1446}, {0xff6b2f86, 0xff230f3a}, {0xff1d4f93, 0xff0a1838}}; final float[] y = {.20f, .42f, .63f, .84f};
            for (int i = 0; i < 4; i++) { final float t = y[i] * h, s = (i % 2 == 0 ? 1 : -1) * h * .09f; final Path q = new Path(); q.moveTo(0, t + s); q.cubicTo(w * .35f, t - s * 1.7f, w * .6f, t + s * 1.9f, w, t - s); q.lineTo(w, h); q.lineTo(0, h); q.close(); p.setShader(new LinearGradient(0, t - h * .08f, 0, t + h * .38f, k[i][0], k[i][1], Shader.TileMode.CLAMP)); c.drawPath(q, p); }
        }
    }
}
