// Java, tools/android_check/PageTest.java: halaman CEF untuk WebView lama (web/PageWithScript.java) dengan server http sebenar di PC ni.
package com.eeykal46.malaycity.web;

import android.net.Uri;
import android.webkit.CookieManager;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;

import com.sun.net.httpserver.HttpExchange;
import com.sun.net.httpserver.HttpServer;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;
import java.util.zip.GZIPOutputStream;

public final class PageTest {
    private static final String SCRIPT = "<script>window.cef = {}</script>";
    private static final PageWithScript PAGES = new PageWithScript("window.cef = {}");
    private static int failed;
    private static String site, seenCookie, seenAgent;
    private static int status;

    private static void check(String what, boolean good) {
        System.out.println((good ? "PASS " : "FAIL ") + what);
        if (!good) failed++;
    }

    private static void answer(HttpExchange e, int code, byte[] body, String... headers) throws IOException {
        seenCookie = e.getRequestHeaders().getFirst("Cookie");
        seenAgent = e.getRequestHeaders().getFirst("User-Agent");
        for (int i = 0; i < headers.length; i += 2) e.getResponseHeaders().add(headers[i], headers[i + 1]);
        e.sendResponseHeaders(code, body.length == 0 ? -1 : body.length);
        if (body.length > 0) try (OutputStream out = e.getResponseBody()) { out.write(body); }
        e.close();
    }

    private static byte[] bytes(String text) {
        return text.getBytes(StandardCharsets.UTF_8);
    }

    private static WebResourceResponse open(String address, boolean main, String method, String accept) {
        final Map<String, String> headers = new HashMap<>();
        headers.put("User-Agent", "phone");
        headers.put("Accept", accept);
        headers.put("Accept-Encoding", "gzip, deflate, br");
        status = 0;
        return PAGES.answer(new WebResourceRequest() {
            public Uri getUrl() { return new Uri(address.startsWith("/") ? site + address : address); }
            public boolean isForMainFrame() { return main; }
            public String getMethod() { return method; }
            public Map<String, String> getRequestHeaders() { return headers; }
        }, code -> status = code);
    }

    private static WebResourceResponse open(String address) {
        return open(address, true, "GET", "text/html,*/*");
    }

    private static String body(WebResourceResponse r) throws IOException {
        final ByteArrayOutputStream out = new ByteArrayOutputStream();
        for (int b; (b = r.body.read()) >= 0; ) out.write(b);
        return new String(out.toByteArray(), StandardCharsets.UTF_8);
    }

    private static String inside(String address) {
        final String made = PAGES.address(address);
        return new String(java.util.Base64.getDecoder().decode(made.substring(made.indexOf(',') + 1)), StandardCharsets.UTF_8);
    }

    public static void main(String[] args) throws IOException {
        final String filler = new String(new char[5000]).replace('\0', 'x'), end = "<html><head><script>cef.on()</script></head>" + filler + "</html>";
        final HttpServer server = HttpServer.create(new InetSocketAddress("127.0.0.1", 0), 0);
        final ByteArrayOutputStream zip = new ByteArrayOutputStream();
        try (GZIPOutputStream z = new GZIPOutputStream(zip)) { z.write(bytes("<!DOCTYPE html>" + end)); }
        server.createContext("/page", e -> answer(e, 200, bytes("\n<!DOCTYPE html>" + end), "Content-Type", "text/html; charset=UTF-8", "Set-Cookie", "session=5; Path=/"));
        server.createContext("/old", e -> answer(e, 200, bytes(end), "Content-Type", "text/html"));
        server.createContext("/mark", e -> answer(e, 200, bytes("\uFEFF" + end), "Content-Type", "text/html"));
        server.createContext("/short", e -> answer(e, 200, bytes("hi"), "Content-Type", "text/html"));
        server.createContext("/zip", e -> answer(e, 200, zip.toByteArray(), "Content-Type", "text/html", "Content-Encoding", "gzip"));
        server.createContext("/missing", e -> answer(e, 404, bytes("<!doctype html>no such page"), "Content-Type", "text/html"));
        server.createContext("/picture", e -> answer(e, 200, bytes("png"), "Content-Type", "image/png"));
        server.createContext("/move", e -> answer(e, 302, bytes(""), "Location", "/page?a='<"));
        server.start();
        site = "http://127.0.0.1:" + server.getAddress().getPort();

        WebResourceResponse r = open("/page");
        check("the script stands right after the doctype, the page is whole", body(r).equals("\n<!DOCTYPE html>" + SCRIPT + end) && status == 200);
        check("type, charset and cookie", r.type.equals("text/html") && "utf-8".equals(r.charset) && "session=5".equals(CookieManager.getInstance().cookie));
        check("a page without a doctype", body(open("/old")).equals(SCRIPT + end));
        check("the cookie and the browser name go back to the server", "session=5".equals(seenCookie) && "phone".equals(seenAgent));
        check("a byte order mark stays in front", body(open("/mark")).equals("\uFEFF" + SCRIPT + end));
        check("a tiny page", body(open("/short")).equals(SCRIPT + "hi"));
        check("a compressed page", body(open("/zip")).equals("<!DOCTYPE html>" + SCRIPT + end));
        r = open("/missing");
        check("404 keeps its page and its number", r.code == 404 && status == 404 && body(r).equals("<!doctype html>" + SCRIPT + "no such page"));
        r = open("/move");
        check("a redirect is a new navigation", status == 302 && body(r).equals("<script>location.replace('" + site + "/page?a=%27%3C')</script>"));
        r = open("/picture");
        check("other things are passed on as they are", r.type.equals("image/png") && body(r).equals("png"));
        check("a picture in a page is not ours", open("/picture", false, "GET", "image/*") == null);
        check("an iframe gets the script, the number of the page stays", body(open("/old", false, "GET", "text/html")).equals(SCRIPT + end) && status == 0);
        check("forms that are sent are not ours", open("/page", true, "POST", "text/html") == null);
        check("other addresses are not ours", open("data:text/html,hi") == null);
        check("a page inside the address", inside("data:text/html,<p>100% + caf%C3%A9</p>").equals(SCRIPT + "<p>100% + café</p>"));
        check("with its doctype and character set", inside("data:Text/HTML; charset=UTF-8,%3C!DOCTYPE html>x").equals("<!DOCTYPE html>" + SCRIPT + "x")
                && PAGES.address("data:Text/HTML; charset=UTF-8,x").startsWith("data:text/html;charset=utf-8;base64,"));
        check("in base64", inside("data:text/html;base64,PHA%2BaGk8L3A%2B").equals(SCRIPT + "<p>hi</p>"));
        for (String same : new String[] {"about:blank", "http://127.0.0.1/data:text/html,x", "data:text/plain,hi", "data:text/html", "data:text/html;base64,A"})
            check("left alone: " + same, PAGES.address(same).equals(same));
        server.stop(0);
        check("no server: the WebView reports it", open("/page") == null && status == 0);
        System.out.println(failed + " checks failed");
        if (failed > 0) System.exit(1);
    }
}
