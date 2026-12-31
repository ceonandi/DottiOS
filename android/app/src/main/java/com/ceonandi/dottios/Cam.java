package com.ceonandi.dottios;

import android.content.ContentValues;
import android.graphics.ImageFormat;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.hardware.camera2.CameraAccessException;
import android.hardware.camera2.CameraCaptureSession;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraDevice;
import android.hardware.camera2.CameraManager;
import android.hardware.camera2.CaptureRequest;
import android.hardware.camera2.params.StreamConfigurationMap;
import android.media.CamcorderProfile;
import android.media.Image;
import android.media.ImageReader;
import android.media.MediaRecorder;
import android.net.Uri;
import android.os.Environment;
import android.os.Handler;
import android.os.HandlerThread;
import android.provider.MediaStore;
import android.util.Log;
import android.util.Size;
import android.view.Surface;
import android.view.TextureView;
import com.google.zxing.BarcodeFormat;
import com.google.zxing.BinaryBitmap;
import com.google.zxing.DecodeHintType;
import com.google.zxing.MultiFormatReader;
import com.google.zxing.PlanarYUVLuminanceSource;
import com.google.zxing.common.HybridBinarizer;
import java.io.OutputStream;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.EnumMap;
import java.util.List;
import java.util.Locale;

/** Photo, video and QR codes. The picture goes to the layer below DottiOS, the buttons are DottiOS's. */
final class Cam {
    private final Host host; private final TextureView view;
    private final HandlerThread t = new HandlerThread("camera"); private final Handler h;
    private CameraDevice dev; private CameraCaptureSession ses; private CameraCharacteristics ch; private CaptureRequest.Builder prev;
    private ImageReader jpg, yuv; private MediaRecorder rec; private android.os.ParcelFileDescriptor out; private Uri outUri; private Surface face;
    private int mode; private boolean front, light, recording, closed; private Size ps = new Size(1280, 720); private long looked; private String last = "";

    Cam(Host host, TextureView view, int mode) { this.host = host; this.view = view; this.mode = mode; t.start(); h = new Handler(t.getLooper()); h.post(this::open); }
    private static void say(int st, boolean rec, String q) { Core.tell(10, st + "\t" + (rec ? 1 : 0) + "\t" + P.clean(q)); }

    void close() { closed = true; h.post(() -> { if (recording) stop(); shut(); t.quitSafely(); }); }
    private void shut() { try { if (ses != null) ses.close(); } catch (Exception ignored) { } ses = null; if (dev != null) dev.close(); dev = null; if (jpg != null) jpg.close(); if (yuv != null) yuv.close(); jpg = yuv = null; if (face != null) face.release(); face = null; }

    private void open() {
        if (!App.has("android.permission.CAMERA")) { say(3, false, ""); return; }
        // the layer below only gets its surface once it is shown
        App.main.post(() -> view.setVisibility(android.view.View.VISIBLE));
        for (int i = 0; i < 40 && !view.isAvailable(); i++) try { Thread.sleep(50); } catch (InterruptedException e) { return; }
        if (closed || !view.isAvailable()) return;
        try {
            final CameraManager m = host.getSystemService(CameraManager.class);
            String id = null;
            for (String c : m.getCameraIdList()) { final Integer f = m.getCameraCharacteristics(c).get(CameraCharacteristics.LENS_FACING); if (id == null) id = c; if (f != null && f == (front ? CameraCharacteristics.LENS_FACING_FRONT : CameraCharacteristics.LENS_FACING_BACK)) { id = c; break; } }
            if (id == null) { say(4, false, ""); return; }
            ch = m.getCameraCharacteristics(id);
            m.openCamera(id, new CameraDevice.StateCallback() {
                @Override public void onOpened(CameraDevice d) { dev = d; if (closed) { shut(); return; } start(); }
                @Override public void onDisconnected(CameraDevice d) { shut(); if (!closed) say(4, false, ""); }
                @Override public void onError(CameraDevice d, int e) { shut(); if (!closed) say(4, false, ""); }
            }, h);
        } catch (SecurityException e) { say(3, false, ""); } catch (Exception e) { Log.w("DottiOS", "camera", e); say(4, false, ""); }
    }
    /** the biggest one of the wanted shape that is not wider than this */
    private static Size pick(Size[] all, int max, double shape) {
        Size b = null;
        for (int pass = 0; pass < 2 && b == null; pass++) for (Size s : all) if (s.getWidth() <= max && (pass == 1 || Math.abs(s.getWidth() / (double) s.getHeight() - shape) < .05) && (b == null || s.getWidth() * (long) s.getHeight() > b.getWidth() * (long) b.getHeight())) b = s;
        return b == null ? all[0] : b;
    }
    private void start() {
        try {
            if (ses != null) { ses.close(); ses = null; }
            final StreamConfigurationMap m = ch.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
            final double shape = mode == 1 ? 16 / 9.0 : 4 / 3.0;
            ps = pick(m.getOutputSizes(SurfaceTexture.class), mode == 1 ? 1920 : 1440, shape);
            final SurfaceTexture s = view.getSurfaceTexture();
            if (s == null) return;
            s.setDefaultBufferSize(ps.getWidth(), ps.getHeight());
            App.main.post(this::fit);
            if (face != null) face.release();
            face = new Surface(s);
            final List<Surface> to = new ArrayList<>(); to.add(face);
            if (jpg != null) jpg.close(); if (yuv != null) yuv.close(); jpg = yuv = null;
            if (mode == 0) { final Size z = pick(m.getOutputSizes(ImageFormat.JPEG), 99999, shape); jpg = ImageReader.newInstance(z.getWidth(), z.getHeight(), ImageFormat.JPEG, 2); jpg.setOnImageAvailableListener(r -> { try (Image i = r.acquireNextImage()) { if (i == null) return; final java.nio.ByteBuffer b = i.getPlanes()[0].getBuffer(); final byte[] d = new byte[b.remaining()]; b.get(d); App.run(App.net, () -> save(d)); } }, h); to.add(jpg.getSurface()); }
            if (mode == 2) { final Size z = pick(m.getOutputSizes(ImageFormat.YUV_420_888), 1280, shape); yuv = ImageReader.newInstance(z.getWidth(), z.getHeight(), ImageFormat.YUV_420_888, 2); yuv.setOnImageAvailableListener(this::look, h); to.add(yuv.getSurface()); }
            if (recording) to.add(rec.getSurface());
            prev = dev.createCaptureRequest(recording ? CameraDevice.TEMPLATE_RECORD : CameraDevice.TEMPLATE_PREVIEW);
            prev.addTarget(face); if (mode == 2) prev.addTarget(yuv.getSurface()); if (recording) prev.addTarget(rec.getSurface());
            dev.createCaptureSession(to, new CameraCaptureSession.StateCallback() {
                @Override public void onConfigured(CameraCaptureSession c) { ses = c; if (closed || dev == null) return; repeat(); if (recording) try { rec.start(); say(2, true, ""); } catch (Exception e) { Log.w("DottiOS", "video", e); drop(); say(2, false, ""); } else say(2, false, ""); }
                @Override public void onConfigureFailed(CameraCaptureSession c) { say(4, false, ""); }
            }, h);
        } catch (Exception e) { Log.w("DottiOS", "camera", e); if (recording) drop(); say(4, false, ""); }
    }
    private void repeat() {
        if (ses == null || prev == null) return;
        prev.set(CaptureRequest.CONTROL_AF_MODE, mode == 1 ? CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_VIDEO : CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
        prev.set(CaptureRequest.FLASH_MODE, light && mode > 0 ? CaptureRequest.FLASH_MODE_TORCH : CaptureRequest.FLASH_MODE_OFF);
        try { ses.setRepeatingRequest(prev.build(), null, h); } catch (Exception e) { Log.w("DottiOS", "camera", e); }
    }
    /** fills the screen without stretching */
    private void fit() {
        final float w = view.getWidth(), g = view.getHeight(); if (w == 0) return;
        final float pw = ps.getHeight(), ph = ps.getWidth(), k = Math.max(w / pw, g / ph);
        final Matrix m = new Matrix(); m.setScale(pw * k / w, ph * k / g, w / 2, g / 2); view.setTransform(m);
    }
    private int turn() { final Integer o = ch.get(CameraCharacteristics.SENSOR_ORIENTATION); return o == null ? 90 : o; }

    void op(int what, int v) {
        h.post(() -> {
            if (what == 2) { if (mode == 0) shoot(); else if (mode == 1) { if (recording) { stop(); start(); } else film(); } }
            if (what == 3 && !recording) { front = !front; shut(); open(); }
            if (what == 4) { light = v != 0; repeat(); }
            if (what == 5 && !recording && v != mode) { mode = v; last = ""; if (dev != null) start(); else open(); }
        });
    }
    private void shoot() {
        if (ses == null || jpg == null) return;
        try {
            final CaptureRequest.Builder b = dev.createCaptureRequest(CameraDevice.TEMPLATE_STILL_CAPTURE);
            b.addTarget(jpg.getSurface());
            b.set(CaptureRequest.CONTROL_AF_MODE, CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
            b.set(CaptureRequest.CONTROL_AE_MODE, light ? CaptureRequest.CONTROL_AE_MODE_ON_ALWAYS_FLASH : CaptureRequest.CONTROL_AE_MODE_ON);
            b.set(CaptureRequest.JPEG_ORIENTATION, turn()); b.set(CaptureRequest.JPEG_QUALITY, (byte) 95);
            ses.capture(b.build(), new CameraCaptureSession.CaptureCallback() { }, h);
            new android.media.MediaActionSound().play(android.media.MediaActionSound.SHUTTER_CLICK);
        } catch (Exception e) { Log.w("DottiOS", "photo", e); }
    }
    private static String name(String p) { return p + new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.ROOT).format(new Date()); }
    private void save(byte[] d) throws Exception {
        final ContentValues v = new ContentValues();
        v.put("_display_name", name("IMG_") + ".jpg"); v.put("mime_type", "image/jpeg"); v.put("relative_path", Environment.DIRECTORY_DCIM + "/Camera"); v.put("is_pending", 1);
        final Uri u = host.getContentResolver().insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, v);
        try (OutputStream o = host.getContentResolver().openOutputStream(u)) { o.write(d); }
        v.clear(); v.put("is_pending", 0); host.getContentResolver().update(u, v, null, null);
    }
    private void film() {
        try {
            final ContentValues v = new ContentValues();
            v.put("_display_name", name("VID_") + ".mp4"); v.put("mime_type", "video/mp4"); v.put("relative_path", Environment.DIRECTORY_DCIM + "/Camera"); v.put("is_pending", 1);
            outUri = host.getContentResolver().insert(MediaStore.Video.Media.EXTERNAL_CONTENT_URI, v);
            out = host.getContentResolver().openFileDescriptor(outUri, "rw");
            final boolean mic = App.has("android.permission.RECORD_AUDIO");
            rec = new MediaRecorder();
            if (mic) rec.setAudioSource(MediaRecorder.AudioSource.CAMCORDER);
            rec.setVideoSource(MediaRecorder.VideoSource.SURFACE);
            rec.setOutputFormat(MediaRecorder.OutputFormat.MPEG_4);
            rec.setOutputFile(out.getFileDescriptor());
            final Size z = pick(ch.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP).getOutputSizes(MediaRecorder.class), 1920, 16 / 9.0);
            rec.setVideoEncodingBitRate(z.getWidth() >= 1920 ? 14000000 : 7000000); rec.setVideoFrameRate(30); rec.setVideoSize(z.getWidth(), z.getHeight()); rec.setVideoEncoder(MediaRecorder.VideoEncoder.H264);
            if (mic) { rec.setAudioEncoder(MediaRecorder.AudioEncoder.AAC); rec.setAudioEncodingBitRate(128000); rec.setAudioSamplingRate(44100); }
            rec.setOrientationHint(turn());
            rec.prepare();
            recording = true; start();
        } catch (Exception e) { Log.w("DottiOS", "video", e); drop(); say(2, false, ""); }
    }
    /** a recording that did not start leaves nothing behind */
    private void drop() { recording = false; if (rec != null) rec.release(); rec = null; try { if (out != null) out.close(); } catch (Exception ignored) { } out = null; if (outUri != null) host.getContentResolver().delete(outUri, null, null); outUri = null; }
    private void stop() {
        if (rec == null) return;
        try { rec.stop(); } catch (RuntimeException e) { drop(); say(2, false, ""); return; }
        recording = false; rec.release(); rec = null;
        try { out.close(); } catch (Exception ignored) { }
        final ContentValues v = new ContentValues(); v.put("is_pending", 0); host.getContentResolver().update(outUri, v, null, null); outUri = null; out = null;
        say(2, false, "");
    }

    private final MultiFormatReader qr = new MultiFormatReader();
    private void look(ImageReader r) {
        try (Image i = r.acquireLatestImage()) {
            if (i == null || android.os.SystemClock.uptimeMillis() - looked < 160) return;
            looked = android.os.SystemClock.uptimeMillis();
            final Image.Plane p = i.getPlanes()[0]; final int w = i.getWidth(), g = i.getHeight(), s = p.getRowStride(); final byte[] d = new byte[p.getBuffer().remaining()]; p.getBuffer().get(d);
            final byte[] y = new byte[w * g]; for (int k = 0; k < g; k++) System.arraycopy(d, k * s, y, k * w, Math.min(w, d.length - k * s));
            final String a = read(qr, y, w, g);
            if (a != null && !a.equals(last)) { last = a; say(2, false, a); }
        } catch (Exception ignored) { }
    }
    static String read(MultiFormatReader r, byte[] y, int w, int h) {
        final EnumMap<DecodeHintType, Object> o = new EnumMap<>(DecodeHintType.class); o.put(DecodeHintType.POSSIBLE_FORMATS, Arrays.asList(BarcodeFormat.QR_CODE)); o.put(DecodeHintType.CHARACTER_SET, "UTF-8");
        try { return r.decode(new BinaryBitmap(new HybridBinarizer(new PlanarYUVLuminanceSource(y, w, h, 0, 0, w, h, false))), o).getText(); } catch (Exception e) { return null; }
    }
}
