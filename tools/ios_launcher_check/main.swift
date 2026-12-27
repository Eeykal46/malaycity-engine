// Swift, tools/ios_launcher_check/main.swift, macOS (mesin build CI, tools/ios_launcher_check/run.sh).
// Peraturan fail launcher iOS (MCManifest.swift + MCDownloader.swift sebenar) dengan hosting palsu: apa yang iPhone minta, apa yang tak
// pernah diminta, dan apa yang dibuang dari telefon yang dah ada data lama. Padanan tools/android_check/LauncherTest.java. Tiada
// rangkaian sebenar: setiap permintaan URLSession.shared dijawab di sini. Keluar 1 kalau ada yang gagal.
import CryptoKit
import Foundation

var logLines: [String] = []
func mcLog(_ text: String) { logLines.append(text) }

var failed = 0, total = 0
func check(_ ok: Bool, _ what: String) {
    total += 1
    if !ok {
        failed += 1
        print("FAIL \(what)")
    }
}

final class FakeHosting: URLProtocol {
    static var manifest: [String: Any]?  // nil = tiada internet
    override class func canInit(with request: URLRequest) -> Bool { true }
    override class func canonicalRequest(for request: URLRequest) -> URLRequest { request }
    override func startLoading() {
        guard let m = Self.manifest, let data = try? JSONSerialization.data(withJSONObject: m),
              let r = HTTPURLResponse(url: request.url!, statusCode: 200, httpVersion: "HTTP/1.1", headerFields: nil) else {
            client?.urlProtocol(self, didFailWithError: URLError(.notConnectedToInternet))
            return
        }
        client?.urlProtocol(self, didReceive: r, cacheStoragePolicy: .notAllowed)
        client?.urlProtocol(self, didLoad: data)
        client?.urlProtocolDidFinishLoading(self)
    }
    override func stopLoading() {}
}
URLProtocol.registerClass(FakeHosting.self)

let work = FileManager.default.temporaryDirectory.appendingPathComponent("mc-launcher-\(UUID().uuidString)")
let data = work.appendingPathComponent("data"), priv = work.appendingPathComponent("private")
for folder in [data, priv] { try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true) }

func put(_ path: String, _ text: String) throws {
    let url = data.appendingPathComponent(path)
    try FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true)
    try Data(text.utf8).write(to: url)
}
func has(_ path: String) -> Bool { FileManager.default.fileExists(atPath: data.appendingPathComponent(path).path) }
func md5(_ text: String) -> String { Insecure.MD5.hash(data: Data(text.utf8)).map { String(format: "%02x", $0) }.joined() }

let wanted = ["texdb/gta3/gta3.pvr.dat", "texdb/gta3/gta3.txt", "texdb/menu/menu.pvr.dat", "texdb/player/player.pvr.dat", "samp/SAMP.ide", "Text/american.gxt"]
let otherTypes = ["texdb/gta3/gta3.dxt.dat", "texdb/gta3/gta3.etc.toc", "texdb/samp/SAMP.ETC.DAT"]
let never = ["texdb/samp/samp.unc.dat", "texdb/txd/txd.360.toc", "texdb/menu/menu.dxt.dat", "texdb/playerhi/playerhi.pvr.dat"]
func list(_ paths: [String]) -> [String: Any] {
    ["files": paths.map { p -> [String: Any] in
        var f: [String: Any] = ["path": p, "size": p.utf8.count, "md5": md5(p)]
        if let kind = ["dxt", "etc", "pvr"].first(where: { p.lowercased().contains(".\($0).") }) { f["gpu"] = kind }
        return f
    }, "devDevices": ["AB:CD:12:34:56:78"], "server": ["name": "MALAYCITY", "host": "10.1.2.3", "port": 7777, "password": "secret"]]
}

// 1. pasang baru: hanya set PVR dan fail biasa
FakeHosting.manifest = list(wanted + otherTypes + never)
var d = MCDownloader(dataRoot: data, privateDir: priv, gpuType: MCConfig.gpuType)
var r = d.check(versionCode: 1)
check(MCConfig.gpuType == "pvr" && !MCConfig.allGPUTextures, "iPhone GPUs read PVR")
check(r["status"] as? String == "need" && r["count"] as? Int == wanted.count, "a new install asks for \(wanted.count) files: \(r)")
check(d.entries.map { $0.path }.sorted() == wanted.sorted(), "only what the iPhone needs: \(d.entries.map { $0.path })")

// 2. telefon yang dah ada semua: yang tak diperlukan dibuang, yang lain kekal
for p in wanted + otherTypes + never { try put(p, p) }
let mine = ["Adjustable.cfg", "texdb/mine.dxt.png", "SAMP/settings.ini", "audio/old.osw", "texdb/old/old.pvr.dat"]
for p in mine { try put(p, "mine") }
try put("texdb/gta3/gta3.dxt.dat.mcpart", "half")
try put("texdb/old/old.dxt.dat", "old")
var index: [String: String] = [:]
for p in wanted + otherTypes + never { index[p] = md5(p) + ":" + String(p.utf8.count) }
for p in ["texdb/old/old.dxt.dat", "texdb/old/old.pvr.dat", "audio/old.osw"] { index[p] = "x:1" }
try JSONSerialization.data(withJSONObject: index).write(to: priv.appendingPathComponent(MCConfig.indexFile))

d = MCDownloader(dataRoot: data, privateDir: priv, gpuType: MCConfig.gpuType)
d.setDev(id: "abcd12345678", wanted: true)
r = d.check(versionCode: 1)
check(r["dev"] as? Bool == true && otherTypes.allSatisfy(has) && never.allSatisfy(has), "developer mode removes nothing")
d.setDev(id: "", wanted: false)
let saved = FakeHosting.manifest
FakeHosting.manifest = nil
r = d.check(versionCode: 1)
check(r["status"] as? String == "offline" && r["canPlay"] as? Bool == true && never.allSatisfy(has), "offline: the game can start, nothing is removed: \(r)")
FakeHosting.manifest = saved
r = d.check(versionCode: 1)
check(r["status"] as? String == "ok", "nothing to download: \(r)")
check(!(otherTypes + never + ["texdb/gta3/gta3.dxt.dat.mcpart", "texdb/old/old.dxt.dat"]).contains(where: has), "textures the iPhone does not use are removed")
check((wanted + mine).allSatisfy(has), "everything else stays, also files the hosting no longer has")
check(logLines.contains { $0.contains("removed 9 texture files") }, "the log tells what was removed: \(logLines.suffix(3))")
let after = (try? JSONSerialization.jsonObject(with: Data(contentsOf: priv.appendingPathComponent(MCConfig.indexFile)))) as? [String: String] ?? [:]
check(Set(after.keys) == Set(wanted + ["texdb/old/old.pvr.dat", "audio/old.osw"]), "the list of verified files follows: \(after.keys.sorted())")
d = MCDownloader(dataRoot: data, privateDir: priv, gpuType: MCConfig.gpuType)
check(d.check(versionCode: 1)["status"] as? String == "ok", "the next start is clean too")
check(!logLines.contains { $0.contains("10.1.2.3") || $0.contains("secret") }, "no server address or password in the log")

try? FileManager.default.removeItem(at: work)
print("\(total) checks, \(failed) failed")
exit(failed == 0 ? 0 : 1)
