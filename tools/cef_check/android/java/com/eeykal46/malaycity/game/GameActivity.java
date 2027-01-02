// Java, tools/cef_check/android: ganti GameActivity untuk app ujian halaman CEF. Satu warna "game", mcui dan halaman yang sebenar atasnya, disambung
// macam GameActivity asal (platform/android/.../game/GameActivity.java). Langkah ujian: ../../phone_steps.h dalam cpp/page_app.cpp, yang memanggil
// kaedah statik di bawah dari thread ujian.
package com.eeykal46.malaycity.game;

import android.annotation.TargetApi;
import android.app.Activity;
import android.app.Instrumentation;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.graphics.Rect;
import android.os.Bundle;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.PixelCopy;
import android.view.View;
import android.view.WindowManager;
import android.webkit.WebView;
import android.widget.RelativeLayout;

import androidx.webkit.WebViewFeature;

import com.eeykal46.malaycity.Screen;
import com.eeykal46.malaycity.web.WebPages;

import java.util.concurrent.CountDownLatch;
import java.util.concurrent.FutureTask;

@TargetApi(26)
public final class GameActivity extends Activity {
    private static GameActivity now;
    private static final Instrumentation FINGER = new Instrumentation();

    private RelativeLayout layout;
    private UiOverlay ui;
    private WebPages pages;
    private TouchRouter touch;
    private volatile int taps;
    private volatile float keyboard;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        now = this;
        System.loadLibrary("pagecheck");
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING);
        Screen.fill(getWindow());
        layout = new RelativeLayout(this);
        final View game = new View(this) {
            @Override
            public boolean onTouchEvent(MotionEvent event) {
                if (event.getActionMasked() == MotionEvent.ACTION_DOWN) taps++;
                return true;
            }
        };
        game.setBackgroundColor(Color.rgb(51, 89, 77));
        game.setFocusable(true);
        game.setFocusableInTouchMode(true);
        layout.addView(game, full());
        setContentView(layout);
        touch = new TouchRouter(game);
        ui = new UiOverlay(this, new float[] {0, 0, 0, 0});
        layout.addView(ui.view(), full());
        pages = WebPages.start(this, layout);
        touch.setUi(ui, pages);
        ui.load();
        nativeTest(getIntent().getStringExtra("site"));
    }

    private static RelativeLayout.LayoutParams full() {
        return new RelativeLayout.LayoutParams(RelativeLayout.LayoutParams.MATCH_PARENT, RelativeLayout.LayoutParams.MATCH_PARENT);
    }

    // ---- sama dengan GameActivity asal

    void replaceUiView(View old, View fresh) {
        int at = old == null ? -1 : layout.indexOfChild(old);
        if (old != null) layout.removeView(old);
        if (fresh != null) layout.addView(fresh, at < 0 ? layout.getChildCount() : at, full());
    }

    public void focusGame() {
        if (pages != null && pages.takeKeys()) return;
        layout.getChildAt(0).requestFocus();
    }

    void panelChanged(boolean open) {
        if (pages != null) pages.panel(open);
    }

    void keyboardChanged(float height) {
        keyboard = height;
        if (pages != null) pages.keyboard(height);
    }

    @Override
    public boolean dispatchTouchEvent(MotionEvent event) {
        return touch.dispatch(event);
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (event.getKeyCode() != KeyEvent.KEYCODE_BACK) return super.dispatchKeyEvent(event);
        if (event.getAction() == KeyEvent.ACTION_UP && !event.isCanceled()) {
            if (pages != null && pages.back()) return true;
            ui.back(() -> {});
        }
        return true;
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) Screen.hideBars(getWindow());
    }

    // ---- untuk page_app.cpp, thread ujian

    private static <T> T onScreenThread(java.util.concurrent.Callable<T> what) {
        final FutureTask<T> task = new FutureTask<>(what);
        now.runOnUiThread(task);
        try {
            return task.get();
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    static void uiSend(String event, String json) {
        now.runOnUiThread(() -> now.ui.send(event, json));
    }

    /** {merah, hijau, biru, pemilik sentuhan: 0 game, 1 mcui, 2 halaman} */
    static int[] look(float x, float y) throws InterruptedException {
        final View all = now.layout;
        final int px = Math.round(x * all.getWidth()), py = Math.round(y * all.getHeight());
        final Bitmap one = Bitmap.createBitmap(1, 1, Bitmap.Config.ARGB_8888);
        final CountDownLatch done = new CountDownLatch(1);
        final HandlerThread thread = new HandlerThread("look");
        thread.start();
        PixelCopy.request(now.getWindow(), new Rect(px, py, px + 1, py + 1), one, result -> done.countDown(), new Handler(thread.getLooper()));
        done.await();
        thread.quit();
        final int c = one.getPixel(0, 0);
        final int owner = onScreenThread(() -> now.pages.holder() != null ? 2 : now.ui.takes(px, py) ? 1 : 0);
        return new int[] {Color.red(c), Color.green(c), Color.blue(c), owner};
    }

    static int[] size() {
        final float density = now.getResources().getDisplayMetrics().density;
        return new int[] {Math.round(now.layout.getWidth() / density), Math.round(now.layout.getHeight() / density)};
    }

    static void tap(float x, float y) {
        final long at = SystemClock.uptimeMillis();
        for (int action : new int[] {MotionEvent.ACTION_DOWN, MotionEvent.ACTION_UP}) {
            final MotionEvent e = MotionEvent.obtain(at, SystemClock.uptimeMillis(), action, x * now.layout.getWidth(), y * now.layout.getHeight(), 0);
            e.setSource(InputDevice.SOURCE_TOUCHSCREEN);
            FINGER.sendPointerSync(e);
            SystemClock.sleep(60);
        }
    }

    static void type(String text) {
        FINGER.sendStringSync(text);
    }

    static void back() {
        FINGER.sendKeyDownUpSync(KeyEvent.KEYCODE_BACK);
    }

    static float keyboardHeight() {
        return now.keyboard;
    }

    static int gameTaps() {
        return now.taps;
    }

    static boolean mutedInside() {
        return !WebViewFeature.isFeatureSupported(WebViewFeature.MUTE_AUDIO);
    }

    /** Semua WebView app kongsi satu proses. */
    static void endWebProcess() {
        now.runOnUiThread(() -> ((WebView) now.ui.view()).loadUrl("chrome://crash"));
    }

    private static native void nativeTest(String site);
}
