// Swift, platform/ios/platform/MCBackgroundTime.swift, iOS arm64.
// Bila app ditinggalkan, iOS tidurkan semua thread dalam beberapa saat: RakNet berhenti menjawab dan server SA-MP buang
// pemain lepas ~10 s. Jadi minta masa latar (iOS bagi ~30 s): thread rangkaian terus menjawab server, game + lukisan tetap
// berhenti. Balas mesej sekejap dan balik = masih dalam server. Lebih lama: network.cpp (AwayMs) sambung semula.
import UIKit

private var backgroundTask = UIBackgroundTaskIdentifier.invalid

private func endBackgroundTime() {
    guard backgroundTask != .invalid else { return }
    let task = backgroundTask
    backgroundTask = .invalid
    UIApplication.shared.endBackgroundTask(task)
}

// Thread utama (acara kitar hayat SDL)
@_cdecl("mc_ios_background_time")
public func mcBackgroundTime(_ wanted: Bool) {
    endBackgroundTime()
    guard wanted else { return }
    backgroundTask = UIApplication.shared.beginBackgroundTask(withName: "MALAYCITY server connection") {
        mcLog("[MC-IOS] background time used up, the server connection sleeps until the app is back")
        endBackgroundTime()
    }
}
