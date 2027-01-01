package com.ceonandi.dottios;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.webkit.MimeTypeMap;
import java.io.File;
import java.io.FileNotFoundException;
import java.util.ArrayList;
import java.util.Locale;

/** Hands one file to another app, read only, and only a file the person chose to share or open. */
public final class Shared extends ContentProvider {
    private static final ArrayList<File> list = new ArrayList<>();
    static synchronized Uri give(File f) { int k = list.indexOf(f); if (k < 0) { list.add(f); k = list.size() - 1; } return new Uri.Builder().scheme("content").authority("com.ceonandi.dottios.files").appendPath("" + k).appendPath(f.getName()).build(); }
    private static synchronized File of(Uri u) { try { return list.get(Integer.parseInt(u.getPathSegments().get(0))); } catch (Exception e) { return null; } }
    static String type(String name) {
        final int d = name.lastIndexOf('.');
        final String t = d < 0 ? null : MimeTypeMap.getSingleton().getMimeTypeFromExtension(name.substring(d + 1).toLowerCase(Locale.ROOT));
        return t == null ? "application/octet-stream" : t;
    }
    @Override public boolean onCreate() { return true; }
    @Override public String getType(Uri u) { final File f = of(u); return f == null ? null : type(f.getName()); }
    @Override public ParcelFileDescriptor openFile(Uri u, String mode) throws FileNotFoundException {
        final File f = of(u);
        if (f == null || !"r".equals(mode)) throw new FileNotFoundException();
        return ParcelFileDescriptor.open(f, ParcelFileDescriptor.MODE_READ_ONLY);
    }
    @Override public Cursor query(Uri u, String[] want, String s, String[] a, String o) {
        final File f = of(u);
        if (want == null) want = new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        final MatrixCursor c = new MatrixCursor(want, 1);
        if (f != null) { final Object[] r = new Object[want.length]; for (int i = 0; i < want.length; i++) r[i] = OpenableColumns.DISPLAY_NAME.equals(want[i]) ? f.getName() : OpenableColumns.SIZE.equals(want[i]) ? (Object) f.length() : null; c.addRow(r); }
        return c;
    }
    @Override public Uri insert(Uri u, ContentValues v) { return null; }
    @Override public int delete(Uri u, String s, String[] a) { return 0; }
    @Override public int update(Uri u, ContentValues v, String s, String[] a) { return 0; }
}
