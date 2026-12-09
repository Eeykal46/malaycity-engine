// Swift, platform/ios/launcher/MCLauncher.swift, iOS arm64 (iOS 15+).
// Pintu masuk launcher dari C. SDL_main (platform/SDL_ios.cpp) panggil mc_launcher_jalankan() pada main thread
// sebelum SDL_Init, macam LauncherActivity Android yang dibuka sebelum activity game (SAMP).
//
// Launcher dipapar dalam UIWindow sendiri, dan run loop utama dijalankan di sini secara bersarang (cara yang sama
// SDL_PumpEvents jalankan UIKit dari dalam SDL_main) sampai pemain tekan MAIN. Lepas tu nama + server disimpan dalam
// memori untuk enjin (mc_launcher_simpan, platform/mc_ios_launcher.c), tetingkap launcher ditutup, WKWebView dilepas,
// dan fungsi ni pulang supaya enjin GTA mula.

import UIKit

/// Satu baris ke Documents/log.txt (mc_ios_log, platform/mc_ios_sistem.c), sama fail dengan log enjin.
func mcLog(_ teks: String) {
    mc_ios_log_teks(teks)
}

private final class MCLauncherSesi {
    private var window: UIWindow?
    private var launcher: LauncherViewController?
    private(set) var selesai = false

    func buka() {
        let w = UIWindow(frame: UIScreen.main.bounds)
        w.backgroundColor = UIColor(red: 0x0B/255.0, green: 0x05/255.0, blue: 0x08/255.0, alpha: 1)
        let vc = LauncherViewController()
        vc.onMain = { [weak self] nama, server in
            let samp = MCBridge.sampHidup
            mc_launcher_simpan(MCConfig.dataDir.path, nama, server.host, Int32(server.port), server.password,
                               server.version, samp ? 1 : 0)
            // host, port dan kata laluan tak masuk log (log.txt boleh dibaca dalam app Files)
            mcLog("[MC-IOS] MAIN: nama \(nama), server \(server.name), versi \(server.version), "
                  + "SA-MP \(samp ? "ON" : "OFF")")
            self?.selesai = true
        }
        w.rootViewController = vc
        w.makeKeyAndVisible()
        window = w
        launcher = vc
    }

    func tutup() {
        launcher?.tutup()
        window?.isHidden = true
        window?.rootViewController = nil
        window = nil
        launcher = nil
    }
}

/// 1 = MAIN ditekan (hasil dalam mc_launcher_*), 0 = tak dapat dibuka. Butang keluar launcher terus exit(0).
@_cdecl("mc_launcher_jalankan")
public func mcLauncherJalankan() -> Int32 {
    guard Thread.isMainThread else {
        mcLog("[MC-IOS] launcher: mesti dipanggil dari main thread")
        return 0
    }
    mcLog("[MC-IOS] launcher dibuka")
    let sesi = MCLauncherSesi()
    sesi.buka()
    let jejak = CFRunLoopMode(rawValue: RunLoop.Mode.tracking.rawValue as CFString)
    while !sesi.selesai {
        autoreleasepool {
            _ = CFRunLoopRunInMode(.defaultMode, 0.05, false)
            // UIScrollView (panel tetapan) skrol dalam mod tracking: sama macam UIKit_PumpEvents SDL
            while CFRunLoopRunInMode(jejak, 0, true) == .handledSource {}
        }
    }
    sesi.tutup()
    // satu pusingan lagi supaya UIKit sempat sorok tetingkap dan lepaskan WKWebView sebelum enjin cipta tetingkapnya
    _ = CFRunLoopRunInMode(.defaultMode, 0.05, false)
    mcLog("[MC-IOS] launcher ditutup, enjin GTA mula")
    return 1
}
