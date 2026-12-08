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
            var asal = console[level];
            console[level] = function(){
              post(level, arguments);
              if (asal) asal.apply(console, arguments);
            };
          });
          window.addEventListener("error", function(e){
            var fail = String(e.filename || "").split("/").pop();
            post("RALAT", [String(e.message) + " (" + fail + ":" + e.lineno + ")"]);
          });
          window.addEventListener("unhandledrejection", function(e){
            post("RALAT", ["promise: " + String(e.reason)]);
          });
        })();
        """
        return WKUserScript(source: js, injectionTime: .atDocumentStart,
                            forMainFrameOnly: true)
    }

    func userContentController(_ userContentController: WKUserContentController,
                               didReceive message: WKScriptMessage) {
        let teks = (message.body as? String) ?? String(describing: message.body)
        mcLog("[JS] " + String(teks.prefix(2000)))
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
        mcLog("[MC-IOS] launcher: versi \(versionName) (\(versionCode)), data \(MCConfig.dataDir.path), "
              + "tekstur \(MCConfig.allGPUTextures ? "semua" : MCConfig.gpuType)")

        let settings = MCSettings(dataRoot: MCConfig.dataDir)

        let config = WKWebViewConfiguration()
        // Audio launcher (media/music.mp3) mesti main tanpa gestur pengguna
        // dlm WebView; di iOS ini dikawal oleh WKWebView, bukan Info.plist.
        config.allowsInlineMediaPlayback = true
        config.mediaTypesRequiringUserActionForPlayback = []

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

        // Landskap: takuk / Dynamic Island di kiri atau kanan, dan index.html
        // cuma kira env(safe-area-inset-top). Jadi WebView duduk dalam kawasan
        // selamat kiri-kanan (jalur tepi ikut warna latar launcher) dan penuh
        // atas-bawah.
        NSLayoutConstraint.activate([
            webView.topAnchor.constraint(equalTo: view.topAnchor),
            webView.bottomAnchor.constraint(equalTo: view.bottomAnchor),
            webView.leadingAnchor.constraint(equalTo: view.safeAreaLayoutGuide.leadingAnchor),
            webView.trailingAnchor.constraint(equalTo: view.safeAreaLayoutGuide.trailingAnchor),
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
            self?.webView?.evaluateJavaScript(
                "console.log('[MC-IOS] auto-lock dimatikan: \(busy)')",
                completionHandler: nil)
        }
        bridge.onPlay = { [weak self] nick, server in
            self?.onMain?(nick, server)
        }

        // PENTING: guna webView.configuration, BUKAN `config`. WKWebView
        // MENYALIN configuration semasa init(), jadi perubahan pada objek
        // `config` selepas itu tidak sampai ke WebView - skrip tidak
        // disuntik dan window.MCNative kekal tiada (mod demo senyap).
        pasangSkrip()
        loadLauncher()
    }

    /// Skrip log dulu (supaya console.log dari skrip jambatan pun masuk
    /// log), kemudian jambatan dengan cache tetapan terkini.
    private func pasangSkrip() {
        let ucc = webView.configuration.userContentController
        ucc.removeAllUserScripts()
        ucc.removeScriptMessageHandler(forName: MCLogJS.handlerName)
        ucc.add(logJS, name: MCLogJS.handlerName)
        ucc.addUserScript(MCLogJS.script())
        ucc.removeScriptMessageHandler(forName: MCBridge.handlerName)
        ucc.add(bridge, name: MCBridge.handlerName)
        ucc.addUserScript(bridge.userScript())
    }

    override func viewDidAppear(_ animated: Bool) {
        super.viewDidAppear(animated)
        mcLog("[MC-IOS] launcher dimuatkan")
    }

    override var supportedInterfaceOrientations: UIInterfaceOrientationMask { .landscape }
    override var preferredInterfaceOrientationForPresentation: UIInterfaceOrientation { .landscapeRight }
    override var prefersHomeIndicatorAutoHidden: Bool { true }
    override var prefersStatusBarHidden: Bool { true }

    /// Lepas MAIN: henti muat turun, lepaskan WKWebView (proses WebContent
    /// tamat, memori untuk GTA) dan pulangkan auto-lock kepada enjin.
    func tutup() {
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
        index.html tidak dijumpai dlm bundle.

        Dicuba: \(tried.isEmpty ? "(tiada resourceURL)" : tried.joined(separator: ", "))
        Bundle root: \(top.joined(separator: ", "))
        assets/launcher: \(launcherTop.isEmpty ? "(tiada)" : launcherTop.joined(separator: ", "))

        Semak:
          1. platform/ios/launcher/assets/launcher/index.html wujud dalam repo
          2. platform/ios/CMakeLists.txt bundle launcher/assets (MACOSX_PACKAGE_LOCATION)
          3. CI: langkah "Bungkus MalayCity.ipa" semak assets/launcher/index.html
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
        mcLog("[MC-IOS] RALAT: \(msg)")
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
        mcLog("[MC-IOS] proses WebContent mati - launcher dimuat semula")
        pasangSkrip()
        loadLauncher()
    }
}
