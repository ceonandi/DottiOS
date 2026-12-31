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
import java.util.ArrayList;
import java.util.List;

/** The call screen. Android only uses it when the person made DottiOS the phone app. Emergency calls always go through the phone's own app. */
public final class Calls extends InCallService {
    static volatile Calls it;
    static final List<Call> all = new ArrayList<>();
    private final Call.Callback watch = new Call.Callback() { @Override public void onStateChanged(Call c, int s) { tell(); } @Override public void onDetailsChanged(Call c, Call.Details d) { tell(); } };

    @Override public void onCallAdded(Call c) {
        it = this; all.add(c); c.registerCallback(watch);
        final boolean in = c.getState() == Call.STATE_RINGING;
        final PendingIntent go = PendingIntent.getActivity(this, 11, new Intent(this, CallScreen.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), PendingIntent.FLAG_IMMUTABLE);
        App.channel(this, "call", "Calls", NotificationManager.IMPORTANCE_HIGH);
        getSystemService(NotificationManager.class).notify(9, new Notification.Builder(this, "call").setSmallIcon(R.drawable.ic_dot).setContentTitle(who(c)).setContentText(in ? "Incoming call" : "Call").setCategory(Notification.CATEGORY_CALL).setOngoing(true).setVisibility(Notification.VISIBILITY_PUBLIC).setContentIntent(go).setFullScreenIntent(go, in).build());
        if (!in || Core.visible) startActivity(new Intent(this, CallScreen.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        tell();
    }
    @Override public void onCallRemoved(Call c) { c.unregisterCallback(watch); all.remove(c); if (all.isEmpty()) { getSystemService(NotificationManager.class).cancel(9); it = null; } tell(); }
    @Override public void onCallAudioStateChanged(CallAudioState s) { tell(); }
    private static void tell() { App.main.post(CallScreen::fresh); }

    static Call now() { for (Call c : all) if (c.getState() == Call.STATE_RINGING) return c; for (Call c : all) if (c.getState() == Call.STATE_ACTIVE || c.getState() == Call.STATE_DIALING || c.getState() == Call.STATE_CONNECTING) return c; return all.isEmpty() ? null : all.get(0); }
    static String number(Call c) { final Uri u = c.getDetails().getHandle(); return u == null ? "" : u.getSchemeSpecificPart(); }
    static String who(Call c) { final String n = number(c), p = People.name(n); return !p.isEmpty() ? p : n.isEmpty() ? "Private number" : n; }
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
