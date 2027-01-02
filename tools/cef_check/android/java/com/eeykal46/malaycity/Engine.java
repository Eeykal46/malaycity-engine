// Java, tools/cef_check/android: ganti com.eeykal46.malaycity.Engine untuk app ujian halaman CEF (log dan mcui sahaja).
package com.eeykal46.malaycity;

import android.util.Log;

import java.nio.charset.StandardCharsets;

public final class Engine {
    private Engine() {}

    public static void log(String text) {
        Log.i("PAGECHECK", "     " + text);
    }

    public static native void uiReceive(String event, String args);

    public static byte[] utf8(String text) {
        return (text == null ? "" : text).getBytes(StandardCharsets.UTF_8);
    }
}
