// Swift, tools/ios_microphone_check/log.swift: mcLog app (platform/ios/launcher/MCLauncher.swift) tanpa launcher, dan apa yang launcher Swift
// panggil sendiri (senarai dan pilihan mikrofon) untuk app.m.
import Foundation

func mcLog(_ text: String) {
    mc_log_text(text)
}

@_cdecl("check_names")
public func checkNames(_ out: UnsafeMutablePointer<CChar>, _ size: Int32) {
    strlcpy(out, mcMicrophoneNames().joined(separator: ", "), Int(size))
}

@_cdecl("check_choose")
public func checkChoose(_ name: UnsafePointer<CChar>) {
    mcMicrophoneChosen = String(cString: name).components(separatedBy: ", ")[0]
}
