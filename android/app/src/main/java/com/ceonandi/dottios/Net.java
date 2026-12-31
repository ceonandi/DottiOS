package com.ceonandi.dottios;

import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.SocketTimeoutException;
import java.net.URL;
import java.net.UnknownHostException;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import javax.net.ssl.SSLException;

/** Connections for NetSurf. Android checks the certificates; a page with a wrong one is not opened. */
final class Net {
    private static final ExecutorService pool = Executors.newFixedThreadPool(8);
    private static final ConcurrentHashMap<Integer, Boolean> live = new ConcurrentHashMap<>();

    static void cancel(int id) { live.remove(id); }

    static void get(int id, String url, byte[] body, String type, String headers) {
        live.put(id, true);
        pool.execute(() -> {
            HttpURLConnection c = null;
            try {
                if (!live.containsKey(id)) return;
                c = (HttpURLConnection) new URL(url).openConnection();
                c.setInstanceFollowRedirects(false);
                c.setConnectTimeout(15000);
                c.setReadTimeout(25000);
                c.setUseCaches(false);
                for (String h : headers.split("\n")) { final int k = h.indexOf(':'); if (k > 0 && !h.regionMatches(true, 0, "Accept-Encoding", 0, k)) c.addRequestProperty(h.substring(0, k), h.substring(k + 1).trim()); }
                if (body != null) { c.setRequestMethod("POST"); c.setDoOutput(true); c.setFixedLengthStreamingMode(body.length); if (type != null) c.setRequestProperty("Content-Type", type); c.getOutputStream().write(body); }
                final int code = c.getResponseCode();
                final StringBuilder s = new StringBuilder().append(code).append('\n');
                for (Map.Entry<String, List<String>> e : c.getHeaderFields().entrySet()) if (e.getKey() != null) for (String v : e.getValue()) if (v != null) s.append(e.getKey()).append(": ").append(v.replace('\n', ' ')).append('\n');
                final byte[] h = Core.b(s.toString());
                Core.netGot(id, 1, h, h.length);
                final InputStream i = code >= 400 ? c.getErrorStream() : c.getInputStream();
                if (i != null) {
                    final byte[] b = new byte[32768];
                    int n, at = 0;
                    while (live.containsKey(id)) { n = i.read(b, at, b.length - at); if (n < 0) break; at += n; if (at == b.length) { Core.netGot(id, 2, b, at); at = 0; } else if (i.available() == 0 && at > 0) { Core.netGot(id, 2, b, at); at = 0; } }
                    if (at > 0) Core.netGot(id, 2, b, at);
                    i.close();
                }
                Core.netGot(id, 3, null, 0);
            } catch (UnknownHostException e) { fail(id, "No internet, or this site does not exist"); }
            catch (SocketTimeoutException e) { fail(id, "The site took too long to answer"); }
            catch (SSLException e) { fail(id, "The connection to this site is not secure"); }
            catch (IOException | RuntimeException e) { fail(id, "The connection did not work"); }
            finally { live.remove(id); if (c != null) c.disconnect(); }
        });
    }
    private static void fail(int id, String why) { final byte[] b = Core.b(why); Core.netGot(id, 4, b, b.length); }
}
