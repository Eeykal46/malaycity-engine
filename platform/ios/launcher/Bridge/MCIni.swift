//
//  MCIni.swift
//  MalayCity
//
//  Pembaca/penulis INI minimum - cukup untuk SAMP/settings.ini yang
//  dibaca libsamp (settings.cpp).
//
//  SENGAJA bukan parser INI penuh: tiada escape, tiada nilai berbilang
//  baris, tiada interpolasi. Ini padanan tingkah laku ini4j dengan
//  config.setEscape(false) + config.setStrictOperator(true) yang dipakai
//  McSettings.java:40-41 - nama watak ditulis APA ADANYA, dan pasangan
//  ditulis `kunci=nilai` tanpa ruang.
//

import Foundation

struct MCIni {

    private struct Item {
        var key: String
        var value: String
    }

    private struct Section {
        var name: String
        var items: [Item]
    }

    private var sections: [Section] = []

    static func parse(_ text: String) -> MCIni {
        var ini = MCIni()
        for raw in text.components(separatedBy: .newlines) {
            let line = raw.trimmingCharacters(in: .whitespaces)
            if line.isEmpty { continue }
            if line.hasPrefix(";") || line.hasPrefix("#") { continue }

            if line.hasPrefix("[") && line.hasSuffix("]") {
                let name = String(line.dropFirst().dropLast())
                    .trimmingCharacters(in: .whitespaces)
                ini.sections.append(Section(name: name, items: []))
                continue
            }

            // Hanya '=' pertama mengasingkan kunci/nilai - nilai boleh
            // mengandungi '=' (cth kata laluan atau URL).
            guard let eq = line.firstIndex(of: "=") else { continue }
            let key = String(line[line.startIndex..<eq])
                .trimmingCharacters(in: .whitespaces)
            let value = String(line[line.index(after: eq)...])
                .trimmingCharacters(in: .whitespaces)
            if ini.sections.isEmpty {
                ini.sections.append(Section(name: "", items: []))
            }
            ini.sections[ini.sections.count - 1].items.append(Item(key: key, value: value))
        }
        return ini
    }

    func get(_ section: String, _ key: String) -> String? {
        for s in sections where s.name == section {
            for i in s.items where i.key == key { return i.value }
        }
        return nil
    }

    mutating func put(_ section: String, _ key: String, _ value: String) {
        if let si = sections.firstIndex(where: { $0.name == section }) {
            if let ii = sections[si].items.firstIndex(where: { $0.key == key }) {
                sections[si].items[ii].value = value
            } else {
                sections[si].items.append(Item(key: key, value: value))
            }
            return
        }
        sections.append(Section(name: section, items: [Item(key: key, value: value)]))
    }

    mutating func remove(_ section: String, _ key: String) {
        guard let si = sections.firstIndex(where: { $0.name == section }) else { return }
        sections[si].items.removeAll { $0.key == key }
    }

    /// Tulis semula keseluruhan fail. Susunan seksyen/kunci dikekalkan
    /// supaya fail buatan pemain tidak disusun semula secara mengejut.
    func serialized() -> String {
        var out = ""
        for s in sections {
            if !s.name.isEmpty { out += "[" + s.name + "]\n" }
            for i in s.items { out += i.key + "=" + i.value + "\n" }
            out += "\n"
        }
        return out
    }
}
