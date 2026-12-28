// Swift, platform/ios/platform/MCAudioSession.swift, iOS arm64.
// Sesi audio iOS untuk bunyi game (OpenAL Soft 1.15.1 game + backend SDL: platform/shared/openal/alc_sdl.c).
//
// Android main bunyi game di saluran media: tetap berbunyi walaupun telefon dalam mod senyap, dan bercampur dengan
// muzik app lain tanpa merendahkannya (game Android tak minta fokus audio). Padanan iOS: kategori Playback (suis
// senyap tak matikan bunyi game) + mixWithOthers. SDL buka peranti dengan Playback + mixWithOthers + duckOthers
// (rendahkan bunyi app lain selagi game hidup), jadi lepas peranti dibuka pilihan ditukar ke mixWithOthers sahaja.
// Laluan bunyi (speaker, fon kepala, Bluetooth), volum dan gangguan (panggilan, Siri) masuk log. Jeda/sambung bila
// panggilan masuk diurus SDL (AudioQueue), jeda bila app ke latar belakang diurus game (PauseOpenSLES).
// Semasa mikrofon voice chat terbuka (MCMicrophone.swift) kategorinya Play and Record, kemudian balik ke sini.
import AVFoundation

private var audioObservers: [NSObjectProtocol] = []

func mcAudioOutput(_ session: AVAudioSession) -> String {
    let all = session.currentRoute.outputs.map { "\($0.portType.rawValue) (\($0.portName))" }
    return all.isEmpty ? "none" : all.joined(separator: ", ")
}

/// Bunyi game sahaja: dipanggil bila peranti bunyi dibuka dan bila mikrofon ditutup.
func mcAudioPlaybackSession() {
    let session = AVAudioSession.sharedInstance()
    do {
        try session.setCategory(.playback, mode: .default, options: [.mixWithOthers])
        try session.setActive(true)
    } catch {
        mcLog("[MC-IOS] audio: failed to set the audio session: \(error.localizedDescription)")
    }
}

@_cdecl("mc_audio_device_opened")
public func mcAudioDeviceOpened() {
    let session = AVAudioSession.sharedInstance()
    mcAudioPlaybackSession()
    let volume = Int((session.outputVolume * 100).rounded())
    mcLog("[MC-IOS] audio: session \(session.category.rawValue) options \(session.categoryOptions.rawValue), "
          + "\(Int(session.sampleRate)) Hz, output \(mcAudioOutput(session)), phone volume \(volume)%, "
          + "other app playing: \(session.isOtherAudioPlaying ? "yes" : "no")")
    if volume == 0 {
        mcLog("[MC-IOS] audio: phone volume 0% (press the volume up button)")
    }

    guard audioObservers.isEmpty else { return }
    let center = NotificationCenter.default
    audioObservers.append(center.addObserver(forName: AVAudioSession.routeChangeNotification, object: session,
                                            queue: nil) { n in
        let reason = (n.userInfo?[AVAudioSessionRouteChangeReasonKey] as? UInt) ?? 0
        mcLog("[MC-IOS] audio: route changed (reason \(reason)): \(mcAudioOutput(AVAudioSession.sharedInstance()))")
    })
    audioObservers.append(center.addObserver(forName: AVAudioSession.interruptionNotification, object: session,
                                            queue: nil) { n in
        let kind = (n.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt) ?? 0
        let began = kind == AVAudioSession.InterruptionType.began.rawValue
        mcLog("[MC-IOS] audio: interruption \(began ? "began (call/Siri/other app)" : "ended")")
    })
}
