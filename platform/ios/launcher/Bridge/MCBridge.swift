//
//  MCBridge.swift
//  MalayCity
//
//  Mengisi semula `window.MCNative` untuk index.html. Padanan kelas
//  `Bridge` dalam LauncherActivity.java.
//
//  PERBEZAAN PENTING DARI ANDROID
//  ------------------------------
//  Android `@JavascriptInterface` boleh pulangkan String secara SEGERAK
//  (`getSettings()`). iOS `WKScriptMessageHandler` TIDAK boleh - setiap
//  panggilan ialah mesej tak segerak, tiada nilai pulangan.
//
//  index.html:483 memanggil `var r=call("getSettings")` dan terus
//  `JSON.parse(r)`. Jadi:
//    - Swift menyuntik tetapan terkini sebagai LITERAL JS semasa dokumen
//      bermula, dan
//    - setiap `setSetting` mengemas kini nilai itu dalam JS.
//  `getSettings()` di iOS mengembalikan rentetan JSON segerak dari cache
//  itu. HTML tidak perlu diubah.
//

import CryptoKit
import Foundation
import UIKit
import WebKit

final class MCBridge: NSObject {

    /// Nama pengendali mesej. index.html memanggil `MCNative.<fn>(...)`;
    /// shim JS di bawah menukarnya kepada satu mesej JSON.
    static let handlerName = "mc"

    private let settings: MCSettings
    private let downloader: MCDownloader
    weak var webView: WKWebView?

    /// Cache tetapan untuk `getSettings()` segerak.
    private let cacheLock = NSLock()
    private var settingsCache: [String: Any]

    private let versionName: String
    private let versionCode: Int

    init(webView: WKWebView, settings: MCSettings,
         downloader: MCDownloader, versionName: String, versionCode: Int) {
        self.webView = webView
        self.settings = settings
        self.downloader = downloader
        self.versionName = versionName
        self.versionCode = versionCode
        // mod pembangun ikut suis terakhir (LauncherActivity.onCreate: dl.setDev)
        downloader.setDev(id: MCBridge.deviceId, wanted: UserDefaults.standard.bool(forKey: "devMode"))
        self.settingsCache = MCBridge.fullSettings(settings: settings, downloader: downloader,
                                                   version: versionName, code: versionCode)
        super.init()
        // UJI84: app ke latar belakang -> HTML henti muzik & video (LauncherActivity onPause/onResume)
        let nc = NotificationCenter.default
        observers = [
            nc.addObserver(forName: UIApplication.willResignActiveNotification, object: nil, queue: .main) {
                [weak self] _ in
                mc_microphone_test_stop(0)
                self?.emit("pause", [:])
            },
            nc.addObserver(forName: UIApplication.didBecomeActiveNotification, object: nil, queue: .main) {
                [weak self] _ in self?.emit("resume", [:]) },
        ]
    }

    private var observers: [NSObjectProtocol] = []

    /// Satu baris gilir untuk semakan (padanan ExecutorService `bg` satu thread LauncherActivity): ready, check dan
    /// tukar mod pembangun tak boleh semak manifest serentak (manifest, senarai fail dan indeks dikongsi).
    private let bg = DispatchQueue(label: "mc.launcher.bg", qos: .userInitiated)

    /// Launcher ditutup (MAIN): buang pemerhati kitar hayat, dan tunggu laporan terakhir ujian mikrofon.
    func release() {
        mc_microphone_test_stop(1)
        observers.forEach { NotificationCenter.default.removeObserver($0) }
        observers.removeAll()
    }

    /// UJI77: ID peranti untuk mod pembangun - 12 hex pertama SHA-256("MALAYCITY-DEV:" + ID), macam
    /// LauncherActivity.deviceId() (ANDROID_ID asal tak didedahkan). iOS: identifierForVendor (kekal selagi app
    /// ditandatangan oleh pihak yang sama), kalau tiada: UUID rawak yang disimpan. Dikira sekali (main thread).
    /// Suis SA-MP (tetapan launcher "SA-MP Client", skrip assets/shared/samp_settings.js): ON = terus masuk dunia
    /// SA-MP, OFF = GTA asal tanpa SA-MP (untuk asingkan bug SA-MP vs GTA). Lalai ON. Tetapan launcher peribadi
    /// (UserDefaults), bukan settings.ini.
    static var sampEnabled: Bool {
        return UserDefaults.standard.object(forKey: "sampMode") as? Bool ?? true
    }

    /// S20 (tab SA-MP, samp_settings.js): alamat server awam yang user taip, "host:port". "" = cari server ujian dalam
    /// WiFi yang sama. Skrip launcher dah semak dan kemaskan; enjin semak sekali lagi (mc_samp_server_address).
    static var serverAddress: String {
        return UserDefaults.standard.string(forKey: "sampAddress") ?? ""
    }

    /// Server untuk kiraan pemain di skrin utama: yang PLAY akan masuk. Alamat yang ditaip dulu, kalau kosong server manifest.
    private func queryServer() -> (host: String, port: Int)? {
        let parts = MCBridge.serverAddress.split(separator: ":")
        if MCBridge.sampEnabled, parts.count == 2, let port = Int(parts[1]) {
            return (String(parts[0]), port)
        }
        guard let s = downloader.manifest?.server, !s.host.isEmpty else { return nil }
        return (s.host, s.port)
    }

    /// Yang teras SA-MP baca sendiri dari SAMP/sa-mp.cfg (source/samp/core/client_settings.h): kunci JS, kunci fail, lalai. Sama dengan
    /// Android dan PC. fpslimit: fail yang sama dengan arahan /fpslimit dalam game.
    private static let inGame: [(js: String, key: String, def: Int32)] = [
        ("sampFps", "fpslimit", 60), ("voice", "voicechat", 1), ("voicesVolume", "voicevolume", 100), ("micVolume", "micvolume", 100),
    ]
    private static func sampConfigPath() -> String {
        let dir = MCConfig.dataDir.appendingPathComponent("SAMP", isDirectory: true)
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        return dir.appendingPathComponent("sa-mp.cfg").path
    }

    /// Kadar skrin tertinggi (iPhone Pro 120). Dibaca sekali, pada main thread (init jambatan).
    private static let screenHz: Int = UIScreen.main.maximumFramesPerSecond

    static let deviceId: String = {
        var aid = UIDevice.current.identifierForVendor?.uuidString ?? ""
        if aid.isEmpty {
            aid = UserDefaults.standard.string(forKey: "devSalt") ?? ""
            if aid.isEmpty {
                aid = UUID().uuidString
                UserDefaults.standard.set(aid, forKey: "devSalt")
            }
        }
        let h = SHA256.hash(data: Data(("MALAYCITY-DEV:" + aid).utf8))
        return h.prefix(6).map { String(format: "%02x", $0) }.joined()
    }()

    /// Padanan McSettings + settingsJson() Java: tetapan INI *dan* dua
    /// kunci yang datang dari Swift (`dataDir`, `version`). index.html
    /// memaparkan kedua-duanya di panel "Fail game" (index.html:438-439),
    /// dan laluan Android yang dikodkan di index.html:504 TIDAK boleh
    /// dipakai di iOS.
    private static func fullSettings(settings: MCSettings, downloader: MCDownloader,
                                     version: String, code: Int) -> [String: Any] {
        var s = settings.readAll()
        // iOS: nama folder seperti dalam app Files (laluan penuh sandbox tak berguna kepada pemain)
        s["dataDir"] = MCConfig.dataFolderDisplay
        s["version"] = "\(version) (\(code))"
        // UJI77 (LauncherActivity.settingsJson)
        s["deviceId"] = deviceId
        s["devMode"] = UserDefaults.standard.bool(forKey: "devMode")
        s["devAllowed"] = downloader.devAllowed
        s["devActive"] = downloader.isDevActive
        s["samp"] = sampEnabled
        s["sampAddress"] = serverAddress
        for m in inGame { s[m.js] = Int(mc_samp_config_get(sampConfigPath(), m.key, m.def)) }
        s["voice"] = s["voice"] as? Int != 0
        s["microphone"] = mcMicrophoneChosen
        s["screenHz"] = screenHz
        s["sampAllowed"] = true  // enjin ni ada suis SA-MP (app Android lama: tiada, baris disorok)
        return s
    }

    private func freshSettings() -> [String: Any] {
        return MCBridge.fullSettings(settings: settings, downloader: downloader,
                                     version: versionName, code: versionCode)
    }

    /// Cache Swift + cache JS (getSettings segerak) sekali gus.
    private func setCache(_ fresh: [String: Any]) {
        cacheLock.lock(); settingsCache = fresh; cacheLock.unlock()
        let js = "window.__mcSetCache&&__mcSetCache(\(Self.jsonString(fresh) ?? "{}"))"
        DispatchQueue.main.async { [weak self] in
            self?.webView?.evaluateJavaScript(js, completionHandler: nil)
        }
    }

    // MARK: - Pemasangan

    /// Skrip yang MESTI berjalan sebelum HTML (WKUserScript .atDocumentStart),
    /// kerana index.html:217 membaca `window.MCNative` sejurus setelah
    /// ditakrifkan, dan baris 501 memutuskan mod demo berdasarkan itu.
    func userScript() -> WKUserScript {
        let cached = Self.jsonString(settingsCache) ?? "{}"
        let js = """
        (function(){
          if (window.MCNative) return;
          var _cache = \(cached);
          function _post(fn, args){
            try {
              window.webkit.messageHandlers.\(Self.handlerName).postMessage({fn: fn, args: args});
            } catch(e) { console.log("MC post:", e); }
          }
          // Setiap kaedah yang index.html panggil (lihat call() di
          // index.html:221). Senarai ini MESTI sepadan dengan switch
          // dalam handle() di bawah. SATU-SATUNYA pengecualian: debugGet
          // (hujung senarai) - ia tiada dlm index.html dan tiada dlm
          // Android, jadi ia tiada `case` Swift. Jangan panggil ia dari
          // index.html; ia alat diagnosis manual sahaja.
          window.MCNative = {
            ready:      function(){ _post("ready", []); },
            check:      function(){ _post("check", []); },
            download:   function(){ _post("download", []); },
            verifyAll:  function(){ _post("verifyAll", []); },
            query:      function(){ _post("query", []); },
            setNick:    function(n){ _post("setNick", [String(n == null ? "" : n)]); },
            setSetting: function(k, v){
                          k = String(k); v = String(v);
                          _cache[k] = (v === "true" || v === "false") ? (v === "true")
                                    : (isNaN(+v) ? v : +v);
                          _post("setSetting", [k, v]);
                        },
            microphones: function(){ _post("microphones", []); },
            micTest:    function(on){ _post("micTest", [String(on)]); },
            // SEGERAK dari cache - lihat nota di atas.
            getSettings: function(){ return JSON.stringify(_cache); },
            play:       function(n){ _post("play", [String(n == null ? "" : n)]); },
            openUrl:    function(u){ _post("openUrl", [String(u == null ? "" : u)]); },
            exitApp:    function(){ _post("exitApp", []); },
            // UJI77: salin ID peranti (Tetapan > Game Files > Device ID)
            copyText:   function(t){ _post("copyText", [String(t == null ? "" : t)]); },
            // KAEDAH NYAHPEPIJAT sahaja - tiada dlm index.html, tiada dlm
            // Android. Membaca pemboleh ubah teratas index.html pada masa
            // jalanan, sebab `var N` dan `var S` di sana bukan harta window
            // dan tidak boleh dibaca dari konsol Safari secara langsung.
            //   MCNative.debugGet("N")   -> "ada" | "tiada" | "RALAT: ..."
            //   MCNative.debugGet("S")   -> JSON keadaan launcher
            // Jawapan datang tak segerak melalui <pre id="mcdbg">.
            debugGet:   function(expr){
              var el = document.getElementById("mcdbg");
              if (!el) {
                el = document.createElement("pre");
                el.id = "mcdbg";
                el.style.cssText = "position:fixed;left:0;bottom:0;right:0;z-index:2147483647;"
                  + "margin:0;padding:6px 8px;font:11px/1.35 -apple-system,monospace;"
                  + "background:rgba(0,0,0,.82);color:#0f0;white-space:pre-wrap;"
                  + "max-height:55%;overflow:auto;pointer-events:none";
                document.body.appendChild(el);
              }
              var out;
              try { out = eval(String(expr)); } catch(e) { out = "ERROR: " + e; }
              try {
                el.textContent = String(expr) + " = "
                  + (typeof out === "object" ? JSON.stringify(out) : String(out));
              } catch(e) { el.textContent = String(expr) + " = (cannot display)"; }
            }
          };
          window.__mcSetCache = function(o){ _cache = o || {}; };
        })();
        """
        return WKUserScript(source: js, injectionTime: .atDocumentStart,
                            forMainFrameOnly: true)
    }

    // MARK: - Terima daripada JS

    /// Dipanggil oleh WKScriptMessageHandler pada main thread.
    func handle(_ body: Any) {
        guard let msg = body as? [String: Any],
              let fn = msg["fn"] as? String else { return }
        let args = msg["args"] as? [String] ?? []

        switch fn {
        case "ready":
            bg.async { [weak self] in
                guard let self else { return }
                self.emit("state", self.stateJson())
                self.doCheck()
            }
            loadContent()

        case "check":
            bg.async { [weak self] in
                self?.doCheck()
            }
            loadContent()   // cuba semula selepas offline

        case "download":
            downloader.download(verifyAll: false) { }

        case "verifyAll":
            downloader.download(verifyAll: true) { }

        case "query":
            DispatchQueue.global(qos: .utility).async { [weak self] in
                guard let self else { return }
                guard let s = self.queryServer() else {
                    self.emit("query", ["online": false])
                    return
                }
                let r = MCQuery.query(host: s.host, port: s.port, timeout: 2.5)
                self.emit("query", r)
            }

        case "setNick":
            let n = (args.first ?? "").trimmingCharacters(in: .whitespaces)
            if MCConfig.isValidNick(n) {
                UserDefaults.standard.set(n, forKey: "nick")
                cacheLock.lock(); settingsCache["nick"] = n; cacheLock.unlock()
            }

        case "setSetting":
            guard args.count >= 2 else { return }
            let k = args[0], v = args[1]
            if k == "samp" {
                let on = v == "true"
                UserDefaults.standard.set(on, forKey: "sampMode")
                mcLog("[MC-IOS] settings: SA-MP \(on ? "ON" : "OFF (original GTA)")")
                cacheLock.lock(); settingsCache["samp"] = on; cacheLock.unlock()
                return
            }
            if k == "sampAddress" {
                UserDefaults.standard.set(v, forKey: "sampAddress")
                mcLog("[MC-IOS] settings: server address \(v.isEmpty ? "empty, test server on this WiFi" : v)")
                cacheLock.lock(); settingsCache["sampAddress"] = v; cacheLock.unlock()
                return
            }
            if let m = MCBridge.inGame.first(where: { $0.js == k }) {
                let number = v == "true" ? 1 : v == "false" ? 0 : Int32(v) ?? m.def
                let saved = mc_samp_config_set(MCBridge.sampConfigPath(), m.key, number) != 0
                mcLog("[MC-IOS] settings: \(m.key) \(number)\(saved ? "" : " NOT saved")")
                guard saved else { return }
                cacheLock.lock()
                if k == "voice" { settingsCache[k] = number != 0 } else { settingsCache[k] = Int(number) }
                cacheLock.unlock()
                return
            }
            if k == "microphone" {
                mcMicrophoneChosen = v
                mc_microphone_test_stop(0)
                cacheLock.lock(); settingsCache["microphone"] = v; cacheLock.unlock()
                return
            }
            if k == "devMode" {
                // UJI77: bukan settings.ini - tetapan launcher (peribadi). Semak semula fail ikut mod baru.
                let on = v == "true"
                bg.async { [weak self] in
                    guard let self else { return }
                    UserDefaults.standard.set(on, forKey: "devMode")
                    self.downloader.setDev(id: MCBridge.deviceId, wanted: on)
                    self.doCheck()
                    let fresh = self.freshSettings()
                    self.setCache(fresh)
                    self.emit("settings", fresh)
                }
                return
            }
            DispatchQueue.global(qos: .utility).async { [weak self] in
                guard let self else { return }
                if self.settings.set(k, v) {
                    self.setCache(self.freshSettings())
                }
            }

        case "microphones":
            DispatchQueue.global(qos: .userInitiated).async { [weak self] in
                self?.emit("microphones", mcMicrophoneNames())
            }

        case "micTest":
            testMicrophone(args.first == "true")

        case "play":
            startGame(args.first ?? "")

        case "openUrl":
            openUrl(args.first ?? "")

        case "copyText":
            let t = args.first ?? ""
            DispatchQueue.main.async { UIPasteboard.general.string = t }

        case "exitApp":
            // iOS TIADA finishAndRemoveTask. exit(0) sah untuk app
            // sideload, tetapi penyemak App Store menolaknya - tukar
            // sebelum hantar ke TestFlight.
            DispatchQueue.main.async { exit(0) }

        default:
            mcLog("[MC-IOS] MCNative.\(fn) has no Swift match")
        }
    }

    /// MCDownloaderListener: muat turun mula/berhenti. Disampaikan ke
    /// LauncherViewController yang memegang flag idleTimerDisabled.
    var onBusyChange: ((Bool) -> Void)?

    func onBusy(_ busy: Bool) {
        DispatchQueue.main.async { [weak self] in
            self?.onBusyChange?(busy)
        }
    }

    // MARK: - Swift -> JS

    /// Padanan LauncherActivity.emit(): `window.MCL&&MCL.on(ev, data)`.
    func emit(_ event: String, _ data: [String: Any]) {
        send(event, Self.jsonString(data) ?? "{}")
    }

    func emit(_ event: String, _ list: [String]) {
        send(event, Self.jsonString(list) ?? "[]")
    }

    private func send(_ event: String, _ payload: String) {
        let js = "window.MCL&&MCL.on(\(Self.jsonQuote(event)),\(payload))"
        DispatchQueue.main.async { [weak self] in
            self?.webView?.evaluateJavaScript(js, completionHandler: nil)
        }
    }

    // MARK: - Tindakan

    private func stateJson() -> [String: Any] {
        let stored = settings.getNick()
        let nick = stored.isEmpty
            ? (UserDefaults.standard.string(forKey: "nick") ?? "")
            : stored
        cacheLock.lock()
        let cached = settingsCache
        cacheLock.unlock()

        return [
            "version": versionName,
            "abi": "arm64",
            "nick": nick,
            // UJI90: telefon RAM rendah -> kesan visual Low secara lalai
            "lowRam": ProcessInfo.processInfo.physicalMemory < 2560 * 1024 * 1024,
            // Objek, bukan rentetan: H.state() menyalinnya terus ke
            // S.settings (index.html:271).
            "settings": cached,
        ]
    }

    private func doCheck() {
        emit("checking", ["text": "Checking for updates…"])
        var r = downloader.check(versionCode: versionCode)
        // dataDir datang dari Swift, bukan HTML: index.html:504 mengodkan
        // laluan Android. Dihantar bersama `check` supaya panel tetapan
        // memaparkan laluan iOS yang betul walaupun tetapan belum dibaca.
        if r["status"] as? String == "ok" || r["status"] as? String == "need" {
            r["dataDir"] = MCConfig.dataFolderDisplay
        }
        emit("check", r)
    }

    /// Tab Voice. Kali pertama iOS tanya pemain, kemudian ujian bermula sendiri.
    private func testMicrophone(_ on: Bool) {
        guard on else { return mc_microphone_test_stop(0) }
        mcMicrophoneAllowed { [weak self] allowed in
            DispatchQueue.main.async {
                guard let self, self.webView != nil else { return }
                guard allowed else { return self.emit("micTest", ["state": "denied", "level": 0]) }
                let volume = mc_samp_config_get(MCBridge.sampConfigPath(), "micvolume", 100)
                // self kekal sampai laporan terakhir: release() menunggunya
                mc_microphone_test_start(volume, { bridge, state, level in
                    let names = ["off", "listen", "play", "failed"]  // MC_MICROPHONE_TEST_*
                    guard let bridge else { return }
                    Unmanaged<MCBridge>.fromOpaque(bridge).takeUnretainedValue()
                        .emit("micTest", ["state": names[Int(state)], "level": Int(level)])
                }, Unmanaged.passUnretained(self).toOpaque())
            }
        }
    }

    private func startGame(_ nickRaw: String) {
        let n = nickRaw.trimmingCharacters(in: .whitespaces)
        guard MCConfig.isValidNick(n) else {
            emit("playError", ["message": "Invalid name"])
            return
        }
        guard let s = downloader.manifest?.server, !s.host.isEmpty else {
            emit("playError",
                 ["message": "Server info missing - connect to the internet & try again"])
            return
        }
        DispatchQueue.global(qos: .userInitiated).async { [weak self] in
            guard let self else { return }
            do {
                UserDefaults.standard.set(n, forKey: "nick")
                // HANYA nama ditulis ke settings.ini. Host/port/kata laluan
                // kekal dalam memori (MCSettings.writeClient).
                try self.settings.writeClient(nick: n)
            } catch {
                mcLog("[MC-IOS] play: \(error)")
                self.emit("playError", ["message": "Failed to write settings.ini"])
                return
            }
            // Padanan Intent ke SAMP.class (LauncherActivity.play): nama +
            // server terus ke enjin dalam memori. LauncherViewController ->
            // MCLauncher.swift tutup launcher dan SDL_main sambung mula GTA.
            DispatchQueue.main.async { [weak self] in
                self?.onPlay?(n, s)
            }
        }
    }

    /// Dipanggil pada main thread bila MAIN sah (nama betul, server ada,
    /// settings.ini ditulis). Dipasang oleh LauncherViewController.
    var onPlay: ((String, MCServer) -> Void)?

    private func openUrl(_ raw: String) {
        let u = raw.trimmingCharacters(in: .whitespaces)
        let low = u.lowercased()
        // Hanya http/https (LauncherActivity.openUrl:178).
        guard low.hasPrefix("https://") || low.hasPrefix("http://"),
              let url = URL(string: u) else { return }
        DispatchQueue.main.async {
            UIApplication.shared.open(url, options: [:], completionHandler: nil)
        }
    }

    // MARK: - launcher.json (UJI85) + video latar (UJI87)

    private let contentQueue = DispatchQueue(label: "mc.launcher.content")
    private var lastContent: String?

    /// Padanan LauncherActivity.loadContent(): salinan dulu (laju), kemudian hosting. Gagal dan tiada salinan ->
    /// HTML papar ERROR. Dipanggil pada "ready" dan "check".
    private func loadContent() {
        contentQueue.async { [weak self] in
            guard let self else { return }
            if self.lastContent == nil, let c = MCDownloader.readContentCache(privateDir: MCConfig.privateDir) {
                self.emitContent(c)
            }
            if let fresh = MCDownloader.fetchContent(privateDir: MCConfig.privateDir) {
                self.emitContent(fresh)
            }
            guard let current = self.lastContent else {
                self.emit("content", ["_error": "load"])
                return
            }
            self.emitBg(from: current)
        }
    }

    private func emitContent(_ text: String) {
        guard text != lastContent,
              let obj = (try? JSONSerialization.jsonObject(with: Data(text.utf8))) as? [String: Any] else { return }
        lastContent = text
        emit("content", obj)
    }

    /// Video latar dari launcher.json "background.video". Android (McBgVideo) simpan video dalam cache; iOS main
    /// terus dari link https (macam mod demo HTML). Kosong = tiada video, HTML guna gambar.
    private func emitBg(from text: String) {
        guard let obj = (try? JSONSerialization.jsonObject(with: Data(text.utf8))) as? [String: Any] else { return }
        let bg = obj["background"] as? [String: Any]
        let url = (bg?["video"] as? String ?? "").trimmingCharacters(in: .whitespaces)
        if url.lowercased().hasPrefix("https://") {
            emit("bg", ["state": "ready", "url": url, "src": url])
        } else {
            emit("bg", ["state": "none", "url": ""])
        }
    }

    // MARK: - Bantu

    static func jsonString(_ obj: Any) -> String? {
        guard JSONSerialization.isValidJSONObject(obj),
              let d = try? JSONSerialization.data(withJSONObject: obj),
              let s = String(data: d, encoding: .utf8) else { return nil }
        return s
    }

    /// String JSON BERQUOTE. Tidak boleh guna jsonString() di sini:
    /// JSONSerialization.isValidJSONObject() memulangkan FALSE untuk
    /// String, jadi nama event akan menjadi kosong dan MCL.on("") tidak
    /// memadankan H[ev] - semua kemajuan hilang tanpa ralat.
    static func jsonQuote(_ s: String) -> String {
        var out = "\""
        for ch in s.unicodeScalars {
            switch ch {
            case "\"":  out += "\\\""
            case "\\":  out += "\\\\"
            case "\n":  out += "\\n"
            case "\r":  out += "\\r"
            case "\t":  out += "\\t"
            default:
                if ch.value < 0x20 {
                    out += String(format: "\\u%04x", ch.value)
                } else {
                    out.unicodeScalars.append(ch)
                }
            }
        }
        return out + "\""
    }
}

extension MCBridge: WKScriptMessageHandler {
    func userContentController(_ userContentController: WKUserContentController,
                              didReceive message: WKScriptMessage) {
        handle(message.body)
    }
}

extension MCBridge: MCDownloaderListener {
    func onEvent(_ event: String, _ data: [String: Any]) {
        emit(event, data)
    }
}
