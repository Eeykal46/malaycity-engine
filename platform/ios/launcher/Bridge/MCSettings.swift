//
//  MCSettings.swift
//  MalayCity
//
//  Tetapan launcher <-> SAMP/settings.ini. Padanan McSettings.java.
//  Nama kunci & nilai lalai SAMA dengan settings.cpp (libsamp) - kalau
//  salah, enjin membaca nilai yang salah TANPA ralat, jadi jadual ini
//  mesti kekal sama dengan Java.
//

import Foundation

final class MCSettings {

    /// kunciJS, seksyen, kunciIni, jenis ("i"=int, "b"=bool), lalai.
    /// Susunannya SAMA dengan McSettings.MAP - satu baris satu tetapan.
    private static let map: [(js: String, section: String, key: String, type: Character, def: String)] = [
        ("fpsLimit",        "gui",    "FPSLimit",        "i", "60"),
        ("fpsCounter",      "gui",    "fps",             "b", "false"),
        ("cutout",          "gui",    "cutout",          "b", "false"),
        ("radarRect",       "gui",    "radarrect",       "b", "false"),
        ("chatLines",       "gui",    "ChatMaxMessages", "i", "6"),
        ("androidKeyboard", "gui",    "androidkeyboard", "b", "false"),
        ("autoAim",         "client", "autoaim",         "b", "false"),
        ("firstPerson",     "gui",    "firstperson",     "b", "true"),
        ("hpText",          "gui",    "hparmourtext",    "b", "false"),
        ("voice",           "gui",    "VoiceChatEnable", "b", "true"),
    ]

    private let file: URL
    private let lock = NSLock()

    init(dataRoot: URL) {
        file = dataRoot.appendingPathComponent("SAMP/settings.ini")
    }

    var path: String { file.path }

    // MARK: - Fail

    private func openLocked() -> MCIni {
        let fm = FileManager.default
        let dir = file.deletingLastPathComponent()
        if !fm.fileExists(atPath: dir.path) {
            try? fm.createDirectory(at: dir, withIntermediateDirectories: true)
        }
        guard let data = try? Data(contentsOf: file),
              let text = String(data: data, encoding: .utf8) else {
            return MCIni()
        }
        return MCIni.parse(text)
    }

    private func storeLocked(_ ini: MCIni) throws {
        let text = ini.serialized()
        try Data(text.utf8).write(to: file, options: .atomic)
    }

    // MARK: - Nilai

    private static func parseBool(_ v: String?, _ d: Bool) -> Bool {
        guard let raw = v else { return d }
        switch raw.trimmingCharacters(in: .whitespaces).lowercased() {
        case "1", "true", "yes", "on":  return true
        case "0", "false", "no", "off": return false
        default:                        return d
        }
    }

    /// Semua tetapan sebagai kamus JSON. Kunci yang hilang/rosak dapat
    /// nilai lalai, TIDAK meletupkan pemanggil.
    func readAll() -> [String: Any] {
        lock.lock(); defer { lock.unlock() }
        let ini = openLocked()
        var out: [String: Any] = [:]
        for m in Self.map {
            let raw = ini.get(m.section, m.key)
            if m.type == "b" {
                out[m.js] = Self.parseBool(raw, m.def == "true")
            } else {
                if let raw, let n = Int(raw.trimmingCharacters(in: .whitespaces)) {
                    out[m.js] = n
                } else {
                    out[m.js] = Int(m.def) ?? 0
                }
            }
        }
        return out
    }

    /// @return true jika kunci dikenali & disimpan.
    @discardableResult
    func set(_ key: String, _ value: String) -> Bool {
        guard let m = Self.map.first(where: { $0.js == key }) else { return false }
        let v: String
        if m.type == "b" {
            v = Self.parseBool(value, false) ? "true" : "false"
        } else {
            guard let n = Int(value.trimmingCharacters(in: .whitespaces)) else { return false }
            v = String(n)
        }
        lock.lock(); defer { lock.unlock() }
        var ini = openLocked()
        ini.put(m.section, m.key, v)
        do { try storeLocked(ini); return true } catch { return false }
    }

    func getNick() -> String {
        lock.lock(); defer { lock.unlock() }
        return openLocked().get("client", "name") ?? ""
    }

    /// Ditulis sejurus sebelum game dimulakan. HANYA nama.
    /// IP/port/kata laluan TIDAK disimpan di sini (fail ini boleh dibaca
    /// pemain) - ia datang dari manifest dan dihantar ke enjin dalam
    /// memori. Kunci lama dari versi sebelum ini dipadam.
    func writeClient(nick: String) throws {
        lock.lock(); defer { lock.unlock() }
        var ini = openLocked()
        ini.put("client", "name", nick)
        ini.remove("client", "host")
        ini.remove("client", "port")
        ini.remove("client", "password")
        try storeLocked(ini)
    }
}
