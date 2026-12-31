package com.ceonandi.dottios;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;

import java.io.InputStream;
import java.util.HashMap;

/** Nandi's own emoji. What they lack comes from the phone. Used on the DottiOS thread only. */
final class Emoji {
    private static HashMap<String, int[]> at;
    private static byte[] all;
    static final String[] seq = new String[256];

    private static byte[] read(String n) throws java.io.IOException { try (InputStream i = App.it.getAssets().open(n)) { return i.readAllBytes(); } }

    static String text(int cp) { final String s = cp >= 0x200000 ? seq[cp - 0x200000 & 255] : null; return s != null ? s : cp >= 0x200000 ? "?" : new String(Character.toChars(cp)); }

    /** draws it into a square of the given size; false when there is none */
    static boolean draw(String s, Canvas c, float x, float y, float size, Paint p) {
        try {
            if (at == null) {
                at = new HashMap<>();
                for (String l : Core.s(read("dottimoji.txt")).split("\n")) { final String[] q = l.split(" "); at.put(q[0], new int[]{Integer.parseInt(q[1]), Integer.parseInt(q[2])}); }
                all = read("dottimoji.bin");
            }
            final StringBuilder k = new StringBuilder();
            s.codePoints().forEach(q -> { if (q != 0xfe0f) k.append(k.length() > 0 ? "-" : "").append(Integer.toHexString(q)); });
            final int[] a = at.get(k.toString());
            if (a == null) return false;
            final Bitmap b = BitmapFactory.decodeByteArray(all, a[0], a[1]);
            if (b == null) return false;
            c.drawBitmap(b, null, new RectF(x, y, x + size, y + size), p);
            return true;
        } catch (Exception | OutOfMemoryError e) { if (at == null) at = new HashMap<>(); return false; }
    }
}
