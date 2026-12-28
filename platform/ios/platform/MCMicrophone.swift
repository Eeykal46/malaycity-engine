// Swift, platform/ios/platform/MCMicrophone.swift, iOS arm64.
// Mikrofon iPhone untuk voice chat (mc_microphone.h): AudioQueue 48000 Hz mono 16-bit, 20 ms setiap penimbal. Dipanggil dari thread
// mikrofon (platform/shared/microphone/mc_microphone.cpp), bukan thread game atau thread utama.
//
// Kenapa bukan SDL macam Android: SDL matikan sesi audio dulu (bunyi game terputus) dan benarkan fon kepala Bluetooth jadi mikrofon,
// yang tukar bunyi game ke kualiti panggilan telefon. Di sini kategori ditukar terus semasa bunyi game jalan, keluaran kekal di tempat
// yang sama (speaker atau fon kepala stereo), dan suara diambil dari mikrofon iPhone (atau mikrofon fon kepala berwayar).
import AVFoundation
import AudioToolbox

private let sampleRate = 48000.0
private let samplesPerBuffer: UInt32 = 960
private let bufferCount = 6

// disentuh thread mikrofon sahaja
private var queue: AudioQueueRef?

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
    guard permission() == .undetermined else { return }  // iOS tanya sekali sahaja; lepas tu hanya dalam Settings
    let answered: (Bool) -> Void = { mcLog("[MC-IOS] microphone: the player \($0 ? "allowed" : "refused") it") }
    DispatchQueue.main.async {
        if #available(iOS 17.0, *) {
            AVAudioApplication.requestRecordPermission(completionHandler: answered)
        } else {
            AVAudioSession.sharedInstance().requestRecordPermission(answered)
        }
    }
}

private func failed(_ step: String, _ status: OSStatus) -> Int32 {
    mcLog("[MC-IOS] microphone: \(step) failed (\(status))")
    mcMicrophoneDeviceClose()
    return 0
}

@_cdecl("mc_microphone_device_open")
public func mcMicrophoneDeviceOpen() -> Int32 {
    let session = AVAudioSession.sharedInstance()
    do {
        try session.setCategory(.playAndRecord, mode: .default,
                                options: [.mixWithOthers, .defaultToSpeaker, .allowBluetoothA2DP, .allowAirPlay])
        try session.setActive(true)
    } catch {
        mcLog("[MC-IOS] microphone: the audio session refused to record: \(error.localizedDescription)")
        mcAudioPlaybackSession()
        return 0
    }

    var format = AudioStreamBasicDescription(
        mSampleRate: sampleRate, mFormatID: kAudioFormatLinearPCM,
        mFormatFlags: kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
        mBytesPerPacket: 2, mFramesPerPacket: 1, mBytesPerFrame: 2, mChannelsPerFrame: 1, mBitsPerChannel: 16, mReserved: 0)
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

@_cdecl("mc_microphone_device_close")
public func mcMicrophoneDeviceClose() {
    if let q = queue {
        AudioQueueStop(q, true)
        AudioQueueDispose(q, true)
        queue = nil
    }
    mcAudioPlaybackSession()
}
