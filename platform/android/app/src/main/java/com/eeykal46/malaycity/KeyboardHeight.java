// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/KeyboardHeight.java, Android 5.0+ (API 21).
// Tinggi papan kekunci skrin (pecahan tinggi skrin). Game: mcui "kbh", bar chat duduk atas papan kekunci. Launcher: halaman dinaikkan
// sampai kotak yang ditaip nampak. Tetingkap sendiri tak diubah oleh papan kekunci (ADJUST_NOTHING). Android 11+ beritahu terus lewat
// insets; sebelum tu diukur dengan tetingkap kosong selebar 0 yang Android kecilkan bila papan kekunci keluar.
package com.eeykal46.malaycity;

import android.app.Activity;
import android.graphics.Rect;
import android.graphics.drawable.ColorDrawable;
import android.os.Build;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.widget.PopupWindow;

public final class KeyboardHeight {
    public interface Listener {
        void onHeight(float fraction);
    }

    private final Activity activity;
    private final Listener listener;
    private PopupWindow probe;
    private int tallest;
    private float last = -1;

    public KeyboardHeight(Activity activity, Listener listener) {
        this.activity = activity;
        this.listener = listener;
    }

    public void start() {
        final View root = activity.getWindow().getDecorView();
        if (Build.VERSION.SDK_INT >= 30) {
            root.getViewTreeObserver().addOnGlobalLayoutListener(this::fromInsets);
            root.getViewTreeObserver().addOnPreDrawListener(() -> {
                fromInsets();
                return true;
            });
            return;
        }
        root.post(() -> {
            if (probe != null || activity.isFinishing() || root.getWindowToken() == null) return;
            final View view = new View(activity);
            probe = new PopupWindow(view, 0, ViewGroup.LayoutParams.MATCH_PARENT);
            probe.setBackgroundDrawable(new ColorDrawable(0));
            probe.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
            probe.setInputMethodMode(PopupWindow.INPUT_METHOD_NEEDED);
            view.getViewTreeObserver().addOnGlobalLayoutListener(() -> fromProbe(view));
            probe.showAtLocation(root, Gravity.NO_GRAVITY, 0, 0);
        });
    }

    private void fromInsets() {
        if (Build.VERSION.SDK_INT < 30) return;
        View root = activity.getWindow().getDecorView();
        WindowInsets insets = root.getRootWindowInsets();
        if (insets == null || root.getHeight() <= 0) return;
        int height = insets.isVisible(WindowInsets.Type.ime()) ? insets.getInsets(WindowInsets.Type.ime()).bottom : 0;
        report(height / (float) root.getHeight());
    }

    private void fromProbe(View view) {
        Rect visible = new Rect();
        view.getWindowVisibleDisplayFrame(visible);
        tallest = Math.max(tallest, visible.bottom);
        int height = activity.getWindow().getDecorView().getHeight();
        if (height > 0) report((tallest - visible.bottom) / (float) height);
    }

    private void report(float fraction) {
        float f = fraction < 0.1f ? 0 : Math.min(0.9f, Math.round(fraction * 1000) / 1000f);  // bar navigasi bukan papan kekunci
        if (f == last) return;
        last = f;
        listener.onHeight(f);
    }

    public void stop() {
        if (probe != null) probe.dismiss();
        probe = null;
    }
}
