package com.ceonandi.dottios;

import android.app.AppOpsManager;
import android.app.role.RoleManager;
import android.app.usage.UsageStats;
import android.app.usage.UsageStatsManager;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.CallLog;
import android.provider.Settings;
import android.text.format.DateUtils;
import java.io.File;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import org.json.JSONArray;
import org.json.JSONObject;

/** What is on DottiOS's phone pages: calls, messages, contacts, the app store and "This phone". */
final class Pages {
    static final int SET = 7, CON = 10, STORE = 28, TEL = 29, MSG = 30;
    /** where each app is, newest last */
    private static final Map<Integer, ArrayDeque<String>> way = new HashMap<>();
    static volatile int now = -1; private static String typed = "", find = "", sfind = ""; private static JSONArray hits; private static String hitmsg = "";

    private static ArrayDeque<String> w(int a) { ArrayDeque<String> d = way.get(a); if (d == null) { d = new ArrayDeque<>(); d.add("main"); way.put(a, d); } return d; }
    static void open(int a) { now = a; if (a == SET) { final ArrayDeque<String> d = w(a); d.clear(); d.add("main"); } App.run(App.bg, () -> show(a, true)); }
    static void fresh(int a) { if (now == a) App.run(App.bg, () -> show(a, false)); }
    static void back(int a) { App.run(App.bg, () -> { final ArrayDeque<String> d = w(a); if (d.size() > 1) { d.removeLast(); show(a, true); } else if (a == SET) Core.tell(1, "7\t!close\t\t"); }); }
    /** straight to one place, for a tap on "Message" in a contact */
    private static void to(int a, String p) { final ArrayDeque<String> d = w(a); d.clear(); d.add("main"); d.add(p); now = a; Core.tell(22, "" + a); }
    static void dial(String n) { typed = n; final ArrayDeque<String> d = w(TEL); d.clear(); d.add("main"); now = TEL; Core.tell(22, "" + TEL); }

    static void act(Host h, int a, String s) {
        final String[] p = s.split("\\x1f", -1); final Map<String, String> f = new HashMap<>(); for (int i = 1; i < p.length; i++) { final int k = p[i].indexOf('='); if (k > 0) f.put(p[i].substring(0, k), p[i].substring(k + 1)); }
        App.run(App.bg, () -> { final String x = p[0]; if (x.startsWith(">")) { w(a).add(x.substring(1)); show(a, true); return; } final int c = x.indexOf(':'); go(h, a, c < 0 ? x : x.substring(0, c), c < 0 ? "" : x.substring(c + 1), f); });
    }
    private static String f(Map<String, String> m, String k) { final String s = m.get(k); return s == null ? "" : s.trim(); }

    private static void go(Host h, int a, String x, String v, Map<String, String> f) throws Exception {
        switch (x) {
            case "ask": h.ask(Integer.parseInt(v)); break;
            /* calls */
            case "dial": case "call": { final String n = v.isEmpty() ? f(f, "n") : v; typed = n; if (n.isEmpty()) break; if (!App.has("android.permission.CALL_PHONE") && !Calls.emergency(n)) { h.ask(7); break; } App.main.post(() -> Calls.call(h, n)); typed = ""; if (a == TEL) show(a, true); break; }
            case "sms": to(MSG, "new=" + v); break;
            case "save": h.go(new Intent(Intent.ACTION_INSERT_OR_EDIT).setType("vnd.android.cursor.item/contact").putExtra("phone", v.isEmpty() ? f(f, "n") : v), true); break;
            /* messages */
            case "send": {
                final String text = f(f, "m"); String no = v.isEmpty() ? f(f, "to").replaceAll("[^0-9+*#]", "") : v; if (text.isEmpty()) break;
                if (no.isEmpty()) { Core.tell(21, "30\tType a phone number first"); break; }
                if (!App.has("android.permission.SEND_SMS")) { h.ask(8); break; }
                Texts.send(no, text); if (v.isEmpty()) { w(a).removeLast(); w(a).add("num=" + no); } sent = text; sentTo = no; sentAt = System.currentTimeMillis(); show(a, true); break;
            }
            /* contacts */
            case "q": find = f(f, "q"); show(a, false); break;
            case "add": { final String n = f(f, "name"), t = f(f, "phone"); if (n.isEmpty() && t.isEmpty()) break; if (!App.has("android.permission.WRITE_CONTACTS")) { h.ask(6); break; } People.add(n.isEmpty() ? t : n, t, f(f, "mail")); w(a).removeLast(); show(a, true); break; }
            case "edit": h.go(new Intent(Intent.ACTION_EDIT).setDataAndType(Uri.withAppendedPath(android.provider.ContactsContract.Contacts.CONTENT_URI, v), "vnd.android.cursor.item/contact"), true); break;
            case "mail": h.go(new Intent(Intent.ACTION_SENDTO, Uri.fromParts("mailto", v, null)), true); break;
            /* this phone */
            case "check": Installer.state = "Looking"; show(a, false); Installer.check(true); break;
            case "update": if (Installer.may(h)) Installer.get(SET, App.prefs().getString("newurl", ""), App.it.getPackageName()); break;
            case "flag": App.prefs().edit().putBoolean(v, !App.prefs().getBoolean(v, true)).apply(); show(a, false); break;
            case "kb": { final boolean on = !App.prefs().getBoolean("syskb", false); App.prefs().edit().putBoolean("syskb", on).apply(); Core.tell(15, "0\t" + (on ? 1 : 0)); show(a, false); break; }
            case "sug": { final boolean on = !App.prefs().getBoolean("words", true); App.prefs().edit().putBoolean("words", on).apply(); Core.tell(15, "1\t" + (on ? 1 : 0)); show(a, false); break; }
            case "dialer": { final RoleManager r = App.it.getSystemService(RoleManager.class); if (Calls.mine()) h.go(new Intent(Settings.ACTION_MANAGE_DEFAULT_APPS_SETTINGS), true); else if (r != null && r.isRoleAvailable(RoleManager.ROLE_DIALER)) App.main.post(() -> { try { h.startActivityForResult(r.createRequestRoleIntent(RoleManager.ROLE_DIALER), Host.HOME); } catch (Exception ignored) { } }); break; }
            case "set": h.go(v.equals("app") || v.equals("full") || v.equals("batt") ? new Intent(v.equals("app") ? Settings.ACTION_APPLICATION_DETAILS_SETTINGS : v.equals("full") ? "android.settings.MANAGE_APP_USE_FULL_SCREEN_INTENT" : Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS).setData(v.equals("batt") ? null : Uri.parse("package:" + App.it.getPackageName())) : new Intent(v), true); break;
            case "test": { final long t = System.currentTimeMillis() + 10000; Ring.box(App.it).edit().putString("list", Ring.box(App.it).getString("list", "") + "Z\t0\t" + t + "\t0\t" + T.t("Test alarm") + "\n").commit(); Ring.plan(App.it); Core.tell(21, "0\tRings in 10 seconds. You can close DottiOS"); break; }
            case "back": Backups.make(true); break;
            case "restore": w(a).add("sure=" + v); show(a, true); break;
            case "restore2": Backups.restore(h, v); break;
            case "share": App.main.post(() -> h.op(20, 1, 0, Reports.file().getPath())); break;
            case "drop": Reports.file().delete(); w(a).removeLast(); show(a, true); break;
            case "lock": h.lock(Integer.parseInt(v), ""); break;
            /* the store */
            case "sq": sfind = f(f, "s"); if (sfind.isEmpty()) break; hits = null; hitmsg = "Looking"; show(a, false); App.run(App.net, () -> { try { hits = new JSONObject(Web.text("https://search.f-droid.org/api/search_apps?q=" + Uri.encode(sfind))).getJSONArray("apps"); hitmsg = hits.length() == 0 ? "Nothing found" : ""; } catch (Exception e) { hitmsg = "Could not reach F-Droid. Check your internet"; } fresh(STORE); }); break;
            case "get": { if (!Installer.may(h)) break; final String[] q = v.split("\\|"); Installer.get(STORE, "https://f-droid.org/repo/" + q[0] + "_" + q[1] + ".apk", q[0]); break; }
            case "url": h.go(new Intent(Intent.ACTION_VIEW, Uri.parse(v)), true); break;
            case "run": { final Intent i = App.it.getPackageManager().getLaunchIntentForPackage(v); if (i != null) h.go(i, true); break; }
            default:
        }
    }
    private static String sent = "", sentTo = ""; private static long sentAt;

    private static void show(int a, boolean start) {
        if (a != now) return;
        final String at = w(a).getLast(); final int e = at.indexOf('='); final String k = e < 0 ? at : at.substring(0, e), v = e < 0 ? "" : at.substring(e + 1);
        if (start && a != STORE) Installer.state = "";
        try { if (a == TEL) tel(k, v); else if (a == MSG) msg(k, v); else if (a == CON) con(k, v); else if (a == SET) set(k, v); else if (a == STORE) store(k, v); }
        catch (SecurityException x) { new P(a, "no", "b", "").text("Android did not allow this. Check the permissions of DottiOS in Android’s settings.").show(); }
    }
    private static String when(long t) { final long n = System.currentTimeMillis(); return DateUtils.isToday(t) ? DateUtils.formatDateTime(App.it, t, DateUtils.FORMAT_SHOW_TIME) : DateUtils.formatDateTime(App.it, t, n - t < 6 * 86400000L ? DateUtils.FORMAT_SHOW_WEEKDAY | DateUtils.FORMAT_ABBREV_WEEKDAY : DateUtils.FORMAT_SHOW_DATE | DateUtils.FORMAT_ABBREV_MONTH); }
    private static String nm(String n) { final String s = People.name(n); return s.isEmpty() ? n.isEmpty() ? T.t("Private number") : n : s; }

    /* ---------- DottiPhone ---------- */
    private static void tel(String k, String v) {
        if (k.equals("one")) { final P p = new P(TEL, "one" + v, "b", ""); p.face("n" + nm(v)).big(nm(v)); if (!nm(v).equals(v)) p.mid(v); p.round("call:" + v, "46", "Call", "2bb673", "sms:" + v, "47", "Message", "3a63f0"); if (nm(v).equals(v)) p.btn("save:" + v, "Save as contact", false); p.head("Calls"); log(p, v); p.show(); return; }
        final P p = new P(TEL, "main", typed.isEmpty() ? "r" : "", "Phone").keys(typed).round("call", "46", "Call", "2bb673"); typed = "";
        if (App.has("android.permission.READ_CALL_LOG")) { p.head("Recent calls"); log(p, null); } else p.row("ask:9", "s46,2bb673", "Show recent calls", "Android asks you first");
        p.show();
    }
    private static void log(P p, String number) {
        if (!App.has("android.permission.READ_CALL_LOG")) return;
        int n = 0; String last = "";
        try (Cursor c = App.it.getContentResolver().query(CallLog.Calls.CONTENT_URI, new String[]{"number", "type", "date", "duration"}, null, null, "date DESC")) {
            while (c != null && c.moveToNext() && n < 60) {
                final String no = c.getString(0) == null ? "" : c.getString(0); if (number != null && !android.telephony.PhoneNumberUtils.compare(no, number) || number == null && no.equals(last)) continue; last = no; n++;
                final int t = c.getInt(1), s = c.getInt(3); final String what = t == CallLog.Calls.MISSED_TYPE ? T.t("Missed") : t == CallLog.Calls.OUTGOING_TYPE ? T.t("You called") : t == CallLog.Calls.REJECTED_TYPE ? T.t("Declined") : t == CallLog.Calls.BLOCKED_TYPE ? T.t("Blocked") : T.t("Called you");
                p.row(number == null && !no.isEmpty() ? ">one=" + no : "", "n" + nm(no), nm(no), what + (s > 0 ? ", " + (s < 60 ? s + " s" : s / 60 + " " + T.t("min")) : ""), when(c.getLong(2)));
            }
        }
        if (n == 0) p.text("No calls yet.");
    }

    /* ---------- DottiMessages ---------- */
    private static void msg(String k, String v) {
        if (!Texts.ok()) { new P(MSG, "ask", "", "Messages").text("DottiMessages shows the text messages on this phone and sends new ones. Your phone’s own messages app stays in charge and keeps receiving them.").btn("ask:8", "Show my messages", true).show(); return; }
        Texts.watch();
        if (k.equals("new")) { new P(MSG, "new" + v, "b", "New message").field("to", "Phone number", v, "").write("send", "Write a message").show(); return; }
        if (k.equals("num")) for (String[] t : Texts.threads()) if (android.telephony.PhoneNumberUtils.compare(t[1], v)) { k = "t"; v = t[0]; break; }
        if (k.equals("t") || k.equals("num")) {
            final List<String[]> l = k.equals("t") ? Texts.thread(v) : new ArrayList<>(); final String no = l.isEmpty() ? v : l.get(l.size() - 1)[0];
            final P p = new P(MSG, k + v, sent.isEmpty() ? "be" : "ber", nm(no)); boolean had = false;
            for (int i = 0; i < l.size(); i++) { final String[] m = l.get(i); final int t = Integer.parseInt(m[3]); final long d = Long.parseLong(m[2]); had |= t != 1 && m[1].equals(sent) && d > sentAt - 5000; final boolean gap = i + 1 == l.size() || !l.get(i + 1)[3].equals(m[3]) || Long.parseLong(l.get(i + 1)[2]) - d > 600000; p.say(t != 1, m[1], t == 5 ? T.t("Not sent") : t == 4 || t == 6 ? T.t("Sending") : gap ? when(d) : ""); }
            if (!sent.isEmpty() && sentTo.equals(no) && !had && System.currentTimeMillis() - sentAt < 20000) p.say(true, sent, T.t("Sending")); else sent = "";
            p.write("send:" + no, "Write a message").show(); return;
        }
        final P p = new P(MSG, "main", "", "Messages").btn(">new", "New message", true); int n = 0;
        for (String[] t : Texts.threads()) { p.row(">t=" + t[0], "n" + nm(t[1]), (t[4].equals("0") && t[5].equals("1") ? "● " : "") + nm(t[1]), t[2].length() > 90 ? t[2].substring(0, 90) : t[2], when(Long.parseLong(t[3]))); n++; }
        if (n == 0) p.text("No messages yet."); p.show();
    }

    /* ---------- DottiContacts ---------- */
    private static void con(String k, String v) {
        if (!People.ok()) { new P(CON, "ask", "", "Contacts").btn("ask:6", "Show my phone’s contacts", true).row("!own", "s10,12a594", "Kept in DottiOS", "Contacts you added here before").show(); return; }
        if (k.equals("new")) { new P(CON, "new", "b", "New contact").field("name", "Name", "", "").field("phone", "Phone", "", "").field("mail", "Email", "", "").btn("add", "Save", true).show(); return; }
        if (k.equals("p")) {
            final List<String[]> d = People.details(v); if (d.isEmpty()) { back(CON); return; } String no = "";
            for (String[] x : d) if (x[0].equals("phone") && no.isEmpty()) no = x[1];
            final P p = new P(CON, "p" + v, "b", "").face("n" + d.get(0)[1]).big(d.get(0)[1]); if (!no.isEmpty()) p.round("call:" + no, "46", "Call", "2bb673", "sms:" + no, "47", "Message", "3a63f0");
            for (String[] x : d) if (x[0].equals("phone")) p.row("call:" + x[1], "s46,2bb673", x[1], "Phone"); else if (x[0].equals("mail")) p.row("mail:" + x[1], "s3,8a5bd6", x[1], "Email");
            p.btn("edit:" + v, "Edit", false).show(); return;
        }
        final P p = new P(CON, "main", "", "Contacts").field("q", "Search", find, "q").btns(">new", "New contact", "!own", "Kept in DottiOS"); int n = 0;
        for (String[] c : People.list(find)) { p.row(">p=" + c[0], "n" + c[1], c[1], c[2]); n++; }
        if (n == 0) p.text(find.isEmpty() ? "No contacts with a phone number yet." : "Nothing found"); p.show();
    }

    /* ---------- Settings, This phone ---------- */
    private static void set(String k, String v) {
        final android.content.SharedPreferences q = App.prefs();
        if (k.equals("upd")) { final String n = q.getString("newest", ""); final boolean is = !n.isEmpty() && Integer.parseInt(n) > BuildNumber.of(App.it); final P p = new P(SET, "upd", "b", "Updates").text(T.f("You have DottiOS %.", BuildNumber.name(App.it))); if (is) p.row("", "s36,0891b2", T.f("Build % is ready", n), "Your notes, files and settings stay").btn("update", "Download and install", true); else p.btn("check", "Look for a new version", true); if (!Installer.state.isEmpty()) p.text(Installer.state); p.sw("flag:autocheck", "s36,5b6673", "Look once a day", "Only asks GitHub for the version number", q.getBoolean("autocheck", true)).text(android.os.Build.MODEL + ", Android " + android.os.Build.VERSION.RELEASE + ", " + (android.os.Build.SUPPORTED_64_BIT_ABIS.length > 0 ? "64-bit" : "32-bit") + ", " + String.join(" ", android.os.Build.SUPPORTED_ABIS) + ", Linux " + System.getProperty("os.version") + ", " + android.os.Build.DISPLAY).show(); return; }
        if (k.equals("back")) { final P p = new P(SET, "back", "b", "Backups").sw("flag:autoback", "s8,2b8fe0", "Every day by itself", "Kept in DottiOS, Backups on this phone", q.getBoolean("autoback", true)).btn("back", "Back up now", true); if (!android.os.Environment.isExternalStorageManager()) p.text("Allow access to all files first. Otherwise nothing can be saved."); p.head("Backups on this phone"); int n = 0; for (File x : Backups.list()) { p.row("restore:" + x.getName(), "s8,2b8fe0", x.getName().substring(8, x.getName().length() - 4), x.length() / 1024 + " KB"); n++; } if (n == 0) p.text("None yet."); p.text("A backup is not encrypted. It holds DottiOS’s notes, settings and own files, not your photos and never your PIN.").show(); return; }
        if (k.equals("sure")) { new P(SET, "sure", "b", "Restore this backup?").text(T.f("Everything in DottiOS now is replaced by %. Your photos and other files stay as they are.", v)).btn("restore2:" + v, "Replace and restart", true).show(); return; }
        if (k.equals("rep")) { new P(SET, "rep", "b", "Problem report").text(T.f("DottiOS stopped on %. The report says where, with your phone’s model and Android version. It stays on this phone until you share it.", DateUtils.formatDateTime(App.it, Reports.file().lastModified(), DateUtils.FORMAT_SHOW_DATE | DateUtils.FORMAT_SHOW_TIME))).btns("share", "Share", "drop", "Delete").show(); return; }
        if (k.equals("alarm")) { final android.app.NotificationManager m = App.it.getSystemService(android.app.NotificationManager.class); final boolean n = m.areNotificationsEnabled(), full = android.os.Build.VERSION.SDK_INT < 34 || m.canUseFullScreenIntent(); final long t = Ring.box(App.it).getLong("next", 0);
            new P(SET, "alarm", "b", "Alarms").text(t > System.currentTimeMillis() ? T.t("Next") + ": " + when(t) + ", " + DateUtils.formatDateTime(App.it, t, DateUtils.FORMAT_SHOW_TIME) : "Nothing is set to ring.").btn("test", "Test: ring in 10 seconds", true).row(n ? "" : "ask:10", "s0,24302e", "Notifications", n ? "Allowed" : "Needed to show the alarm. Tap to allow", n ? "OK" : "").row(full ? "" : "set:full", "s30,3a63f0", "Over the lock screen", full ? "Allowed" : "Tap to allow", full ? "OK" : "").row("set:batt", "s22,2bb673", "Battery limits", "On Samsung, keep DottiOS out of sleeping apps").text("Alarms ring when DottiOS is closed, the screen is off or battery saver is on, and again after a restart. Force stop in Android’s settings turns them off until you open DottiOS.").show(); return; }
        if (k.equals("use")) { use(); return; }
        if (k.equals("loc")) { final P p = new P(SET, "loc", "b", "App lock").text("Hold an app on the home screen and tap Lock or unlock. DottiOS then asks for your fingerprint or the phone’s PIN before it opens the app. It only protects apps opened from DottiOS: Android’s own home screen and notifications still open them."); p.show(); return; }
        final boolean rep = Reports.file().exists(), role = Calls.mine();
        final P p = new P(SET, "main", "b", "This phone");
        if (rep) p.row(">rep", "s22,e5472d", "DottiOS stopped last time", "See the report");
        p.row(">upd", "s36,0891b2", "Updates", q.getString("newest", "").isEmpty() ? "DottiOS " + BuildNumber.name(App.it) : "A new version is ready").row(">back", "s8,2b8fe0", "Backups", "Every day, on this phone").row(">alarm", "s0,24302e", "Alarms", "Check and test them")
            .head("Calls and messages").sw("dialer", "s46,2bb673", "DottiOS answers calls", role ? "DottiOS is your phone app" : "Off. Your normal phone app stays in charge", role).text("Emergency calls always go through the phone’s own app. Text messages are received by your own messages app, and DottiMessages shows the same ones.")
            .head("Keyboard").sw("kb", "s13,5b6673", "Use the phone’s keyboard", "Autocorrect, swipe, emoji, voice, any language", q.getBoolean("syskb", false)).sw("sug", "s13,3a63f0", "Suggest words", "Above DottiOS’s own keyboard", q.getBoolean("words", true))
            .head("Privacy").row(">loc", "s30,8a5bd6", "App lock", "Fingerprint before an app opens").row("set:" + Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS, "s32,e5472d", "Notifications of all apps", Notes.allowed() ? "On" : "Off").row("set:app", "s30,15803d", "Permissions", "Everything DottiOS may use")
            .head("Phone").row(">use", "s22,2bb673", "App use and storage", "What you use and what takes space").row("set:" + Settings.ACTION_MANAGE_DEFAULT_APPS_SETTINGS, "s31,3a63f0", "Default apps", "Browser, home screen, phone").row("set:" + Settings.ACTION_SETTINGS, "s7,7e8b94", "Android settings", "Everything else");
        p.show();
    }
    private static void use() {
        final P p = new P(SET, "use", "b", "App use and storage"); final AppOpsManager o = App.it.getSystemService(AppOpsManager.class);
        final android.os.StatFs f = new android.os.StatFs(android.os.Environment.getDataDirectory().getPath()); final long all = f.getTotalBytes(), free = f.getAvailableBytes();
        p.row("set:" + Settings.ACTION_INTERNAL_STORAGE_SETTINGS, "s8,2b8fe0", T.f("% used", android.text.format.Formatter.formatShortFileSize(App.it, all - free)), T.f("% free", android.text.format.Formatter.formatShortFileSize(App.it, free))).row("set:" + Intent.ACTION_POWER_USAGE_SUMMARY, "s22,2bb673", "Battery", "Which apps use the battery");
        if (o.unsafeCheckOpNoThrow(AppOpsManager.OPSTR_GET_USAGE_STATS, android.os.Process.myUid(), App.it.getPackageName()) != AppOpsManager.MODE_ALLOWED) { p.row("set:" + Settings.ACTION_USAGE_ACCESS_SETTINGS, "s15,0f766e", "Show time per app", "Allow DottiOS in Android’s list").show(); return; }
        p.head("Today"); final java.util.Calendar c = java.util.Calendar.getInstance(); c.set(java.util.Calendar.HOUR_OF_DAY, 0); c.set(java.util.Calendar.MINUTE, 0);
        final List<UsageStats> l = new ArrayList<>(App.it.getSystemService(UsageStatsManager.class).queryAndAggregateUsageStats(c.getTimeInMillis(), System.currentTimeMillis()).values()); l.sort((x, y) -> Long.compare(y.getTotalTimeInForeground(), x.getTotalTimeInForeground())); int n = 0;
        for (UsageStats u : l) { final long m = u.getTotalTimeInForeground() / 60000; if (m < 1 || n++ > 14) break; String name = u.getPackageName(); try { name = App.it.getPackageManager().getApplicationLabel(App.it.getPackageManager().getApplicationInfo(name, 0)).toString(); } catch (Exception ignored) { } int id = -1; for (Map.Entry<Integer, String> e : Apps.keys.entrySet()) if (e.getValue().startsWith(u.getPackageName() + "/")) id = e.getKey(); p.row("", id < 0 ? "s7,7e8b94" : "a" + id, name, "", m < 60 ? m + " " + T.t("min") : m / 60 + " " + T.t("h") + " " + m % 60 + " " + T.t("min")); }
        if (n == 0) p.text("Nothing yet today."); p.show();
    }

    /* ---------- DottiStore ---------- */
    private static void store(String k, String v) {
        if (k.equals("app")) {
            final P p = new P(STORE, "app" + v, "b", ""); JSONObject a = null; try { for (int i = 0; hits != null && i < hits.length(); i++) if (hits.getJSONObject(i).getString("url").endsWith("/" + v)) a = hits.getJSONObject(i); } catch (Exception ignored) { }
            final String name = a == null ? v : a.optString("name", v); p.face("n" + name).big(name).mid(v); if (a != null) p.text(a.optString("summary"));
            boolean in = false; try { App.it.getPackageManager().getPackageInfo(v, 0); in = true; } catch (Exception ignored) { }
            final String c = code.get(v); if (c == null) { p.text("Looking up the version"); App.run(App.net, () -> { try { code.put(v, "" + new JSONObject(Web.text("https://f-droid.org/api/v1/packages/" + v)).getLong("suggestedVersionCode")); } catch (Exception e) { code.put(v, ""); } fresh(STORE); }); }
            else if (c.isEmpty()) p.text("F-Droid did not answer. Go back and try again."); else p.btn("get:" + v + "|" + c, in ? "Update or install again" : "Install", !in);
            if (in) p.btn("run:" + v, "Open", true); if (!Installer.state.isEmpty()) p.text(Installer.state); p.row("url:https://f-droid.org/packages/" + v, "s43,0f9d94", "More about this app", "Opens in your browser").text("Android asks you before anything is installed. The app comes from F-Droid, a catalogue of open-source apps, and not from DottiOS.").show(); if (c != null && c.isEmpty()) code.remove(v); return;
        }
        Installer.state = ""; final P p = new P(STORE, "main", "", "Store").field("s", "Find an open-source app", sfind, "").btns("sq", "Search F-Droid", "!own", "DottiOS apps"); if (!hitmsg.isEmpty()) p.text(hitmsg);
        try { for (int i = 0; hits != null && i < hits.length() && i < 60; i++) { final JSONObject a = hits.getJSONObject(i); final String u = a.getString("url"); p.row(">app=" + u.substring(u.lastIndexOf('/') + 1), "n" + a.getString("name"), a.getString("name"), a.optString("summary")); } } catch (Exception ignored) { }
        if (hits == null && hitmsg.isEmpty()) p.text("Apps from F-Droid are free and open source. For all other apps, use the Play Store: whatever you install there shows up in DottiOS by itself."); p.show();
    }
    private static final Map<String, String> code = new java.util.concurrent.ConcurrentHashMap<>();
}
