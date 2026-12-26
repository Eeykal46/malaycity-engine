// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/RestartActivity.java, Android 5.0+ (API 21).
// Mulakan app semula dalam proses baru. Activity kecil ni hidup dalam proses sendiri (":restart", AndroidManifest.xml): ia matikan
// proses game, kemudian buka launcher. Kalau proses game yang matikan diri lepas startActivity, Android kadang-kadang tutup terus
// launcher yang baru dibuka dalam proses yang sama.
package com.eeykal46.malaycity;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.os.Bundle;
import android.os.Process;

import com.eeykal46.malaycity.launcher.LauncherActivity;

public final class RestartActivity extends Activity {
    private static final String PID = "pid";

    public static void restart(Context context) {
        context.startActivity(new Intent(context, RestartActivity.class).putExtra(PID, Process.myPid())
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK));
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        int old = getIntent().getIntExtra(PID, 0);
        if (old > 0 && old != Process.myPid()) Process.killProcess(old);
        startActivity(Intent.makeRestartActivityTask(new Intent(this, LauncherActivity.class).getComponent()));
        finish();
        Process.killProcess(Process.myPid());
    }
}
