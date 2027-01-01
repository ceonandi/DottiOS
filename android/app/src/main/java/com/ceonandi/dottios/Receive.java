package com.ceonandi.dottios;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.provider.OpenableColumns;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.util.ArrayList;

/** "Share" and "Open with" from other apps: words become a note, files are copied into Download/DottiOS. */
public final class Receive extends Activity {
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        final Intent i = getIntent(); final ArrayList<Uri> l = new ArrayList<>();
        if (Intent.ACTION_SEND_MULTIPLE.equals(i.getAction())) { final ArrayList<Uri> m = i.getParcelableArrayListExtra(Intent.EXTRA_STREAM); if (m != null) l.addAll(m); }
        else if (Intent.ACTION_SEND.equals(i.getAction())) { final Uri u = i.getParcelableExtra(Intent.EXTRA_STREAM); if (u != null) l.add(u); }
        else if (i.getData() != null) l.add(i.getData());
        startActivity(new Intent(this, Host.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        final String words = i.getStringExtra(Intent.EXTRA_TEXT);
        if (l.isEmpty()) { if (words != null) App.main.postDelayed(() -> Core.tell(12, "0\t" + (words.length() > 1900 ? words.substring(0, 1900) : words).replace('\t', ' ')), 600); finish(); return; }
        if (!Environment.isExternalStorageManager()) { App.main.postDelayed(() -> Core.tell(21, "8\tAllow file access first"), 600); finish(); return; }
        // the right to read these files belongs to this screen, so it stays until they are copied
        final Uri[] all = l.toArray(new Uri[0]);
        App.run(App.net, () -> {
            int ok = 0; boolean pic = true;
            final File d = new File(Environment.getExternalStorageDirectory(), "Download/DottiOS"); d.mkdirs();
            for (Uri u : all) try {
                if (!"content".equals(u.getScheme())) continue;                              // never a path another app made up
                String n = T.t("Shared file"); try (Cursor c = getContentResolver().query(u, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) { if (c != null && c.moveToFirst() && c.getString(0) != null) n = c.getString(0); } catch (Exception ignored) { }
                n = n.replaceAll("[\\\\/:*?\"<>|\\x00-\\x1f]", "-"); while (n.startsWith(".")) n = n.substring(1); if (n.isEmpty()) n = T.t("Shared file"); if (n.length() > 100) n = n.substring(n.length() - 100);
                final int p = n.lastIndexOf('.'); final String a = p > 0 ? n.substring(0, p) : n, x = p > 0 ? n.substring(p) : "";
                File to = new File(d, n); for (int k = 2; to.exists(); k++) to = new File(d, a + " " + k + x);
                final File part = new File(to.getPath() + ".part");
                try (InputStream in = getContentResolver().openInputStream(u); FileOutputStream o = new FileOutputStream(part)) { final byte[] q = new byte[65536]; int k; while ((k = in.read(q)) > 0) o.write(q, 0, k); }
                if (part.renameTo(to)) { ok++; final String t = Shared.type(to.getName()); pic &= t.startsWith("image/") || t.startsWith("video/"); android.media.MediaScannerConnection.scanFile(App.it, new String[]{to.getPath()}, null, null); }
            } catch (Exception e) { android.util.Log.w("DottiOS", "share", e); }
            if (ok > 0) { Core.tell(21, (pic ? "9" : "8") + "\tSaved in Download, DottiOS"); final boolean g = pic; App.main.postDelayed(() -> Core.tell(12, g ? "2\t" : "1\t"), 700); } else Core.tell(21, "8\tThat file could not be read");
            runOnUiThread(this::finish);
        });
    }
}
