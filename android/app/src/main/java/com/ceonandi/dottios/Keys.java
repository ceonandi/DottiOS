package com.ceonandi.dottios;

import android.content.Context;
import android.content.Intent;
import android.speech.RecognizerIntent;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
import android.view.View;
import android.view.WindowInsets;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.Arrays;

/** Typing: the phone's own keyboard when the person wants it, and the words above DottiOS's keyboard. */
final class Keys {
    private final Host a; private final EditText box; private boolean own, open;
    Keys(Host a, FrameLayout f) {
        this.a = a;
        box = new EditText(a) { @Override protected void onSelectionChanged(int s, int e) { super.onSelectionChanged(s, e); if (Keys.this.open && !own) send(); } };
        box.setAlpha(0); box.setCursorVisible(false); box.setFocusable(false); box.setShowSoftInputOnFocus(true); box.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        f.addView(box, 0, new FrameLayout.LayoutParams(2, 2));
        box.addTextChangedListener(new TextWatcher() { public void beforeTextChanged(CharSequence s, int x, int y, int z) { } public void onTextChanged(CharSequence s, int x, int y, int z) { } public void afterTextChanged(Editable e) { if (open && !own) send(); } });
        box.setOnEditorActionListener((v, act, e) -> { if (act == EditorInfo.IME_ACTION_DONE) { Core.post(() -> Core.key('\n')); return true; } return false; });
        f.setOnApplyWindowInsetsListener((v, i) -> { final boolean up = i.isVisible(WindowInsets.Type.ime()); if (up) Core.tell(18, "" + (int) (i.getInsets(WindowInsets.Type.ime()).bottom * 720f / Math.max(1, v.getWidth()))); else if (shown && open) { open = false; Core.tell(20, ""); } shown = up; return i; });
    }
    private boolean shown;
    private void send() { final String s = box.getText().toString(); final int c = Core.b(s.substring(0, Math.max(0, Math.min(s.length(), box.getSelectionEnd())))).length; Core.tell(8, c + "\t" + s.replace('\t', ' ')); }
    void show(int caret, int lines, String text) {
        own = true;
        box.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES | InputType.TYPE_TEXT_FLAG_AUTO_CORRECT | (lines == 1 ? 0 : InputType.TYPE_TEXT_FLAG_MULTI_LINE));
        box.setImeOptions((lines == 1 ? EditorInfo.IME_ACTION_DONE : EditorInfo.IME_FLAG_NO_ENTER_ACTION) | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        box.setText(text); final byte[] b = Core.b(text); box.setSelection(Math.min(text.length(), Core.s(Arrays.copyOf(b, Math.min(b.length, Math.max(0, caret)))).length()));
        own = false; open = true; box.setFocusable(true); box.setFocusableInTouchMode(true); box.requestFocus();
        final InputMethodManager m = (InputMethodManager) a.getSystemService(Context.INPUT_METHOD_SERVICE); m.restartInput(box); box.post(() -> m.showSoftInput(box, 0));
    }
    void hide() { open = false; ((InputMethodManager) a.getSystemService(Context.INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(box.getWindowToken(), 0); box.setFocusable(false); }

    void voice(int lang) { try { a.startActivityForResult(new Intent(RecognizerIntent.ACTION_RECOGNIZE_SPEECH).putExtra(RecognizerIntent.EXTRA_LANGUAGE_MODEL, RecognizerIntent.LANGUAGE_MODEL_FREE_FORM).putExtra(RecognizerIntent.EXTRA_LANGUAGE, lang == 1 ? "hu-HU" : lang == 2 ? "de-DE" : "en-GB"), Host.VOICE); } catch (Exception e) { Core.tell(21, "7\tThis phone has no voice typing"); } }

    /* ---------- words: the most used first, one list per language ---------- */
    private static String[] words = {}; private static int loaded = -1; private static volatile String want = "";
    static void suggest(int lang, String w) {
        want = w;
        App.run(App.bg, () -> {
            if (!w.equals(want)) return;
            if (loaded != lang) { loaded = lang; words = load(new String[]{"en", "hu", "de"}[Math.max(0, Math.min(2, lang))]); }
            Core.tell(9, w.isEmpty() ? "" : String.join("\t", find(words, w.toLowerCase(java.util.Locale.ROOT))));
        });
    }
    private static String[] load(String l) { final java.util.ArrayList<String> r = new java.util.ArrayList<>(); try (BufferedReader b = new BufferedReader(new InputStreamReader(App.it.getAssets().open("words/" + l + ".txt"), java.nio.charset.StandardCharsets.UTF_8))) { String s; while ((s = b.readLine()) != null) r.add(s); } catch (Exception e) { android.util.Log.w("DottiOS", "words", e); } return r.toArray(new String[0]); }
    /** three words: the ones that start like this, and when there are none, the ones that are one slip away */
    static String[] find(String[] all, String w) {
        final String[] r = {"", "", ""}; int n = 0; final String p = plain(w);
        for (int i = 0; i < all.length && n < 3; i++) if (all[i].startsWith(w) && all[i].length() > w.length()) r[n++] = all[i];
        for (int i = 0; i < all.length && n < 3; i++) if (!all[i].equals(w) && plain(all[i]).startsWith(p) && !all[i].startsWith(w)) r[n++] = all[i];
        if (w.length() > 2) for (int i = 0; i < all.length && n < 3; i++) if (slip(all[i], w)) r[n++] = all[i];
        return r;
    }
    private static String plain(String s) { return java.text.Normalizer.normalize(s, java.text.Normalizer.Form.NFD).replaceAll("\\p{M}", ""); }
    private static boolean slip(String a, String b) {
        final int x = a.length(), y = b.length(); if (Math.abs(x - y) > 1 || a.equals(b)) return false;
        int i = 0; while (i < x && i < y && a.charAt(i) == b.charAt(i)) i++;
        int p = x, q = y; while (p > i && q > i && a.charAt(p - 1) == b.charAt(q - 1)) { p--; q--; }
        return p - i <= 1 && q - i <= 1 || p - i == 2 && q - i == 2 && a.charAt(i) == b.charAt(i + 1) && a.charAt(i + 1) == b.charAt(i);
    }
}
