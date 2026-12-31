// Swift, platform/ios/platform/MCMicrophone.swift, iOS arm64.
// Mikrofon iPhone untuk voice chat (mc_microphone.h): AudioQueue 48000 Hz mono 16-bit, 20 ms setiap penimbal. Dipanggil dari thread
// mikrofon (platform/shared/microphone/mc_microphone.cpp), bukan thread game atau thread utama. Juga senarai mikrofon dan pembesar suara
// untuk ujian mikrofon launcher (tab Voice). Padanan Microphone.java.
//
// Kenapa bukan SDL macam bunyi game: SDL matikan sesi audio dulu (bunyi game terputus) dan benarkan fon kepala Bluetooth jadi mikrofon,
// yang tukar bunyi game ke kualiti panggilan telefon. Di sini kategori ditukar terus semasa bunyi game jalan, keluaran kekal di tempat
// yang sama (speaker atau fon kepala stereo), dan suara diambil dari mikrofon iPhone (atau yang berwayar). Sebab itu juga mikrofon
// Bluetooth tak masuk senarai.
import AVFoundation
import AudioToolbox
import UIKit

private let sampleRate = 48000.0
private let samplesPerBuffer: UInt32 = 960
private let bufferCount = 6

private let sessionLock = NSLock()  // launcher menyenaraikan mikrofon semasa thread mikrofon membuka satu
private var queue: AudioQueueRef?   // dalam sessionLock; bukan nil = kategori merakam
private var speaker: AudioQueueRef?  // thread ujian sahaja
private var speakerSamples: Int32 = 0

private let voiceFormat = AudioStreamBasicDescription(
    mSampleRate: sampleRate, mFormatID: kAudioFormatLinearPCM,
    mFormatFlags: kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
    mBytesPerPacket: 2, mFramesPerPacket: 1, mBytesPerFrame: 2, mChannelsPerFrame: 1, mBitsPerChannel: 16, mReserved: 0)

private func recordingSession(_ session: AVAudioSession) throws {
    try session.setCategory(.playAndRecord, mode: .default, options: [.mixWithOthers, .defaultToSpeaker, .allowBluetoothA2DP, .allowAirPlay])
}

// MARK: - Pilihan pemain (UserDefaults, tab Voice)

/// Nama mikrofon yang dipilih. Kosong, atau sudah dicabut = yang iOS pilih sendiri.
var mcMicrophoneChosen: String {
    get { UserDefaults.standard.string(forKey: "microphone") ?? "" }
    set { UserDefaults.standard.set(newValue, forKey: "microphone") }
}

/// Yang ada sekarang. iOS beri senarainya dalam kategori yang merakam sahaja: ditukar sekejap, tanpa menghidupkan sesi. Bukan thread utama.
func mcMicrophoneNames() -> [String] {
    sessionLock.lock()
    defer { sessionLock.unlock() }
    let session = AVAudioSession.sharedInstance()
    let before = (session.category, session.mode, session.categoryOptions)
    var names: [String] = []
    do {
        if queue == nil { try recordingSession(session) }
        for port in session.availableInputs ?? [] where !names.contains(port.portName) {
            names.append(port.portName)
        }
        if queue == nil { try session.setCategory(before.0, mode: before.1, options: before.2) }
    } catch {
        mcLog("[MC-IOS] microphone: the list is not available: \(error.localizedDescription)")
    }
    return names.isEmpty ? ["\(UIDevice.current.model) Microphone"] : names  // setiap iPhone dan iPad ada satu
}

private let received: AudioQueueInputCallback = { _, queue, buffer, _, _, _ in
    let bytes = Int(buffer.pointee.mAudioDataByteSize)
    mc_microphone_samples(buffer.pointee.mAudioData.assumingMemoryBound(to: Int16.self), Int32(bytes / 2))
    AudioQueueEnqueueBuffer(queue, buffer, 0, nil)
}

private func permission() -> AVAudioSession.RecordPermission {
    if #available(iOS 17.0, *) {
        switch AVAudioApplication.shared.recordPermission {
        case .granted: return .granted
        case .denied: return .denied
        default: return .undetermined
        }
    }
    return AVAudioSession.sharedInstance().recordPermission
}

@_cdecl("mc_microphone_present")
public func mcMicrophonePresent() -> Int32 {
    return 1  // setiap iPhone dan iPad ada
}

@_cdecl("mc_microphone_permission")
public func mcMicrophonePermission() -> Int32 {
    switch permission() {
    case .granted: return Int32(MC_MICROPHONE_ALLOWED)
    case .denied: return Int32(MC_MICROPHONE_DENIED)
    default: return Int32(MC_MICROPHONE_NOT_ASKED)
    }
}

@_cdecl("mc_microphone_ask")
public func mcMicrophoneAsk() {
    mcMicrophoneAllowed { _ in }
}

/// Soalan iOS kalau pemain belum ditanya (sekali sahaja; lepas tu hanya dalam Settings), kemudian jawapannya, mana-mana thread.
func mcMicrophoneAllowed(_ then: @escaping (Bool) -> Void) {
    guard permission() == .undetermined else { return then(permission() == .granted) }
    let answered: (Bool) -> Void = {
        mcLog("[MC-IOS] microphone: the player \($0 ? "allowed" : "refused") it")
        then($0)
    }
    DispatchQueue.main.async {
        if #available(iOS 17.0, *) {
            AVAudioApplication.requestRecordPermission(completionHandler: answered)
        } else {
            AVAudioSession.sharedInstance().requestRecordPermission(answered)
        }
    }
}

// MARK: - Merakam

private func failed(_ step: String, _ status: OSStatus) -> Int32 {
    mcLog("[MC-IOS] microphone: \(step) failed (\(status))")
    closeDevice()
    return 0
}

private func choosePort(_ session: AVAudioSession) {
    let wanted = mcMicrophoneChosen
    guard !wanted.isEmpty || session.preferredInput != nil else { return }
    let port = session.availableInputs?.first { $0.portName == wanted }
    if port == nil, !wanted.isEmpty {
        mcLog("[MC-IOS] microphone: \"\(wanted)\" is not connected, using the default one")
    }
    do {
        try session.setPreferredInput(port)  // nil = iOS pilih sendiri
    } catch {
        mcLog("[MC-IOS] microphone: \"\(wanted)\" cannot be used: \(error.localizedDescription)")
    }
}

@_cdecl("mc_microphone_device_open")
public func mcMicrophoneDeviceOpen() -> Int32 {
    sessionLock.lock()
    defer { sessionLock.unlock() }
    let session = AVAudioSession.sharedInstance()
    do {
        try recordingSession(session)
        try session.setActive(true)
        choosePort(session)
    } catch {
        mcLog("[MC-IOS] microphone: the audio session refused to record: \(error.localizedDescription)")
        mcAudioPlaybackSession()
        return 0
    }

    var format = voiceFormat
    var status = AudioQueueNewInput(&format, received, nil, nil, nil, 0, &queue)
    guard status == noErr, let q = queue else { return failed("AudioQueueNewInput", status) }
    for _ in 0..<bufferCount {
        var buffer: AudioQueueBufferRef?
        status = AudioQueueAllocateBuffer(q, samplesPerBuffer * 2, &buffer)
        guard status == noErr, let b = buffer else { return failed("AudioQueueAllocateBuffer", status) }
        status = AudioQueueEnqueueBuffer(q, b, 0, nil)
        guard status == noErr else { return failed("AudioQueueEnqueueBuffer", status) }
    }
    status = AudioQueueStart(q, nil)
    guard status == noErr else { return failed("AudioQueueStart", status) }

    let inputs = session.currentRoute.inputs.map { "\($0.portType.rawValue) (\($0.portName))" }
    mcLog("[MC-IOS] microphone: open, input \(inputs.isEmpty ? "none" : inputs.joined(separator: ", ")), "
          + "\(Int(session.sampleRate)) Hz, output \(mcAudioOutput(session))")
    return 1
}

private func closeDevice() {
    if let q = queue {
        AudioQueueStop(q, true)
        AudioQueueDispose(q, true)
        queue = nil
    }
    mcAudioPlaybackSession()
}

@_cdecl("mc_microphone_device_close")
public func mcMicrophoneDeviceClose() {
    sessionLock.lock()
    defer { sessionLock.unlock() }
    closeDevice()
}

// MARK: - Memainkan rakaman ujian (thread ujian, selepas mikrofon ditutup: sesi sudah balik ke Playback)

@_cdecl("mc_microphone_playback_start")
public func mcMicrophonePlaybackStart(_ samples: UnsafePointer<Int16>, _ count: Int32) -> Int32 {
    var format = voiceFormat, buffer: AudioQueueBufferRef?
    let bytes = UInt32(count) * 2
    var status = AudioQueueNewOutput(&format, { _, _, _ in }, nil, nil, nil, 0, &speaker)
    if status == noErr, let q = speaker { status = AudioQueueAllocateBuffer(q, bytes, &buffer) }
    if status == noErr, let q = speaker, let b = buffer {
        memcpy(b.pointee.mAudioData, samples, Int(bytes))
        b.pointee.mAudioDataByteSize = bytes
        status = AudioQueueEnqueueBuffer(q, b, 0, nil)
        if status == noErr { status = AudioQueueStart(q, nil) }
    }
    speakerSamples = count
    if status == noErr { return 1 }
    mcLog("[MC-IOS] launcher: the recording cannot be played (\(status))")
    mcMicrophonePlaybackStop()
    return 0
}

@_cdecl("mc_microphone_playback_position")
public func mcMicrophonePlaybackPosition() -> Int32 {
    var time = AudioTimeStamp()
    guard let q = speaker, AudioQueueGetCurrentTime(q, nil, &time, nil) == noErr else { return 0 }
    return Int32(max(0, min(time.mSampleTime, Double(speakerSamples))))
}

@_cdecl("mc_microphone_playback_stop")
public func mcMicrophonePlaybackStop() {
    if let q = speaker { AudioQueueDispose(q, true) }
    speaker = nil
}
