// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/LauncherActivity.java, Android 5.0+ (API 21).
// Skrin pertama app: launcher MALAYCITY (HTML assets/launcher/index.html = source/ui/launcher, sama dengan iOS) dalam WebView, dengan
// jambatan window.MCNative. Semak manifest -> muat turun data -> nama + tetapan -> PLAY -> GameActivity dalam proses yang sama.
// Padanan LauncherViewController.swift + MCBridge.swift; asal: LauncherActivity.java app Android MALAYCITY lama.
package com.eeykal46.malaycity.launcher;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.media.AudioManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.webkit.ConsoleMessage;
import android.webkit.JavascriptInterface;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.eeykal46.malaycity.Engine;
import com.eeykal46.malaycity.KeepAliveService;
import com.eeykal46.malaycity.KeyboardHeight;
import com.eeykal46.malaycity.Microphone;
import com.eeykal46.malaycity.Screen;
import com.eeykal46.malaycity.game.GameActivity;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Locale;
import java.util.UUID;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.RejectedExecutionException;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public final class LauncherActivity extends Activity implements Downloader.Listener {
    /** Versi WebView terendah yang mcui perlukan (CSS inset, max(), aspect-ratio). */
    private static final int WEBVIEW_MIN = 88;
    private static final String WEBVIEW_STORE = "https://play.google.com/store/apps/details?id=com.google.android.webview";
    private static final int BACKGROUND = Color.rgb(11, 5, 8);
    /** Yang teras SA-MP baca sendiri dari SAMP/sa-mp.cfg (client_settings.h): kunci HTML, kunci fail, lalai. Sama dengan iOS dan PC. */
    private static final String[][] IN_GAME = {{"sampFps", "fpslimit", "60"}, {"voice", "voicechat", "1"},
            {"voicesVolume", "voicevolume", "100"}, {"micVolume", "micvolume", "100"}};
    private static final int MICROPHONE_REQUEST = 4605;

    /** Semakan, tetapan dan PLAY satu demi satu (manifest, senarai fail dan indeks dikongsi). */
    private final ExecutorService work = Executors.newSingleThreadExecutor();
    /** Status server dan launcher.json: jangan tunggu semakan fail. */
    private final ExecutorService net = Executors.newFixedThreadPool(2);

    private WebView web;
    private SharedPreferences prefs;
    private File data;
    private SettingsFile settings;
    private volatile Downloader downloader;
    private volatile boolean destroyed;
    private volatile int screenHz = 60;
    private volatile JSONObject content;
    private String versionName = "?";
    private int versionCode;
    private boolean pageReady;
    private float[] edges = {0, 0, 0, 0};
    private KeyboardHeight keyboard;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        // ikon app ditekan semasa game masih hidup (dibuka asalnya dari pemasang atau app lain): balik ke game
        if (Engine.gameRunning()) {
            startActivity(new Intent(this, GameActivity.class).addFlags(Intent.FLAG_ACTIVITY_REORDER_TO_FRONT));
            finish();
            return;
        }
        Screen.fill(getWindow());
        getWindow().getDecorView().setBackgroundColor(BACKGROUND);
        if (!Engine.start(this)) {
            message("This phone cannot run MALAYCITY.\n\n" + Engine.loadError(), null, null);
            return;
        }
        try {
            PackageInfo info = getPackageManager().getPackageInfo(getPackageName(), 0);
            versionName = info.versionName;
            versionCode = info.versionCode;
        } catch (PackageManager.NameNotFoundException ignored) {
        }
        data = Engine.dataFolder(this);
        prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        settings = new SettingsFile(data);
        Microphone.choose(prefs.getString("microphone", ""));
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        screenHz = Screen.maxHz(this);
        Engine.log("launcher: version " + versionName + " (" + versionCode + "), data " + data + ", screen up to " + screenHz + " Hz");

        try {
            web = new WebView(this);
        } catch (RuntimeException e) {
            Engine.log("no WebView: " + e);  // dimatikan, atau sedang dikemas kini
            message("Android System WebView is missing or being updated.\n\nUpdate \"Android System WebView\" and \"Google Chrome\" in the "
                    + "Play Store, then open MALAYCITY again.", "Open Play Store", () -> openUrl(WEBVIEW_STORE));
            return;
        }
        int version = webViewVersion(web.getSettings().getUserAgentString());
        Engine.log("launcher: WebView " + version);
        // tambahan "any_webview" = ujian emulator (tools/android_screen_check): imej Android 11 ada WebView lama
        if (version > 0 && version < WEBVIEW_MIN && !getIntent().getBooleanExtra("any_webview", false)) {
            message("Android System WebView is too old (" + version + ", needs " + WEBVIEW_MIN + " or newer).\n\nThe game menu and chat "
                    + "need the new version. Update it in the Play Store, then open MALAYCITY again.", "Open Play Store",
                    () -> openUrl(WEBVIEW_STORE));
            return;
        }
        work.execute(() -> {
            Https.prepare(this);
            downloader = new Downloader(data, getFilesDir(), textureType(), this);
            downloader.setDev(deviceId(), prefs.getBoolean("devMode", false));
        });
        openPage();
    }

    /** Jenis tekstur untuk GPU telefon ni: "pvr", "dxt" atau "etc". "" = semua jenis. */
    private String textureType() {
        if (LauncherConfig.ALL_TEXTURES) return "";
        String type = GpuType.detect(), last = prefs.getString("textureType", "");
        if (type.isEmpty()) type = last;  // konteks GL gagal kali ni: jenis yang lepas, jangan muat turun jenis lain
        else if (!type.equals(last)) prefs.edit().putString("textureType", type).apply();
        Engine.log("launcher: textures for this phone: " + (type.isEmpty() ? "all (GPU type unknown)" : type));
        return type;
    }

    static int webViewVersion(String agent) {
        Matcher m = Pattern.compile("Chrome/(\\d+)").matcher(String.valueOf(agent));
        return m.find() ? Integer.parseInt(m.group(1)) : 0;
    }

    /** Skrin mesej tanpa WebView (WebView tiada / lama, pustaka tak dapat dimuat). */
    private void message(String text, String button, Runnable action) {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.setBackgroundColor(BACKGROUND);
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        box.setPadding(pad * 2, pad, pad * 2, pad);
        TextView label = new TextView(this);
        label.setText(text);
        label.setTextColor(Color.WHITE);
        label.setTextSize(15);
        label.setGravity(Gravity.CENTER);
        box.addView(label);
        LinearLayout row = new LinearLayout(this);
        row.setPadding(0, pad, 0, 0);
        row.setGravity(Gravity.CENTER);
        if (button != null) row.addView(button(button, action));
        row.addView(button("Exit", this::finishAndRemoveTask));
        box.addView(row);
        setContentView(box);
    }

    private Button button(String text, Runnable action) {
        Button b = new Button(this);
        b.setText(text);
        b.setOnClickListener(v -> action.run());
        return b;
    }

    // ---- halaman

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    private void openPage() {
        web.setBackgroundColor(BACKGROUND);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);  // video latar + muzik launcher
        s.setAllowFileAccess(true);
        s.setAllowContentAccess(false);
        s.setUseWideViewPort(true);  // <meta viewport> dipakai
        s.setLoadWithOverviewMode(false);
        s.setTextZoom(100);  // saiz tulisan telefon tak rosakkan susun atur
        web.setVerticalScrollBarEnabled(false);
        web.setHorizontalScrollBarEnabled(false);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.setLongClickable(false);
        web.setOnLongClickListener(v -> !(v instanceof WebView
                && ((WebView) v).getHitTestResult().getType() == WebView.HitTestResult.EDIT_TEXT_TYPE));  // tekan lama: kotak teks sahaja
        web.setHapticFeedbackEnabled(false);
        web.addJavascriptInterface(new Bridge(), "MCNative");
        web.setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onConsoleMessage(ConsoleMessage m) {
                String where = m.messageLevel() == ConsoleMessage.MessageLevel.ERROR ? " (line " + m.lineNumber() + ")" : "";
                Engine.log("[JS] " + m.message() + where);
                return true;
            }
        });
        web.setWebViewClient(new WebViewClient() {
            @Override
            public boolean shouldOverrideUrlLoading(WebView view, String url) {
                openUrl(url);
                return true;
            }

            @Override
            public void onPageFinished(WebView view, String url) {
                pageReady = true;
                view.evaluateJavascript(sharedScripts(), null);
                sendEdges();
                Engine.log("launcher loaded");
            }

            // renderer mati (memori): tanpa ni Android tutup seluruh app. Buka semula launcher
            @Override
            public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
                Engine.log("launcher WebView process ended, opening the launcher again");
                if (view == web) closePage();
                if (!destroyed) recreate();
                return true;
            }
        });
        web.setOnApplyWindowInsetsListener((v, insets) -> {
            edges = Screen.edges(v, insets);
            sendEdges();
            return insets;  // WebView tak perlu tahu: halaman guna "edges", dan keyboardMoved naikkan halaman
        });
        web.addOnLayoutChangeListener((v, l, t, r, b, ol, ot, or, ob) -> {
            if (Build.VERSION.SDK_INT < 28) return;
            edges = Screen.edges(v, v.getRootWindowInsets());
            sendEdges();
        });
        setContentView(web);
        keyboard = new KeyboardHeight(this, this::keyboardMoved);
        keyboard.start();
        web.loadUrl("file:///android_asset/launcher/index.html");
    }

    /** Papan kekunci tutup separuh bawah skrin: naikkan halaman secukupnya supaya kotak yang ditaip nampak (iOS buat sendiri). */
    private void keyboardMoved(float height) {
        if (web == null) return;
        web.evaluateJavascript("(function(){var e=document.activeElement;return e&&e.tagName==='INPUT'?"
                + "e.getBoundingClientRect().bottom/innerHeight:0})()", bottom -> {
            if (web == null) return;
            float under = 0;
            try {
                under = Float.parseFloat(bottom) + 0.05f - (1 - height);
            } catch (NumberFormatException ignored) {
            }
            web.setTranslationY(height > 0 && under > 0 ? -under * web.getHeight() : 0);
        });
    }

    private void sendEdges() {
        if (pageReady) emit("edges", Screen.edgesJson(edges));
    }

    /** platform/shared/launcher/*.js (assets/shared), sama dengan iOS: sorok tetapan yang belum berfungsi, tab Voice, tab SA-MP. */
    private String sharedScripts() {
        boolean music = false;
        try (InputStream in = getAssets().open("launcher/media/music.mp3")) {
            music = true;
        } catch (IOException ignored) {
        }
        return asset("shared/setting_rows.js") + asset("shared/voice_settings.js") + asset("shared/hide_settings.js")
                + "\nmcHideSettings([\"firstPerson\"], " + !music + ");\nmcPhoneVoiceTab();\n" + asset("shared/samp_settings.js");
    }

    private String asset(String path) {
        try (InputStream in = getAssets().open(path)) {
            return TextFiles.readAll(in);
        } catch (IOException e) {
            Engine.log("launcher: " + path + " missing from the app");
            return "";
        }
    }

    /** Java -> JS: MCL.on(event, data), data = JSONObject atau JSONArray. Mana-mana thread. */
    private void emit(String event, Object detail) {
        final String js = "window.MCL&&MCL.on(" + JSONObject.quote(event) + "," + detail + ")";
        runOnUiThread(() -> {
            if (web != null && !destroyed) web.evaluateJavascript(js, null);
        });
    }

    private void run(ExecutorService on, Runnable task) {
        try {
            on.execute(task);
        } catch (RejectedExecutionException ignored) {
            // launcher dah ditutup
        }
    }

    private void openUrl(String url) {
        String u = url == null ? "" : url.trim(), low = u.toLowerCase(Locale.ROOT);
        if (!low.startsWith("https://") && !low.startsWith("http://")) return;
        try {
            startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(u)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        } catch (ActivityNotFoundException e) {
            Engine.log("no app opens links: " + e.getMessage());
        }
    }

    // ---- Downloader.Listener

    @Override
    public void onEvent(String event, JSONObject detail) {
        emit(event, detail);
    }

    /** Muat turun: skrin jangan tidur, dan beri masa bila pemain tukar app sekejap. */
    @Override
    public void onBusy(boolean busy) {
        runOnUiThread(() -> {
            if (destroyed) return;
            if (busy) {
                getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                KeepAliveService.start(this);
            } else {
                getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                KeepAliveService.stop(this);
            }
        });
    }

    // ---- tindakan

    /** 12 hex pertama SHA-256("MALAYCITY-DEV:" + ANDROID_ID): ID peranti untuk mod pembangun, ID asal tak didedahkan. */
    @SuppressLint("HardwareIds")
    private String deviceId() {
        String id = Settings.Secure.getString(getContentResolver(), Settings.Secure.ANDROID_ID);
        if (id == null || id.isEmpty()) {
            id = prefs.getString("devSalt", "");
            if (id.isEmpty()) prefs.edit().putString("devSalt", id = UUID.randomUUID().toString()).apply();
        }
        try {
            byte[] h = MessageDigest.getInstance("SHA-256").digest(("MALAYCITY-DEV:" + id).getBytes(StandardCharsets.UTF_8));
            StringBuilder out = new StringBuilder();
            for (int i = 0; i < 6; i++) out.append(String.format(Locale.ROOT, "%02x", h[i]));
            return out.toString();
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    private File sampConfig() {
        return new File(data, "SAMP/sa-mp.cfg");
    }

    private boolean sampOn() {
        return prefs.getBoolean("sampMode", true);
    }

    private String serverAddress() {
        return prefs.getString("sampAddress", "");
    }

    /** settings.ini + kunci yang datang dari native, sama dengan MCBridge.fullSettings (iOS). */
    private JSONObject settingsJson() {
        Downloader d = downloader;
        try {
            JSONObject s = settings.readAll();
            s.put("dataDir", LauncherConfig.DATA_FOLDER_DISPLAY);
            s.put("version", versionName + " (" + versionCode + ")");
            s.put("deviceId", deviceId());
            s.put("devMode", prefs.getBoolean("devMode", false));
            s.put("devAllowed", d != null && d.devAllowed());
            s.put("devActive", d != null && d.devActive());
            s.put("samp", sampOn());
            s.put("sampAddress", serverAddress());
            for (String[] m : IN_GAME) s.put(m[0], Engine.configGet(sampConfig(), m[1], Integer.parseInt(m[2])));
            s.put("voice", s.getInt("voice") != 0);
            s.put("microphone", prefs.getString("microphone", ""));
            s.put("screenHz", screenHz);
            s.put("sampAllowed", true);  // enjin ni ada suis SA-MP
            return s;
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    /** Telefon RAM rendah (Android Go, 2 GB ke bawah): kesan visual launcher Low secara lalai. */
    private boolean lowRam() {
        ActivityManager manager = (ActivityManager) getSystemService(Context.ACTIVITY_SERVICE);
        if (manager.isLowRamDevice()) return true;
        ActivityManager.MemoryInfo info = new ActivityManager.MemoryInfo();
        manager.getMemoryInfo(info);
        return info.totalMem > 0 && info.totalMem < 2560L * 1024 * 1024;
    }

    private JSONObject stateJson() {
        try {
            JSONObject o = new JSONObject();
            String nick = settings.nick();
            o.put("version", versionName);
            o.put("abi", Build.SUPPORTED_64_BIT_ABIS.length > 0 && is64Bit() ? "64-bit" : "32-bit");
            o.put("nick", nick.isEmpty() ? prefs.getString("nick", "") : nick);
            o.put("lowRam", lowRam());
            o.put("settings", settingsJson());
            return o;
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    /** Proses ni 64-bit? (telefon 64-bit boleh pasang app 32-bit) */
    private boolean is64Bit() {
        if (Build.VERSION.SDK_INT >= 23) return android.os.Process.is64Bit();
        return getApplicationInfo().nativeLibraryDir.contains("64");
    }

    private void check() {
        emit("checking", json("text", "Checking for updates…"));
        JSONObject r = downloader.check(versionCode);
        String status = r.optString("status");
        try {
            if (status.equals("ok") || status.equals("need")) r.put("dataDir", LauncherConfig.DATA_FOLDER_DISPLAY);
        } catch (JSONException ignored) {
        }
        emit("check", r);
    }

    /** launcher.json: salinan dulu (laju), kemudian hosting. Tiada dua-dua = HTML papar ralat. */
    private void loadContent() {
        if (content == null) showContent(Downloader.cachedContent(getFilesDir()));
        showContent(Downloader.fetchContent(getFilesDir()));
        JSONObject now = content;
        if (now == null) {
            emit("content", json("_error", "load"));
            return;
        }
        // video latar terus dari link https; kosong = HTML guna gambar
        JSONObject background = now.optJSONObject("background");
        String video = background == null ? "" : background.optString("video", "").trim();
        JSONObject bg = new JSONObject();
        try {
            boolean on = video.toLowerCase(Locale.ROOT).startsWith("https://");
            bg.put("state", on ? "ready" : "none");
            bg.put("url", on ? video : "");
            if (on) bg.put("src", video);
        } catch (JSONException ignored) {
        }
        emit("bg", bg);
    }

    private void showContent(JSONObject fresh) {
        if (fresh == null || (content != null && fresh.toString().equals(content.toString()))) return;
        content = fresh;
        emit("content", fresh);
    }

    private static JSONObject json(String key, Object value) {
        try {
            return new JSONObject().put(key, value);
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    /** Server untuk kiraan pemain di skrin utama: yang PLAY akan masuk. Alamat yang ditaip dulu, kemudian server manifest. */
    private void query() {
        String host = "";
        int port = 0;
        String[] typed = serverAddress().split(":");
        if (sampOn() && typed.length == 2) {
            host = typed[0];
            port = Integer.parseInt(typed[1]);  // "host:port", dikemaskan oleh samp_settings.js
        } else {
            Downloader d = downloader;
            JSONObject server = d == null ? null : d.server();
            if (server != null) {
                host = server.optString("host", "");
                port = server.optInt("port", 7777);
            }
        }
        emit("query", host.isEmpty() ? json("online", false) : ServerQuery.query(host, port, 2500));
    }

    /** Tab Voice. Kali pertama Android tanya pemain, kemudian ujian bermula sendiri. */
    private void testMicrophone(boolean on) {
        if (!on) {
            Engine.stopMicrophoneTest(false);
        } else if (Build.VERSION.SDK_INT >= 23 && checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(new String[] {Manifest.permission.RECORD_AUDIO}, MICROPHONE_REQUEST);
        } else {
            final String[] names = {"off", "listen", "play", "failed"};  // MC_MICROPHONE_TEST_*
            Engine.testMicrophone(Engine.configGet(sampConfig(), "micvolume", 100), (state, level) -> microphoneTested(names[state], level));
        }
    }

    private void microphoneTested(String state, int level) {
        try {
            emit("micTest", new JSONObject().put("state", state).put("level", level));
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    @Override
    public void onRequestPermissionsResult(int request, String[] permissions, int[] results) {
        if (request != MICROPHONE_REQUEST || results.length == 0) return;  // kosong = soalan ditutup tanpa jawapan
        boolean allowed = results[0] == PackageManager.PERMISSION_GRANTED;
        Engine.log("microphone: the player " + (allowed ? "allowed" : "refused") + " it");
        if (allowed) testMicrophone(true);
        else microphoneTested("denied", 0);
    }

    private void play(String typed) {
        final String name = typed == null ? "" : typed.trim();
        if (!LauncherConfig.validNick(name)) {
            emit("playError", json("message", "Invalid name"));
            return;
        }
        JSONObject server = downloader.server();
        if (server == null || server.optString("host", "").isEmpty()) {
            emit("playError", json("message", "Server info missing - connect to the internet & try again"));
            return;
        }
        prefs.edit().putString("nick", name).apply();
        try {
            settings.writeClient(name);  // HANYA nama ditulis; alamat dan kata laluan server kekal dalam memori
        } catch (IOException e) {
            Engine.log("play: " + e);
            emit("playError", json("message", "Failed to write settings.ini"));
            return;
        }
        String version = server.optString("version", "");
        Engine.log("PLAY: name " + name + ", server " + server.optString("name", "MALAYCITY") + ", version " + version + ", SA-MP "
                + (sampOn() ? "ON" : "OFF"));
        Engine.stopMicrophoneTest(true);
        final String missing = Engine.play(data, name, server.optString("host", ""), server.optInt("port", 7777),
                server.optString("password", ""), version, sampOn(), serverAddress());
        runOnUiThread(() -> {
            if (destroyed) return;
            if (missing != null) {
                new AlertDialog.Builder(this).setTitle("MALAYCITY").setMessage(missing).setPositiveButton("OK", null).show();
                emit("playError", json("message", "Game data incomplete"));
                run(work, this::check);
                return;
            }
            startActivity(new Intent(this, GameActivity.class));
            finish();
            overridePendingTransition(0, 0);
        });
    }

    /** window.MCNative (thread JavaBridge WebView). Nama kaedah = call() dalam index.html, sama dengan iOS. */
    private final class Bridge {
        @JavascriptInterface
        public void ready() {
            run(work, () -> {
                emit("state", stateJson());
                LauncherActivity.this.check();
            });
            run(net, LauncherActivity.this::loadContent);
        }

        @JavascriptInterface
        public void check() {
            run(work, LauncherActivity.this::check);
            run(net, LauncherActivity.this::loadContent);  // cuba semula selepas offline
        }

        @JavascriptInterface
        public void download() {
            run(work, () -> downloader.download(false));
        }

        @JavascriptInterface
        public void verifyAll() {
            run(work, () -> downloader.download(true));
        }

        @JavascriptInterface
        public void query() {
            run(net, LauncherActivity.this::query);
        }

        @JavascriptInterface
        public void setNick(String name) {
            String n = name == null ? "" : name.trim();
            if (LauncherConfig.validNick(n)) prefs.edit().putString("nick", n).apply();
        }

        @JavascriptInterface
        public void setSetting(String key, String value) {
            final boolean on = "true".equals(value);
            for (String[] m : IN_GAME) {
                if (!m[0].equals(key)) continue;
                int number = on ? 1 : 0;
                try {
                    if (!key.equals("voice")) number = Integer.parseInt(value.trim());
                } catch (NumberFormatException e) {
                    number = Integer.parseInt(m[2]);
                }
                sampConfig().getParentFile().mkdirs();
                Engine.log("settings: " + m[1] + " " + number + (Engine.configSet(sampConfig(), m[1], number) ? "" : " NOT saved"));
                return;
            }
            switch (key) {
                case "samp":
                    prefs.edit().putBoolean("sampMode", on).apply();
                    Engine.log("settings: SA-MP " + (on ? "ON" : "OFF (original GTA)"));
                    break;
                case "sampAddress":
                    prefs.edit().putString("sampAddress", value).apply();
                    Engine.log("settings: server address " + (value.isEmpty() ? "empty, test server on this WiFi" : value));
                    break;
                case "microphone":
                    prefs.edit().putString("microphone", value).apply();
                    Engine.stopMicrophoneTest(false);
                    Microphone.choose(value);
                    break;
                case "devMode":  // tetapan launcher, bukan settings.ini: semak semula fail ikut mod baru
                    prefs.edit().putBoolean("devMode", on).apply();
                    run(work, () -> {
                        downloader.setDev(deviceId(), on);
                        LauncherActivity.this.check();
                        emit("settings", settingsJson());
                    });
                    break;
                default:
                    run(work, () -> settings.set(key, value));
            }
        }

        @JavascriptInterface
        public void microphones() {
            emit("microphones", new JSONArray(Microphone.names()));
        }

        @JavascriptInterface
        public void micTest(boolean on) {
            runOnUiThread(() -> testMicrophone(on));
        }

        @JavascriptInterface
        public String getSettings() {
            return settingsJson().toString();
        }

        @JavascriptInterface
        public void play(String name) {
            run(work, () -> LauncherActivity.this.play(name));
        }

        @JavascriptInterface
        public void openUrl(String url) {
            runOnUiThread(() -> LauncherActivity.this.openUrl(url));
        }

        @JavascriptInterface
        public void copyText(String text) {
            runOnUiThread(() -> ((ClipboardManager) getSystemService(CLIPBOARD_SERVICE))
                    .setPrimaryClip(ClipData.newPlainText("MALAYCITY", text == null ? "" : text)));
        }

        @JavascriptInterface
        public void exitApp() {
            runOnUiThread(LauncherActivity.this::finishAndRemoveTask);
        }
    }

    // ---- kitar hayat

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) Screen.hideBars(getWindow());
    }

    // app ke latar belakang: HTML henti muzik + video latar (muat turun terus jalan), mikrofon ditutup
    @Override
    protected void onPause() {
        super.onPause();
        Engine.stopMicrophoneTest(false);
        emit("pause", new JSONObject());
    }

    @Override
    protected void onResume() {
        super.onResume();
        emit("resume", new JSONObject());
    }

    @Override
    public void onBackPressed() {
        if (pageReady && web != null) emit("back", new JSONObject());  // HTML putuskan (tetapan -> utama, "keluar?")
        else finishAndRemoveTask();
    }

    private void closePage() {
        if (keyboard != null) keyboard.stop();
        if (web == null) return;
        web.removeJavascriptInterface("MCNative");
        if (web.getParent() instanceof ViewGroup) ((ViewGroup) web.getParent()).removeView(web);
        web.destroy();
        web = null;
        pageReady = false;
    }

    @Override
    protected void onDestroy() {
        destroyed = true;
        Engine.stopMicrophoneTest(false);
        if (downloader != null) {
            downloader.cancel();
            if (!Engine.ready()) KeepAliveService.stop(this);
        }
        work.shutdown();
        net.shutdownNow();
        closePage();
        super.onDestroy();
    }
}
