// Swift, platform/ios/launcher/MCLauncher.swift, iOS arm64 (iOS 15+).
// Pintu masuk launcher dari C. SDL_main (platform/SDL_ios.cpp) panggil mc_launcher_run() pada main thread
// sebelum SDL_Init, macam LauncherActivity Android yang dibuka sebelum activity game (SAMP).
//
// Launcher dipapar dalam UIWindow sendiri, dan run loop utama dijalankan di sini secara bersarang (cara yang sama
// SDL_PumpEvents jalankan UIKit dari dalam SDL_main) sampai pemain tekan MAIN. Lepas tu nama + server disimpan dalam
// memori untuk enjin (mc_launcher_save, platform/shared/launcher/mc_launcher.c), tetingkap launcher ditutup, WKWebView dilepas,
// dan fungsi ni pulang supaya enjin GTA mula.

import UIKit

/// Satu baris ke Documents/log.txt (mc_log, platform/shared/system/mc_log.c), sama fail dengan log enjin.
func mcLog(_ text: String) {
    mc_log_text(text)
}

private final class MCLauncherSession {
    private var window: UIWindow?
    private var launcher: LauncherViewController?
    private(set) var finished = false

    func open() {
        let w = UIWindow(frame: UIScreen.main.bounds)
        w.backgroundColor = UIColor(red: 0x0B/255.0, green: 0x05/255.0, blue: 0x08/255.0, alpha: 1)
        let vc = LauncherViewController()
        vc.onMain = { [weak self] name, server in
            let samp = MCBridge.sampEnabled
            mc_launcher_save(MCConfig.dataDir.path, name, server.host, Int32(server.port), server.password,
                               server.version, samp ? 1 : 0)
            mc_launcher_save_address(MCBridge.serverAddress)  // S20: server awam dari tab SA-MP, kosong = WiFi
            // host, port dan kata laluan tak masuk log (log.txt boleh dibaca dalam app Files)
            mcLog("[MC-IOS] MAIN: name \(name), server \(server.name), version \(server.version), "
                  + "SA-MP \(samp ? "ON" : "OFF")")
            self?.finished = true
        }
        w.rootViewController = vc
        w.makeKeyAndVisible()
        window = w
        launcher = vc
    }

    func close() {
        launcher?.close()
        window?.isHidden = true
        window?.rootViewController = nil
        window = nil
        launcher = nil
    }
}

/// 1 = MAIN ditekan (hasil dalam mc_launcher_*), 0 = tak dapat dibuka. Butang keluar launcher terus exit(0).
@_cdecl("mc_launcher_run")
public func mcLauncherRun() -> Int32 {
    guard Thread.isMainThread else {
        mcLog("[MC-IOS] launcher: must be called from the main thread")
        return 0
    }
    mcLog("[MC-IOS] launcher opened")
    let session = MCLauncherSession()
    session.open()
    let trackingMode = CFRunLoopMode(rawValue: RunLoop.Mode.tracking.rawValue as CFString)
    while !session.finished {
        autoreleasepool {
            _ = CFRunLoopRunInMode(.defaultMode, 0.05, false)
            // UIScrollView (panel tetapan) skrol dalam mod tracking: sama macam UIKit_PumpEvents SDL
            while CFRunLoopRunInMode(trackingMode, 0, true) == .handledSource {}
        }
    }
    session.close()
    // satu pusingan lagi supaya UIKit sempat sorok tetingkap dan lepaskan WKWebView sebelum enjin cipta tetingkapnya
    _ = CFRunLoopRunInMode(.defaultMode, 0.05, false)
    mcLog("[MC-IOS] launcher closed, GTA engine starting")
    return 1
}
