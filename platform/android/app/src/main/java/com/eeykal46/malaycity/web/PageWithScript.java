// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/web/PageWithScript.java, Android 5.0+ (API 21).
// WebView lama yang tak kenal addDocumentStartJavaScript: HTML setiap halaman dan iframe diambil di sini, dan cef.js diletak sejurus selepas
// <!doctype>, jadi ia tetap jalan sebelum skrip halaman yang pertama. Gambar, skrip dan yang lain tetap diambil oleh WebView.
package com.eeykal46.malaycity.web;

import android.util.Base64;
import android.webkit.CookieManager;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.SequenceInputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.zip.GZIPInputStream;

final class PageWithScript {
    interface Status {
        void is(int code);
    }

    private final byte[] script;

    PageWithScript(String script) {
        this.script = ("<script>" + script + "</script>").getBytes(StandardCharsets.UTF_8);
    }

    /** Halaman dalam alamat sendiri (data:text/html,...) tak lalu answer(): skrip masuk ke dalam alamatnya. Alamat lain pulang sama. */
    String address(String url) {
        final int comma = url.indexOf(',');
        if (comma < 0 || !url.regionMatches(true, 0, "data:", 0, 5)) return url;
        final String head = url.substring(5, comma).toLowerCase(Locale.ROOT).replace(" ", "");
        if (!head.startsWith("text/html")) return url;
        try {
            byte[] page = plain(url.substring(comma + 1));
            if (head.endsWith(";base64")) page = Base64.decode(page, Base64.DEFAULT);
            final ByteArrayOutputStream out = new ByteArrayOutputStream();
            final InputStream in = withScript(new ByteArrayInputStream(page));
            final byte[] part = new byte[8192];
            for (int n; (n = in.read(part)) > 0; ) out.write(part, 0, n);
            return "data:" + head.replaceAll(";base64$", "") + ";base64," + Base64.encodeToString(out.toByteArray(), Base64.NO_WRAP);
        } catch (IOException | IllegalArgumentException e) {
            return url;
        }
    }

    // %XX jadi bait, yang lain tetap (+ ialah tanda tambah, bukan ruang)
    private static byte[] plain(String text) {
        final byte[] in = text.getBytes(StandardCharsets.UTF_8);
        final ByteArrayOutputStream out = new ByteArrayOutputStream(in.length);
        for (int i = 0; i < in.length; i++) {
            final int a = i + 2 < in.length && in[i] == '%' ? Character.digit(in[i + 1], 16) : -1, b = a < 0 ? -1 : Character.digit(in[i + 2], 16);
            out.write(b < 0 ? in[i] : a << 4 | b);
            if (b >= 0) i += 2;
        }
        return out.toByteArray();
    }

    /** null = WebView mengambilnya sendiri. Thread rangkaian WebView. */
    WebResourceResponse answer(WebResourceRequest request, Status status) {
        final String url = request.getUrl().toString(), accept = header(request.getRequestHeaders(), "accept");
        if (!url.startsWith("http") || !"GET".equals(request.getMethod())) return null;
        if (!request.isForMainFrame() && !accept.startsWith("text/html")) return null;
        try {
            final HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
            c.setInstanceFollowRedirects(false);
            c.setConnectTimeout(15000);
            c.setReadTimeout(30000);
            for (Map.Entry<String, String> h : request.getRequestHeaders().entrySet()) c.setRequestProperty(h.getKey(), h.getValue());
            c.setRequestProperty("Accept-Encoding", "gzip");
            final String cookies = CookieManager.getInstance().getCookie(url);
            if (cookies != null) c.setRequestProperty("Cookie", cookies);
            final int code = c.getResponseCode();
            for (Map.Entry<String, List<String>> h : c.getHeaderFields().entrySet())
                if ("set-cookie".equalsIgnoreCase(h.getKey())) for (String one : h.getValue()) CookieManager.getInstance().setCookie(url, one);
            final String next = c.getHeaderField("Location");
            if (code >= 300 && code < 400 && next != null) {
                if (request.isForMainFrame()) status.is(code);
                final String to = new URL(new URL(url), next).toString().replace("\\", "%5C").replace("'", "%27").replace("<", "%3C");
                return page(200, "OK", new HashMap<>(), new ByteArrayInputStream(("<script>location.replace('" + to + "')</script>").getBytes(StandardCharsets.UTF_8)), "utf-8");
            }
            InputStream body = code >= 400 ? c.getErrorStream() : c.getInputStream();
            final String type = c.getContentType() == null ? "text/html" : c.getContentType().toLowerCase(Locale.ROOT);
            if (body == null || code < 200 || code >= 300 && code < 400) return null;
            if ("gzip".equalsIgnoreCase(c.getContentEncoding())) body = new GZIPInputStream(body);
            if (request.isForMainFrame()) status.is(code);
            final String words = c.getResponseMessage(), reason = words == null || words.isEmpty() ? "OK" : words;
            final int set = type.indexOf("charset=");
            final String charset = set < 0 ? null : type.substring(set + 8).replaceAll("[\"; ].*$", "");
            if (!type.startsWith("text/html"))
                return new WebResourceResponse(type.replaceAll(";.*$", ""), charset, code, reason, Collections.emptyMap(), body);
            return page(code, reason, headers(c), withScript(body), charset);
        } catch (IOException | IllegalArgumentException e) {
            return null;  // WebView mencuba sendiri dan melaporkan ralatnya
        }
    }

    private static WebResourceResponse page(int code, String reason, Map<String, String> headers, InputStream body, String charset) {
        return new WebResourceResponse("text/html", charset, code, reason, headers, body);
    }

    private static Map<String, String> headers(HttpURLConnection c) {
        final Map<String, String> out = new HashMap<>();
        for (String name : new String[] {"Access-Control-Allow-Origin", "Referrer-Policy"}) if (c.getHeaderField(name) != null) out.put(name, c.getHeaderField(name));
        return out;
    }

    // Skrip sebelum <!doctype> menjadikan halaman mod lama (quirks): letak selepasnya
    private InputStream withScript(InputStream body) throws IOException {
        final byte[] start = new byte[1024];
        int size = 0;
        for (int n; size < start.length && (n = body.read(start, size, start.length - size)) > 0; ) size += n;
        final String text = new String(start, 0, size, StandardCharsets.ISO_8859_1);
        final int doctype = text.toLowerCase(Locale.ROOT).indexOf("<!doctype"), end = doctype < 0 ? -1 : text.indexOf('>', doctype);
        final int at = end < 0 ? text.startsWith("\u00EF\u00BB\u00BF") ? 3 : 0 : end + 1;
        return join(new ByteArrayInputStream(start, 0, at), new ByteArrayInputStream(script), new ByteArrayInputStream(start, at, size - at), body);
    }

    private static InputStream join(InputStream... parts) {
        InputStream out = parts[0];
        for (int i = 1; i < parts.length; i++) out = new SequenceInputStream(out, parts[i]);
        return out;
    }

    private static String header(Map<String, String> headers, String name) {
        for (Map.Entry<String, String> h : headers.entrySet()) if (h.getKey().equalsIgnoreCase(name)) return h.getValue();
        return "";
    }
}
