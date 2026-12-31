package com.ceonandi.dottios;

import android.database.ContentObserver;
import android.database.Cursor;
import android.net.Uri;
import android.telephony.SmsManager;
import java.util.ArrayList;
import java.util.List;

/** Text messages. The phone's own messages app stays in charge: it receives and stores them, also picture messages, and DottiOS reads the same list. */
final class Texts {
    static boolean ok() { return App.has("android.permission.READ_SMS"); }
    private static boolean on;
    static void watch() {
        if (on || !ok()) return;
        on = true;
        App.it.getContentResolver().registerContentObserver(Uri.parse("content://sms"), true, new ContentObserver(App.main) { @Override public void onChange(boolean s) { App.main.removeCallbacks(later); App.main.postDelayed(later, 400); } });
    }
    private static final Runnable later = () -> App.run(App.bg, () -> { Apps.stats(); Pages.fresh(30); });

    static int unread() { if (!ok()) return 0; try (Cursor c = App.it.getContentResolver().query(Uri.parse("content://sms/inbox"), new String[]{"_id"}, "read=0", null, null)) { return c == null ? 0 : c.getCount(); } catch (Exception e) { return 0; } }

    /** newest message of every conversation: thread, number, text, time, read, who wrote it */
    static List<String[]> threads() {
        final List<String[]> r = new ArrayList<>();
        final java.util.HashSet<String> had = new java.util.HashSet<>();
        try (Cursor c = App.it.getContentResolver().query(Uri.parse("content://sms"), new String[]{"thread_id", "address", "body", "date", "read", "type"}, null, null, "date DESC LIMIT 3000")) {
            while (c != null && c.moveToNext() && r.size() < 200) if (had.add(c.getString(0))) r.add(new String[]{c.getString(0), c.getString(1) == null ? "" : c.getString(1), c.getString(2) == null ? "" : c.getString(2), c.getString(3), c.getString(4), c.getString(5)});
        }
        return r;
    }
    static List<String[]> thread(String id) {
        final List<String[]> r = new ArrayList<>();
        try (Cursor c = App.it.getContentResolver().query(Uri.parse("content://sms"), new String[]{"address", "body", "date", "type"}, "thread_id=?", new String[]{id}, "date DESC LIMIT 120")) {
            while (c != null && c.moveToNext()) r.add(0, new String[]{c.getString(0) == null ? "" : c.getString(0), c.getString(1) == null ? "" : c.getString(1), c.getString(2), c.getString(3)});
        }
        return r;
    }
    static void send(String to, String text) {
        final SmsManager m = App.it.getSystemService(SmsManager.class);
        final ArrayList<String> p = m.divideMessage(text);
        if (p.size() == 1) m.sendTextMessage(to, null, text, null, null); else m.sendMultipartTextMessage(to, null, p, null, null);
    }
}
