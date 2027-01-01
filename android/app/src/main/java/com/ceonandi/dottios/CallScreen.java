package com.ceonandi.dottios;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.PowerManager;
import android.telecom.Call;
import android.telecom.CallAudioState;
import android.widget.LinearLayout;
import android.widget.TextView;

/** Who is calling, and the buttons for a call. */
public final class CallScreen extends Activity {
    private static CallScreen it;
    private String shown = "";
    private TextView time;
    private Look.Round mute, loud;
    static boolean front;
    private boolean keys;
    private PowerManager.WakeLock ear;
    private int told = -2;
    private final Runnable tick = new Runnable() { public void run() { final Call c = Calls.now(); if (time != null && c != null && c.getState() == Call.STATE_ACTIVE) { final long s = Math.max(0, (System.currentTimeMillis() - c.getDetails().getConnectTimeMillis()) / 1000); time.setText(s < 3600 ? String.format(java.util.Locale.ROOT, "%d:%02d", s / 60, s % 60) : String.format(java.util.Locale.ROOT, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60)); } App.main.postDelayed(this, 500); } };

    @Override protected void onCreate(Bundle b) { super.onCreate(b); it = this; draw(); answer(getIntent()); }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); setIntent(i); answer(i); fresh(); }
    /** the "Answer" button of the notification opens this page too */
    private void answer(Intent i) { if (i != null && "answer".equals(i.getAction())) { i.setAction(null); Calls.answer(); } }
    @Override protected void onStart() { super.onStart(); front = true; App.main.removeCallbacks(tick); App.main.post(tick); near(); Calls.tell(); }
    @Override protected void onStop() { front = false; App.main.removeCallbacks(tick); near(); super.onStop(); }
    @Override protected void onDestroy() { App.main.removeCallbacks(tick); front = false; near(); if (it == this) it = null; super.onDestroy(); }
    @Override public void onBackPressed() { final Call c = Calls.now(); if (c == null || c.getState() != Call.STATE_RINGING) super.onBackPressed(); }

    static void fresh() { final CallScreen s = it; if (s == null) return; final Call c = Calls.now(); if (c == null) { s.finish(); return; } if (!s.look(c).equals(s.shown)) s.draw(); s.marks(); s.near(); }
    /** everything the page depends on: when this changes, it is drawn again */
    private String look(Call c) { return c.getState() + "," + Calls.who(c) + "," + Calls.canHold(c) + "," + Calls.all.size() + "," + keys; }
    private void marks() {
        final CallAudioState a = Calls.it == null ? null : Calls.it.getCallAudioState();
        if (a == null || mute == null) return;
        mute.state(a.isMuted(), T.t("Mute")); loud.state(a.getRoute() == CallAudioState.ROUTE_SPEAKER, T.t(a.getRoute() == CallAudioState.ROUTE_BLUETOOTH ? "Bluetooth" : "Speaker"));
    }

    /** while the phone is at the ear the proximity sensor turns the screen off. Not with the speaker on, and not while it still rings */
    private void near() {
        final Call c = Calls.now(); final CallAudioState a = Calls.it == null ? null : Calls.it.getCallAudioState(); final int s = c == null ? -1 : c.getState();
        final boolean want = front && a != null && a.getRoute() == CallAudioState.ROUTE_EARPIECE && (s == Call.STATE_ACTIVE || s == Call.STATE_DIALING || s == Call.STATE_CONNECTING);
        final int w = a == null ? -1 : a.getRoute() * 100 + (want ? 1 : 0);
        if (w != told) { told = w; android.util.Log.i("DottiOS", "call: state " + s + ", route " + (a == null ? -1 : a.getRoute()) + " of " + (a == null ? 0 : a.getSupportedRouteMask()) + ", page in front " + front + ", sensor " + getSystemService(PowerManager.class).isWakeLockLevelSupported(PowerManager.PROXIMITY_SCREEN_OFF_WAKE_LOCK)); }
        if (want == (ear != null)) return;
        try {
            if (want) { final PowerManager p = getSystemService(PowerManager.class); if (!p.isWakeLockLevelSupported(PowerManager.PROXIMITY_SCREEN_OFF_WAKE_LOCK)) return; ear = p.newWakeLock(PowerManager.PROXIMITY_SCREEN_OFF_WAKE_LOCK, "DottiOS:ear"); ear.setReferenceCounted(false); ear.acquire(4 * 3600000L); }
            else { ear.release(PowerManager.RELEASE_FLAG_WAIT_FOR_NO_PROXIMITY); ear = null; }
        } catch (RuntimeException e) { ear = null; }
    }

    private void draw() {
        final Call c = Calls.now();
        if (c == null) { finish(); return; }
        shown = look(c);
        final int s = c.getState(); final boolean in = s == Call.STATE_RINGING;
        final LinearLayout l = Look.screen(this);
        time = Look.text(l, T.t(in ? "Incoming call" : s == Call.STATE_DIALING || s == Call.STATE_CONNECTING ? "Calling" : s == Call.STATE_HOLDING ? "On hold" : s == Call.STATE_DISCONNECTED || s == Call.STATE_DISCONNECTING ? "Call ended" : "Connected"), 18, false);
        Look.text(l, Calls.who(c), 34, true);
        final Call o = Calls.other(c); if (o != null) Look.text(l, T.t("On hold") + ": " + Calls.who(o), 15, false);
        Look.space(l);
        mute = loud = null;
        if (in) { final LinearLayout r = Look.line(l); Look.round(r, Look.END, T.t("Decline"), Look.RED, Calls::end); Look.round(r, Look.PHONE, T.t("Answer"), Look.GREEN, Calls::answer); return; }
        if (keys) for (String row : new String[]{"123", "456", "789", "*0#"}) { final LinearLayout r = Look.line(l); for (char k : row.toCharArray()) Look.key(r, k, () -> { c.playDtmfTone(k); App.main.postDelayed(c::stopDtmfTone, 180); }); }
        final LinearLayout r = Look.line(l);
        mute = Look.round(r, Look.MIC, T.t("Mute"), Look.SOFT, () -> { if (Calls.it != null && Calls.it.getCallAudioState() != null) Calls.it.setMuted(!Calls.it.getCallAudioState().isMuted()); });
        Look.round(r, Look.KEYS, T.t("Keypad"), Look.SOFT, () -> { keys = !keys; draw(); });
        loud = Look.round(r, Look.LOUD, T.t("Speaker"), Look.SOFT, () -> { if (Calls.it != null && Calls.it.getCallAudioState() != null) Calls.it.setAudioRoute(Calls.it.getCallAudioState().getRoute() == CallAudioState.ROUTE_SPEAKER ? CallAudioState.ROUTE_WIRED_OR_EARPIECE : CallAudioState.ROUTE_SPEAKER); });
        final LinearLayout q = Look.line(l);
        if (s == Call.STATE_HOLDING || Calls.canHold(c)) Look.round(q, s == Call.STATE_HOLDING ? Look.GO : Look.HOLD, T.t(s == Call.STATE_HOLDING ? "Go on" : "Hold"), Look.SOFT, () -> { if (c.getState() == Call.STATE_HOLDING) c.unhold(); else c.hold(); });
        Look.round(q, Look.END, T.t("End call"), Look.RED, Calls::end);
        marks();
    }
}
