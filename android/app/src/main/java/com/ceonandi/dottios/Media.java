package com.ceonandi.dottios;

import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.media.MediaMetadataRetriever;
import android.media.MediaPlayer;
import android.media.PlaybackParams;
import android.os.Handler;
import android.os.Looper;
import android.view.Surface;

/** Music and video through Android's own player. Runs on the main thread. States: 1 loading 2 playing 3 paused 4 ended 5 cannot play */
final class Media {
    private static MediaPlayer p;
    private static int st;
    private static boolean vid;
    static Surface screen;
    static int vw, vh;
    static Runnable sized;
    private static AudioFocusRequest focus;
    private static final Handler main = new Handler(Looper.getMainLooper());
    private static final Runnable tick = new Runnable() { public void run() { tell(); if (st == 2) main.postDelayed(this, vid ? 100 : 240); } };

    static boolean sounding() { return st == 2 && !vid; }

    private static void tell() {
        final int s = st, pos, dur;
        if (p != null && s >= 2 && s <= 4) { pos = p.getCurrentPosition(); dur = Math.max(0, p.getDuration()); } else { pos = 0; dur = 0; }
        Core.post(() -> Core.media(s, pos, dur));
        Play.now(s, pos, dur, vid);
    }

    static void open(Host h, String path, boolean video) {
        close();
        vid = video;
        if (path.isEmpty()) { st = 5; tell(); st = 0; return; }
        st = 1;
        final MediaPlayer m = p = new MediaPlayer();
        m.setWakeMode(App.it, android.os.PowerManager.PARTIAL_WAKE_LOCK);
        m.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(video ? AudioAttributes.CONTENT_TYPE_MOVIE : AudioAttributes.CONTENT_TYPE_MUSIC).build());
        m.setOnPreparedListener(q -> { if (p != m) return; focus(h, true); m.start(); st = 2; main.removeCallbacks(tick); tick.run(); });
        m.setOnCompletionListener(q -> { if (p != m || st == 5) return; st = 4; tell(); });
        m.setOnErrorListener((q, a, b) -> { if (p == m) { st = 5; tell(); } return true; });
        m.setOnVideoSizeChangedListener((q, w, hh) -> { if (p == m) { vw = w; vh = hh; if (sized != null) sized.run(); } });
        try {
            m.setDataSource(path);
            if (video && screen != null) m.setSurface(screen);
            m.prepareAsync();
            if (!video) h.work.execute(() -> tags(path));
        } catch (Exception e) { st = 5; tell(); }
    }

    private static void tags(String path) {
        try (MediaMetadataRetriever r = new MediaMetadataRetriever()) {
            r.setDataSource(path);
            final String t = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_TITLE), a = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_ARTIST);
            final String n = t != null && !t.trim().isEmpty() ? t.trim() : path.substring(path.lastIndexOf('/') + 1).replaceAll("\\.[^.]*$", "");
            main.post(() -> Play.song(n, a == null ? "" : a.trim()));
            if (t != null && !t.trim().isEmpty()) Core.post(() -> Core.tag(Core.b(t.trim()), Core.b(a == null ? "" : a.trim())));
        } catch (Exception ignored) { }
    }

    static void play(Host h, boolean on) {
        if (p == null || st < 2 || st > 4) return;
        if (on) { focus(h, true); p.start(); st = 2; main.removeCallbacks(tick); tick.run(); } else { resume = false; if (p.isPlaying()) p.pause(); st = 3; tell(); }
    }
    static void seek(int ms) { if (p != null && st >= 2 && st <= 4) { p.seekTo(ms, MediaPlayer.SEEK_CLOSEST); if (st == 4) st = 3; tell(); } }
    static void mute(boolean on) { if (p != null) p.setVolume(on ? 0 : 1, on ? 0 : 1); }
    static void speed(float s) { if (p != null && st >= 2 && st <= 4) try { final boolean on = st == 2; p.setPlaybackParams(new PlaybackParams().setSpeed(s)); if (!on) p.pause(); } catch (Exception ignored) { } }
    static void surface(Surface s) { screen = s; if (p != null && vid) try { p.setSurface(s); } catch (Exception ignored) { } }
    static void hidden(Host h) { if (vid) play(h, false); }
    static void close() { main.removeCallbacks(tick); if (p != null) { p.release(); p = null; } st = 0; vw = vh = 0; if (!vid) Play.now(0, 0, 0, false); if (focus != null) { App.it.getSystemService(AudioManager.class).abandonAudioFocusRequest(focus); focus = null; } }

    private static boolean resume, listens;              // music that a call stopped goes on afterwards
    /** headphones pulled out: the music stops instead of going on aloud */
    private static final android.content.BroadcastReceiver noisy = new android.content.BroadcastReceiver() { @Override public void onReceive(android.content.Context c, android.content.Intent i) { play(null, false); } };
    private static void focus(Host h, boolean on) {
        resume = false;
        if (!listens) { listens = true; App.it.registerReceiver(noisy, new android.content.IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY)); }
        if (focus != null) return;
        focus = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN).setOnAudioFocusChangeListener(c -> { if (c == AudioManager.AUDIOFOCUS_LOSS || c == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT) { resume = c == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT && st == 2; final boolean r = resume; play(h, false); resume = r; if (c == AudioManager.AUDIOFOCUS_LOSS) focus = null; } else if (c == AudioManager.AUDIOFOCUS_GAIN && resume) play(h, true); }, main).build();
        App.it.getSystemService(AudioManager.class).requestAudioFocus(focus);
    }
}
