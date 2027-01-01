package com.ceonandi.dottios;

import android.content.ContentUris;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.CalendarContract;
import java.util.TimeZone;

/** The phone's own calendars, shown in DottiCalendar. */
final class Dates {
    static void send() {
        if (!App.has("android.permission.READ_CALENDAR")) return;
        App.run(App.bg, () -> {
            final long now = System.currentTimeMillis(), D = 86400000L;
            final Uri.Builder u = CalendarContract.Instances.CONTENT_URI.buildUpon();
            ContentUris.appendId(u, now - 35 * D); ContentUris.appendId(u, now + 100 * D);
            final StringBuilder s = new StringBuilder();
            try (Cursor c = App.it.getContentResolver().query(u.build(), new String[]{"event_id", "title", "begin", "end", "allDay", "displayColor"}, "visible=1", null, "begin ASC")) {
                int n = 0;
                while (c != null && c.moveToNext() && n < 300) {
                    final boolean all = c.getInt(4) != 0; final long b = c.getLong(2), e = c.getLong(3);
                    final long local = all ? b : b + TimeZone.getDefault().getOffset(b);
                    final int days = all ? (int) Math.max(1, Math.min(14, (e - b) / D)) : 1;
                    for (int d = 0; d < days && n < 300; d++, n++) s.append(Math.floorDiv(local, D) + d).append('\t').append(all ? -1 : Math.floorMod(local, D) / 60000).append('\t').append(Integer.toHexString(c.getInt(5) & 0xffffff)).append('\t').append(c.getString(0)).append('\t').append(P.clean(c.getString(1) == null ? T.t("Event") : c.getString(1))).append('\n');
                }
            }
            Core.tell(5, s.toString());
        });
    }
    static void open(Host h, String id) { h.go(new Intent(Intent.ACTION_VIEW, ContentUris.withAppendedId(CalendarContract.Events.CONTENT_URI, Long.parseLong(id))), true); }
    static void add(Host h, int day) { final long t = day * 86400000L + 10 * 3600000L; h.go(new Intent(Intent.ACTION_INSERT, CalendarContract.Events.CONTENT_URI).putExtra(CalendarContract.EXTRA_EVENT_BEGIN_TIME, t - TimeZone.getDefault().getOffset(t)), true); }
}
