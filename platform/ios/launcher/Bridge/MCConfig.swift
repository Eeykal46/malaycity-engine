//
//  MCConfig.swift
//  MalayCity
//
//  Tetapan tetap jambatan iOS. Padanan McConfig.java (Android).
//
//  SAMA seperti Android: semua yang boleh berubah tanpa build baru (server,
//  berita, link, senarai fail, versi app) datang dari manifest.json di
//  website. Hanya perkara di bawah ini yang dikodkan dalam app.
//

import Foundation

enum MCConfig {

    /// Padanan McConfig.MANIFEST_URL Android (19 Nov): manifest.php AUTOMATIK
    /// (imbas folder files/ hosting) dulu, manifest.json lama kalau gagal /
    /// bukan JSON. Fail game dimuat turun dari "baseUrl" dalam manifest
    /// (relatif kepada URL manifest yang berjaya).
    static let manifestURL = URL(string: "https://malaycity.com/mobile/manifest.php")!
    static let manifestFallback = URL(string: "https://malaycity.com/mobile/manifest.json")!

    /// Padanan McConfig.CONTENT_URL (UJI85): kandungan launcher (tajuk,
    /// sosial, berita update/event/rules, tip, latar) - BERASINGAN dari
    /// manifest muat turun. Salinan terakhir dalam folder peribadi.
    static let contentURL = URL(string: "https://malaycity.com/mobile/launcher.json")!
    static let contentCache = ".mc_launcher.json"

    /// Tetapan launcher Android yang BELUM berfungsi di iOS: disorok dari
    /// panel tetapan (arahan user 8 Dis: butang yang tak berfungsi jangan
    /// letak). firstPerson + voice dibaca oleh client SA-MP (settings.ini);
    /// buang dari senarai ni bila client SA-MP iOS (mc/samp) sokong.
    /// "music" disorok sendiri bila media/music.mp3 tiada dalam bundle.
    static let settingsNotYetAvailable: Set<String> = ["firstPerson", "voice"]

    /// Folder data seperti pemain nampak dalam app Files (panel tetapan
    /// "Files Folder"). Nama app = CFBundleDisplayName.
    static let dataFolderDisplay = "Files > On My iPhone > MALAYCITY"

    /// Android: McConfig.ALL_GPU_TEXTURES = true (keputusan 20 Okt 2026),
    /// muat turun SEMUA varian tekstur (.dxt./.etc./.pvr.).
    ///
    /// iOS (malaycity-engine, 8 Dis 2026): enjin GTA dah ada dan SENTIASA
    /// guna PVR. RQES2Misc.cpp pilih PVR bila GL_IMG_texture_compression_pvrtc
    /// ada, dan OpenGL ES setiap iPhone/iPad ada sambungan itu (log app:
    /// "format tekstur game: PVR"); menu + player pula dipaksa DF_PVR. Jadi
    /// varian .dxt./.etc. (~590 MB) tak dimuat turun. Dua nilai ini mesti
    /// berubah BERSAMA.
    static let allGPUTextures = false

    /// Jenis GPU yang dihantar ke MCDownloader ("" = jangan tapis).
    static let gpuType = "pvr"

    /// Bilangan fail dimuat turun serentak (McConfig.PARALLEL).
    static let parallel = 3

    /// Cubaan semula setiap fail sebelum menyerah (McConfig.RETRIES).
    static let retries = 4

    /// Ruang lebihan wajib selepas muat turun (McConfig.SPACE_MARGIN).
    static let spaceMargin: Int64 = 64 * 1024 * 1024

    static let connectTimeout: TimeInterval = 15
    static let readTimeout: TimeInterval = 30

    /// Nama fail kawalan dalam folder data (McConfig).
    static let indexFile = ".mc_index.json"
    static let manifestCache = ".mc_manifest.json"
    static let partExt = ".mcpart"

    /// Nama pengguna: SAMA dengan NICK (LauncherActivity.java:39) dan
    /// NICK_RE (index.html:405). Tiga tempat, satu peraturan - jangan ubah
    /// satu tanpa yang lain.
    static let nickPattern = "^[A-Za-z0-9_\\[\\]().$@=]{3,20}$"

    static func isValidNick(_ s: String) -> Bool {
        return s.range(of: nickPattern, options: .regularExpression) != nil
    }

    // ==================================================================
    //  Folder
    // ==================================================================

    /// Folder data game. Android: getExternalFilesDir(null).
    /// iOS: Documents/ - antara muka paling mudah untuk app sandbox, dan
    /// pemain boleh melihatnya melalui app Files (UIFileSharingEnabled).
    static var dataDir: URL {
        let fm = FileManager.default
        let u = fm.urls(for: .documentDirectory, in: .userDomainMask)[0]
        try? fm.createDirectory(at: u, withIntermediateDirectories: true)
        return u
    }

    /// Folder PERIBADI app. Android letak cache manifest di getFilesDir
    /// (bukan folder data) kerana manifest mengandungi IP, port DAN kata
    /// laluan server. iOS: Application Support, yang tidak dipaparkan
    /// walaupun UIFileSharingEnabled hidup.
    static var privateDir: URL {
        let fm = FileManager.default
        var u = fm.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
        u.appendPathComponent("mc", isDirectory: true)
        try? fm.createDirectory(at: u, withIntermediateDirectories: true)
        return u
    }

    /// Fail sementara muat turun. Diasingkan supaya rename ke folder data
    /// sentiasa satu volume (rename merentas volume menyalin senyap).
    static var tempDir: URL {
        let fm = FileManager.default
        let u = privateDir.appendingPathComponent("tmp", isDirectory: true)
        try? fm.createDirectory(at: u, withIntermediateDirectories: true)
        return u
    }
}

/// Ralat jambatan. Satu jenis sahaja - mesejnya pergi terus ke HTML
/// (`MCL.on("dlerror")`) dan ke log, jadi ia mesti boleh dibaca manusia.
struct MCError: LocalizedError {
    let text: String
    init(_ text: String) { self.text = text }
    var errorDescription: String? { text }
}

/// Pelayan mengabaikan `Range` dan menghantar fail penuh. Bukan kegagalan
/// sebenar: mula semula fail itu dari kosong.
struct MCRestartError: Error {}
