// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/web/WebPage.java, Android 5.0+ (API 21).
// Satu halaman CEF: WebView lutsinar seluas skrin dengan cef.js (source/malaycity/cef/page) sebelum skrip halaman yang pertama.
package com.eeykal46.malaycity.web;

import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.net.Uri;
import android.net.http.SslError;
import android.os.Build;
import android.os.SystemClock;
import android.view.View;
import android.view.WindowManager;
import android.webkit.ConsoleMessage;
import android.webkit.CookieManager;
import android.webkit.JavascriptInterface;
import android.webkit.JsPromptResult;
import android.webkit.JsResult;
import android.webkit.PermissionRequest;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.SslErrorHandler;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.EditText;

import androidx.webkit.WebViewCompat;
import androidx.webkit.WebViewFeature;

import com.eeykal46.malaycity.Engine;

import org.json.JSONArray;
import org.json.JSONException;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

final class WebPage {
    private static final int MOST_RESTARTS = 5;

    private final WebPages all;
    private final int number;
    private final List<PermissionRequest> asking = new ArrayList<>();  // mikrofon: menunggu jawapan pemain
    private AlertDialog box;  // alert, confirm atau prompt yang sedang terbuka
    private WebView web;
    private PageWithScript old;  // WebView lama sahaja
    private String address;
    private boolean shown, closed;
    private float depth;
    private int restarts;

    // muatan halaman utama yang sedang berjalan
    private int wrong;            // kod HTTP yang server beri kalau bukan 200; 0 = tiada
    private boolean waiting;      // onPageStarted sudah, onPageFinished belum
    private boolean broken;       // tak dapat dimuat: halaman ralat putih Android tak ditunjuk
    private String left;          // alamat yang masih dimuat semasa alamat lain diminta: onPageFinished-nya bukan milik kita lagi
    private String running;
    private long brokenAt;
    private int turn;

    static String readScript(Context context) {
        try (InputStream in = context.getAssets().open("cef/cef.js")) {
            final ByteArrayOutputStream out = new ByteArrayOutputStream();
            final byte[] part = new byte[8192];
            for (int n; (n = in.read(part)) > 0; ) out.write(part, 0, n);
            return new String(out.toByteArray(), StandardCharsets.UTF_8);
        } catch (IOException e) {
            Engine.log("cef: " + e);
            return "";
        }
    }

    WebPage(WebPages all, int number, String address) {
        this.all = all;
        this.number = number;
        this.address = address;
        create();
    }

    View view() {
        return web;
    }

    // ---- arahan

    void load(String address) {
        this.address = address;
        closeBox();
        left = waiting ? running : null;
        begin();
        if (web != null) go();
    }

    private void go() {
        web.loadUrl(old == null ? address : old.address(address));
    }

    void show(boolean on) {
        shown = on;
        apply();
    }

    void script(String text) {
        if (web != null) web.evaluateJavascript(text, null);
    }

    void close() {
        closed = true;
        destroy();
    }

    void depth(float z) {
        depth = z;
        if (web != null) web.setZ(z);
    }

    /** Papan kekunci ke halaman ni. */
    void take() {
        if (web == null) return;
        web.setFocusable(true);
        web.setFocusableInTouchMode(true);
        web.requestFocus();
    }

    void give() {
        if (web == null) return;
        web.clearFocus();
        web.setFocusable(false);
        web.setFocusableInTouchMode(false);
        lift(0);
    }

    void apply() {
        if (web == null) return;
        final boolean seen = shown && !broken && !all.covered(), silent = !shown || all.covered() || all.away();
        web.setVisibility(seen ? View.VISIBLE : View.INVISIBLE);  // GONE: halaman tersorok bersaiz 0 x 0
        if (seen && !all.away()) web.onResume();
        else web.onPause();  // document.hidden: tiada lukisan, pemasa perlahan. Skripnya terus jalan
        if (WebViewFeature.isFeatureSupported(WebViewFeature.MUTE_AUDIO)) WebViewCompat.setAudioMuted(web, silent);
        else web.evaluateJavascript("window.__mcCef&&__mcCef.silence(" + silent + ")", null);
    }

    /** Pemain menutup papan kekunci: kotak itu dilepaskan (macam iPhone), kalau tak ia terbuka semula sendiri bila halaman difokus lagi. */
    void leaveBox() {
        script("window.__mcCef&&__mcCef.leave()");
    }

    /** Jawapan pemain kepada soalan mikrofon. Kebenaran Android untuk app menyusul kalau belum ada. */
    void answer(boolean yes) {
        if (yes) all.activity.microphone(this::allow);
        else allow(false);
    }

    private void allow(boolean yes) {
        for (PermissionRequest request : asking) {
            if (yes) request.grant(new String[] {PermissionRequest.RESOURCE_AUDIO_CAPTURE});
            else request.deny();
        }
        asking.clear();
    }

    /** alert, confirm, prompt. Skrip halaman menunggu sampai dijawab; menutup kotaknya dengan cara lain = Cancel. Halaman tersorok tak bertanya. */
    private boolean ask(String url, String message, boolean cancel, String text, JsResult answer) {
        closeBox();
        if (web == null || web.getVisibility() != View.VISIBLE || all.activity.isFinishing()) {
            answer.cancel();
            return true;
        }
        final EditText input = text == null ? null : new EditText(all.activity);
        if (input != null) {
            input.setSingleLine();
            input.setText(text);
            input.selectAll();
            input.setOnEditorActionListener((view, action, key) -> box.getButton(AlertDialog.BUTTON_POSITIVE).performClick());  // Done, Enter
        }
        final AlertDialog.Builder b = new AlertDialog.Builder(all.activity).setTitle(Uri.parse(url).getHost()).setMessage(message).setView(input)
                .setOnCancelListener(d -> answer.cancel()).setPositiveButton("OK", (d, w) -> {
                    if (input != null) ((JsPromptResult) answer).confirm(input.getText().toString());
                    else answer.confirm();
                });
        if (cancel) b.setNegativeButton("Cancel", (d, w) -> answer.cancel());
        box = b.create();
        if (input != null) box.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_VISIBLE);
        box.show();
        if (input != null) input.requestFocus();
        return true;
    }

    private void closeBox() {
        if (box != null && box.isShowing()) box.cancel();
        box = null;
    }

    void lift(float keyboard) {
        final WebView view = web;
        if (view == null) return;
        if (keyboard <= 0 || !all.focused(this)) {
            view.setTranslationY(0);
            return;
        }
        view.evaluateJavascript("window.__mcCef&&__mcCef.typing()", box -> {
            if (view != web) return;
            float up = 0;
            try {
                final float bottom = (float) new JSONArray(box).getDouble(1) + 0.03f;
                up = Math.max(0, Math.min(keyboard, bottom - (1 - keyboard)));
            } catch (JSONException ignored) {
                // tiada kotak yang sedang ditaip
            }
            view.setTranslationY(-up * view.getHeight());
        });
    }

    // ---- WebView

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    private void create() {
        left = null;
        begin();
        final WebView view;
        try {
            view = new WebView(all.activity);
        } catch (RuntimeException e) {
            Engine.log("cef: no WebView: " + e);  // sedang dikemas kini
            WebPages.loaded(number, 0);
            return;
        }
        web = view;
        view.setBackgroundColor(Color.TRANSPARENT);
        final WebSettings s = view.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setDatabaseEnabled(true);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setMixedContentMode(WebSettings.MIXED_CONTENT_COMPATIBILITY_MODE);
        s.setUseWideViewPort(true);
        s.setLoadWithOverviewMode(true);  // halaman saiz PC dikecilkan ke skrin (cef.js, viewport)
        s.setTextZoom(100);
        s.setSupportZoom(false);
        CookieManager.getInstance().setAcceptThirdPartyCookies(view, true);
        view.setVerticalScrollBarEnabled(false);
        view.setHorizontalScrollBarEnabled(false);
        view.setOverScrollMode(View.OVER_SCROLL_NEVER);
        view.setHapticFeedbackEnabled(false);
        view.setOutlineProvider(null);  // setZ tanpa bayang
        view.setOnApplyWindowInsetsListener((v, insets) -> insets);  // papan kekunci: lift()
        view.setFocusable(false);
        view.setFocusableInTouchMode(false);
        view.setZ(depth);
        view.addJavascriptInterface(new Bridge(), "mcWeb");
        if (WebViewFeature.isFeatureSupported(WebViewFeature.DOCUMENT_START_SCRIPT))
            WebViewCompat.addDocumentStartJavaScript(view, all.script, Collections.singleton("*"));
        else old = new PageWithScript(all.script);
        view.setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onConsoleMessage(ConsoleMessage m) {
                if (m.messageLevel() == ConsoleMessage.MessageLevel.ERROR) Engine.log("cef: page error: " + m.message() + " (" + m.sourceId() + ":" + m.lineNumber() + ")");
                return true;
            }

            @Override
            public void onPermissionRequest(PermissionRequest request) {
                final String[] wanted = request.getResources();
                if (wanted.length != 1 || !wanted[0].equals(PermissionRequest.RESOURCE_AUDIO_CAPTURE)) {  // kamera, DRM, MIDI
                    request.deny();
                    return;
                }
                asking.add(request);
                WebPages.said(number, "ask\nmicrophone\n" + request.getOrigin());
            }

            @Override
            public void onPermissionRequestCanceled(PermissionRequest request) {
                asking.remove(request);
            }

            @Override
            public boolean onJsAlert(WebView view, String url, String message, JsResult result) {
                return ask(url, message, false, null, result);
            }

            @Override
            public boolean onJsConfirm(WebView view, String url, String message, JsResult result) {
                return ask(url, message, true, null, result);
            }

            @Override
            public boolean onJsPrompt(WebView view, String url, String message, String text, JsPromptResult result) {
                return ask(url, message, true, text == null ? "" : text, result);
            }

            // server yang menutup atau menukar halaman, bukan pemain: tiada "Leave this page?"
            @Override
            public boolean onJsBeforeUnload(WebView view, String url, String message, JsResult result) {
                result.confirm();
                return true;
            }
        });
        view.setWebViewClient(new Client());
        apply();
        all.place(view);
        go();
    }

    private void destroy() {
        final WebView view = web;
        web = null;
        asking.clear();
        closeBox();
        if (view == null) return;
        all.remove(view);
        view.destroy();
    }

    private void begin() {
        ++turn;
        wrong = 0;
        waiting = broken = false;
        running = null;
    }

    // Turutan onPageStarted, onReceivedHttpError dan onReceivedError untuk satu muatan berbeza ikut versi WebView
    private void started(String url) {
        if (broken && url.equals(running) && SystemClock.uptimeMillis() - brokenAt < 1000) return;
        ++turn;
        broken = false;
        waiting = true;
        running = url;
        apply();
    }

    private void failed(String url, String why) {
        Engine.log("cef: cannot load " + url + ": " + why);
        broken = waiting = true;
        running = url;
        brokenAt = SystemClock.uptimeMillis();
        apply();
        final int now = turn;
        all.main.postDelayed(() -> {
            if (now == turn) finished(url);  // onPageFinished tak datang
        }, 500);
    }

    private void finished(String url) {
        if (closed || (!waiting && url.equals(left))) return;
        if (!waiting && running != null) return;  // sudah dilaporkan
        final int status = broken ? 0 : wrong != 0 ? wrong : 200;
        wrong = 0;
        if (status >= 300 && status < 400) return;  // PageWithScript: halaman yang hanya membawa ke alamat lain
        WebPages.loaded(number, status);
        waiting = false;
        left = null;
        running = url;
        if (broken) return;
        restarts = 0;
        apply();  // halaman baru belum tahu ia patut senyap
    }

    private final class Client extends WebViewClient {
        @Override
        public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
            return other(request.getUrl().getScheme());
        }

        @Override
        @SuppressWarnings("deprecation")
        public boolean shouldOverrideUrlLoading(WebView view, String url) {
            final int end = url.indexOf(':');
            return other(end < 0 ? null : url.substring(0, end));
        }

        // pautan ke app lain (intent:, market:, tel:) tak dibuka dari halaman server
        private boolean other(String scheme) {
            return !"http".equalsIgnoreCase(scheme) && !"https".equalsIgnoreCase(scheme);
        }

        @Override
        public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
            return old == null ? null : old.answer(request, code -> all.main.post(() -> wrong = code == 200 ? 0 : code));
        }

        @Override
        public void onPageStarted(WebView view, String url, Bitmap icon) {
            if (view == web) started(url);
        }

        @Override
        public void onPageFinished(WebView view, String url) {
            if (view == web) finished(url);
        }

        @Override
        public void onReceivedHttpError(WebView view, WebResourceRequest request, WebResourceResponse response) {
            if (view == web && request.isForMainFrame()) wrong = response.getStatusCode();
        }

        @Override
        public void onReceivedError(WebView view, WebResourceRequest request, WebResourceError error) {
            if (view == web && Build.VERSION.SDK_INT >= 23 && request.isForMainFrame())
                failed(request.getUrl().toString(), error.getErrorCode() + " " + error.getDescription());
        }

        @Override
        @SuppressWarnings("deprecation")
        public void onReceivedError(WebView view, int code, String description, String url) {  // Android 5: halaman utama sahaja
            if (view == web) failed(url, code + " " + description);
        }

        @Override
        public void onReceivedSslError(WebView view, SslErrorHandler handler, SslError error) {
            handler.cancel();
            if (view == web && error.getUrl().equals(running == null ? address : running)) failed(error.getUrl(), "certificate error " + error.getPrimaryError());
        }

        // semua WebView kongsi satu proses: bila ia mati (memori rendah), setiap halaman dibuka semula
        @Override
        public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
            if (view != web) return true;
            destroy();
            if (++restarts > MOST_RESTARTS) {
                Engine.log("cef: the WebView process keeps ending, page given up");
                WebPages.loaded(number, 0);
                return true;
            }
            Engine.log("cef: WebView process ended, page opened again");
            all.main.postDelayed(() -> {
                if (closed || web != null || all.activity.isFinishing()) return;
                create();
                if (all.focused(WebPage.this)) all.takeKeys();
            }, 1000);
            return true;
        }
    }

    /** window.mcWeb (thread JavaBridge). */
    private final class Bridge {
        @JavascriptInterface
        public void said(String message) {
            if (message == null || closed) return;
            if (message.startsWith("typing")) all.main.post(() -> lift(all.keyboard()));
            else WebPages.said(number, message);
        }
    }
}
