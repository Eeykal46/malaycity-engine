// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/game/TouchRouter.java, Android 5.0+ (API 21).
// Pembahagi sentuhan antara game (SDLSurface), mcui (WebView lutsinar atasnya) dan halaman web yang difokus (web/WebPages.java, memegang
// semuanya kecuali semasa panel mcui terbuka). Setiap jari milik tempat ia mula menyentuh sampai
// ia diangkat, macam hitTest iOS (MCUiOverlay.swift): satu jari pegang joystick, satu lagi tekan butang mcui, dan sebaliknya. Kalau
// diserah kepada ViewGroup Android, jari kedua ikut WebView yang sudah memegang jari pertama walaupun ia di luar kawasan UI.
package com.eeykal46.malaycity.game;

import android.view.MotionEvent;
import android.view.MotionEvent.PointerCoords;
import android.view.MotionEvent.PointerProperties;
import android.view.View;

import com.eeykal46.malaycity.web.WebPages;

import java.util.HashSet;
import java.util.Set;

final class TouchRouter {
    /** Satu penerima: jari yang ia pegang dan masa jari pertamanya. */
    private static final class Target {
        final Set<Integer> fingers = new HashSet<>();
        long downTime;
    }

    private final View gameView;
    private final Target game = new Target(), page = new Target(), web = new Target();
    private final int[] corner = new int[2];
    private UiOverlay ui;
    private WebPages pages;
    private View touched;  // halaman web yang dipegang jari, walaupun ia baru kehilangan fokus

    TouchRouter(View gameView) {
        this.gameView = gameView;
    }

    void setUi(UiOverlay overlay, WebPages web) {
        ui = overlay;
        pages = web;
    }

    private Target ownerAt(float x, float y) {
        final View focused = pages == null ? null : pages.holder();
        if (focused != null && (web.fingers.isEmpty() || touched == focused)) {
            touched = focused;
            return web;
        }
        return ui != null && ui.takes(x, y) ? page : game;
    }

    boolean dispatch(MotionEvent e) {
        final int action = e.getActionMasked(), at = e.getActionIndex();
        switch (action) {
            case MotionEvent.ACTION_DOWN:
                cancel(e);  // sisa gerak isyarat lama (tak patut ada)
                // fallthrough
            case MotionEvent.ACTION_POINTER_DOWN: {
                Target owner = ownerAt(e.getX(at), e.getY(at));
                if (owner.fingers.isEmpty()) owner.downTime = e.getEventTime();
                owner.fingers.add(e.getPointerId(at));
                send(owner, e, owner.fingers.size() == 1 ? MotionEvent.ACTION_DOWN : MotionEvent.ACTION_POINTER_DOWN, e.getPointerId(at));
                return true;
            }
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP: {
                int finger = e.getPointerId(at);
                Target owner = web.fingers.contains(finger) ? web : page.fingers.contains(finger) ? page : game;
                if (!owner.fingers.contains(finger)) return true;
                send(owner, e, owner.fingers.size() == 1 ? MotionEvent.ACTION_UP : MotionEvent.ACTION_POINTER_UP, finger);
                owner.fingers.remove(finger);
                return true;
            }
            case MotionEvent.ACTION_CANCEL:
                cancel(e);
                return true;
            case MotionEvent.ACTION_MOVE:
                if (!web.fingers.isEmpty()) send(web, e, MotionEvent.ACTION_MOVE, -1);
                if (!page.fingers.isEmpty()) send(page, e, MotionEvent.ACTION_MOVE, -1);
                if (!game.fingers.isEmpty()) send(game, e, MotionEvent.ACTION_MOVE, -1);
                return true;
            default:
                return true;
        }
    }

    private void cancel(MotionEvent e) {
        for (Target t : new Target[] {web, page, game}) {
            if (!t.fingers.isEmpty()) send(t, e, MotionEvent.ACTION_CANCEL, -1);
            t.fingers.clear();
        }
    }

    /** Hantar bahagian acara milik satu penerima (jarinya sahaja). finger = jari yang tindakannya berubah. */
    private void send(Target to, MotionEvent e, int action, int finger) {
        final View view = to == web ? touched : to == page ? ui.view() : gameView;
        if (view == null) return;
        int count = 0, index = 0;
        PointerProperties[] who = new PointerProperties[to.fingers.size()];
        PointerCoords[] where = new PointerCoords[to.fingers.size()];
        for (int i = 0; i < e.getPointerCount() && count < who.length; i++) {
            if (!to.fingers.contains(e.getPointerId(i))) continue;
            e.getPointerProperties(i, who[count] = new PointerProperties());
            e.getPointerCoords(i, where[count] = new PointerCoords());
            if (e.getPointerId(i) == finger) index = count;
            count++;
        }
        if (count == 0) return;
        if (action == MotionEvent.ACTION_POINTER_DOWN || action == MotionEvent.ACTION_POINTER_UP)
            action |= index << MotionEvent.ACTION_POINTER_INDEX_SHIFT;
        view.getLocationInWindow(corner);  // koordinat acara ikut tetingkap, view mahu koordinatnya sendiri
        MotionEvent part = MotionEvent.obtain(to.downTime, e.getEventTime(), action, count, who, where, e.getMetaState(),
                e.getButtonState(), e.getXPrecision(), e.getYPrecision(), e.getDeviceId(), e.getEdgeFlags(), e.getSource(), e.getFlags());
        part.offsetLocation(-corner[0], -corner[1]);
        view.dispatchTouchEvent(part);
        part.recycle();
    }
}
