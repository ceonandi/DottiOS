package com.ceonandi.dottios;

import android.content.Context;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

/** Words in the language DottiOS is set to, for what Android shows itself: calls, alarms, notifications. The list is the same one DottiOS uses (tools/lang.txt).
    The language is kept where it can be read before the phone is unlocked for the first time. */
final class T {
    private static Map<String, String> words;
    private static int have = -1;

    static void lang(int l, int h24) { Ring.box(App.it).edit().putBoolean("h24", h24 != 0).apply(); final int old = of(App.it); Ring.box(App.it).edit().putInt("lang", l).apply(); if (old != l) synchronized (T.class) { words = null; } }
    /** the time the way DottiOS shows it */
    static String clock(Context c) { return new java.text.SimpleDateFormat(Ring.box(c).getBoolean("h24", true) ? "H:mm" : "h:mm", java.util.Locale.ROOT).format(new java.util.Date()); }
    static int of(Context c) { try { return Ring.box(c).getInt("lang", 0); } catch (Exception e) { return 0; } }
    static synchronized String t(Context c, String s) {
        final int l = of(c);
        if (l <= 0 || l > 2) return s;
        if (words == null || have != l) {
            final Map<String, String> m = new HashMap<>();
            try (BufferedReader r = new BufferedReader(new InputStreamReader(c.getAssets().open("lang.txt"), StandardCharsets.UTF_8))) { String x; while ((x = r.readLine()) != null) { final String[] f = x.split("\\|", -1); if (f.length == 3 && !f[l].isEmpty()) m.put(f[0], f[l]); } } catch (Exception ignored) { }
            words = m; have = l;
        }
        final String o = words.get(s);
        return o == null ? s : o;
    }
    static String t(String s) { return t(App.it, s); }
    /** every % in the sentence is replaced by the next word */
    static String f(String s, Object... a) { String o = t(s); for (Object x : a) { final int k = o.indexOf('%'); if (k < 0) break; o = o.substring(0, k) + String.valueOf(x).replace('%', '\u0001') + o.substring(k + 1); } return o.replace('\u0001', '%'); }
}
