package com.ceonandi.dottios;

import android.app.Notification;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.role.RoleManager;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.telecom.Call;
import android.telecom.CallAudioState;
import android.telecom.InCallService;
import android.telecom.TelecomManager;
import android.telecom.VideoProfile;
import java.util.List;

/** The call screen. Android only uses it when the person made DottiOS the phone app. Emergency calls always go through the phone's own app. */
public final class Calls extends InCallService {
    static volatile Calls it;
    static final List<Call> all = new java.util.concurrent.CopyOnWriteArrayList<>();
    private final Call.Callback watch = new Call.Callback() { @Override public void onStateChanged(Call c, int s) { log("state " + s); tell(); } @Override public void onDetailsChanged(Call c, Call.Details d) { tell(); } };

    @Override public void onCallAdded(Call c) {
        it = this; all.add(c); c.registerCallback(watch); log("added, state " + c.getState() + ", can hold " + (c.getDetails() != null && c.getDetails().can(Call.Details.CAPABILITY_HOLD)));
        final boolean in = c.getState() == Call.STATE_RINGING;
        note();
        if (!in || Core.visible) startActivity(new Intent(this, CallScreen.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        tell();
    }
    private int noted = -1;
    /** the notification changes with the call: while it rings it can be answered or declined, later only ended */
    private void note() {
        final Call c = now(); if (c == null) return; final boolean in = c.getState() == Call.STATE_RINGING, quiet = !in || Core.visible || CallScreen.front; final int k = (in ? 1 : 0) + (quiet ? 2 : 0) + all.indexOf(c) * 4 + who(c).hashCode() * 64; if (k == noted) return; noted = k;
        final Intent i = new Intent(this, CallScreen.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        final PendingIntent go = PendingIntent.getActivity(this, 11, i, PendingIntent.FLAG_IMMUTABLE), yes = PendingIntent.getActivity(this, 12, new Intent(i).setAction("answer"), PendingIntent.FLAG_IMMUTABLE), no = PendingIntent.getBroadcast(this, 13, new Intent(this, End.class), PendingIntent.FLAG_IMMUTABLE);
        App.channel(this, "call", T.t("Incoming call"), NotificationManager.IMPORTANCE_HIGH); App.channel(this, "calling", T.t("Calls"), NotificationManager.IMPORTANCE_LOW);
        // once the call page is on the screen, nothing may pop up over it
        final Notification.Builder b = new Notification.Builder(this, quiet ? "calling" : "call").setSmallIcon(R.drawable.ic_dot).setContentTitle(who(c)).setContentText(T.t(in ? "Incoming call" : "Call")).setCategory(Notification.CATEGORY_CALL).setOngoing(true).setOnlyAlertOnce(!in).setVisibility(Notification.VISIBILITY_PUBLIC).setContentIntent(go).setFullScreenIntent(quiet ? null : go, !quiet)
            .addAction(new Notification.Action.Builder(null, T.t(in ? "Decline" : "End call"), no).build());
        if (in) b.addAction(new Notification.Action.Builder(null, T.t("Answer"), yes).build());
        getSystemService(NotificationManager.class).notify(9, b.build());
    }
    public static final class End extends android.content.BroadcastReceiver { @Override public void onReceive(android.content.Context c, Intent i) { end(); } }
    @Override public void onCallRemoved(Call c) { final android.telecom.DisconnectCause w = c.getDetails() == null ? null : c.getDetails().getDisconnectCause(); log("removed, cause " + (w == null ? -1 : w.getCode())); c.unregisterCallback(watch); all.remove(c); if (all.isEmpty()) { getSystemService(NotificationManager.class).cancel(9); noted = -1; it = null; } tell(); }
    @Override public void onDestroy() { log("service gone, calls " + all.size()); all.clear(); try { getSystemService(NotificationManager.class).cancel(9); } catch (Exception ignored) { } if (it == this) it = null; tell(); super.onDestroy(); }
    @Override public void onCallAudioStateChanged(CallAudioState s) { tell(); }
    static boolean canHold(Call c) { final Call.Details d = c.getDetails(); return c.getState() == Call.STATE_ACTIVE && d != null && d.can(Call.Details.CAPABILITY_HOLD); }
    static Call other(Call c) { for (Call o : all) if (o != c && o.getState() == Call.STATE_HOLDING) return o; return null; }
    static void tell() { App.main.post(() -> { final Calls s = it; if (s != null) s.note(); bar(false); CallScreen.fresh(); }); }

    /** never a number or a name: only what happened, so that a problem can be found later */
    private static void log(String s) { android.util.Log.i("DottiOS", "call: " + s); }
    private static String told = "";
    /** DottiOS shows a running call at the top of its own screen. A tap there opens the call page again */
    static void bar(boolean again) {
        final Call c = now(); final int s = c == null ? -1 : c.getState();
        final int k = s == Call.STATE_RINGING ? 1 : s == Call.STATE_ACTIVE ? 3 : s == Call.STATE_HOLDING ? 4 : s == Call.STATE_DIALING || s == Call.STATE_CONNECTING ? 2 : 0;
        final long since = k == 3 ? c.getDetails().getConnectTimeMillis() : 0; final String x = k + " " + since; if (!again && x.equals(told)) return; told = x;
        Core.tell(27, k + "\t" + (k == 3 ? Math.max(0, (System.currentTimeMillis() - since) / 1000) : 0));
    }

    static Call now() { for (Call c : all) if (c.getState() == Call.STATE_RINGING) return c; for (Call c : all) if (c.getState() == Call.STATE_ACTIVE || c.getState() == Call.STATE_DIALING || c.getState() == Call.STATE_CONNECTING) return c; return all.isEmpty() ? null : all.get(0); }
    static String number(Call c) { final Uri u = c.getDetails().getHandle(); return u == null ? "" : u.getSchemeSpecificPart(); }
    static String who(Call c) { final String n = number(c), p = People.name(n); return !p.isEmpty() ? p : n.isEmpty() ? T.t("Private number") : n; }
    static void answer() { final Call c = now(); if (c != null) c.answer(VideoProfile.STATE_AUDIO_ONLY); }
    static void end() { final Call c = now(); if (c == null) return; if (c.getState() == Call.STATE_RINGING) c.reject(false, null); else c.disconnect(); }

    static boolean mine() { final RoleManager r = App.it.getSystemService(RoleManager.class); return r != null && r.isRoleHeld(RoleManager.ROLE_DIALER); }
    static boolean emergency(String n) { try { return App.it.getSystemService(android.telephony.TelephonyManager.class).isEmergencyNumber(n); } catch (Exception e) { return n.matches("112|911|999|10[4-7]"); } }

    /** needs CALL_PHONE. An emergency number is only handed to the phone's own app, with the number filled in */
    static void call(Host h, String number) {
        final String n = number.replaceAll("[^0-9+*#,;]", "");
        if (n.isEmpty()) return;
        if (emergency(n)) { h.go(new Intent(Intent.ACTION_DIAL, Uri.fromParts("tel", n, null)).setPackage(App.it.getSystemService(TelecomManager.class).getSystemDialerPackage()), true); return; }
        try { App.it.getSystemService(TelecomManager.class).placeCall(Uri.fromParts("tel", n, null), null); } catch (SecurityException e) { h.go(new Intent(Intent.ACTION_DIAL, Uri.fromParts("tel", n, null)), true); }
    }
}
