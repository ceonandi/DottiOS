package com.ceonandi.dottios;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ImageDecoder;
import android.graphics.Paint;
import android.graphics.Rect;
import android.media.ThumbnailUtils;
import android.util.Size;
import java.io.File;
import java.io.FileOutputStream;
import java.util.Locale;

/** Real photos and videos, made small enough for the screen. The files themselves are only ever read. */
final class Pictures {
    static final int THUMB = 208;
    static File cache;

    static boolean isVideo(String p) { return p.toLowerCase(Locale.ROOT).matches(".*\\.(mp4|webm|mkv|mov|m4v|3gp|avi|mpg|mpeg)"); }

    /** slot 4 is a square preview, the others are for the whole screen. Returns width, height and the pixels */
    static int[] decode(String path, int slot, int max) throws Exception {
        if (path.isEmpty()) return null;
        return slot == 4 ? thumb(new File(path)) : full(new File(path), max);
    }

    private static int[] thumb(File f) throws Exception {
        final long key = (f.getPath() + '|' + f.lastModified() + '|' + f.length()).hashCode() * 31L + f.length();
        final File kept = new File(cache, Long.toHexString(key) + ".jpg");
        if (kept.exists()) {
            final Bitmap b = BitmapFactory.decodeFile(kept.getPath());
            if (b != null && b.getWidth() == THUMB && b.getHeight() == THUMB) return pixels(b);
        }
        Bitmap b = null;
        try { b = isVideo(f.getPath()) ? ThumbnailUtils.createVideoThumbnail(f, new Size(384, 384), null) : ThumbnailUtils.createImageThumbnail(f, new Size(384, 384), null); }
        catch (Exception e) { if (isVideo(f.getPath())) throw e; }
        if (b == null) b = whole(f, 600 * 600, 600, 600);
        final int q = Math.min(b.getWidth(), b.getHeight()), x = (b.getWidth() - q) / 2, y = (b.getHeight() - q) / 2;
        final Bitmap o = Bitmap.createBitmap(THUMB, THUMB, Bitmap.Config.ARGB_8888);
        final Canvas c = new Canvas(o);
        c.drawColor(Color.WHITE);
        c.drawBitmap(soft(b), new Rect(x, y, x + q, y + q), new Rect(0, 0, THUMB, THUMB), new Paint(Paint.FILTER_BITMAP_FLAG));
        final File part = new File(cache, kept.getName() + "." + Thread.currentThread().getId());
        try (FileOutputStream w = new FileOutputStream(part)) { o.compress(Bitmap.CompressFormat.JPEG, 86, w); }
        part.renameTo(kept);
        return pixels(o);
    }

    private static Bitmap soft(Bitmap b) { return b.getConfig() == Bitmap.Config.HARDWARE ? b.copy(Bitmap.Config.ARGB_8888, false) : b; }

    private static Bitmap whole(File f, int max, int mw, int mh) throws Exception {
        return ImageDecoder.decodeBitmap(ImageDecoder.createSource(f), (d, info, src) -> {
            final int w = info.getSize().getWidth(), h = info.getSize().getHeight();
            final double k = Math.min(Math.min(1, Math.min((double) mw / w, (double) mh / h)), Math.sqrt((double) max / ((double) w * h)));
            d.setTargetSize(Math.max(1, (int) (w * k)), Math.max(1, (int) (h * k)));
            d.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
        });
    }

    private static int[] full(File f, int max) throws Exception {
        if (isVideo(f.getPath())) return null;
        final Bitmap b = whole(f, max, 1080, 1560);
        final Bitmap o = Bitmap.createBitmap(b.getWidth(), b.getHeight(), Bitmap.Config.ARGB_8888);
        final Canvas c = new Canvas(o);
        c.drawColor(Color.WHITE);
        c.drawBitmap(b, 0, 0, null);
        return pixels(o);
    }

    private static int[] pixels(Bitmap b) {
        final int w = b.getWidth(), h = b.getHeight();
        final int[] p = new int[w * h + 2];
        p[0] = w; p[1] = h;
        b.getPixels(p, 2, w, 0, 0, w, h);
        for (int i = 2; i < p.length; i++) p[i] &= 0xffffff;
        return p;
    }

    /** a picture on a web page: width, height, pixels with their see-through parts */
    static int[] web(byte[] d) {
        final BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        BitmapFactory.decodeByteArray(d, 0, d.length, o);
        if (o.outWidth <= 0) return null;
        o.inSampleSize = 1;
        while ((long) (o.outWidth / o.inSampleSize) * (o.outHeight / o.inSampleSize) > 6000000) o.inSampleSize *= 2;
        o.inJustDecodeBounds = false;
        o.inPreferredConfig = Bitmap.Config.ARGB_8888;
        final Bitmap b = BitmapFactory.decodeByteArray(d, 0, d.length, o);
        if (b == null) return null;
        final int w = b.getWidth(), h = b.getHeight();
        final int[] p = new int[w * h + 2];
        p[0] = w; p[1] = h;
        b.getPixels(p, 2, w, 0, 0, w, h);
        b.recycle();
        return p;
    }

    /** old previews go when there are very many */
    static void tidy() {
        final File[] l = cache.listFiles();
        if (l == null || l.length < 9000) return;
        java.util.Arrays.sort(l, (a, b) -> Long.compare(a.lastModified(), b.lastModified()));
        for (int i = 0; i < l.length / 3; i++) l[i].delete();
    }

    /** a screenshot becomes a real picture, next to the ones Android makes */
    static void shot(int[] p, int w, int h) {
        for (int i = 0; i < p.length; i++) p[i] |= 0xff000000;
        final String n = "Screenshot_" + new java.text.SimpleDateFormat("yyyyMMdd_HHmmss", Locale.ROOT).format(new java.util.Date()) + "_DottiOS.png";
        final android.content.ContentResolver r = App.it.getContentResolver(); android.net.Uri u = null;
        final boolean dcim = new File(android.os.Environment.getExternalStoragePublicDirectory(android.os.Environment.DIRECTORY_DCIM), "Screenshots").isDirectory();       // Samsung keeps them there
        try {
            final android.content.ContentValues v = new android.content.ContentValues();
            v.put("_display_name", n); v.put("mime_type", "image/png"); v.put("relative_path", (dcim ? android.os.Environment.DIRECTORY_DCIM : android.os.Environment.DIRECTORY_PICTURES) + "/Screenshots"); v.put("is_pending", 1);
            u = r.insert(android.provider.MediaStore.Images.Media.EXTERNAL_CONTENT_URI, v); if (u == null) throw new java.io.IOException("no place");
            final Bitmap b = Bitmap.createBitmap(p, w, h, Bitmap.Config.ARGB_8888);
            try (java.io.OutputStream o = r.openOutputStream(u)) { if (o == null || !b.compress(Bitmap.CompressFormat.PNG, 100, o)) throw new java.io.IOException("not written"); }
            v.clear(); v.put("is_pending", 0); r.update(u, v, null, null); Core.tell(28, "1\t" + n);
        } catch (Exception e) { android.util.Log.w("DottiOS", "screenshot", e); if (u != null) try { r.delete(u, null, null); } catch (Exception ignored) { } Core.tell(28, "0\t"); }
    }
}
