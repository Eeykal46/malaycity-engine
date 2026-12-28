// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/Engine.java, Android 5.0+ (API 21).
// Jambatan ke enjin C++ (libmalaycity.so: platform/android/cpp/mc_android_jni.cpp). Launcher dan game jalan dalam SATU proses,
// macam iOS: launcher simpan hasil PLAY dalam memori enjin, kemudian GameActivity mulakan thread SDL.
// Teks lalu sebagai bait UTF-8 (byte[]), supaya emoji dalam chat tak rosak.
package com.eeykal46.malaycity;

import android.content.Context;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.util.Log;

import com.eeykal46.malaycity.game.GameActivity;

import java.io.File;
import java.nio.charset.StandardCharsets;

public final class Engine {
    private static final String TAG = "MALAYCITY";

    private static boolean started;
    private static String loadError;
    /** Activity game yang sedang hidup (panggilan dari enjin, mana-mana thread). */
    private static volatile GameActivity game;
    /** PLAY ditekan dan data lengkap: GameActivity boleh mulakan enjin. Kosong lepas Android mulakan semula proses. */
    private static volatile boolean ready;

    private Engine() {}

    /** Muat enjin, buka log.txt dan pengesan crash. Sekali setiap proses. false = pustaka tak dapat dimuat (loadError()). */
    public static synchronized boolean start(Context context) {
        if (started) return true;
        try {
            System.loadLibrary("malaycity");
        } catch (UnsatisfiedLinkError e) {
            loadError = String.valueOf(e.getMessage());
            Log.e(TAG, "libmalaycity.so: " + loadError);
            return false;
        }
        nativeStart(context.getApplicationContext().getAssets(), utf8(dataFolder(context).getPath()),
                context.getPackageManager().hasSystemFeature(PackageManager.FEATURE_MICROPHONE));
        catchJavaCrashes();
        started = true;
        return true;
    }

    public static String loadError() {
        return loadError == null ? "" : loadError;
    }

    /** Folder data game = folder muat turun launcher = folder fail pemain dan log (iOS: Documents). */
    public static File dataFolder(Context context) {
        File folder = context.getExternalFilesDir(null);
        if (folder == null) folder = context.getFilesDir();  // storan dalaman tak dapat dibaca (jarang)
        folder.mkdirs();
        return folder;
    }

    /** Satu baris ke log.txt (dan logcat). */
    public static void log(String text) {
        if (started) nativeLog(utf8("[MC-AND] " + text));
        else Log.i(TAG, text);
    }

    // Exception Java yang tiada siapa tangkap: masuk log.txt + crash.txt dulu, kemudian Android tutup app macam biasa
    private static void catchJavaCrashes() {
        final Thread.UncaughtExceptionHandler system = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((thread, error) -> {
            try {
                nativeCrash(utf8("Java exception in thread " + thread.getName() + "\n" + Log.getStackTraceString(error)));
            } catch (Throwable ignored) {
            }
            if (system != null) system.uncaughtException(thread, error);
            else System.exit(10);
        });
    }

    // ---- launcher

    public static int configGet(File file, String key, int missing) {
        return started ? nativeConfigGet(utf8(file.getPath()), utf8(key), missing) : missing;
    }

    public static boolean configSet(File file, String key, int value) {
        return started && nativeConfigSet(utf8(file.getPath()), utf8(key), value);
    }

    /**
     * PLAY: simpan hasil launcher dalam memori enjin (host, port dan kata laluan tak pernah ditulis ke fail atau log), kemudian
     * semak data game. Thread latar. null = sedia, kalau tak mesej untuk pemain.
     */
    public static String play(File folder, String name, String host, int port, String password, String serverVersion,
                              boolean samp, String address) {
        byte[] missing = nativePlay(utf8(folder.getPath()), utf8(name), utf8(host), port, utf8(password), utf8(serverVersion),
                samp, utf8(address));
        ready = missing == null;
        return missing == null ? null : text(missing);
    }

    public static boolean ready() {
        return ready;
    }

    // ---- game

    public static void attach(GameActivity activity) {
        game = activity;
    }

    public static void detach(GameActivity activity) {
        if (game == activity) game = null;
    }

    public static boolean gameRunning() {
        return game != null;
    }

    public static boolean sampActive() {
        return nativeSampActive();
    }

    /** mcui (WebView) -> SA-MP: mcNative.send(ev, json). */
    public static void uiReceive(String ev, String args) {
        nativeUiReceive(utf8(ev), utf8(args));
    }

    /** Kadar skrin tertinggi (Hz) dan bahagian lebar skrin yang tertutup di satu sisi (takuk, kamera lubang). */
    public static void screen(int hz, float side) {
        nativeScreen(hz, side);
    }

    // ---- dipanggil enjin (mc_android_jni.cpp), mana-mana thread

    static void uiInstall() {
        GameActivity activity = game;
        if (activity != null) activity.runOnUiThread(activity::installUi);
    }

    static void uiSend(byte[] ev, byte[] json) {
        GameActivity activity = game;
        if (activity == null) return;
        final String event = text(ev), data = text(json);
        activity.runOnUiThread(() -> activity.sendUi(event, data));
    }

    static void uiShow(int visible) {
        GameActivity activity = game;
        if (activity != null) activity.runOnUiThread(() -> activity.showUi(visible != 0));
    }

    static void setFps(int fps) {
        GameActivity activity = game;
        if (activity != null) activity.runOnUiThread(() -> activity.setFps(fps));
    }

    static void audioOpened() {
        GameActivity activity = game;
        if (activity != null) activity.runOnUiThread(activity::logAudio);
    }

    /** Kebenaran mikrofon: 1 = belum ditanya, 2 = tak dibenarkan, 3 = dibenarkan (MC_MICROPHONE_* dalam mc_microphone.h). */
    static int microphonePermission() {
        GameActivity activity = game;
        return activity != null ? activity.microphonePermission() : 1;
    }

    static void microphoneAsk() {
        GameActivity activity = game;
        if (activity != null) activity.runOnUiThread(activity::askMicrophone);
    }

    static void quit() {
        GameActivity activity = game;
        if (activity != null) activity.runOnUiThread(activity::quit);
    }

    static void restart(byte[] message) {
        GameActivity activity = game;
        final String reason = text(message);
        if (activity != null) activity.runOnUiThread(() -> activity.restart(reason));
    }

    // ---- bantu

    public static byte[] utf8(String text) {
        return (text == null ? "" : text).getBytes(StandardCharsets.UTF_8);
    }

    private static String text(byte[] bytes) {
        return new String(bytes, StandardCharsets.UTF_8);
    }

    private static native void nativeStart(AssetManager assets, byte[] folder, boolean microphone);
    private static native void nativeLog(byte[] line);
    private static native void nativeCrash(byte[] text);
    private static native int nativeConfigGet(byte[] path, byte[] key, int missing);
    private static native boolean nativeConfigSet(byte[] path, byte[] key, int value);
    private static native byte[] nativePlay(byte[] folder, byte[] name, byte[] host, int port, byte[] password, byte[] version,
                                            boolean samp, byte[] address);
    private static native boolean nativeSampActive();
    private static native void nativeUiReceive(byte[] ev, byte[] args);
    private static native void nativeScreen(int hz, float side);
}
