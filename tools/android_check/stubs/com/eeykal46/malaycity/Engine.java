// Java, tools/android_check: ganti Engine (enjin C++) untuk ujian di PC. Log disimpan supaya ujian boleh baca.
package com.eeykal46.malaycity;

import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public final class Engine {
    public static final List<String> LOG = new CopyOnWriteArrayList<>();

    public static void log(String text) {
        LOG.add(text);
    }

    static void microphoneSamples(short[] samples, int count) {
    }
}
