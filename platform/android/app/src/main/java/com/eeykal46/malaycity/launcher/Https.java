// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/Https.java, Android 5.0+ (API 21).
// Sambungan HTTP launcher. Android sebelum 7.1.1 (API 25) tak kenal pengeluar sijil baru (contoh ISRG Root X1, Let's Encrypt), jadi
// di sana sijil juga disemak lawan senarai akar yang dibundle (assets/mcui/ca/cacert.pem, Mozilla, sama dengan lagu https dalam game).
package com.eeykal46.malaycity.launcher;

import android.content.Context;
import android.os.Build;

import com.eeykal46.malaycity.Engine;

import java.io.BufferedInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.KeyStore;
import java.security.cert.Certificate;
import java.security.cert.CertificateException;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;

import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLContext;
import javax.net.ssl.SSLSocketFactory;
import javax.net.ssl.TrustManager;
import javax.net.ssl.TrustManagerFactory;
import javax.net.ssl.X509TrustManager;

final class Https {
    private Https() {}

    private static SSLSocketFactory oldPhones;

    /** Sekali, sebelum sambungan pertama (thread latar: membaca ~140 sijil). */
    static synchronized void prepare(Context context) {
        if (Build.VERSION.SDK_INT >= 25 || oldPhones != null) return;
        try {
            KeyStore bundled = KeyStore.getInstance(KeyStore.getDefaultType());
            bundled.load(null, null);
            int count = 0;
            try (InputStream in = new BufferedInputStream(context.getAssets().open("mcui/ca/cacert.pem"))) {
                for (Certificate c : CertificateFactory.getInstance("X.509").generateCertificates(in))
                    bundled.setCertificateEntry("ca" + count++, c);
            }
            final X509TrustManager phone = manager(null), ours = manager(bundled);
            SSLContext ssl = SSLContext.getInstance("TLS");
            ssl.init(null, new TrustManager[] {new X509TrustManager() {
                @Override public void checkClientTrusted(X509Certificate[] chain, String type) throws CertificateException {
                    phone.checkClientTrusted(chain, type);
                }

                @Override public void checkServerTrusted(X509Certificate[] chain, String type) throws CertificateException {
                    try {
                        phone.checkServerTrusted(chain, type);
                    } catch (CertificateException e) {
                        ours.checkServerTrusted(chain, type);
                    }
                }

                @Override public X509Certificate[] getAcceptedIssuers() {
                    return ours.getAcceptedIssuers();
                }
            }}, null);
            oldPhones = ssl.getSocketFactory();
            Engine.log("launcher: old Android, " + count + " bundled certificates added");
        } catch (Exception e) {
            Engine.log("launcher: bundled certificates not loaded: " + e);
        }
    }

    private static X509TrustManager manager(KeyStore store) throws Exception {
        TrustManagerFactory factory = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm());
        factory.init(store);
        for (TrustManager m : factory.getTrustManagers()) if (m instanceof X509TrustManager) return (X509TrustManager) m;
        throw new IOException("no X.509 trust manager");
    }

    static HttpURLConnection open(URL url, int connectMs, int readMs) throws IOException {
        HttpURLConnection c = (HttpURLConnection) url.openConnection();
        if (oldPhones != null && c instanceof HttpsURLConnection) ((HttpsURLConnection) c).setSSLSocketFactory(oldPhones);
        c.setConnectTimeout(connectMs);
        c.setReadTimeout(readMs);
        c.setUseCaches(false);
        return c;
    }

    static String text(String url, int connectMs, int readMs) throws IOException {
        HttpURLConnection c = open(new URL(url), connectMs, readMs);
        c.setRequestProperty("Cache-Control", "no-cache");
        try {
            int code = c.getResponseCode();
            if (code != 200) throw new IOException("HTTP " + code);
            try (InputStream in = c.getInputStream()) {
                return TextFiles.readAll(in);
            }
        } finally {
            c.disconnect();
        }
    }
}
