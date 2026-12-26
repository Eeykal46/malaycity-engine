// Java, tools/android_check: ganti Https untuk ujian di PC. Alamat hosting dalam LauncherConfig dialih ke server ujian tempatan.
package com.eeykal46.malaycity.launcher;

import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;

final class Https {
    static final String HOSTING = "https://malaycity.com/mobile/";
    static String server;  // "http://127.0.0.1:port/", null = tiada internet

    static HttpURLConnection open(URL url, int connectMs, int readMs) throws IOException {
        if (server == null) throw new IOException("no network");
        String u = url.toString();
        if (!u.startsWith(HOSTING)) throw new IOException("unexpected address " + u);
        HttpURLConnection c = (HttpURLConnection) new URL(server + u.substring(HOSTING.length())).openConnection();
        c.setConnectTimeout(connectMs);
        c.setReadTimeout(readMs);
        return c;
    }

    static String text(String url, int connectMs, int readMs) throws IOException {
        HttpURLConnection c = open(new URL(url), connectMs, readMs);
        int code = c.getResponseCode();
        if (code != 200) throw new IOException("HTTP " + code);
        try (InputStream in = c.getInputStream()) {
            return TextFiles.readAll(in);
        }
    }
}
