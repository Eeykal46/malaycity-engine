//
//  LauncherViewController.swift
//  MalayCity
//
//  Hos WKWebView utk assets/launcher/index.html - salinan launcher iOS dari
//  MALAYCITY_FULL/ios (index.html asal: mobile/app/src/main/assets/launcher/
//  Android, disalin 23 Okt 2026).
//
//  malaycity-engine (8 Dis 2026): dibuka oleh MCLauncher.swift SEBELUM enjin
//  GTA (tiada AppDelegate sendiri; app delegate ialah SDL). MAIN -> onMain ->
//  launcher ditutup -> SDL_main (platform/SDL_ios.cpp) mula GTA. Landskap
//  macam LauncherActivity Android (sensorLandscape). console.log dan ralat
//  JS masuk Documents/log.txt.
//
//  Tema CYBER (index.html Android UJI83+, 8 Dis 2026 malam): tetapan yang
//  belum berfungsi di iOS disorok oleh skrip MCSettingsIOS (HTML tak diubah).
//
//  Jambatan window.MCNative dipasang di sini melalui MCBridge, SEBELUM
//  index.html dimuatkan (wajib - lihat komen di viewDidLoad).
//  Gambaran keseluruhan jambatan: Bridge/*.swift.
//

import UIKit
import WebKit

/// console.log/info/warn/error, window.onerror dan promise yang gagal dari
/// index.html -> log.txt (pemain tiada Mac untuk Safari Web Inspector).
/// Objek berasingan tanpa rujukan balik, sebab WKUserContentController
/// memegang pengendali mesej secara kuat.
private final class MCLogJS: NSObject, WKScriptMessageHandler {
    static let handlerName = "mclog"

    static func script() -> WKUserScript {
        let js = """
        (function(){
          function post(level, args){
            try {
              var parts = [];
              for (var i = 0; i < args.length; i++) {
                var a = args[i];
                if (typeof a === "string") { parts.push(a); continue; }
                try { parts.push(JSON.stringify(a)); } catch(e) { parts.push(String(a)); }
              }
              window.webkit.messageHandlers.mclog.postMessage(level + " " + parts.join(" "));
            } catch(e) {}
          }
          ["log", "info", "warn", "error"].forEach(function(level){
            var orig = console[level];
            console[level] = function(){
              post(level, arguments);
              if (orig) orig.apply(console, arguments);
            };
          });
          window.addEventListener("error", function(e){
            var file = String(e.filename || "").split("/").pop();
            post("ERROR", [String(e.message) + " (" + file + ":" + e.lineno + ")"]);
          });
          window.addEventListener("unhandledrejection", function(e){
            post("ERROR", ["promise: " + String(e.reason)]);
          });
        })();
        """
        return WKUserScript(source: js, injectionTime: .atDocumentStart,
                            forMainFrameOnly: true)
    }

    func userContentController(_ userContentController: WKUserContentController,
                               didReceive message: WKScriptMessage) {
        let text = (message.body as? String) ?? String(describing: message.body)
        mcLog("[JS] " + String(text.prefix(2000)))
    }
}

/// Sorok tetapan + butang yang belum berfungsi di iOS (arahan user 8 Dis 2026: butang yang tak berfungsi jangan
/// letak). index.html kekal sama dengan Android: skrip ni (hujung dokumen, selepas `var TABS`) tapis senarai TABS dan
/// sorok butang bunyi bila tiada media/music.mp3.
private enum MCSettingsIOS {
    static func script(hasMusic: Bool) -> WKUserScript {
        var remove_files = Array(MCConfig.settingsNotYetAvailable).sorted()
        if !hasMusic { remove_files.append("music") }
        let list = MCBridge.jsonString(remove_files) ?? "[]"
        let hideSound = hasMusic ? "false" : "true"
        let js = """
        (function(){
          var hidden = \(list);
          try {
            if (typeof TABS !== "undefined" && TABS && TABS.map) {
              TABS = TABS.map(function(t){
                var b = Object.assign({}, t);
                b.opts = (t.opts || []).filter(function(o){ return !(o.k && hidden.indexOf(o.k) >= 0); });
                return b;
              }).filter(function(t){ return t.opts.length > 0; });
            }
          } catch(e) { console.log("[MC-IOS] filter TABS: " + e); }
          if (\(hideSound)) {
            var st = document.createElement("style");
            st.textContent = "#bSnd{display:none!important}";
            (document.head || document.documentElement).appendChild(st);
          }
          console.log("[MC-IOS] settings hidden (not working on iOS yet): " + hidden.join(", "));
        })();
        """
        return WKUserScript(source: js, injectionTime: .atDocumentEnd, forMainFrameOnly: true)
    }
}

/// Skrip launcher yang dikongsi semua platform (platform/shared/launcher -> MalayCity.app/assets/shared): suis SA-MP
/// (samp_settings.js). Dipasang selepas MCSettingsIOS, hujung dokumen; index.html Android tak diubah.
private enum MCSharedScripts {
    static func scripts() -> [WKUserScript] {
        let name = ["samp_settings"]
        return name.compactMap { n in
            guard let url = Bundle.main.url(forResource: n, withExtension: "js", subdirectory: "assets/shared"),
                  let js = try? String(contentsOf: url, encoding: .utf8) else {
                mcLog("[MC-IOS] shared script \(n).js missing from the bundle")
                return nil
            }
            return WKUserScript(source: js, injectionTime: .atDocumentEnd, forMainFrameOnly: true)
        }
    }
}

final class LauncherViewController: UIViewController {

    private var webView: WKWebView!
    private var bridge: MCBridge!
    private var downloader: MCDownloader!
    private let logJS = MCLogJS()

    /// MAIN ditekan dan sah: nama pemain + server dari manifest (dalam
    /// memori, macam Intent extras SAMP.EXTRA_* Android). MCLauncher.swift.
    var onMain: ((String, MCServer) -> Void)?

    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = UIColor(red: 0x0B/255.0, green: 0x05/255.0, blue: 0x08/255.0, alpha: 1)

        // Versi dari bundle, bukan tetap: H.state() memaparkannya di
        // splash (index.html:269) dan panel tetapan.
        let info = Bundle.main.infoDictionary
        let versionName = info?["CFBundleShortVersionString"] as? String ?? "1.0.0"
        let versionCode = Int(info?["CFBundleVersion"] as? String ?? "1") ?? 1
        mcLog("[MC-IOS] launcher: version \(versionName) (\(versionCode)), data \(MCConfig.dataDir.path), "
              + "textures \(MCConfig.allGPUTextures ? "all" : MCConfig.gpuType)")

        let settings = MCSettings(dataRoot: MCConfig.dataDir)

        let config = WKWebViewConfiguration()
        // Audio launcher (media/music.mp3) mesti main tanpa gestur pengguna
        // dlm WebView; di iOS ini dikawal oleh WKWebView, bukan Info.plist.
        config.allowsInlineMediaPlayback = true
        config.mediaTypesRequiringUserActionForPlayback = []
        config.defaultWebpagePreferences.preferredContentMode = .mobile  // iPad: <meta viewport> dipakai macam di iPhone
        // Fon tema CYBER (media/fonts/*.woff2) dimuat dari file:// - tanpa ini WebKit boleh anggap setiap fail
        // tempatan asal lain dan tolak fon (@font-face guna mod CORS). Tetapan dalaman WebKit: disemak dulu
        // supaya versi iOS tanpanya tak crash (NSUndefinedKeyException).
        if config.preferences.responds(to: NSSelectorFromString("_setAllowFileAccessFromFileURLs:")) {
            config.preferences.setValue(true, forKey: "allowFileAccessFromFileURLs")
        } else {
            mcLog("[MC-IOS] allowFileAccessFromFileURLs missing - fonts may fall back to system fonts")
        }

        webView = WKWebView(frame: .zero, configuration: config)
        webView.translatesAutoresizingMaskIntoConstraints = false
        // HTML sudah guna env(safe-area-inset-top) sendiri; jangan tambah
        // inset lagi atau pulau dinamik turun dua kali.
        webView.scrollView.contentInsetAdjustmentBehavior = .never
        webView.scrollView.bounces = false
        webView.isOpaque = false
        webView.backgroundColor = .clear
        webView.navigationDelegate = self
        // Menu tekan-lama dimatikan: launcher bukan dokumen untuk dibaca.
        webView.allowsLinkPreview = false
        view.addSubview(webView)

        // Penuh skrin: tema CYBER kira sendiri takuk / Dynamic Island di kiri-kanan landskap
        // (--pad/--padr = env(safe-area-inset-left/right), viewport-fit=cover).
        NSLayoutConstraint.activate([
            webView.topAnchor.constraint(equalTo: view.topAnchor),
            webView.bottomAnchor.constraint(equalTo: view.bottomAnchor),
            webView.leadingAnchor.constraint(equalTo: view.leadingAnchor),
            webView.trailingAnchor.constraint(equalTo: view.trailingAnchor),
        ])

        // Jambatan MESTI dipasang SEBELUM HTML dimuatkan: index.html:217
        // membaca window.MCNative dan baris 501 memilih mod demo jika ia
        // tiada. Selepas muat, sudah terlambat.
        let dl = MCDownloader(dataRoot: MCConfig.dataDir,
                              privateDir: MCConfig.privateDir,
                              gpuType: MCConfig.gpuType)
        downloader = dl
        bridge = MCBridge(webView: webView, settings: settings, downloader: dl,
                          versionName: versionName, versionCode: versionCode)
        dl.listener = bridge
        // iOS menggantung app bila skrin dikunci. Muat turun data jauh
        // lebih lama daripada tamat masa auto-lock, jadi ia mesti dimatikan
        // SEMASA muat turun sahaja (bukan sepanjang masa - itu membazir
        // bateri pada skrin menu).
        bridge.onBusyChange = { [weak self] busy in
            UIApplication.shared.isIdleTimerDisabled = busy
            self?.updateBackgroundTask(busy)
            self?.webView?.evaluateJavaScript(
                "console.log('[MC-IOS] auto-lock disabled: \(busy)')",
                completionHandler: nil)
        }
        bridge.onPlay = { [weak self] nick, server in
            self?.onMain?(nick, server)
        }

        // PENTING: guna webView.configuration, BUKAN `config`. WKWebView
        // MENYALIN configuration semasa init(), jadi perubahan pada objek
        // `config` selepas itu tidak sampai ke WebView - skrip tidak
        // disuntik dan window.MCNative kekal tiada (mod demo senyap).
        installScripts()
        loadLauncher()
    }

    /// Skrip log dulu (supaya console.log dari skrip jambatan pun masuk
    /// log), kemudian jambatan dengan cache tetapan terkini.
    private func installScripts() {
        let ucc = webView.configuration.userContentController
        ucc.removeAllUserScripts()
        ucc.removeScriptMessageHandler(forName: MCLogJS.handlerName)
        ucc.add(logJS, name: MCLogJS.handlerName)
        ucc.addUserScript(MCLogJS.script())
        ucc.removeScriptMessageHandler(forName: MCBridge.handlerName)
        ucc.add(bridge, name: MCBridge.handlerName)
        ucc.addUserScript(bridge.userScript())
        ucc.addUserScript(MCSettingsIOS.script(hasMusic: hasMusic))
        MCSharedScripts.scripts().forEach { ucc.addUserScript($0) }
    }

    /// media/music.mp3 dalam bundle? (media/BACA.txt: "letak fail sendiri"). Tiada = tetapan muzik + butang bunyi
    /// tak berfungsi, jadi disorok.
    private var hasMusic: Bool {
        guard let res = Bundle.main.resourceURL else { return false }
        let f = res.appendingPathComponent("assets/launcher/media/music.mp3")
        return FileManager.default.fileExists(atPath: f.path)
    }

    override func viewDidAppear(_ animated: Bool) {
        super.viewDidAppear(animated)
        mcLog("[MC-IOS] launcher loaded")
    }

    override var supportedInterfaceOrientations: UIInterfaceOrientationMask { .landscape }
    override var preferredInterfaceOrientationForPresentation: UIInterfaceOrientation { .landscapeRight }
    override var prefersHomeIndicatorAutoHidden: Bool { true }
    override var prefersStatusBarHidden: Bool { true }

    /// Semasa muat turun: minta masa tambahan iOS bila app ke latar belakang (lebih kurang 30 s), supaya tukar app
    /// sekejap tak putuskan muat turun. Lepas tu iOS gantung app; buka semula = sambung dari .mcpart.
    private var backgroundTask: UIBackgroundTaskIdentifier = .invalid

    private func updateBackgroundTask(_ busy: Bool) {
        if busy, backgroundTask == .invalid {
            backgroundTask = UIApplication.shared.beginBackgroundTask(withName: "MALAYCITY download") { [weak self] in
                mcLog("[MC-IOS] iOS background time expired - download paused, it resumes when the app is opened")
                self?.endBackgroundTask()
            }
        } else if !busy {
            endBackgroundTask()
        }
    }

    private func endBackgroundTask() {
        if backgroundTask != .invalid {
            UIApplication.shared.endBackgroundTask(backgroundTask)
            backgroundTask = .invalid
        }
    }

    /// Lepas MAIN: henti muat turun, lepaskan WKWebView (proses WebContent
    /// tamat, memori untuk GTA) dan pulangkan auto-lock kepada enjin.
    func close() {
        endBackgroundTask()
        bridge?.release()
        downloader?.cancel()
        bridge?.onPlay = nil
        bridge?.onBusyChange = nil
        if let wv = webView {
            let ucc = wv.configuration.userContentController
            ucc.removeScriptMessageHandler(forName: MCBridge.handlerName)
            ucc.removeScriptMessageHandler(forName: MCLogJS.handlerName)
            ucc.removeAllUserScripts()
            wv.navigationDelegate = nil
            wv.stopLoading()
            wv.removeFromSuperview()
        }
        webView = nil
        UIApplication.shared.isIdleTimerDisabled = false
    }

    private func loadLauncher() {
        // Fail launcher dibundle ke MalayCity.app/assets/launcher/
        // (platform/ios/CMakeLists.txt, MACOSX_PACKAGE_LOCATION). Senarai
        // pendek dicuba dan yang dipakai dilog; kalau tiada satu pun padan,
        // skrin ralat senaraikan isi bundle sebenar - bukan skrin putih.
        guard let res = Bundle.main.resourceURL else {
            showMissingResource(tried: [])
            return
        }
        let candidates = [
            "assets/launcher/index.html",  // dijangka
            "launcher/index.html",
            "index.html",
        ]
        for rel in candidates {
            let url = res.appendingPathComponent(rel)
            if FileManager.default.fileExists(atPath: url.path) {
                let dir = url.deletingLastPathComponent()
                mcLog("[MC-IOS] index.html: \(rel) (bundle)")
                // allowingReadAccessTo: dir (BUKAN res) supaya media/bg.mp4
                // + media/music.mp3 dlm folder yg sama boleh dibaca tanpa
                // memberi akses ke seluruh bundle.
                webView.loadFileURL(url, allowingReadAccessTo: dir)
                return
            }
        }
        showMissingResource(tried: candidates)
    }

    /// Ralat nyata, bukan skrin kosong: senaraikan apa yang ada dlm bundle.
    private func showMissingResource(tried: [String]) {
        let res = Bundle.main.resourceURL
        let top = (try? FileManager.default.contentsOfDirectory(atPath: res?.path ?? ""))?
            .sorted() ?? []
        let launcherTop = (try? FileManager.default.contentsOfDirectory(
            atPath: res?.appendingPathComponent("assets/launcher").path ?? ""
        ))?.sorted() ?? []

        let msg = """
        index.html not found in the bundle.

        Tried: \(tried.isEmpty ? "(missing resourceURL)" : tried.joined(separator: ", "))
        Bundle root: \(top.joined(separator: ", "))
        assets/launcher: \(launcherTop.isEmpty ? "(missing)" : launcherTop.joined(separator: ", "))

        Check:
          1. platform/ios/launcher/assets/launcher/index.html exists in the repo
          2. platform/ios/CMakeLists.txt bundle launcher/assets (MACOSX_PACKAGE_LOCATION)
          3. CI: step "Package MalayCity.ipa" checks assets/launcher/index.html
        """
        let label = UITextView()
        label.translatesAutoresizingMaskIntoConstraints = false
        label.text = msg
        label.font = .monospacedSystemFont(ofSize: 12, weight: .regular)
        label.textColor = .white
        label.backgroundColor = .clear
        label.isEditable = false
        view.addSubview(label)
        NSLayoutConstraint.activate([
            label.topAnchor.constraint(equalTo: view.safeAreaLayoutGuide.topAnchor, constant: 20),
            label.bottomAnchor.constraint(equalTo: view.safeAreaLayoutGuide.bottomAnchor, constant: -20),
            label.leadingAnchor.constraint(equalTo: view.safeAreaLayoutGuide.leadingAnchor, constant: 16),
            label.trailingAnchor.constraint(equalTo: view.safeAreaLayoutGuide.trailingAnchor, constant: -16),
        ])
        mcLog("[MC-IOS] ERROR: \(msg)")
    }
}

extension LauncherViewController: WKNavigationDelegate {

    /// Launcher tiada pautan luar buat masa ini. Kalau ada, buka dlm Safari
    /// (bukan dlm WebView) - elak app jadi pelayar tak berkesudahan.
    func webView(
        _ webView: WKWebView,
        decidePolicyFor navigationAction: WKNavigationAction,
        decisionHandler: @escaping (WKNavigationActionPolicy) -> Void
    ) {
        guard let url = navigationAction.request.url else {
            decisionHandler(.cancel)
            return
        }
        if url.isFileURL {
            decisionHandler(.allow)
            return
        }
        UIApplication.shared.open(url)
        decisionHandler(.cancel)
    }

    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
        mcLog("[MC-IOS] didFinish \(webView.url?.lastPathComponent ?? "?")")
        // fon tema dimuat? (keputusan masuk log lewat console.log -> [JS])
        let checkFonts = """
        document.fonts && document.fonts.ready.then(function(){
          var a = [];
          document.fonts.forEach(function(f){ a.push(f.family + " " + f.weight + " " + f.status); });
          console.log("[MC-IOS] fonts: " + a.join(", "));
        });
        """
        webView.evaluateJavaScript(checkFonts, completionHandler: nil)
    }

    func webView(
        _ webView: WKWebView,
        didFail navigation: WKNavigation!,
        withError error: Error
    ) {
        mcLog("[MC-IOS] didFail: \(error)")
    }

    func webView(
        _ webView: WKWebView,
        didFailProvisionalNavigation navigation: WKNavigation!,
        withError error: Error
    ) {
        mcLog("[MC-IOS] didFailProvisional: \(error)")
    }

    /// Proses WebContent mati (memori rendah dll): tanpa ini skrin jadi
    /// kosong. Padanan onRenderProcessGone Android: muat semula launcher,
    /// dengan cache tetapan terkini dalam skrip jambatan.
    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) {
        mcLog("[MC-IOS] WebContent process died - launcher reloaded")
        installScripts()
        loadLauncher()
    }
}
