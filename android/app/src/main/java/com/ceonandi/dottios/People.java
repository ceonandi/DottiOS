package com.ceonandi.dottios;

import android.content.ContentProviderOperation;
import android.database.Cursor;
import android.net.Uri;
import android.provider.ContactsContract;
import android.provider.ContactsContract.CommonDataKinds.Email;
import android.provider.ContactsContract.CommonDataKinds.Phone;
import android.provider.ContactsContract.CommonDataKinds.StructuredName;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;

/** The phone's own contacts. */
final class People {
    private static final Map<String, String> names = new HashMap<>();
    static boolean ok() { return App.has("android.permission.READ_CONTACTS"); }

    static synchronized String name(String number) {
        if (number.isEmpty() || !ok()) return "";
        String n = names.get(number);
        if (n != null) return n;
        n = "";
        try (Cursor c = App.it.getContentResolver().query(Uri.withAppendedPath(ContactsContract.PhoneLookup.CONTENT_FILTER_URI, Uri.encode(number)), new String[]{"display_name"}, null, null, null)) { if (c != null && c.moveToFirst() && c.getString(0) != null) n = c.getString(0); } catch (Exception ignored) { }
        if (names.size() > 500) names.clear();
        names.put(number, n);
        return n;
    }
    static synchronized void forget() { names.clear(); }

    /** id, name, number. At most 400, those that fit the words */
    static java.util.List<String[]> list(String q) {
        final java.util.LinkedHashMap<String, String[]> r = new java.util.LinkedHashMap<>();
        final Uri u = q.isEmpty() ? Phone.CONTENT_URI : Uri.withAppendedPath(Phone.CONTENT_FILTER_URI, Uri.encode(q));
        try (Cursor c = App.it.getContentResolver().query(u, new String[]{Phone.CONTACT_ID, Phone.DISPLAY_NAME, Phone.NUMBER, Phone.STARRED}, null, null, Phone.STARRED + " DESC, " + Phone.SORT_KEY_PRIMARY)) {
            while (c != null && c.moveToNext() && r.size() < 400) r.putIfAbsent(c.getString(0), new String[]{c.getString(0), c.getString(1) == null ? c.getString(2) : c.getString(1), c.getString(2), c.getString(3)});
        }
        return new ArrayList<>(r.values());
    }
    static java.util.List<String[]> details(String id) {
        final java.util.List<String[]> r = new ArrayList<>();
        try (Cursor c = App.it.getContentResolver().query(ContactsContract.Data.CONTENT_URI, new String[]{"mimetype", "data1", "display_name"}, "contact_id=?", new String[]{id}, null)) {
            while (c != null && c.moveToNext()) { final String m = c.getString(0), v = c.getString(1); if (r.isEmpty()) r.add(new String[]{"name", c.getString(2) == null ? "" : c.getString(2)}); if (v == null || v.isEmpty()) continue; if (Phone.CONTENT_ITEM_TYPE.equals(m) || Email.CONTENT_ITEM_TYPE.equals(m)) { boolean had = false; for (String[] o : r) had |= o[1].replaceAll("[ ()-]", "").equals(v.replaceAll("[ ()-]", "")); if (!had) r.add(new String[]{Phone.CONTENT_ITEM_TYPE.equals(m) ? "phone" : "mail", v}); } }
        }
        return r;
    }
    static void add(String name, String phone, String mail) throws Exception {
        final ArrayList<ContentProviderOperation> o = new ArrayList<>();
        o.add(ContentProviderOperation.newInsert(ContactsContract.RawContacts.CONTENT_URI).withValue("account_type", null).withValue("account_name", null).build());
        o.add(ContentProviderOperation.newInsert(ContactsContract.Data.CONTENT_URI).withValueBackReference("raw_contact_id", 0).withValue("mimetype", StructuredName.CONTENT_ITEM_TYPE).withValue(StructuredName.DISPLAY_NAME, name).build());
        if (!phone.isEmpty()) o.add(ContentProviderOperation.newInsert(ContactsContract.Data.CONTENT_URI).withValueBackReference("raw_contact_id", 0).withValue("mimetype", Phone.CONTENT_ITEM_TYPE).withValue(Phone.NUMBER, phone).withValue(Phone.TYPE, Phone.TYPE_MOBILE).build());
        if (!mail.isEmpty()) o.add(ContentProviderOperation.newInsert(ContactsContract.Data.CONTENT_URI).withValueBackReference("raw_contact_id", 0).withValue("mimetype", Email.CONTENT_ITEM_TYPE).withValue(Email.ADDRESS, mail).build());
        App.it.getContentResolver().applyBatch(ContactsContract.AUTHORITY, o);
        forget();
    }
}
