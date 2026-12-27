// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/GameFile.java, Android 5.0+ (API 21).
// Satu fail dalam manifest: {path, size, md5, gpu?, keep?}. Padanan MCFileEntry (MCManifest.swift).
package com.eeykal46.malaycity.launcher;

import java.io.UnsupportedEncodingException;
import java.net.MalformedURLException;
import java.net.URL;
import java.net.URLEncoder;
import java.util.Locale;

final class GameFile {
    final String path;
    final long size;
    final String md5;
    /** Fail tetapan pemain (contoh settings.ini): cukup wujud, jangan timpa. */
    final boolean keep;
    final URL url;

    GameFile(String path, long size, String md5, boolean keep, URL base) throws MalformedURLException {
        this.path = path;
        this.size = size;
        this.md5 = md5;
        this.keep = keep;
        this.url = new URL(base, encode(path));
    }

    /** Kunci indeks fail yang dah disahkan. */
    String key() {
        return md5 + ":" + size;
    }

    /** Manifest datang dari rangkaian: tolak laluan yang boleh keluar dari folder data. */
    static boolean safePath(String p) {
        if (p == null || p.isEmpty() || p.startsWith("/") || p.contains("\\") || p.indexOf('\0') >= 0) return false;
        for (String part : p.split("/", -1)) if (part.isEmpty() || part.equals(".") || part.equals("..")) return false;
        return !p.endsWith(LauncherConfig.PART_EXT) && !p.startsWith(".mc_");
    }

    private static String encode(String path) {
        StringBuilder out = new StringBuilder();
        for (String part : path.split("/")) {
            if (out.length() > 0) out.append('/');
            try {
                out.append(URLEncoder.encode(part, "UTF-8").replace("+", "%20"));
            } catch (UnsupportedEncodingException e) {
                throw new IllegalStateException(e);
            }
        }
        return out.toString();
    }

    /**
     * Tekstur yang game tak pernah buka di mana-mana telefon: set PC / konsol (.unc. .360. .ps3.), pakaian CJ HD (playerhi:
     * UseHiDetailPlayer() sentiasa false), dan menu / player jenis lain (game paksa set .pvr., Init_overlay.cpp). Sama dengan
     * MCManifest.neverOpened (iOS).
     */
    static boolean neverOpened(String path) {
        String p = path.toLowerCase(Locale.ROOT);
        if (!p.startsWith("texdb/")) return false;
        if (p.contains(".unc.") || p.contains(".360.") || p.contains(".ps3.") || p.startsWith("texdb/playerhi/")) return true;
        return (p.startsWith("texdb/menu/") || p.startsWith("texdb/player/")) && (p.contains(".dxt.") || p.contains(".etc."));
    }

    /**
     * Fail ni diperlukan telefon dengan GPU jenis tu ("" = tak diketahui: semua jenis)? Fail tekstur ada ".dxt." / ".etc." / ".pvr." dalam
     * nama. "menu" dan "player" sentiasa set .pvr.: game paksa set tu di semua GPU (Init_overlay.cpp, MobileMenu.cpp).
     */
    static boolean wanted(String path, String declared, String gpu) {
        if (neverOpened(path)) return false;
        String p = path.toLowerCase(Locale.ROOT);
        String type = declared.isEmpty() ? p.contains(".dxt.") ? "dxt" : p.contains(".etc.") ? "etc" : p.contains(".pvr.") ? "pvr" : ""
                : declared.toLowerCase(Locale.ROOT);
        if (type.isEmpty() || gpu.isEmpty() || type.equals(gpu)) return true;
        return type.equals("pvr") && (p.startsWith("texdb/menu/") || p.startsWith("texdb/player/"));
    }
}
