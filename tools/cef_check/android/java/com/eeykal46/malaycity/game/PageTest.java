// Java, tools/cef_check/android: "am instrument" membuka app ujian. Android 13 ke atas hanya membenarkan jari dan kekunci palsu dari sini.
package com.eeykal46.malaycity.game;

import android.app.Instrumentation;
import android.content.Intent;
import android.os.Bundle;

public final class PageTest extends Instrumentation {
    private String site;

    @Override
    public void onCreate(Bundle arguments) {
        super.onCreate(arguments);
        site = arguments.getString("site");
        GameActivity.finger = this;
        start();
    }

    @Override
    public void onStart() {
        getTargetContext().startActivity(new Intent(getTargetContext(), GameActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("site", site));
    }
}
