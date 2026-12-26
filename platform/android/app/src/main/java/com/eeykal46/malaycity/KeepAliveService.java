// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/KeepAliveService.java, Android 5.0+ (API 21).
// Service kosong yang hidup selagi game (atau muat turun launcher) jalan. Android tidurkan app yang ditinggalkan dalam ~10 saat kalau
// ia tiada service: RakNet berhenti menjawab dan server SA-MP buang pemain. Dengan service, app diberi lebih kurang seminit lagi -
// padanan "background time" iOS (~30 s). Balas mesej sekejap dan balik = masih dalam server; lebih lama: client sambung semula.
package com.eeykal46.malaycity;

import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.os.IBinder;

public final class KeepAliveService extends Service {
    /** Panggil masa app di depan; Android sendiri hentikan service lepas app lama ditinggalkan. */
    public static void start(Context context) {
        try {
            context.startService(new Intent(context, KeepAliveService.class));
        } catch (IllegalStateException | SecurityException e) {
            Engine.log("keep alive not allowed now: " + e.getMessage());  // app dah di latar belakang
        }
    }

    public static void stop(Context context) {
        context.stopService(new Intent(context, KeepAliveService.class));
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_NOT_STICKY;
    }

    @Override
    public void onTaskRemoved(Intent root) {
        stopSelf();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
