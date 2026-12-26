// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/Screen.java, Android 5.0+ (API 21).
// Skrin telefon: penuh sampai ke takuk, tepi yang tertutup, dan kadar segar semula. Dipakai launcher dan game.
package com.eeykal46.malaycity;

import android.app.Activity;
import android.content.Context;
import android.os.Build;
import android.os.PowerManager;
import android.provider.Settings;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowManager;

import org.json.JSONException;
import org.json.JSONObject;

public final class Screen {
    private Screen() {}

    /** Tetingkap guna seluruh skrin, kawasan takuk pun (tepi dihantar ke HTML dan game, macam safe area iPhone). */
    public static void fill(Window window) {
        window.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = window.getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            window.setAttributes(lp);
        }
        hideBars(window);
    }

    /** Bar status + navigasi disorok; leret dari tepi tunjuk sekejap. */
    public static void hideBars(Window window) {
        window.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
    }

    /** Tepi yang tertutup takuk / kamera lubang, pecahan skrin {kiri, kanan, atas, bawah}. Android 9+; sebelum tu tiada maklumat. */
    public static float[] edges(View view, WindowInsets insets) {
        float[] out = {0, 0, 0, 0};
        if (Build.VERSION.SDK_INT < 28 || insets == null || view.getWidth() <= 0 || view.getHeight() <= 0) return out;
        DisplayCutout cutout = insets.getDisplayCutout();
        if (cutout == null) return out;
        out[0] = cutout.getSafeInsetLeft() / (float) view.getWidth();
        out[1] = cutout.getSafeInsetRight() / (float) view.getWidth();
        out[2] = cutout.getSafeInsetTop() / (float) view.getHeight();
        out[3] = cutout.getSafeInsetBottom() / (float) view.getHeight();
        return out;
    }

    /** {l, r, t, b} untuk halaman (mcui "edges", launcher H.edges). */
    public static JSONObject edgesJson(float[] e) {
        JSONObject o = new JSONObject();
        try {
            o.put("l", e[0]);
            o.put("r", e[1]);
            o.put("t", e[2]);
            o.put("b", e[3]);
        } catch (JSONException ignored) {
        }
        return o;
    }

    public static Display display(Activity activity) {
        Display d = Build.VERSION.SDK_INT >= 30 ? activity.getDisplay() : null;
        return d != null ? d : ((WindowManager) activity.getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay();
    }

    /**
     * Kadar tertinggi (Hz) pada resolusi sekarang, dihadkan oleh tetapan telefon "peak_refresh_rate" (pemain pilih 60 Hz = app tak
     * boleh dapat lebih) dan mod jimat bateri.
     */
    public static int maxHz(Activity activity) {
        Display d = display(activity);
        float best = d.getRefreshRate();
        if (Build.VERSION.SDK_INT >= 23) {
            Display.Mode now = d.getMode();
            for (Display.Mode m : d.getSupportedModes())
                if (m.getPhysicalWidth() == now.getPhysicalWidth() && m.getPhysicalHeight() == now.getPhysicalHeight())
                    best = Math.max(best, m.getRefreshRate());
        }
        try {
            float peak = Settings.System.getFloat(activity.getContentResolver(), "peak_refresh_rate", 0f);
            if (peak >= 30f) best = Math.min(best, peak);
        } catch (RuntimeException ignored) {
            // sesetengah telefon tak benarkan tetapan ni dibaca
        }
        PowerManager power = (PowerManager) activity.getSystemService(Context.POWER_SERVICE);
        if (power != null && power.isPowerSaveMode()) best = Math.min(best, 60f);
        return Math.max(30, Math.round(best));
    }

    /**
     * Minta mod skrin paling rendah yang cukup untuk fps (60 FPS atas skrin 120 Hz = mod 60 Hz: bateri, suhu). Resolusi tak ditukar.
     * Pulang kadar yang diminta.
     */
    public static float request(Activity activity, int fps) {
        float wanted = Math.max(60, fps), chosen = wanted;
        Window window = activity.getWindow();
        WindowManager.LayoutParams lp = window.getAttributes();
        if (Build.VERSION.SDK_INT >= 23) {
            Display d = display(activity);
            Display.Mode now = d.getMode(), best = null, top = null;
            for (Display.Mode m : d.getSupportedModes()) {
                if (m.getPhysicalWidth() != now.getPhysicalWidth() || m.getPhysicalHeight() != now.getPhysicalHeight()) continue;
                if (top == null || m.getRefreshRate() > top.getRefreshRate()) top = m;
                if (m.getRefreshRate() + 0.5f >= wanted && (best == null || m.getRefreshRate() < best.getRefreshRate())) best = m;
            }
            if (best == null) best = top;  // skrin tak sampai: kadar tertinggi
            if (best != null) {
                lp.preferredDisplayModeId = best.getModeId();
                chosen = best.getRefreshRate();
            }
        }
        lp.preferredRefreshRate = chosen;
        window.setAttributes(lp);
        return chosen;
    }
}
