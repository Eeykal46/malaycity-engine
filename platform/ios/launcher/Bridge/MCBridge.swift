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

import Foundation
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
        self.settingsCache = MCBridge.fullSettings(settings: settings,
                                                   dataRoot: downloader.dataRoot,
                                                   version: versionName,
                                                   code: versionCode)
        super.init()
    }

    /// Padanan McSettings + settingsJson() Java: tetapan INI *dan* dua
    /// kunci yang datang dari Swift (`dataDir`, `version`). index.html
    /// memaparkan kedua-duanya di panel "Fail game" (index.html:438-439),
    /// dan laluan Android yang dikodkan di index.html:504 TIDAK boleh
    /// dipakai di iOS.
    private static func fullSettings(settings: MCSettings, dataRoot: URL,
                                     version: String, code: Int) -> [String: Any] {
        var s = settings.readAll()
        s["dataDir"] = dataRoot.path
        s["version"] = "\(version) (\(code))"
        return s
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
            // SEGERAK dari cache - lihat nota di atas.
            getSettings: function(){ return JSON.stringify(_cache); },
            play:       function(n){ _post("play", [String(n == null ? "" : n)]); },
            openUrl:    function(u){ _post("openUrl", [String(u == null ? "" : u)]); },
            exitApp:    function(){ _post("exitApp", []); },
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
              try { out = eval(String(expr)); } catch(e) { out = "RALAT: " + e; }
              try {
                el.textContent = String(expr) + " = "
                  + (typeof out === "object" ? JSON.stringify(out) : String(out));
              } catch(e) { el.textContent = String(expr) + " = (tak boleh papar)"; }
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
            DispatchQueue.global(qos: .userInitiated).async { [weak self] in
                guard let self else { return }
                self.emit("state", self.stateJson())
                self.doCheck()
            }

        case "check":
            DispatchQueue.global(qos: .userInitiated).async { [weak self] in
                self?.doCheck()
            }

        case "download":
            downloader.download(verifyAll: false) { }

        case "verifyAll":
            downloader.download(verifyAll: true) { }

        case "query":
            DispatchQueue.global(qos: .utility).async { [weak self] in
                guard let self else { return }
                guard let s = self.downloader.manifest?.server, !s.host.isEmpty else {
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
            DispatchQueue.global(qos: .utility).async { [weak self] in
                guard let self else { return }
                if self.settings.set(k, v) {
                    let fresh = MCBridge.fullSettings(
                        settings: self.settings, dataRoot: self.downloader.dataRoot,
                        version: self.versionName, code: self.versionCode)
                    self.cacheLock.lock(); self.settingsCache = fresh; self.cacheLock.unlock()
                }
            }

        case "play":
            startGame(args.first ?? "")

        case "openUrl":
            openUrl(args.first ?? "")

        case "exitApp":
            // iOS TIADA finishAndRemoveTask. exit(0) sah untuk app
            // sideload, tetapi penyemak App Store menolaknya - tukar
            // sebelum hantar ke TestFlight.
            DispatchQueue.main.async { exit(0) }

        default:
            mcLog("[MC-IOS] MCNative.\(fn) tiada padanan Swift")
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
        let payload = Self.jsonString(data) ?? "{}"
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
            // Objek, bukan rentetan: H.state() menyalinnya terus ke
            // S.settings (index.html:271).
            "settings": cached,
        ]
    }

    private func doCheck() {
        emit("checking", ["text": "Menyemak kemas kini…"])
        var r = downloader.check(versionCode: versionCode)
        // dataDir datang dari Swift, bukan HTML: index.html:504 mengodkan
        // laluan Android. Dihantar bersama `check` supaya panel tetapan
        // memaparkan laluan iOS yang betul walaupun tetapan belum dibaca.
        if r["status"] as? String == "ok" || r["status"] as? String == "need" {
            r["dataDir"] = downloader.dataRoot.path
        }
        emit("check", r)
    }

    private func startGame(_ nickRaw: String) {
        let n = nickRaw.trimmingCharacters(in: .whitespaces)
        guard MCConfig.isValidNick(n) else {
            emit("playError", ["message": "Nama tidak sah"])
            return
        }
        guard let s = downloader.manifest?.server, !s.host.isEmpty else {
            emit("playError",
                 ["message": "Maklumat server tiada - sambung internet & cuba lagi"])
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
                self.emit("playError", ["message": "Gagal tulis settings.ini"])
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
