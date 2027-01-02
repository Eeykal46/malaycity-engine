// Java, tools/cef_check/android: ganti GameActivity untuk app ujian halaman CEF. Satu warna "game", mcui dan halaman yang sebenar atasnya, disambung
// macam GameActivity asal (platform/android/.../game/GameActivity.java). Langkah ujian: ../../phone_steps.h dalam cpp/page_app.cpp, yang memanggil
// kaedah statik di bawah dari thread ujian.
package com.eeykal46.malaycity.game;

import android.accessibilityservice.AccessibilityServiceInfo;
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
import android.view.accessibility.AccessibilityNodeInfo;
import android.webkit.WebView;
import android.widget.RelativeLayout;

import androidx.webkit.WebViewFeature;

import com.eeykal46.malaycity.Screen;
import com.eeykal46.malaycity.web.WebPages;

import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.FutureTask;

@TargetApi(26)
public final class GameActivity extends Activity {
    static Instrumentation finger;
    private static GameActivity now;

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
        final Bundle from = getIntent().getExtras();
        nativeTest(from.getString("site"), from.getString("safe"), from.getString("again") != null);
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

    public void microphone(WebPages.Answer then) {
        then.is(true);  // adb shell pm grant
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
            finger.sendPointerSync(e);
            SystemClock.sleep(60);
        }
    }

    static void type(String text) {
        finger.sendStringSync(text);
    }

    static void back() {
        finger.sendKeyDownUpSync(KeyEvent.KEYCODE_BACK);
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

    static void interfaceScript(String javascript) {
        now.runOnUiThread(() -> ((WebView) now.ui.view()).evaluateJavascript(javascript, null));
    }

    // ---- kotak Android di atas app: alert, confirm, prompt, senarai <select>

    private static AccessibilityNodeInfo find(String id, String text) {
        final android.app.UiAutomation eyes = finger.getUiAutomation();
        final AccessibilityServiceInfo info = eyes.getServiceInfo();
        if (info != null && (info.flags & AccessibilityServiceInfo.FLAG_REPORT_VIEW_IDS) == 0) {
            info.flags |= AccessibilityServiceInfo.FLAG_REPORT_VIEW_IDS;
            eyes.setServiceInfo(info);
        }
        final AccessibilityNodeInfo top = eyes.getRootInActiveWindow();
        if (top == null) return null;
        if (id == null) {
            for (AccessibilityNodeInfo node : top.findAccessibilityNodeInfosByText(text)) if (text.contentEquals(node.getText() == null ? "" : node.getText())) return node;
            return null;
        }
        final List<AccessibilityNodeInfo> found = top.findAccessibilityNodeInfosByViewId("android:id/" + id);
        return found.isEmpty() ? null : found.get(0);
    }

    private static boolean press(AccessibilityNodeInfo node) {
        if (node == null) return false;
        final Rect at = new Rect();
        node.getBoundsInScreen(at);
        tap(at.exactCenterX() / now.layout.getWidth(), at.exactCenterY() / now.layout.getHeight());
        return true;
    }

    static String box() {
        final AccessibilityNodeInfo message = find("message", null);
        return message == null || message.getText() == null ? "" : message.getText().toString();
    }

    static void answerBox(boolean yes, String text) {
        if (text != null) {
            final AccessibilityNodeInfo input = finger.getUiAutomation().findFocus(AccessibilityNodeInfo.FOCUS_INPUT);
            final Bundle words = new Bundle();
            words.putCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE, text);
            if (input != null) input.performAction(AccessibilityNodeInfo.ACTION_SET_TEXT, words);
            SystemClock.sleep(500);
        }
        press(find(yes ? "button1" : "button2", null));
    }

    static boolean pick(String option) {
        return press(find(null, option));
    }

    /** Ctrl + huruf, macam papan kekunci Bluetooth. */
    static void control(char letter) {
        final int held = KeyEvent.META_CTRL_ON | KeyEvent.META_CTRL_LEFT_ON;
        for (int action : new int[] {KeyEvent.ACTION_DOWN, KeyEvent.ACTION_UP}) {
            final long at = SystemClock.uptimeMillis();
            finger.sendKeySync(new KeyEvent(at, at, action, KeyEvent.KEYCODE_A + letter - 'a', 0, held));
            SystemClock.sleep(150);
        }
    }

    private static native void nativeTest(String site, String safe, boolean again);
}
