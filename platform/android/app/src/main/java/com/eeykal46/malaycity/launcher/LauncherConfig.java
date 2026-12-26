// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/LauncherConfig.java, Android 5.0+ (API 21).
// Tetapan tetap launcher. Padanan platform/ios/launcher/Bridge/MCConfig.swift: semua yang boleh berubah tanpa build baru (server,
// senarai fail, versi app) datang dari manifest di hosting, dan ayat launcher dari launcher.json.
package com.eeykal46.malaycity.launcher;

import java.util.regex.Pattern;

final class LauncherConfig {
    private LauncherConfig() {}

    /** manifest.php (automatik, imbas folder files/ hosting) dulu, manifest.json lama kalau gagal. */
    static final String MANIFEST_URL = "https://malaycity.com/mobile/manifest.php";
    static final String MANIFEST_FALLBACK = "https://malaycity.com/mobile/manifest.json";
    /** Kandungan launcher (tajuk, sosial, berita, tip, latar). */
    static final String CONTENT_URL = "https://malaycity.com/mobile/launcher.json";

    /**
     * Android: muat turun SEMUA jenis tekstur (.dxt. / .etc. / .pvr.), tak ikut telefon (keputusan user 20 Okt 2026). false =
     * hanya jenis GPU telefon + pangkalan PVR yang game paksa di semua GPU (lebih kurang 600 MB kurang), macam iOS yang ambil PVR
     * sahaja.
     */
    static final boolean ALL_TEXTURES = true;

    /** Fail dimuat turun serentak, dan cubaan setiap fail. */
    static final int PARALLEL = 3;
    static final int RETRIES = 4;
    /** Ruang lebihan wajib selepas muat turun. */
    static final long SPACE_MARGIN = 64L * 1024 * 1024;
    static final int CONNECT_TIMEOUT_MS = 15000;
    static final int READ_TIMEOUT_MS = 30000;

    /** Fail kawalan dalam folder PERIBADI app (manifest ada alamat dan kata laluan server). */
    static final String INDEX_FILE = ".mc_index.json";
    static final String MANIFEST_CACHE = ".mc_manifest.json";
    static final String CONTENT_CACHE = ".mc_launcher.json";
    /** Muat turun separuh, dalam folder data sebelah fail sebenar. */
    static final String PART_EXT = ".mcpart";

    /** Sama dengan NICK_RE index.html dan MCConfig.nickPattern iOS. */
    private static final Pattern NICK = Pattern.compile("^[A-Za-z0-9_\\[\\]().$@=]{3,20}$");

    static boolean validNick(String name) {
        return name != null && NICK.matcher(name).matches();
    }

    /** Folder data seperti pemain nampak (tetapan "Files Folder"): FilesProvider tunjuk folder ni dalam app Files telefon. */
    static final String DATA_FOLDER_DISPLAY = "Files app > MALAYCITY";
}
