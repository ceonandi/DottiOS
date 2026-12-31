package com.ceonandi.dottios;

/** Writes one page in the small language that src/phone.c draws. */
final class P {
    private final StringBuilder s = new StringBuilder();
    private final int app;
    P(int app, String id, String flags, String title) { this.app = app; s.append(app).append('\t').append(id).append('\t').append(flags).append('\t').append(clean(title)).append('\n'); }
    static String clean(String t) { return t == null ? "" : t.replaceAll("[\\t\\n\\r\\x1f]+", " ").trim(); }
    private P line(char k, Object... c) { s.append(k).append(' '); for (int i = 0; i < c.length; i++) s.append(i > 0 ? "\t" : "").append(clean(String.valueOf(c[i]))); s.append('\n'); return this; }
    P head(String t) { return line('H', t); }
    P text(String t) { return line('P', t); }
    P big(String t) { return line('D', t); }
    P mid(String t) { return line('d', t); }
    P face(String icon) { return line('A', icon); }
    P row(String act, String icon, String title, String sub, String right) { return line('R', act, icon, title, sub, right); }
    P row(String act, String icon, String title, String sub) { return row(act, icon, title, sub, ""); }
    P sw(String act, String icon, String title, String sub, boolean on) { return line('S', act, icon, title, sub, on ? 1 : 0); }
    P btn(String act, String t, boolean main) { return line('B', act, t, main ? 1 : 0); }
    P btns(String a, String t, String b, String u) { return line('B', a, t, 1, b, u); }
    P field(String key, String hint, String val, String live) { return line('F', key, hint, val, live); }
    P say(boolean me, String t, String when) { return line('M', me ? 1 : 0, t, when); }
    P round(String... c) { return line('O', (Object[]) c); }
    P keys(String number) { return line('K', number); }
    P write(String act, String hint) { return line('Y', act, hint); }
    void show() { Core.tell(1, s.toString()); }
}
