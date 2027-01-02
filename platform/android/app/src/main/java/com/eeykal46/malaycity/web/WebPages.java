// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/web/WebPages.java, Android 5.0+ (API 21).
// Halaman web atas game (source/malaycity/include/mc_web.h): satu WebView setiap halaman, di antara gambar game dan mcui. Halaman yang difokus
// naik ke atas mcui dan memegang setiap sentuhan, kecuali semasa panel mcui (chat, dialog) terbuka.
// Arahan datang dari thread game lewat command(), semuanya dijalankan dalam thread UI mengikut urutan.
package com.eeykal46.malaycity.web;

import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.webkit.CookieManager;
import android.webkit.WebView;

import com.eeykal46.malaycity.Engine;
import com.eeykal46.malaycity.game.GameActivity;

import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.Map;

public final class WebPages {
    public interface Answer {
        void is(boolean yes);
    }

    private static final int OPEN = 1, CLOSE = 2, LOAD = 3, SHOW = 4, FOCUS = 5, SCRIPT = 6, SHOW_ALL = 7, TOOLS = 8, ANSWER = 9;  // McWebCommand
    private static final float BEHIND = 1, NEXT = .01f, FOCUSED = 3;  // susunan dalam skrin; mcui = INTERFACE
    public static final float INTERFACE = 2;

    private static volatile WebPages running;

    final GameActivity activity;
    final Handler main = new Handler(Looper.getMainLooper());
    final String script;
    private final ViewGroup screen;
    private final Map<Integer, WebPage> pages = new LinkedHashMap<>();  // ikut susunan dibuka
    private WebPage focused;
    private boolean covered;  // menu GTA terbuka
    private boolean panel;    // panel mcui terbuka
    private boolean away;     // app ditinggalkan
    private float keyboard;   // pecahan tinggi skrin

    private WebPages(GameActivity activity, ViewGroup screen) {
        this.activity = activity;
        this.screen = screen;
        script = WebPage.readScript(activity);
    }

    /** null = enjin dibina tanpa source/malaycity. */
    public static WebPages start(GameActivity activity, ViewGroup screen) {
        try {
            nativeStart();
        } catch (UnsatisfiedLinkError e) {
            return null;
        }
        return running = new WebPages(activity, screen);
    }

    // ---- dari enjin (mc_android_web.cpp), thread game

    static void command(int command, int page, int value, byte[] text) {
        final WebPages all = running;
        final String words = text == null ? "" : new String(text, StandardCharsets.UTF_8);
        if (all != null) all.main.post(() -> all.run(command, page, value, words));
    }

    private void run(int command, int number, int value, String text) {
        if (activity.isFinishing()) return;
        if (command == OPEN) {
            pages.put(number, new WebPage(this, number, text));
            arrange();
            return;
        }
        if (command == SHOW_ALL) {
            covered = value == 0;
            for (WebPage page : pages.values()) page.apply();
            if (covered) hideKeyboard();
            return;
        }
        final WebPage page = pages.get(number);
        if (page == null) return;
        switch (command) {
            case CLOSE:
                if (focused == page) focus(null);
                pages.remove(number);
                page.close();
                // log masuk yang baru: Android menulisnya ke storan setiap 30 saat sahaja, dan app boleh dimatikan sebelum tu
                new Thread(() -> CookieManager.getInstance().flush(), "cookies").start();
                break;
            case LOAD:
                page.load(text);
                break;
            case SHOW:
                page.show(value != 0);
                break;
            case FOCUS:
                if (value != 0) focus(page);
                else if (focused == page) focus(null);
                break;
            case SCRIPT:
                page.script(text);
                break;
            case TOOLS:
                WebView.setWebContentsDebuggingEnabled(value != 0);  // chrome://inspect di komputer, lewat kabel USB
                break;
            case ANSWER:
                page.answer(value != 0);
                break;
            default:
                break;
        }
    }

    private void focus(WebPage page) {
        if (focused == page) return;
        final WebPage old = focused;
        focused = page;
        if (old != null) old.give();
        arrange();
        if (page != null) takeKeys();
        else if (!panel) {
            hideKeyboard();
            activity.focusGame();
        }
    }

    // Setiap halaman satu aras sendiri: dua yang sama aras dilukis ikut susunan frame yang lama (Android 11)
    private void arrange() {
        float z = BEHIND;
        for (WebPage page : pages.values()) page.depth(page == focused && !panel ? FOCUSED : (z += NEXT));
    }

    // ---- dari GameActivity, thread UI

    /** Halaman yang memegang setiap sentuhan sekarang, null = tiada. */
    public View holder() {
        return focused == null || panel || covered ? null : focused.view();
    }

    /** Papan kekunci (Bluetooth atau skrin) ke halaman yang difokus. false = tiada. */
    public boolean takeKeys() {
        if (holder() == null) return false;
        focused.take();
        return true;
    }

    /** Panel mcui dibuka / ditutup: ia sentiasa di atas halaman. */
    public void panel(boolean open) {
        if (open && holder() != null) hideKeyboard();  // kotak dalam halaman; mcui membukanya semula untuk kotaknya sendiri
        panel = open;
        arrange();
    }

    /** App ditinggalkan / dibuka semula: halaman berhenti melukis dan berbunyi, dan log masuk yang baru disimpan ke telefon. */
    public void away(boolean on) {
        away = on;
        for (WebPage page : pages.values()) page.apply();
        if (on) CookieManager.getInstance().flush();
    }

    /** Butang Back: kekunci Escape untuk halaman. false = tiada halaman yang difokus. */
    public boolean back() {
        final View view = holder();
        if (view == null) return false;
        view.dispatchKeyEvent(new KeyEvent(KeyEvent.ACTION_DOWN, KeyEvent.KEYCODE_ESCAPE));
        view.dispatchKeyEvent(new KeyEvent(KeyEvent.ACTION_UP, KeyEvent.KEYCODE_ESCAPE));
        return true;
    }

    /** Papan kekunci skrin berubah tinggi: kotak yang ditaip dinaikkan ke atasnya. */
    public void keyboard(float height) {
        final boolean closed = keyboard > 0 && height <= 0;
        keyboard = height;
        for (WebPage page : pages.values()) page.lift(height);
        if (closed) main.postDelayed(() -> {
            if (keyboard <= 0 && holder() != null) focused.leaveBox();
        }, 300);  // antara dua kotak ada papan kekunci yang tertutup sekejap
    }

    float keyboard() {
        return keyboard;
    }

    boolean covered() {
        return covered;
    }

    boolean away() {
        return away;
    }

    boolean focused(WebPage page) {
        return focused == page && !panel;
    }

    void place(View view) {
        screen.addView(view, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        // saiznya sebelum skrip halaman yang pertama, tak tunggu pusingan layout yang berikut
        view.measure(View.MeasureSpec.makeMeasureSpec(screen.getWidth(), View.MeasureSpec.EXACTLY),
                View.MeasureSpec.makeMeasureSpec(screen.getHeight(), View.MeasureSpec.EXACTLY));
        view.layout(0, 0, screen.getWidth(), screen.getHeight());
    }

    void remove(View view) {
        screen.removeView(view);
    }

    private void hideKeyboard() {
        final InputMethodManager ime = (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
        ime.hideSoftInputFromWindow(screen.getWindowToken(), 0);
    }

    // ---- ke enjin

    static void loaded(int page, int status) {
        nativeLoaded(page, status);
    }

    static void said(int page, String message) {
        nativeSaid(page, Engine.utf8(message));
    }

    private static native void nativeStart();
    private static native void nativeLoaded(int page, int status);
    private static native void nativeSaid(int page, byte[] message);
}
