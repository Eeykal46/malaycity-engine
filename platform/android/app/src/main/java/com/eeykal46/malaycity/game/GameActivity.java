// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/game/GameActivity.java, Android 5.0+ (API 21).
// Activity game: SDLActivity (deps/SDL2, surface + thread game + gamepad + bunyi) + lapisan mcui atasnya. Dibuka oleh
// LauncherActivity selepas PLAY, dalam proses yang sama. Bila activity ni tamat, proses ditamatkan sekali: enjin GTA tak boleh
// dimulakan dua kali dalam satu proses (keadaan statik).
package com.eeykal46.malaycity.game;

import android.Manifest;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Rect;
import android.media.AudioDeviceInfo;
import android.media.AudioManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.widget.RelativeLayout;

import com.eeykal46.malaycity.Engine;
import com.eeykal46.malaycity.KeepAliveService;
import com.eeykal46.malaycity.RestartActivity;
import com.eeykal46.malaycity.Screen;
import com.eeykal46.malaycity.launcher.LauncherActivity;
import com.eeykal46.malaycity.web.WebPages;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public final class GameActivity extends SDLActivity {
    private static final int MICROPHONE_REQUEST = 4604;

    private UiOverlay ui;
    private WebPages pages;  // halaman dari server (CEF), di antara game dan mcui
    private TouchRouter touch;
    private float[] edges = {0, 0, 0, 0};
    private int fps = 60;
    private boolean backInGame;  // Back dihantar ke game, tunggu lepas
    private boolean enginePrepared;
    private volatile boolean microphoneRefused;  // jawapan pemain dalam run ni
    private final List<WebPages.Answer> microphoneWaiting = new ArrayList<>();

    @Override
    protected String[] getLibraries() {
        return new String[] {"malaycity"};
    }

    /** Surface SDL tanpa sensor pecutan: game tak guna (SDL hidupkannya 50 kali sesaat sepanjang masa, buang bateri). */
    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new SDLSurface(context) {
            @Override
            public void enableSensor(int type, boolean enabled) {
            }
        };
    }

    @Override
    protected void onCreate(Bundle state) {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING);  // mcui sendiri naikkan bar chat
        Screen.fill(getWindow());
        enginePrepared = Engine.start(this) && Engine.ready();
        super.onCreate(state);
        if (!enginePrepared) {
            // Android tamatkan proses semasa app ditinggalkan (memori) dan buka semula activity ni sahaja: mula dari launcher
            Engine.log("the game process was closed by Android while it was in the background: back to the launcher");
            startActivity(new Intent(this, LauncherActivity.class));
            finish();
            return;
        }
        Engine.attach(this);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        touch = new TouchRouter(mSurface);
        reportScreen();
        View decor = getWindow().getDecorView();
        decor.setOnApplyWindowInsetsListener((v, insets) -> {
            takeInsets(v, insets);
            return v.onApplyWindowInsets(insets);
        });
        // telefon dipusing ke sisi satu lagi, atau tetingkap berubah saiz: takuk bertukar sisi
        decor.addOnLayoutChangeListener((v, l, t, r, b, ol, ot, or, ob) -> {
            if (Build.VERSION.SDK_INT >= 28) takeInsets(v, v.getRootWindowInsets());
            // jari di kayu bedik / kamera selalu bermula di tepi skrin: jangan jadi gerak isyarat Back Android 10+
            if (Build.VERSION.SDK_INT >= 29)
                v.setSystemGestureExclusionRects(Collections.singletonList(new Rect(0, 0, v.getWidth(), v.getHeight())));
        });
        decor.post(() -> Screen.hideBars(getWindow()));  // selepas mesej setWindowStyle SDLActivity.onCreate
        Engine.log("game activity opened");
    }

    private void takeInsets(View view, WindowInsets insets) {
        float[] now = Screen.edges(view, insets);
        boolean same = true;
        for (int i = 0; i < 4; i++) same &= Math.abs(now[i] - edges[i]) < 0.0005f;
        if (same) return;
        edges = now;
        Engine.log("screen cutout: left " + percent(now[0]) + ", right " + percent(now[1]) + ", top " + percent(now[2])
                + ", bottom " + percent(now[3]));
        reportScreen();
        if (ui != null) ui.setEdges(edges);
    }

    private static String percent(float part) {
        return Math.round(part * 1000) / 10f + "%";
    }

    private void reportScreen() {
        Engine.screen(Screen.maxHz(this), Math.max(edges[0], edges[1]));
    }

    // ---- dipanggil enjin (Engine.java), thread UI

    public void installUi() {
        if (ui != null || isFinishing()) return;
        ui = new UiOverlay(this, edges);
        mLayout.addView(ui.view(), new RelativeLayout.LayoutParams(RelativeLayout.LayoutParams.MATCH_PARENT,
                RelativeLayout.LayoutParams.MATCH_PARENT));
        pages = WebPages.start(this, mLayout);
        touch.setUi(ui, pages);
        ui.load();
    }

    /** View baru lepas proses WebView mati. */
    void replaceUiView(View old, View fresh) {
        int at = old == null ? -1 : mLayout.indexOfChild(old);
        if (old != null) mLayout.removeView(old);
        if (fresh != null)
            mLayout.addView(fresh, at < 0 ? mLayout.getChildCount() : at, new RelativeLayout.LayoutParams(
                    RelativeLayout.LayoutParams.MATCH_PARENT, RelativeLayout.LayoutParams.MATCH_PARENT));
    }

    public void sendUi(String event, String json) {
        if (ui != null) ui.send(event, json);
    }

    public void showUi(boolean visible) {
        if (ui != null) ui.show(visible);
    }

    /** Papan kekunci dan fokus balik ke halaman yang difokus, atau ke game, bila panel mcui ditutup. */
    public void focusGame() {
        if (pages != null && pages.takeKeys()) return;
        if (mSurface != null) mSurface.requestFocus();
    }

    void panelChanged(boolean open) {
        if (pages != null) pages.panel(open);
    }

    void keyboardChanged(float height) {
        if (pages != null) pages.keyboard(height);
    }

    public void setFps(int limit) {
        fps = limit;
        float hz = Screen.request(this, limit);
        Surface surface = mSurface == null ? null : mSurface.getNativeSurface();
        if (Build.VERSION.SDK_INT >= 30 && surface != null && surface.isValid()) {
            try {
                surface.setFrameRate(hz, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
            } catch (IllegalStateException | IllegalArgumentException ignored) {
                // surface baru ditutup
            }
        }
        Engine.log("FPS limit " + limit + ": screen asked for " + Math.round(hz) + " Hz (up to " + Screen.maxHz(this) + ")");
        reportScreen();
    }

    public void logAudio() {
        AudioManager audio = (AudioManager) getSystemService(AUDIO_SERVICE);
        int now = audio.getStreamVolume(AudioManager.STREAM_MUSIC), max = audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC);
        StringBuilder out = new StringBuilder();
        if (Build.VERSION.SDK_INT >= 23)
            for (AudioDeviceInfo d : audio.getDevices(AudioManager.GET_DEVICES_OUTPUTS))
                out.append(out.length() > 0 ? ", " : "").append(d.getType()).append(' ').append(d.getProductName());
        Engine.log("audio: media volume " + now + " of " + max + (now == 0 ? " (press the volume up button)" : "") + ", outputs "
                + (out.length() > 0 ? out : "?") + ", other app playing: " + (audio.isMusicActive() ? "yes" : "no"));
    }

    /** Dari thread game (Engine.microphonePermission). */
    public int microphonePermission() {
        if (Build.VERSION.SDK_INT < 23 || checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED)
            return 3;
        return microphoneRefused ? 2 : 1;
    }

    /** Soalan Android. Selepas ditolak dua kali Android sendiri jawab "tidak" tanpa bertanya. */
    public void askMicrophone() {
        if (Build.VERSION.SDK_INT >= 23) requestPermissions(new String[] {Manifest.permission.RECORD_AUDIO}, MICROPHONE_REQUEST);
    }

    /** Untuk halaman web: kebenaran Android, ditanya kalau belum ada. */
    public void microphone(WebPages.Answer then) {
        if (microphonePermission() == 3) {
            then.is(true);
            return;
        }
        microphoneWaiting.add(then);
        if (microphoneWaiting.size() == 1) askMicrophone();
    }

    @Override
    public void onRequestPermissionsResult(int request, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(request, permissions, results);
        if (request != MICROPHONE_REQUEST) return;
        if (results.length > 0) {  // kosong = soalan ditutup tanpa jawapan
            microphoneRefused = results[0] != PackageManager.PERMISSION_GRANTED;
            Engine.log("microphone: the player " + (microphoneRefused ? "refused" : "allowed") + " it");
        }
        for (WebPages.Answer waiting : new ArrayList<>(microphoneWaiting)) waiting.is(microphonePermission() == 3);
        microphoneWaiting.clear();
    }

    /** /quit: app hilang dari senarai terbaru, kemudian proses tamat (onDestroy). */
    public void quit() {
        finishAndRemoveTask();
        getWindow().getDecorView().postDelayed(GameActivity::end, 700);  // kalau Android lambat panggil onDestroy
    }

    /** Mesej, kemudian launcher dalam proses baru. */
    public void restart(String message) {
        new AlertDialog.Builder(this).setTitle("MALAYCITY").setMessage(message).setCancelable(false)
                .setPositiveButton("OK", (d, w) -> RestartActivity.restart(this)).show();
    }

    private static void end() {
        Process.killProcess(Process.myPid());
    }

    // ---- input

    /** Setiap jari milik tempat ia mula menyentuh: kawasan UI mcui atau game (TouchRouter). */
    @Override
    public boolean dispatchTouchEvent(MotionEvent event) {
        return touch != null ? touch.dispatch(event) : super.dispatchTouchEvent(event);
    }

    /** Back: tutup panel mcui yang terbuka dulu, kemudian Escape untuk halaman yang difokus; selain tu ESC game (menu jeda), macam game Android asal. */
    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (event.getKeyCode() != KeyEvent.KEYCODE_BACK || !enginePrepared) return super.dispatchKeyEvent(event);
        if (event.getAction() == KeyEvent.ACTION_UP && !event.isCanceled()) {
            if (pages != null && pages.back()) return true;
            if (ui != null) ui.back(this::gameBack);
            else gameBack();
        }
        return true;
    }

    /** Tekan + lepas, dengan jeda beberapa frame supaya game sempat nampak kedua-duanya. */
    private void gameBack() {
        if (backInGame) return;
        backInGame = true;
        onNativeKeyDown(KeyEvent.KEYCODE_BACK);
        getWindow().getDecorView().postDelayed(() -> {
            onNativeKeyUp(KeyEvent.KEYCODE_BACK);
            backInGame = false;
        }, 80);
    }

    // ---- kitar hayat

    @Override
    protected void onStart() {
        super.onStart();
        if (enginePrepared) KeepAliveService.start(this);
        if (pages != null) pages.away(false);
    }

    @Override
    protected void onStop() {
        if (pages != null) pages.away(true);
        super.onStop();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (!enginePrepared) return;
        Screen.hideBars(getWindow());
        reportScreen();  // pemain mungkin baru tukar kadar skrin atau jimat bateri dalam tetapan telefon
        setFps(fps);
        if (ui != null) ui.resume();
    }

    @Override
    protected void onPause() {
        if (ui != null) ui.pause();
        super.onPause();
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) Screen.hideBars(getWindow());
    }

    @Override
    protected void onDestroy() {
        if (!enginePrepared) {
            super.onDestroy();
            return;
        }
        // enjin tak boleh dimulakan semula dalam proses ni, dan SDLActivity.onDestroy tunggu thread game tanpa had
        Engine.log("game activity closed: the app ends");
        Engine.detach(this);
        KeepAliveService.stop(this);
        end();
        super.onDestroy();
    }
}
