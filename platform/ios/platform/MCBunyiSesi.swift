// Swift, platform/ios/platform/MCBunyiSesi.swift, iOS arm64.
// Sesi audio iOS untuk bunyi game (OpenAL Soft 1.15.1 game + backend SDL: platform/kongsi/openal/alc_sdl.c).
//
// Android main bunyi game di saluran media: tetap berbunyi walaupun telefon dalam mod senyap, dan bercampur dengan
// muzik app lain tanpa merendahkannya (game Android tak minta fokus audio). Padanan iOS: kategori Playback (suis
// senyap tak matikan bunyi game) + mixWithOthers. SDL buka peranti dengan Playback + mixWithOthers + duckOthers
// (rendahkan bunyi app lain selagi game hidup), jadi lepas peranti dibuka pilihan ditukar ke mixWithOthers sahaja.
// Laluan bunyi (speaker, fon kepala, Bluetooth), volum dan gangguan (panggilan, Siri) masuk log. Jeda/sambung bila
// panggilan masuk diurus SDL (AudioQueue), jeda bila app ke latar belakang diurus game (PauseOpenSLES).
import AVFoundation

private var pemerhatiBunyi: [NSObjectProtocol] = []

private func keluaranBunyi(_ sesi: AVAudioSession) -> String {
    let semua = sesi.currentRoute.outputs.map { "\($0.portType.rawValue) (\($0.portName))" }
    return semua.isEmpty ? "tiada" : semua.joined(separator: ", ")
}

@_cdecl("mc_bunyi_peranti_dibuka")
public func mcBunyiPerantiDibuka() {
    let sesi = AVAudioSession.sharedInstance()
    do {
        try sesi.setCategory(.playback, mode: .default, options: [.mixWithOthers])
        try sesi.setActive(true)
    } catch {
        mcLog("[MC-IOS] bunyi: sesi audio gagal ditetapkan: \(error.localizedDescription)")
    }
    let volum = Int((sesi.outputVolume * 100).rounded())
    mcLog("[MC-IOS] bunyi: sesi \(sesi.category.rawValue) pilihan \(sesi.categoryOptions.rawValue), "
          + "\(Int(sesi.sampleRate)) Hz, keluaran \(keluaranBunyi(sesi)), volum telefon \(volum)%, "
          + "app lain berbunyi: \(sesi.isOtherAudioPlaying ? "ya" : "tidak")")
    if volum == 0 {
        mcLog("[MC-IOS] bunyi: volum telefon 0% (tekan butang volum naik)")
    }

    guard pemerhatiBunyi.isEmpty else { return }
    let pusat = NotificationCenter.default
    pemerhatiBunyi.append(pusat.addObserver(forName: AVAudioSession.routeChangeNotification, object: sesi,
                                            queue: nil) { n in
        let sebab = (n.userInfo?[AVAudioSessionRouteChangeReasonKey] as? UInt) ?? 0
        mcLog("[MC-IOS] bunyi: laluan berubah (sebab \(sebab)): \(keluaranBunyi(AVAudioSession.sharedInstance()))")
    })
    pemerhatiBunyi.append(pusat.addObserver(forName: AVAudioSession.interruptionNotification, object: sesi,
                                            queue: nil) { n in
        let jenis = (n.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt) ?? 0
        let mula = jenis == AVAudioSession.InterruptionType.began.rawValue
        mcLog("[MC-IOS] bunyi: gangguan \(mula ? "mula (panggilan/Siri/app lain)" : "tamat")")
    })
}
