//
//  MCManifest.swift
//  MalayCity
//
//  Model + penghurai manifest.json (padanan bahagian manifest dalam
//  McDownloader.java). Manifest ialah SATU-SATUNYA sumber server, berita,
//  link, senarai fail dan versi app - jadi ia boleh diubah tanpa build
//  baru, sama seperti Android.
//

import Foundation

struct MCFileEntry {
    let path: String
    let size: Int64
    let md5: String
    let keep: Bool
    let gpu: String
    let url: URL

    /// Kunci indeks: "md5:size" (McDownloader.java:179).
    var indexKey: String { md5 + ":" + String(size) }
}

struct MCServer {
    let name: String
    let host: String
    let port: Int
    let password: String
    let version: String
}

struct MCAppInfo {
    let minVersionCode: Int
    let latestVersionCode: Int
    let apkUrl: String
}

struct MCManifest {
    let server: MCServer?
    let app: MCAppInfo?
    let news: [[String: Any]]
    let links: [String: Any]
    let files: [MCFileEntry]
    /// UJI77: ID peranti yang dibenarkan mod pembangun (manifest "devDevices").
    let devDevices: [String]

    // MARK: - Laluan

    /// McDownloader.safePath: tolak laluan yang boleh keluar dari folder
    /// data. Ini penting - manifest datang dari rangkaian, dan ".." di sini
    /// akan menulis ke mana-mana dalam sandbox.
    static func isSafe(path p: String) -> Bool {
        if p.isEmpty || p.hasPrefix("/") || p.contains("\\") || p.contains("\0") { return false }
        for seg in p.split(separator: "/", omittingEmptySubsequences: false) {
            if seg.isEmpty || seg == "." || seg == ".." { return false }
        }
        return !p.hasSuffix(MCConfig.partExt) && !p.hasPrefix(".mc_")
    }

    /// Setiap segmen di-encode, '/' dikekalkan (McDownloader.encodePath).
    static func encodePath(_ p: String) -> String {
        return p.split(separator: "/", omittingEmptySubsequences: false)
            .map { seg -> String in
                let allowed = CharacterSet(charactersIn:
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~")
                return String(seg).addingPercentEncoding(withAllowedCharacters: allowed) ?? String(seg)
            }
            .joined(separator: "/")
    }

    private static func gpuOf(path: String, declared: String) -> String {
        if !declared.isEmpty { return declared.lowercased() }
        let l = path.lowercased()
        if l.contains(".dxt.") { return "dxt" }
        if l.contains(".etc.") { return "etc" }
        if l.contains(".pvr.") { return "pvr" }
        return ""
    }

    // MARK: - Hurai

    /// @param gpuType "" = jangan tapis (semua varian), sama seperti Java
    ///        bila GPU tidak diketahui.
    static func parse(_ text: String, gpuType: String, manifestURL: URL = MCConfig.manifestURL) throws -> MCManifest {
        guard let data = text.data(using: .utf8),
              let root = try JSONSerialization.jsonObject(with: data) as? [String: Any] else {
            throw MCError("Manifest is not a JSON object")
        }

        var server: MCServer?
        if let s = root["server"] as? [String: Any] {
            server = MCServer(
                name: s["name"] as? String ?? "MALAYCITY",
                host: s["host"] as? String ?? "",
                port: (s["port"] as? NSNumber)?.intValue ?? 7777,
                password: s["password"] as? String ?? "",
                version: s["version"] as? String ?? ""
            )
        }

        var app: MCAppInfo?
        if let a = root["app"] as? [String: Any] {
            app = MCAppInfo(
                minVersionCode: (a["minVersionCode"] as? NSNumber)?.intValue ?? 0,
                latestVersionCode: (a["latestVersionCode"] as? NSNumber)?.intValue ?? 0,
                apkUrl: a["apkUrl"] as? String ?? ""
            )
        }

        let news = root["news"] as? [[String: Any]] ?? []
        let links = root["links"] as? [String: Any] ?? [:]

        // baseUrl relatif kepada URL manifest (McDownloader.java:130).
        let baseStr = root["baseUrl"] as? String ?? "files/"
        let base = URL(string: baseStr, relativeTo: manifestURL)?.absoluteURL
            ?? manifestURL

        guard let rawFiles = root["files"] as? [[String: Any]] else {
            throw MCError("Manifest has no 'files' list")
        }

        var entries: [MCFileEntry] = []
        entries.reserveCapacity(rawFiles.count)
        for f in rawFiles {
            guard let path = f["path"] as? String else { continue }
            if !isSafe(path: path) { continue }
            // JSONSerialization memberi NSNumber; `as? Int64` pada NSNumber
            // bergantung pada jambatan, jadi ambil melalui NSNumber terus.
            guard let sizeNum = f["size"] as? NSNumber else { continue }
            let size = sizeNum.int64Value
            let md5 = (f["md5"] as? String ?? "").lowercased()
            let keep = f["keep"] as? Bool ?? false
            let gpu = gpuOf(path: path, declared: f["gpu"] as? String ?? "")
            // Tapis ikut GPU hanya bila kedua-dua diketahui.
            if !gpu.isEmpty && !gpuType.isEmpty && gpu != gpuType { continue }
            let enc = encodePath(path)
            guard let url = URL(string: enc, relativeTo: base)?.absoluteURL else { continue }
            entries.append(MCFileEntry(path: path, size: size, md5: md5,
                                       keep: keep, gpu: gpu, url: url))
        }

        let devDevices = (root["devDevices"] as? [Any] ?? []).map { String(describing: $0) }

        return MCManifest(server: server, app: app, news: news, links: links, files: entries,
                          devDevices: devDevices)
    }
}
