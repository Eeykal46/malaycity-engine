//
//  MCDownloader.swift
//  MalayCity
//
//  Enjin fail game. Padanan McDownloader.java - tingkah laku SAMA:
//
//   - manifest.json = senarai fail {path,size,md5,gpu?,keep?} + server
//   - fail yang sudah disahkan dicatat dalam .mc_index.json (path -> md5:size)
//     supaya semakan seterusnya tidak perlu hash semula
//   - muat turun bersambung (HTTP Range) ke fail .mcpart, disahkan saiz +
//     MD5, baru ditukar nama
//   - keep=true (cth settings.ini pemain) = cukup wujud, jangan timpa
//
//  Perbezaan yang disengajakan dari Android:
//   - URLSession (bukan HttpURLConnection). Ia mengendalikan ATS automatik.
//   - tekstur PVR sahaja (MCConfig.gpuType): enjin iOS sentiasa PVR.
//
//  malaycity-engine (8 Dis 2026), disamakan dengan McDownloader.java terkini:
//   - manifest.php dulu, manifest.json kalau gagal (19 Nov)
//   - mod pembangun (UJI77): suis + ID peranti dalam manifest "devDevices"
//     -> hanya fail yang TIADA dimuat turun, fail diubah dikekalkan
//   - indeks dalam folder PERIBADI (UJI71), indeks lama di folder data
//     dibaca sekali dan dipadam
//  Belum: fail dikunci (lock, UJI70) + buang fail tambahan (UJI71).
//

import Foundation

protocol MCDownloaderListener: AnyObject {
    func onEvent(_ event: String, _ data: [String: Any])
    /// Muat turun bermula / berhenti. LauncherViewController guna ini untuk
    /// mematikan auto-lock: iOS menggantung app yang dikunci, dan muat
    /// turun 1.32 GB mengambil masa lebih lama daripada skrin tamat masa.
    func onBusy(_ busy: Bool)
}

final class MCDownloader {

    private let root: URL            // folder data game
    private let privDir: URL         // folder peribadi (cache manifest)
    private let gpuType: String
    /// Ditulis oleh LauncherViewController selepas bridge dicipta.
    weak var listener: MCDownloaderListener?

    private var index: [String: String] = [:]
    private let indexLock = NSLock()

    // UJI77 mod pembangun: aktif HANYA bila suis hidup DAN ID peranti ada
    // dalam manifest "devDevices".
    private let devLock = NSLock()
    private var devId = ""
    private var devWanted = false
    private var devActiveFlag = false

    private(set) var manifest: MCManifest?
    private(set) var entries: [MCFileEntry] = []

    private let runningLock = NSLock()
    private var running = false
    private var cancelled = false
    private let cancelLock = NSLock()

    /// Benar semasa muat turun berjalan. LauncherViewController mendengar
    /// ini (MCBridge.onBusy) untuk mematikan auto-lock.
    private let busyLock = NSLock()
    private var _busy = false

    init(dataRoot: URL, privateDir: URL, gpuType: String) {
        self.root = dataRoot
        self.privDir = privateDir
        self.gpuType = gpuType
        // Cache lama mungkin diletak dalam folder data oleh versi Android
        // (McDownloader.java:70). Buang supaya tiada salinan IP/port di
        // folder yang boleh dibaca pemain.
        try? FileManager.default.removeItem(at: dataRoot.appendingPathComponent(MCConfig.manifestCache))
        loadIndex()
    }

    var dataRoot: URL { root }

    func cancel() {
        cancelLock.lock(); cancelled = true; cancelLock.unlock()
    }

    private var isCancelled: Bool {
        cancelLock.lock(); defer { cancelLock.unlock() }
        return cancelled
    }

    // ==================================================================
    //  Indeks fail disahkan
    // ==================================================================

    private func loadIndex() {
        // UJI71: indeks dalam folder PERIBADI (pemain tak boleh ubah indeks
        // supaya fail yang diedit tak disemak). Indeks lama di folder data
        // (versi iOS sebelum ni) dibaca SEKALI, kemudian dipadam.
        let f = privDir.appendingPathComponent(MCConfig.indexFile)
        let old = root.appendingPathComponent(MCConfig.indexFile)
        let src = FileManager.default.fileExists(atPath: f.path) ? f : old
        guard let data = try? Data(contentsOf: src),
              let obj = try? JSONSerialization.jsonObject(with: data) as? [String: String] else {
            return   // tiada/rosak = indeks kosong, dibina semula ketika muat turun
        }
        indexLock.lock(); index = obj; indexLock.unlock()
        if src == old {
            saveIndex()
            try? FileManager.default.removeItem(at: old)
        }
    }

    private func saveIndex() {
        indexLock.lock()
        let snapshot = index
        indexLock.unlock()

        guard let data = try? JSONSerialization.data(withJSONObject: snapshot) else { return }
        // Tulis ke .tmp lalu tukar nama: proses terbunuh di tengah tidak
        // boleh meninggalkan indeks separuh, yang akan menyebabkan fail
        // disahkan sebagai baik sedangkan ia rosak.
        let tmp = privDir.appendingPathComponent(MCConfig.indexFile + ".tmp")
        do {
            try data.write(to: tmp)
            let f = privDir.appendingPathComponent(MCConfig.indexFile)
            if FileManager.default.fileExists(atPath: f.path) {
                try? FileManager.default.removeItem(at: f)
            }
            try FileManager.default.moveItem(at: tmp, to: f)
        } catch {
            mcLog("[MC-IOS] simpan indeks gagal: \(error)")
        }
    }

    private func fileURL(_ e: MCFileEntry) -> URL {
        return root.appendingPathComponent(e.path)
    }

    /// keep=true: cukup wujud (fail tetapan pemain, jangan sentuh).
    /// Selain itu saiz MESTI padan DAN tercatat dalam indeks.
    private func isOk(_ e: MCFileEntry) -> Bool {
        let f = fileURL(e)
        guard let attrs = try? FileManager.default.attributesOfItem(atPath: f.path),
              let type = attrs[.type] as? FileAttributeType, type == .typeRegular else {
            return false
        }
        if e.keep { return true }
        let size = (attrs[.size] as? NSNumber)?.int64Value ?? -1
        if size != e.size { return false }
        indexLock.lock(); defer { indexLock.unlock() }
        return index[e.path] == e.indexKey
    }

    private func missing(_ list: [MCFileEntry]) -> [MCFileEntry] {
        if isDevActive {
            // UJI77: mod pembangun - hanya fail yang TIADA (fail diubah dikekalkan)
            return list.filter { !FileManager.default.fileExists(atPath: fileURL($0).path) }
        }
        return list.filter { !isOk($0) }
    }

    // ==================================================================
    //  Mod pembangun (UJI77)
    // ==================================================================

    func setDev(id: String, wanted: Bool) {
        devLock.lock(); devId = id; devWanted = wanted; devLock.unlock()
    }

    var isDevActive: Bool {
        devLock.lock(); defer { devLock.unlock() }
        return devActiveFlag
    }

    /// Huruf kecil, hex sahaja (McDownloader.normId).
    static func normId(_ s: String) -> String {
        return String(s.lowercased().filter { ("0"..."9").contains($0) || ("a"..."f").contains($0) })
    }

    /// ID peranti ni tersenarai dalam manifest "devDevices"?
    var devAllowed: Bool {
        devLock.lock(); let id = Self.normId(devId); devLock.unlock()
        guard let m = manifest, id.count >= 8 else { return false }
        return m.devDevices.contains { Self.normId($0) == id }
    }

    private func applyDev() {
        let allowed = devAllowed
        devLock.lock()
        devActiveFlag = devWanted && allowed
        let on = devActiveFlag
        devLock.unlock()
        if on { mcLog("[MC-IOS] MOD PEMBANGUN AKTIF - fail tempatan tidak dipulihkan") }
    }

    private static func sum(_ l: [MCFileEntry]) -> Int64 {
        return l.reduce(0) { $0 + $1.size }
    }

    // ==================================================================
    //  Rangkaian
    // ==================================================================

    /// Muat turun URL ke memori, segerak. Dipanggil hanya pada thread latar
    /// (dari semakan/muat turun), jadi menunggu semaphore di sini tidak
    /// menyekat UI. `internal` (bukan private) kerana RangeFetch memakainya.
    static func fetchDataSync(_ req: URLRequest) throws -> (Data, HTTPURLResponse) {
        let sem = DispatchSemaphore(value: 0)
        var result: Result<(Data, HTTPURLResponse), Error> =
            .failure(MCError("tiada jawapan"))
        let task = URLSession.shared.dataTask(with: req) { data, resp, err in
            defer { sem.signal() }
            if let err { result = .failure(err); return }
            guard let http = resp as? HTTPURLResponse else {
                result = .failure(MCError("Bukan respons HTTP")); return
            }
            result = .success((data ?? Data(), http))
        }
        task.resume()
        sem.wait()
        return try result.get()
    }

    private static func fetchText(_ url: URL) throws -> String {
        var req = URLRequest(url: url)
        req.timeoutInterval = MCConfig.readTimeout
        req.cachePolicy = .reloadIgnoringLocalCacheData
        req.setValue("no-cache", forHTTPHeaderField: "Cache-Control")

        let (data, http) = try fetchDataSync(req)
        guard http.statusCode == 200 else {
            throw MCError("HTTP \(http.statusCode)")
        }
        guard let text = String(data: data, encoding: .utf8) else {
            throw MCError("Respons bukan teks UTF-8")
        }
        return text
    }

    // ==================================================================
    //  launcher.json (UJI85): kandungan launcher, bukan data muat turun
    // ==================================================================

    /// Salinan terakhir launcher.json (folder peribadi), atau nil.
    static func readContentCache(privateDir: URL) -> String? {
        guard let d = try? Data(contentsOf: privateDir.appendingPathComponent(MCConfig.contentCache)),
              (try? JSONSerialization.jsonObject(with: d)) is [String: Any] else { return nil }
        return String(data: d, encoding: .utf8)
    }

    /// Muat launcher.json dari hosting + simpan salinan. nil = gagal (tiada
    /// internet / bukan JSON objek). McDownloader.fetchContent.
    static func fetchContent(privateDir: URL) -> String? {
        var req = URLRequest(url: MCConfig.contentURL)
        req.timeoutInterval = 10   // fail kecil - jangan buat pemain tunggu lama
        req.cachePolicy = .reloadIgnoringLocalCacheData
        req.setValue("no-cache", forHTTPHeaderField: "Cache-Control")
        do {
            let (data, http) = try fetchDataSync(req)
            guard http.statusCode == 200,
                  (try? JSONSerialization.jsonObject(with: data)) is [String: Any],
                  let text = String(data: data, encoding: .utf8) else {
                mcLog("[MC-IOS] launcher.json: HTTP \(http.statusCode) atau bukan JSON")
                return nil
            }
            try? data.write(to: privateDir.appendingPathComponent(MCConfig.contentCache), options: .atomic)
            return text
        } catch {
            mcLog("[MC-IOS] launcher.json gagal: \(error.localizedDescription)")
            return nil
        }
    }

    private func readFile(_ url: URL) -> String? {
        guard let d = try? Data(contentsOf: url) else { return nil }
        return String(data: d, encoding: .utf8)
    }

    private func writeFile(_ url: URL, _ text: String) {
        try? Data(text.utf8).write(to: url, options: .atomic)
    }

    // ==================================================================
    //  Semakan
    // ==================================================================

    /// Padanan McDownloader.check(). Mesti dipanggil pada thread latar.
    func check(versionCode: Int) -> [String: Any] {
        var r: [String: Any] = [:]
        let cacheURL = privDir.appendingPathComponent(MCConfig.manifestCache)

        // 1. Ambil manifest, atau guna cache terakhir kalau luar talian.
        var text = ""
        var online = true
        var sourceURL = MCConfig.manifestURL
        do {
            // manifest.php dulu, manifest.json kalau gagal / bukan JSON
            // (McDownloader.fetchManifest). Sahkan JSON SEBELUM menulis cache:
            // cache rosak akan menggagalkan setiap pembukaan app selepas ini.
            var firstError: Error?
            var got = false
            for u in [MCConfig.manifestURL, MCConfig.manifestFallback] {
                do {
                    let t = try Self.fetchText(u)
                    _ = try JSONSerialization.jsonObject(with: Data(t.utf8))
                    text = t
                    sourceURL = u
                    got = true
                    break
                } catch {
                    mcLog("[MC-IOS] manifest \(u.lastPathComponent) gagal: \(error.localizedDescription)")
                    if firstError == nil { firstError = error }
                }
            }
            if !got { throw firstError ?? MCError("Manifest tiada") }
            writeFile(cacheURL, text)
        } catch {
            mcLog("[MC-IOS] manifest gagal: \(error.localizedDescription)")
            online = false
            let msg = error.localizedDescription
            r["message"] = msg.contains("HTTP")
                ? "Pelayan kemas kini: \(msg)" : "Tiada sambungan internet"
            guard let cached = readFile(cacheURL) else {
                r["status"] = msg.contains("HTTP") ? "error" : "offline"
                r["canPlay"] = false
                return r
            }
            text = cached
        }

        // 2. Hurai.
        let m: MCManifest
        do {
            m = try MCManifest.parse(text, gpuType: MCConfig.allGPUTextures ? "" : gpuType,
                                     manifestURL: sourceURL)
        } catch {
            r["status"] = "error"
            r["message"] = "Manifest rosak: \(error.localizedDescription)"
            r["canPlay"] = false
            return r
        }
        manifest = m
        entries = m.files
        applyDev()
        r["dev"] = isDevActive

        // 3. Data awam untuk HTML. host/port TIDAK didedahkan
        //    (McDownloader.copyPublic: hanya nama).
        if let s = m.server {
            r["server"] = ["name": s.name]
        }
        if !m.news.isEmpty { r["news"] = m.news }
        if !m.links.isEmpty { r["links"] = m.links }

        // 4. Banding dengan fail sedia ada.
        let need = missing(m.files)
        if !online {
            r["status"] = "offline"
            r["canPlay"] = need.isEmpty
            return r
        }

        if let a = m.app {
            r["apkUrl"] = a.apkUrl
            if a.minVersionCode > versionCode {
                r["status"] = "app_required"
                return r
            }
        }
        if !need.isEmpty {
            r["status"] = "need"
            r["count"] = need.count
            r["bytes"] = Self.sum(need)
            indexLock.lock()
            let hadIndex = !index.isEmpty
            indexLock.unlock()
            // update = ini kemas kini, bukan pemasangan baru (HTML guna
            // untuk tajuk skrin muat turun).
            r["update"] = hadIndex
            return r
        }
        if let a = m.app, a.latestVersionCode > versionCode {
            r["status"] = "app_update"
        } else {
            r["status"] = "ok"
        }
        return r
    }

    // ==================================================================
    //  Muat turun
    // ==================================================================

    /// Padanan McDownloader.download(). Kembali SERTA-MERTA; kerja dibuat
    /// pada thread latar. `onFinish` dipanggil bila selesai (bukan pada
    /// pemanggil asal) - dipakai untuk melepaskan flag "running".
    func download(verifyAll: Bool, onFinish: @escaping () -> Void) {
        runningLock.lock()
        if running {                       // sudah berjalan
            runningLock.unlock()
            return
        }
        running = true
        runningLock.unlock()

        cancelLock.lock(); cancelled = false; cancelLock.unlock()

        DispatchQueue.global(qos: .utility).async { [weak self] in
            guard let self else { onFinish(); return }
            self.setBusy(true)
            if verifyAll {
                self.indexLock.lock(); self.index.removeAll(); self.indexLock.unlock()
                self.saveIndex()
            }
            self.runDownload(verifyAll: verifyAll)
            self.setBusy(false)
            onFinish()
        }
    }

    private func setBusy(_ busy: Bool) {
        busyLock.lock(); _busy = busy; busyLock.unlock()
        listener?.onBusy(busy)
    }

    /// Benar semasa muat turun berjalan. LauncherViewController mendengar
    /// ini (MCBridge.onBusy) untuk mematikan auto-lock.
    var busy: Bool {
        busyLock.lock(); defer { busyLock.unlock() }
        return _busy
    }

    private func emit(_ event: String, _ data: [String: Any]) {
        listener?.onEvent(event, data)
    }

    private func emitErr(_ msg: String, _ detail: String) {
        emit("dlerror", ["message": msg, "detail": detail])
    }

    private func runDownload(verifyAll: Bool) {
        var list = entries
        if list.isEmpty {
            // Belum semak / tiada manifest (McDownloader.java:280).
            let c = check(versionCode: Int.max)
            list = entries
            if list.isEmpty {
                emitErr("Tiada senarai fail",
                        c["message"] as? String ?? "Semak sambungan internet.")
                return
            }
        }

        var need = verifyAll ? list : missing(list)
        if verifyAll {
            need.removeAll {
                $0.keep && FileManager.default.fileExists(atPath: fileURL($0).path)
            }
        }
        let total = Self.sum(need)

        // Ruang storan: kira hanya apa yang belum ada di cakera. Fail yang
        // saiznya sudah betul mungkin cuma perlu disahkan - bukan dimuat
        // turun semula.
        var toFetch: Int64 = 0
        for e in need {
            let fSize = fileSize(fileURL(e))
            if fSize == e.size { continue }
            let have = fileSize(partURL(e))
            toFetch += e.size - (have < e.size ? have : 0)
        }

        try? FileManager.default.createDirectory(at: root, withIntermediateDirectories: true)

        let free = availableBytes()
        if free >= 0 && toFetch + MCConfig.spaceMargin > free {
            emit("nospace", ["need": toFetch + MCConfig.spaceMargin, "free": free])
            return
        }

        runParallel(need: need, total: total)
    }

    /// Kemajuan dikongsi antara thread muat turun dan thread pelapor.
    /// Bukan `private` kerana RangeFetch (fail sama, kelas berasingan)
    /// perlu melaporkan bait yang diterima.
    final class Progress {
        private let lock = NSLock()
        private var done: Int64 = 0
        private var file = ""
        private var phase = "download"
        private var fail: String?

        func bump(_ n: Int64) { lock.lock(); done += n; lock.unlock() }
        func unBump(_ n: Int64) { lock.lock(); done -= n; lock.unlock() }

        func set(_ f: String, _ p: String) {
            lock.lock(); file = f; phase = p; lock.unlock()
        }

        func snapshot() -> (Int64, String, String) {
            lock.lock(); defer { lock.unlock() }
            return (done, file, phase)
        }

        func setFail(_ m: String) {
            lock.lock(); if fail == nil { fail = m }; lock.unlock()
        }

        func getFail() -> String? {
            lock.lock(); defer { lock.unlock() }
            return fail
        }
    }

    private func runParallel(need: [MCFileEntry], total: Int64) {
        let progress = Progress()
        let stop = DispatchSemaphore(value: 0)

        // ---- thread pelapor ----
        let reporter = Thread { [weak self] in
            guard let self else { return }
            var lastT = Date()
            var lastB: Int64 = 0
            var speed: Double = 0
            while stop.wait(timeout: .now() + 0.3) == .timedOut {
                let (b, file, phase) = progress.snapshot()
                let now = Date()
                let dt = now.timeIntervalSince(lastT)
                let inst = dt > 0 ? Double(b - lastB) / dt : 0
                speed = speed == 0 ? inst : speed * 0.8 + inst * 0.2
                lastT = now; lastB = b
                self.emit("progress", [
                    "done": min(b, total), "total": total,
                    "speed": phase == "verify" ? 0 : Int64(max(0, speed)),
                    "file": file, "phase": phase,
                ])
            }
        }
        reporter.start()

        // ---- muat turun selari ----
        let pool = DispatchGroup()
        let sem = DispatchSemaphore(value: MCConfig.parallel)
        let saveLock = NSLock()
        var saveCount = 0

        for e in need {
            sem.wait()
            pool.enter()
            DispatchQueue.global(qos: .utility).async { [weak self] in
                defer { sem.signal(); pool.leave() }
                guard let self else { return }
                if self.isCancelled || progress.getFail() != nil { return }
                do {
                    try self.fetchOne(e, progress: progress)
                    self.indexLock.lock()
                    self.index[e.path] = e.indexKey
                    self.indexLock.unlock()
                    saveLock.lock(); saveCount += 1
                    let shouldSave = saveCount % 25 == 0
                    saveLock.unlock()
                    if shouldSave { self.saveIndex() }
                } catch {
                    mcLog("[MC-IOS] gagal \(e.path): \(error.localizedDescription)")
                    if !self.isCancelled {
                        progress.setFail("\(e.path): \(error.localizedDescription)")
                    }
                }
            }
        }
        // Tunggu sambil membatalkan yang lain sebaik satu gagal - kalau
        // tidak, satu fail 404 membakar berjam-jam muat turun sia-sia.
        while pool.wait(timeout: .now() + 1) == .timedOut {
            if progress.getFail() != nil { cancel() }
        }

        stop.signal()
        saveIndex()

        if let msg = progress.getFail() {
            emitErr("Muat turun gagal", "Fail: \(msg).")
        } else if isCancelled {
            emitErr("Muat turun dihentikan", "")
        } else if !missing(entries).isEmpty {
            emitErr("Fail tidak lengkap", "Ada fail gagal disahkan.")
        } else {
            emit("done", ["total": total])
        }
    }

    // ==================================================================
    //  Satu fail
    // ==================================================================

    private func partURL(_ e: MCFileEntry) -> URL {
        return root.appendingPathComponent(e.path + MCConfig.partExt)
    }

    private func fileSize(_ url: URL) -> Int64 {
        let a = try? FileManager.default.attributesOfItem(atPath: url.path)
        return (a?[.size] as? NSNumber)?.int64Value ?? 0
    }

    private func availableBytes() -> Int64 {
        let v = try? root.resourceValues(forKeys: [.volumeAvailableCapacityForImportantUsageKey])
        return v?.volumeAvailableCapacityForImportantUsage ?? -1
    }

    /// Muat turun satu fail: sambung dari .mcpart, sahkan saiz + MD5, baru
    /// tukar nama. Padanan McDownloader.fetchOne().
    private func fetchOne(_ e: MCFileEntry, progress: Progress) throws {
        let target = fileURL(e)
        let part = partURL(e)

        try? FileManager.default.createDirectory(
            at: target.deletingLastPathComponent(), withIntermediateDirectories: true)

        // Fail penuh yang saiznya betul tetapi tiada dalam indeks: sahkan
        // hash terus, jangan muat turun semula 185 MB tanpa sebab.
        if !e.md5.isEmpty, fileSize(target) == e.size, FileManager.default.fileExists(atPath: target.path) {
            progress.set(e.path, "verify")
            let md5 = MCMd5()
            let n = try MCMd5.hashFile(at: target, into: md5) { progress.bump($0) }
            if md5.finalize() == e.md5 { return }
            progress.unBump(n)
            mcLog("[MC-IOS] rosak, muat turun semula: \(e.path)")
            try? FileManager.default.removeItem(at: target)
        }

        var lastError: Error = MCError("tiada cubaan")
        for attempt in 1...MCConfig.retries {
            if isCancelled { throw MCError("dihentikan") }
            var counted: Int64 = 0
            do {
                var md5 = MCMd5()
                var have = fileSize(part)
                if have > e.size {                      // sisa manifest lama
                    try? FileManager.default.removeItem(at: part)
                    have = 0
                }
                if have > 0 {
                    progress.set(e.path, "verify")
                    counted += try MCMd5.hashFile(at: part, into: md5) { progress.bump($0) }
                }
                progress.set(e.path, "download")

                // Pelayan boleh mengabaikan "Range" dan menghantar fail
                // PENUH (HTTP 200). Itu bukan kegagalan - tetapi bait yang
                // sudah ada di cakera mesti dibuang dulu, kalau tidak fail
                // menjadi dua kali ganda panjang. Cuba semula serta-merta
                // (bukan makan satu daripada 4 cubaan).
                var restart = false
                repeat {
                    if restart {
                        try? FileManager.default.removeItem(at: part)
                        have = 0
                        progress.unBump(counted)
                        counted = 0
                        md5 = MCMd5()
                        restart = false
                    }
                    if have < e.size {
                        let fetch = RangeFetch(url: e.url, part: part, start: have,
                                               md5: md5, progress: progress)
                        do {
                            try fetch.run()
                            counted += fetch.received
                        } catch is MCRestartError {
                            restart = true
                        }
                    }
                } while restart

                let got = fileSize(part)
                if got != e.size {
                    throw MCError("saiz \(got) != \(e.size)")
                }
                if !e.md5.isEmpty {
                    let h = md5.finalize()
                    if h != e.md5 {
                        try? FileManager.default.removeItem(at: part)
                        throw MCError("MD5 tak sepadan")
                    }
                }
                // BUKAN try?: kalau tukar nama gagal, fail tiada di tempat
                // yang betul. Menelan ralat di sini akan menandakan fail
                // sebagai selesai sedangkan ia tidak wujud.
                if FileManager.default.fileExists(atPath: target.path) {
                    try FileManager.default.removeItem(at: target)
                }
                try FileManager.default.moveItem(at: part, to: target)
                return
            } catch {
                lastError = error
                // Bait separuh jalan KEKAL dalam .mcpart supaya cubaan
                // seterusnya menyambung, bukan mula dari kosong.
                progress.unBump(counted)
                if isCancelled { break }
                mcLog("[MC-IOS] \(e.path) cubaan \(attempt): \(error.localizedDescription)")
                Thread.sleep(forTimeInterval: Double(attempt))
            }
        }
        throw lastError
    }
}

// MARK: - Muat turun satu julat

/// Satu permintaan HTTP untuk satu fail, menyambung dari `start` jika perlu.
/// Ditulis sebagai kelas berasingan supaya `fetchOne` kekal mudah dibaca dan
/// supaya pengendalian badan respons (streaming) terasing.
private final class RangeFetch {

    private let url: URL
    private let part: URL
    private let start: Int64
    private let md5: MCMd5
    private let progress: MCDownloader.Progress

    /// Bait yang benar-benar diterima (untuk pengiraan kemajuan pemanggil).
    private(set) var received: Int64 = 0

    init(url: URL, part: URL, start: Int64,
         md5: MCMd5, progress: MCDownloader.Progress) {
        self.url = url
        self.part = part
        self.start = start
        self.md5 = md5
        self.progress = progress
    }

    /// Kemajuan yang sudah dilaporkan masuk ke pembilang global. Jika
    /// permintaan ini gagal, bait itu akan dimuat turun semula - jadi
    /// pembilang MESTI dikurangkan, kalau tidak bar kemajuan melompat ke
    /// had dan berhenti di sana walaupun fail belum lengkap.
    func run() throws {
        do {
            try perform()
        } catch {
            progress.unBump(received)
            received = 0
            throw error
        }
    }

    private func perform() throws {
        var req = URLRequest(url: url)
        req.timeoutInterval = MCConfig.readTimeout
        req.cachePolicy = .reloadIgnoringLocalCacheData
        // "identity": jangan minta gzip. Content-Length + Range menjadi
        // tidak boleh dipercayai bila badan dimampatkan.
        req.setValue("identity", forHTTPHeaderField: "Accept-Encoding")
        if start > 0 {
            req.setValue("bytes=\(start)-", forHTTPHeaderField: "Range")
        }

        let cfg = URLSessionConfiguration.ephemeral
        cfg.timeoutIntervalForRequest = MCConfig.connectTimeout
        cfg.timeoutIntervalForResource = 3600
        let session = URLSession(configuration: cfg)
        defer { session.finishTasksAndInvalidate() }

        let lock = NSLock()
        var done = false
        var saved: URL?
        var status = 0
        var failure: Error?

        // downloadTask menstrim badan ke fail sementara - 3 × 185 MB tidak
        // pernah berada dalam memori serentak. (dataTask akan menampan
        // semuanya, dan iOS membunuh app kerana tekanan memori.)
        let scratch = MCConfig.tempDir.appendingPathComponent(UUID().uuidString)
        let task = session.downloadTask(with: req) { tmp, resp, err in
            lock.lock(); defer { lock.unlock(); }
            done = true
            if let err { failure = err; return }
            guard let http = resp as? HTTPURLResponse else {
                failure = MCError("Bukan respons HTTP"); return
            }
            status = http.statusCode
            guard let tmp else { failure = MCError("Tiada badan respons"); return }
            do {
                if FileManager.default.fileExists(atPath: scratch.path) {
                    try FileManager.default.removeItem(at: scratch)
                }
                try FileManager.default.moveItem(at: tmp, to: scratch)
                saved = scratch
            } catch {
                failure = error
            }
        }
        task.resume()

        // Laporkan kemajuan dari task.progress sambil menunggu. 100 ms
        // cukup halus untuk bar 0-100%; pelapor utama mengemas kini pada
        // 300 ms, jadi ini tidak menambah beban.
        while true {
            lock.lock()
            let finished = done
            lock.unlock()
            if finished { break }
            Thread.sleep(forTimeInterval: 0.1)
            let got = task.progress.completedUnitCount
            if got > received {
                let delta = got - received
                received = got
                progress.bump(delta)
            }
        }
        // Muat turun pantas boleh selesai antara dua tinjauan: ambil kiraan
        // AKHIR sekali, kalau tidak kemajuan kekal di bawah 100% walaupun
        // fail sudah lengkap.
        let finalCount = task.progress.completedUnitCount
        if finalCount > received {
            progress.bump(finalCount - received)
            received = finalCount
        }

        defer { try? FileManager.default.removeItem(at: scratch) }

        if let failure { throw failure }

        if status == 416 {
            // Julat tidak sah: fail separuh lebih panjang daripada yang
            // dijangka. Buang dan mula semula.
            try? FileManager.default.removeItem(at: part)
            throw MCRestartError()
        }
        if status == 200 && start > 0 {
            // Pelayan abaikan Range -> badan ialah fail PENUH dari bait 0.
            throw MCRestartError()
        }
        guard status == 200 || status == 206 else {
            throw MCError("HTTP \(status)")
        }
        guard let scratchURL = saved else { throw MCError("Badan respons hilang") }

        // 206 + start>0 = sambung pada hujung; selain itu tulis dari kosong.
        let append = (status == 206) && start > 0
        if !append {
            try? FileManager.default.removeItem(at: part)
            FileManager.default.createFile(atPath: part.path, contents: nil)
        }
        let out = try FileHandle(forWritingTo: part)
        defer { try? out.close() }
        try out.seekToEnd()

        // Hash + salin dalam blok 64 KB. Ini pas kedua pada cakera, tetapi
        // mengelak menyimpan 185 MB dalam RAM.
        let inHandle = try FileHandle(forReadingFrom: scratchURL)
        defer { try? inHandle.close() }
        while true {
            let chunk = try inHandle.read(upToCount: 1 << 16) ?? Data()
            if chunk.isEmpty { break }
            try out.write(contentsOf: chunk)
            md5.update(chunk)
        }
    }
}
