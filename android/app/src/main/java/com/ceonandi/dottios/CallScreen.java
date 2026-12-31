package com.ceonandi.dottios;

import android.app.Activity;
import android.os.Bundle;
import android.telecom.Call;
import android.telecom.CallAudioState;
import android.widget.LinearLayout;
import android.widget.TextView;

/** Who is calling, and the buttons for a call. */
public final class CallScreen extends Activity {
    private static CallScreen it;
    private int shown = -99;
    private TextView time, mute, loud, hold;
    private boolean keys;
    private final Runnable tick = new Runnable() { public void run() { final Call c = Calls.now(); if (time != null && c != null && c.getState() == Call.STATE_ACTIVE) { final long s = Math.max(0, (System.currentTimeMillis() - c.getDetails().getConnectTimeMillis()) / 1000); time.setText(String.format(java.util.Locale.ROOT, "%d:%02d", s / 60, s % 60)); } App.main.postDelayed(this, 500); } };

    @Override protected void onCreate(Bundle b) { super.onCreate(b); it = this; draw(); App.main.post(tick); }
    @Override protected void onDestroy() { App.main.removeCallbacks(tick); if (it == this) it = null; super.onDestroy(); }
    static void fresh() { final CallScreen s = it; if (s == null) return; final Call c = Calls.now(); if (c == null) { s.finish(); return; } if (c.getState() != s.shown) s.draw(); s.marks(); }
    private void marks() { final CallAudioState a = Calls.it == null ? null : Calls.it.getCallAudioState(); if (a == null || mute == null) return; mute.setText(a.isMuted() ? "Muted" : "Mute"); loud.setText(a.getRoute() == CallAudioState.ROUTE_SPEAKER ? "Speaker on" : "Speaker"); }

    private void draw() {
        final Call c = Calls.now();
        if (c == null) { finish(); return; }
        shown = c.getState();
        final boolean in = shown == Call.STATE_RINGING;
        final LinearLayout l = Look.screen(this, Look.TEAL);
        Look.text(l, Calls.who(c), 34, true);
        time = Look.text(l, in ? "Incoming call" : shown == Call.STATE_DIALING || shown == Call.STATE_CONNECTING ? "Calling" : shown == Call.STATE_HOLDING ? "On hold" : shown == Call.STATE_DISCONNECTED ? "Call ended" : "", 20, false);
        Look.space(l);
        mute = null;
        if (in) { final LinearLayout r = Look.line(l); Look.pill(r, "Decline", Look.RED, 0xffffffff, 1, Calls::end); Look.pill(r, "Answer", Look.GREEN, 0xffffffff, 1, Calls::answer); return; }
        if (keys) for (String row : new String[]{"123", "456", "789", "*0#"}) { final LinearLayout r = Look.line(l); for (char k : row.toCharArray()) Look.pill(r, "" + k, 0x33000000, 0xffffffff, 1, () -> { c.playDtmfTone(k); App.main.postDelayed(c::stopDtmfTone, 180); }); }
        final LinearLayout r = Look.line(l);
        mute = Look.pill(r, "Mute", 0x33000000, 0xffffffff, 1, () -> { if (Calls.it != null) Calls.it.setMuted(!Calls.it.getCallAudioState().isMuted()); });
        loud = Look.pill(r, "Speaker", 0x33000000, 0xffffffff, 1, () -> { if (Calls.it != null) Calls.it.setAudioRoute(Calls.it.getCallAudioState().getRoute() == CallAudioState.ROUTE_SPEAKER ? CallAudioState.ROUTE_WIRED_OR_EARPIECE : CallAudioState.ROUTE_SPEAKER); });
        final LinearLayout q = Look.line(l);
        Look.pill(q, "Keypad", 0x33000000, 0xffffffff, 1, () -> { keys = !keys; draw(); });
        hold = Look.pill(q, shown == Call.STATE_HOLDING ? "Go on" : "Hold", 0x33000000, 0xffffffff, 1, () -> { if (c.getState() == Call.STATE_HOLDING) c.unhold(); else c.hold(); });
        Look.pill(l, "End call", Look.RED, 0xffffffff, 1, Calls::end);
        marks();
    }
}
