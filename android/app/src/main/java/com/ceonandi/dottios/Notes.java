package com.ceonandi.dottios;

import android.app.Notification;
import android.app.PendingIntent;
import android.app.RemoteInput;
import android.content.ComponentName;
import android.content.Intent;
import android.os.Bundle;
import android.service.notification.NotificationListenerService;
import android.service.notification.StatusBarNotification;
import java.util.HashMap;
import java.util.Map;

/** The notifications of all apps. Only runs after the person has turned it on in Android's settings. Nothing is stored or sent. */
public final class Notes extends NotificationListenerService {
    private static volatile Notes it;
    private static final Map<String, Integer> ids = new HashMap<>();
    private static final Map<Integer, StatusBarNotification> now = new HashMap<>();
    private static int next = 1;
    private final Runnable later = () -> App.run(App.bg, this::send);

    static boolean allowed() { return App.it.getSystemService(android.app.NotificationManager.class).isNotificationListenerAccessGranted(new ComponentName(App.it, Notes.class)); }

    @Override public void onListenerConnected() { it = this; App.run(App.bg, () -> { send(); Apps.stats(); }); }
    @Override public void onListenerDisconnected() { it = null; Core.tell(3, ""); }
    @Override public void onNotificationPosted(StatusBarNotification s) { App.main.removeCallbacks(later); App.main.postDelayed(later, 150); }
    @Override public void onNotificationRemoved(StatusBarNotification s) { App.main.removeCallbacks(later); App.main.postDelayed(later, 150); }
    static void again() { final Notes n = it; if (n != null) App.run(App.bg, n::send); }

    private static String str(Bundle b, String k) { final CharSequence c = b.getCharSequence(k); return c == null ? "" : c.toString(); }

    private void send() {
        final StatusBarNotification[] all;
        try { all = getActiveNotifications(); } catch (Exception e) { return; }
        if (all == null) return;
        final StringBuilder s = new StringBuilder();
        java.util.Arrays.sort(all, (a, b) -> Long.compare(b.getPostTime(), a.getPostTime()));
        synchronized (now) {
            now.clear();
            for (StatusBarNotification n : all) {
                final Notification o = n.getNotification();
                if (n.getPackageName().equals(getPackageName()) || (o.flags & Notification.FLAG_GROUP_SUMMARY) != 0) continue;
                final Bundle x = o.extras;
                final String title = str(x, Notification.EXTRA_TITLE);
                String text = str(x, Notification.EXTRA_TEXT);
                if (text.isEmpty()) text = str(x, Notification.EXTRA_BIG_TEXT);
                if (title.isEmpty() && text.isEmpty()) continue;
                Integer id = ids.get(n.getKey());
                if (id == null) ids.put(n.getKey(), id = next++);
                now.put(id, n);
                String app = n.getPackageName();
                try { app = getPackageManager().getApplicationLabel(getPackageManager().getApplicationInfo(app, 0)).toString(); } catch (Exception ignored) { }
                final String k = Apps.keyOf(n.getPackageName());
                final long t = (n.getPostTime() + java.util.TimeZone.getDefault().getOffset(n.getPostTime())) / 1000;
                s.append(id).append('\t').append(k == null ? "0" : Apps.hash(k)).append('\t').append(t).append('\t').append((n.isClearable() ? 1 : 0) | (reply(o) != null ? 2 : 0)).append('\t').append(P.clean(app)).append('\t').append(P.clean(title)).append('\t').append(P.clean(text)).append('\n');
            }
        }
        synchronized (now) { if (ids.size() > 300) { final java.util.HashSet<String> live = new java.util.HashSet<>(); for (StatusBarNotification x : now.values()) live.add(x.getKey()); ids.keySet().retainAll(live); } }
        Core.tell(3, s.toString());
    }
    private static Notification.Action reply(Notification o) {
        if (o.actions != null) for (Notification.Action a : o.actions) if (a.getRemoteInputs() != null) for (RemoteInput r : a.getRemoteInputs()) if (r.getAllowFreeFormInput()) return a;
        return null;
    }
    private static StatusBarNotification get(int id) { synchronized (now) { return now.get(id); } }

    static void dismiss(int id) { final Notes n = it; final StatusBarNotification s = get(id); if (n != null && s != null) try { n.cancelNotification(s.getKey()); } catch (Exception ignored) { } }
    static void clear() { final Notes n = it; if (n != null) try { n.cancelAllNotifications(); } catch (Exception ignored) { } }
    static void open(Host h, int id) {
        final StatusBarNotification s = get(id);
        if (s == null) return;
        final PendingIntent p = s.getNotification().contentIntent;
        try {
            if (p == null) return;
            final android.app.ActivityOptions o = android.app.ActivityOptions.makeBasic();
            if (android.os.Build.VERSION.SDK_INT >= 34) o.setPendingIntentBackgroundActivityStartMode(android.app.ActivityOptions.MODE_BACKGROUND_ACTIVITY_START_ALLOWED);
            h.startIntentSender(p.getIntentSender(), null, 0, 0, 0, o.toBundle());
            if ((s.getNotification().flags & Notification.FLAG_AUTO_CANCEL) != 0) dismiss(id);
        } catch (Exception e) { Core.post(() -> Core.say(6, 0)); }
    }
    static void answer(int id, String text) {
        final StatusBarNotification s = get(id);
        final Notification.Action a = s == null ? null : reply(s.getNotification());
        if (a == null) return;
        final Intent i = new Intent();
        final Bundle b = new Bundle();
        for (RemoteInput r : a.getRemoteInputs()) b.putCharSequence(r.getResultKey(), text);
        RemoteInput.addResultsToIntent(a.getRemoteInputs(), i, b);
        try { a.actionIntent.send(App.it, 0, i); } catch (PendingIntent.CanceledException e) { Core.tell(21, "7\tThat answer could not be sent"); }
    }
}
