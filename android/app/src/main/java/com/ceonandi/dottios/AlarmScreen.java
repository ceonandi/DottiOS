package com.ceonandi.dottios;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.widget.LinearLayout;

/** The ringing alarm, also over the lock screen. */
public final class AlarmScreen extends Activity {
    private static AlarmScreen it;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        if (Ring.on == null) { finish(); return; }
        it = this;
        final boolean timer = Ring.kind.equals("R");
        final LinearLayout l = Look.screen(this);
        Look.text(l, android.text.format.DateFormat.getTimeFormat(this).format(new java.util.Date()), 72, true);
        Look.text(l, timer ? T.t(this, "Time’s up") : Ring.label.isEmpty() ? T.t(this, "Alarm") : Ring.label, 24, false);
        Look.space(l);
        if (!timer) Look.pill(l, T.t(this, "Snooze 9 minutes"), Look.ORANGE, 0xff2b1600, 1, () -> send("snooze"));
        Look.pill(l, T.t(this, "Stop"), timer ? Look.ORANGE : Look.SOFT, timer ? 0xff2b1600 : 0xffffffff, 1, () -> send("stop"));
    }
    @Override protected void onDestroy() { if (it == this) it = null; super.onDestroy(); }
    private void send(String a) { startService(new Intent(this, Ring.class).setAction(a)); finish(); }
    static void close() { final AlarmScreen a = it; it = null; if (a != null) App.main.post(a::finish); }
    @Override public void onBackPressed() { }
}
