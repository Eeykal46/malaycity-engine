// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/game/UiOverlay.java, Android 5.0+ (API 21).
// Lapisan UI dalam game (SA-MP ON): WebView lutsinar atas surface SDL yang muat HTML mcui (assets/mcui = source/ui/mcui, sama dengan iOS).
// Padanan MCUiOverlay.swift; asal: McUi.java app Android MALAYCITY lama.
//   JS -> native: window.mcNative.send(ev, json) / setModal(bool) / setHot(x, y, w, h) / setHots(json) / showIme()
//   native -> JS: MC.recv(ev, data)   (mc_ui_send dari source/samp)
// Sentuhan: mcui ambil jari HANYA dalam kawasan panas (setHot / setHots, pecahan skrin) atau bila panel terbuka (setModal); TouchRouter
// tanya takes(). Semua medan diubah dalam thread UI sahaja.
package com.eeykal46.malaycity.game;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.Color;
import android.graphics.RectF;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.view.inputmethod.InputMethodManager;
import android.webkit.ConsoleMessage;
import android.webkit.JavascriptInterface;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import com.eeykal46.malaycity.Engine;
import com.eeykal46.malaycity.KeyboardHeight;
import com.eeykal46.malaycity.Screen;
import com.eeykal46.malaycity.web.WebPages;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

final class UiOverlay {
    private static final int QUEUE_MAX = 256;

    private final GameActivity activity;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final KeyboardHeight keyboard;
    private final ArrayDeque<String> queue = new ArrayDeque<>();
    private final int[] corner = new int[2];
    private WebView web;
    private boolean loaded, hidden, modal;
    private List<RectF> hot = new ArrayList<>();
    private float[] edges;

    UiOverlay(GameActivity activity, float[] edges) {
        this.activity = activity;
        this.edges = edges;
        keyboard = new KeyboardHeight(activity, height -> {
            Engine.log("mcui: keyboard " + Math.round(height * 100) + "% of the screen");
            send("kbh", String.format(Locale.ROOT, "%.3f", height));
            activity.keyboardChanged(height);
        });
        web = create();
    }

    View view() {
        return web;
    }

    void load() {
        keyboard.start();
        if (web != null) web.loadUrl("file:///android_asset/mcui/index.html");
        Engine.log("mcui: transparent WebView installed, touches pass through to the game except UI areas");
    }

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    private WebView create() {
        final WebView view;
        try {
            view = new WebView(activity);
        } catch (RuntimeException e) {
            Engine.log("mcui: no WebView: " + e);  // sedang dikemas kini: launcher dah semak masa mula
            return null;
        }
        view.setBackgroundColor(Color.TRANSPARENT);
        WebSettings s = view.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setUseWideViewPort(true);  // <meta viewport> + fitScreen() mcui dipakai macam di iOS
        s.setLoadWithOverviewMode(false);
        s.setTextZoom(100);
        view.setVerticalScrollBarEnabled(false);
        view.setHorizontalScrollBarEnabled(false);
        view.setOverScrollMode(View.OVER_SCROLL_NEVER);
        view.setHapticFeedbackEnabled(false);
        // tepi takuk ("edges") dan papan kekunci ("kbh") dihantar sendiri: WebView baru yang nampak papan kekunci akan geser halaman
        view.setOnApplyWindowInsetsListener((v, insets) -> insets);
        view.setFocusable(false);
        view.setFocusableInTouchMode(false);
        view.setOutlineProvider(null);  // setZ tanpa bayang
        view.setZ(WebPages.INTERFACE);
        view.setVisibility(hidden ? View.GONE : View.VISIBLE);
        view.addJavascriptInterface(new Bridge(), "mcNative");
        view.setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onConsoleMessage(ConsoleMessage m) {
                String where = m.messageLevel() == ConsoleMessage.MessageLevel.ERROR ? " (line " + m.lineNumber() + ")" : "";
                Engine.log("mcui JS: " + m.message() + where);
                return true;
            }
        });
        view.setWebViewClient(new WebViewClient() {
            @Override
            public boolean shouldOverrideUrlLoading(WebView v, String url) {
                return true;  // mcui satu halaman sahaja
            }

            @Override
            public void onPageFinished(WebView v, String url) {
                if (v != web || loaded) return;
                loaded = true;
                Engine.log("mcui: index.html loaded, " + queue.size() + " queued messages sent");
                sendEdges();
                while (!queue.isEmpty()) v.evaluateJavascript(queue.poll(), null);
            }

            // proses WebView mati (memori rendah): tanpa ni Android tutup game. Pasang semula; mcui hantar "ready" dan SA-MP hantar
            // keadaan semula
            @Override
            public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail detail) {
                Engine.log("mcui: WebView process ended, loading it again");
                if (v != web) return true;
                loaded = false;
                modal = false;
                activity.panelChanged(false);
                hot = new ArrayList<>();
                web = null;
                activity.replaceUiView(v, null);
                v.destroy();
                main.postDelayed(() -> {
                    if (activity.isFinishing() || web != null) return;
                    web = create();
                    activity.replaceUiView(null, web);
                    if (web != null) web.loadUrl("file:///android_asset/mcui/index.html");
                }, 1000);
                return true;
            }
        });
        return view;
    }

    /** Jari yang baru menyentuh di (x, y) milik UI? */
    boolean takes(float x, float y) {
        if (web == null || hidden || web.getWidth() <= 0) return false;
        if (modal) return true;
        web.getLocationInWindow(corner);
        float fx = (x - corner[0]) / web.getWidth(), fy = (y - corner[1]) / web.getHeight();
        for (RectF r : hot) if (r.contains(fx, fy)) return true;
        return false;
    }

    void send(String event, String json) {
        String js = "window.MC&&MC.recv(" + JSONObject.quote(event) + "," + json + ")";
        if (loaded && web != null) web.evaluateJavascript(js, null);
        else if (queue.size() < QUEUE_MAX) queue.add(js);
    }

    void setEdges(float[] now) {
        edges = now;
        sendEdges();
    }

    private void sendEdges() {
        if (loaded) send("edges", Screen.edgesJson(edges).toString());
    }

    /** Sorok / tunjuk seluruh lapisan (menu GTA terbuka). Tersorok: semua sentuhan ke game. */
    void show(boolean visible) {
        hidden = !visible;
        if (web != null) web.setVisibility(hidden ? View.GONE : View.VISIBLE);
        if (hidden) hideKeyboard();
    }

    /** Butang Back: mcui tutup panelnya dulu; tiada panel = unhandled (game). */
    void back(Runnable unhandled) {
        if (web == null || !loaded || hidden) {
            unhandled.run();
            return;
        }
        web.evaluateJavascript("!!(window.MC&&MC.back&&MC.back())", used -> {
            if (!"true".equals(used)) unhandled.run();
        });
    }

    void pause() {
        hideKeyboard();
    }

    void resume() {
        sendEdges();
    }

    private InputMethodManager ime() {
        return (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
    }

    private void hideKeyboard() {
        if (web != null) ime().hideSoftInputFromWindow(web.getWindowToken(), 0);
    }

    private void applyModal(boolean on) {
        modal = on;
        activity.panelChanged(on);
        if (web == null) return;
        // fokus hanya bila panel terbuka: papan kekunci Bluetooth dan gamepad milik game selain masa tu
        web.setFocusable(on);
        web.setFocusableInTouchMode(on);
        if (!on) {
            web.clearFocus();
            hideKeyboard();
            activity.focusGame();
        }
    }

    /** window.mcNative (thread JavaBridge). */
    private final class Bridge {
        @JavascriptInterface
        public void send(String event, String json) {
            Engine.uiReceive(event, json == null ? "[]" : json);
        }

        @JavascriptInterface
        public void setModal(boolean on) {
            main.post(() -> applyModal(on));
        }

        @JavascriptInterface
        public void setHot(float x, float y, float w, float h) {
            List<RectF> list = new ArrayList<>();
            if (w > 0 && h > 0) list.add(new RectF(x, y, x + w, y + h));
            main.post(() -> hot = list);
        }

        /** [[x, y, w, h], ...] pecahan skrin. */
        @JavascriptInterface
        public void setHots(String json) {
            List<RectF> list = new ArrayList<>();
            try {
                JSONArray all = new JSONArray(json);
                for (int i = 0; i < all.length(); i++) {
                    JSONArray r = all.getJSONArray(i);
                    float x = (float) r.getDouble(0), y = (float) r.getDouble(1);
                    list.add(new RectF(x, y, x + (float) r.getDouble(2), y + (float) r.getDouble(3)));
                }
            } catch (JSONException e) {
                Engine.log("mcui: bad touch areas: " + e.getMessage());
                return;
            }
            main.post(() -> hot = list);
        }

        /** Dipanggil mcui selepas input.focus(): WebView Android tak buka papan kekunci sendiri untuk fokus dari skrip. */
        @JavascriptInterface
        public void showIme() {
            main.post(() -> {
                if (web == null) return;
                web.setFocusable(true);
                web.setFocusableInTouchMode(true);
                web.requestFocus();
                main.postDelayed(() -> {
                    if (web != null) ime().showSoftInput(web, InputMethodManager.SHOW_IMPLICIT);
                }, 80);
            });
        }
    }
}
