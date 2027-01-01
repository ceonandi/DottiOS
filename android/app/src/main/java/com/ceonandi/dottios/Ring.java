package com.ceonandi.dottios;

import android.app.AlarmManager;
import android.app.Notification;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.ServiceInfo;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;
import android.os.VibrationEffect;
import android.os.Vibrator;
import java.util.Calendar;

/** Alarms, the timer and reminders. Android's own alarm clock wakes the phone, so DottiOS does not have to be running. */
public final class Ring extends Service {
    static final String WHAT = "what", LINE = "line";
    static volatile Ring on;
    static volatile String label = "", kind = "A", id = "0";
    private AudioTrack sound;
    private Vibrator buzz;
    private PowerManager.WakeLock awake;

    /** readable before the phone is unlocked for the first time after a restart */
    static SharedPreferences box(Context c) { return c.createDeviceProtectedStorageContext().getSharedPreferences("alarms", Context.MODE_PRIVATE); }

    /** the whole list, each time something in it changes. The timer comes as the time that is left */
    static void set(Context c, String list) {
        final StringBuilder s = new StringBuilder();
        final String[] old = box(c).getString("list", "").split("\n");
        for (String l : list.split("\n")) {
            final String[] f = l.split("\t", -1);
            if (f.length < 5) continue;
            if (f[0].equals("R")) {                               // the same timer keeps its exact end
                long end = System.currentTimeMillis() + Long.parseLong(f[2]);
                for (String o : old) if (o.startsWith("R\t")) { final long e = Long.parseLong(o.split("\t", -1)[2]); if (Math.abs(e - end) < 1500) end = e; }
                f[2] = "" + end;
            }
            if (f[0].equals("T")) { final long local = Long.parseLong(f[2]) * 1000; f[2] = "" + (local - java.util.TimeZone.getDefault().getOffset(local - java.util.TimeZone.getDefault().getRawOffset())); }
            s.append(String.join("\t", f)).append('\n');
        }
        for (String o : old) if (o.startsWith("Z\t")) s.append(o).append('\n');          // a snoozed alarm is not DottiOS's to forget
        box(c).edit().putString("list", s.toString()).commit();
        plan(c);
    }

    /** when a line rings next, or 0 */
    static long next(String line, long now) {
        final String[] f = line.split("\t", -1);
        if (f.length < 5) return 0;
        if (!f[0].equals("A")) return Long.parseLong(f[2]);
        final int m = Integer.parseInt(f[2]), days = Integer.parseInt(f[3]);
        for (int d = 0; d < 8; d++) {
            final Calendar k = Calendar.getInstance();
            k.setTimeInMillis(now);
            k.add(Calendar.DAY_OF_MONTH, d);
            k.set(Calendar.HOUR_OF_DAY, m / 60); k.set(Calendar.MINUTE, m % 60); k.set(Calendar.SECOND, 0); k.set(Calendar.MILLISECOND, 0);
            final int wd = (k.get(Calendar.DAY_OF_WEEK) + 5) % 7;                       // Monday is 0
            if (k.getTimeInMillis() > now && (days == 0 || (days >> wd & 1) != 0)) return k.getTimeInMillis();
        }
        return 0;
    }

    /** gives the nearest one to Android */
    static void plan(Context c) {
        final AlarmManager a = c.getSystemService(AlarmManager.class);
        final long now = System.currentTimeMillis();
        long best = 0; String what = null;
        for (String l : box(c).getString("list", "").split("\n")) {
            long t = next(l, now);
            if (t == 0) continue;
            if (t <= now) { if (now - t > 600000) continue; t = now + 500; }             // missed while the phone was off: only if it was just now
            if (best == 0 || t < best) { best = t; what = l; }
        }
        final PendingIntent go = PendingIntent.getBroadcast(c, 1, new Intent(c, Wake.class).setAction("ring").putExtra(LINE, what), PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        a.cancel(go);
        box(c).edit().putLong("next", best).commit();
        if (what == null) return;
        try {
            if (what.startsWith("T")) a.setExactAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, best, go);
            else a.setAlarmClock(new AlarmManager.AlarmClockInfo(best, PendingIntent.getActivity(c, 2, new Intent(c, Host.class), PendingIntent.FLAG_IMMUTABLE)), go);
        } catch (SecurityException e) { a.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, best, go); }
    }

    /** takes a line that has rung off the list. Alarms that repeat stay */
    private static void done(Context c, String line) {
        final StringBuilder s = new StringBuilder();
        for (String l : box(c).getString("list", "").split("\n")) if (!l.isEmpty() && !(l.equals(line) && !(l.startsWith("A\t") && !l.split("\t", -1)[3].equals("0")))) s.append(l).append('\n');
        final SharedPreferences.Editor e = box(c).edit().putString("list", s.toString());
        final String[] f = line.split("\t", -1);
        if (f[0].equals("A") && f[3].equals("0")) e.putString("rung", box(c).getString("rung", "") + f[1] + ",");
        e.putLong("last", System.currentTimeMillis()).commit();
    }
    /** one-day alarms that rang while DottiOS was closed are switched off in its list */
    static void report(Context c) { final String r = box(c).getString("rung", ""); if (r.isEmpty()) return; box(c).edit().remove("rung").commit(); for (String i : r.split(",")) if (!i.isEmpty()) Core.tell(6, i); }

    /** the alarm, a restart, an update or a new time zone */
    public static final class Wake extends BroadcastReceiver {
        @Override public void onReceive(Context c, Intent i) {
            final String line = "ring".equals(i.getAction()) ? i.getStringExtra(LINE) : null;
            if (line == null) { plan(c); return; }
            done(c, line);
            final String[] f = line.split("\t", -1);
            if (f[0].equals("T")) {
                App.channel(c, "reminder", T.t(c, "Reminders"), NotificationManager.IMPORTANCE_HIGH);
                c.getSystemService(NotificationManager.class).notify("t" + f[1], 5, new Notification.Builder(c, "reminder").setSmallIcon(R.drawable.ic_dot).setContentTitle(f[4]).setContentText(T.t(c, "Reminder")).setAutoCancel(true).setCategory(Notification.CATEGORY_REMINDER).setContentIntent(PendingIntent.getActivity(c, 3, new Intent(c, Host.class), PendingIntent.FLAG_IMMUTABLE)).build());
            } else c.startForegroundService(new Intent(c, Ring.class).putExtra(LINE, line));
            plan(c);
            if (Core.running()) report(c);
        }
    }

    static PendingIntent act(Context c, String w) { return PendingIntent.getService(c, w.hashCode(), new Intent(c, Ring.class).setAction(w), PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT); }

    @Override public int onStartCommand(Intent i, int flags, int start) {
        final String a = i == null ? "stop" : i.getAction();
        if ("stop".equals(a) || "snooze".equals(a)) { if ("snooze".equals(a)) snooze(this); end(); return START_NOT_STICKY; }
        final String[] f = i.getStringExtra(LINE).split("\t", -1);
        kind = f[0].equals("Z") ? "A" : f[0]; id = f[1]; label = f[4];
        final String title = kind.equals("R") ? T.t(this, "Timer") : label.isEmpty() ? T.t(this, "Alarm") : label;
        App.channel(this, "alarm", T.t(this, "Alarms"), NotificationManager.IMPORTANCE_HIGH);
        final PendingIntent screen = PendingIntent.getActivity(this, 4, new Intent(this, AlarmScreen.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_NO_USER_ACTION), PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
        final Notification.Builder b = new Notification.Builder(this, "alarm").setSmallIcon(R.drawable.ic_dot).setContentTitle(title).setContentText(kind.equals("R") ? T.t(this, "Time’s up") : "DottiClock").setCategory(Notification.CATEGORY_ALARM).setOngoing(true).setVisibility(Notification.VISIBILITY_PUBLIC).setContentIntent(screen).setFullScreenIntent(screen, true).addAction(new Notification.Action.Builder(null, T.t(this, "Stop"), act(this, "stop")).build());
        if (!kind.equals("R")) b.addAction(new Notification.Action.Builder(null, T.t(this, "Snooze 9 minutes"), act(this, "snooze")).build());
        startForeground(7, b.build(), ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
        on = this;
        begin();
        if (Host.it != null && Core.visible) startActivity(new Intent(this, AlarmScreen.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        return START_REDELIVER_INTENT;
    }

    static void snooze(Context c) {
        final long t = System.currentTimeMillis() + 9 * 60000;
        box(c).edit().putString("list", box(c).getString("list", "") + "Z\t" + id + "\t" + t + "\t0\t" + label + "\n").commit();
        plan(c);
    }

    /** the tones are made here, so the alarm also has its sound before the phone is unlocked */
    private void begin() {
        if (awake == null) { awake = getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "DottiOS:alarm"); awake.acquire(15 * 60000L); }
        if (sound != null) return;
        final int R = 44100, n = R * 2; final short[] s = new short[n];
        final double[] at = {0, .18, .36, .54, 1, 1.18, 1.36, 1.54}, hz = {880, 1174.7, 880, 1174.7, 988, 1318.5, 988, 1318.5};
        for (int k = 0; k < at.length; k++) for (int q = 0; q < R * .3; q++) { final int p = (int) (at[k] * R) + q; if (p < n) { final double t = q / (double) R, e = Math.min(1, t * 200) * Math.exp(-t * 9); s[p] = (short) Math.max(-32000, Math.min(32000, s[p] + 21000 * e * (Math.sin(6.28318 * hz[k] * t) + .35 * Math.sin(12.56637 * hz[k] * t)))); } }
        try {
            sound = new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ALARM).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build()).setAudioFormat(new AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setSampleRate(R).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build()).setTransferMode(AudioTrack.MODE_STATIC).setBufferSizeInBytes(n * 2).build();
            sound.write(s, 0, n); sound.setLoopPoints(0, n, -1); sound.play();
        } catch (Exception e) { android.util.Log.w("DottiOS", "alarm sound", e); }
        buzz = getSystemService(Vibrator.class);
        if (buzz != null) buzz.vibrate(VibrationEffect.createWaveform(new long[]{0, 400, 600}, 0), new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ALARM).build());
        App.main.postDelayed(quiet, 10 * 60000);                                          // nobody there: stop after ten minutes
    }
    private final Runnable quiet = () -> { if (!kind.equals("R")) snooze(this); end(); };
    private void end() {
        App.main.removeCallbacks(quiet);
        if (sound != null) try { sound.stop(); sound.release(); } catch (Exception ignored) { }
        sound = null;
        if (buzz != null) buzz.cancel();
        if (awake != null && awake.isHeld()) awake.release();
        awake = null; on = null;
        AlarmScreen.close();
        stopForeground(STOP_FOREGROUND_REMOVE); stopSelf();
    }
    @Override public IBinder onBind(Intent i) { return null; }
}
