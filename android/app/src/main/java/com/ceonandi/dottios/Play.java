package com.ceonandi.dottios;

import android.app.Notification;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.media.MediaMetadata;
import android.media.session.MediaSession;
import android.media.session.PlaybackState;
import android.os.IBinder;

/** Keeps music playing while DottiOS is not on the screen, with buttons on the lock screen. */
public final class Play extends Service {
    private static MediaSession ses;
    private static String title = "", artist = "";
    private static boolean up;

    /** called on the main thread whenever something about the music changes */
    static void now(int st, int pos, int dur, boolean video) {
        if (video || st == 0 || st >= 4) { if (up && (st == 0 || video)) { up = false; App.it.stopService(new Intent(App.it, Play.class)); } return; }
        if (st != 2 && !up) return;
        if (ses == null) {
            ses = new MediaSession(App.it, "DottiOS");
            ses.setCallback(new MediaSession.Callback() {
                @Override public void onPlay() { Media.play(Host.it, true); }
                @Override public void onPause() { Media.play(Host.it, false); }
                @Override public void onSkipToNext() { Core.tell(11, "1"); }
                @Override public void onSkipToPrevious() { Core.tell(11, "2"); }
                @Override public void onSeekTo(long p) { Media.seek((int) p); }
            });
        }
        ses.setActive(true);
        ses.setPlaybackState(new PlaybackState.Builder().setActions(PlaybackState.ACTION_PLAY | PlaybackState.ACTION_PAUSE | PlaybackState.ACTION_PLAY_PAUSE | PlaybackState.ACTION_SKIP_TO_NEXT | PlaybackState.ACTION_SKIP_TO_PREVIOUS | PlaybackState.ACTION_SEEK_TO).setState(st == 2 ? PlaybackState.STATE_PLAYING : PlaybackState.STATE_PAUSED, pos, 1).build());
        ses.setMetadata(new MediaMetadata.Builder().putString(MediaMetadata.METADATA_KEY_TITLE, title).putString(MediaMetadata.METADATA_KEY_ARTIST, artist).putLong(MediaMetadata.METADATA_KEY_DURATION, dur).build());
        if (!up || last != st) { last = st; up = true; try { App.it.startForegroundService(new Intent(App.it, Play.class)); } catch (Exception e) { up = false; } }
    }
    private static int last;
    static void song(String t, String a) { title = t == null || t.isEmpty() ? T.t("Music") : t; artist = a == null ? "" : a; last = 0; }

    private Notification.Action act(int icon, String t, String a) { return new Notification.Action.Builder(android.graphics.drawable.Icon.createWithResource(this, icon), t, PendingIntent.getService(this, a.hashCode(), new Intent(this, Play.class).setAction(a), PendingIntent.FLAG_IMMUTABLE)).build(); }
    @Override public int onStartCommand(Intent i, int f, int id) {
        final String a = i == null ? null : i.getAction();
        if ("toggle".equals(a)) Media.play(Host.it, last != 2);
        if ("next".equals(a)) Core.tell(11, "1");
        if ("prev".equals(a)) Core.tell(11, "2");
        App.channel(this, "music", T.t("Music"), NotificationManager.IMPORTANCE_LOW);
        final Notification n = new Notification.Builder(this, "music").setSmallIcon(R.drawable.ic_dot).setContentTitle(title).setContentText(artist).setVisibility(Notification.VISIBILITY_PUBLIC).setOngoing(last == 2).setContentIntent(PendingIntent.getActivity(this, 9, new Intent(this, Host.class), PendingIntent.FLAG_IMMUTABLE))
            .addAction(act(android.R.drawable.ic_media_previous, T.t("Previous"), "prev")).addAction(act(last == 2 ? android.R.drawable.ic_media_pause : android.R.drawable.ic_media_play, T.t(last == 2 ? "Pause" : "Play"), "toggle")).addAction(act(android.R.drawable.ic_media_next, T.t("Next"), "next"))
            .setStyle(ses == null ? new Notification.MediaStyle().setShowActionsInCompactView(0, 1, 2) : new Notification.MediaStyle().setMediaSession(ses.getSessionToken()).setShowActionsInCompactView(0, 1, 2)).build();
        startForeground(8, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
        return START_NOT_STICKY;
    }
    @Override public void onDestroy() { up = false; if (ses != null) ses.setActive(false); super.onDestroy(); }
    @Override public IBinder onBind(Intent i) { return null; }
}
