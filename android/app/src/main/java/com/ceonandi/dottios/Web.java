package com.ceonandi.dottios;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;

/** Small requests DottiOS makes itself: updates, the app list, the weather. Always over https. */
final class Web {
    private static HttpURLConnection open(String u) throws IOException {
        if (!u.startsWith("https://")) throw new IOException("not https");
        final HttpURLConnection c = (HttpURLConnection) new URL(u).openConnection();
        c.setConnectTimeout(15000); c.setReadTimeout(25000); c.setRequestProperty("User-Agent", "DottiOS (github.com/ceonandi/DottiOS)");
        if (c.getResponseCode() != 200) { final int k = c.getResponseCode(); c.disconnect(); throw new IOException("answer " + k); }
        return c;
    }
    static byte[] bytes(String u, int max) throws IOException { final HttpURLConnection c = open(u); try (InputStream i = c.getInputStream()) { return i.readNBytes(max); } finally { c.disconnect(); } }
    /** a second try after a moment: phones change networks all the time */
    static String text(String u) throws IOException {
        byte[] b; try { b = bytes(u, 6 << 20); } catch (IOException e) { android.os.SystemClock.sleep(1500); b = bytes(u, 6 << 20); }
        return new String(b, java.nio.charset.StandardCharsets.UTF_8);
    }
    interface Step { void at(int percent); }
    static void file(String u, File to, Step s) throws IOException {
        final HttpURLConnection c = open(u); final long n = c.getContentLengthLong(); long at = 0; int last = -1;
        try (InputStream i = c.getInputStream(); FileOutputStream o = new FileOutputStream(to)) { final byte[] b = new byte[65536]; int k; while ((k = i.read(b)) > 0) { o.write(b, 0, k); at += k; final int p = n > 0 ? (int) (at * 100 / n) : 0; if (p / 5 != last / 5) { last = p; s.at(p); } } } finally { c.disconnect(); }
        if (n > 0 && at != n) throw new IOException("cut off");
    }
}
