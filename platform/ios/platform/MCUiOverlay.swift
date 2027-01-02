// Swift, platform/ios/platform/MCUiOverlay.swift, iOS arm64.
// Lapisan UI dalam game (SA-MP ON): WKWebView lutsinar atas paparan GL SDL yang muat HTML mcui
// (MalayCity.app/assets/mcui/index.html, dari source/ui/mcui, sama dengan WebView app Android lama).
//
// Jambatan sama dengan Android (McUi.java):
//   JS -> native: window.mcNative.send(ev, json) / setModal(bool) / setHot(x, y, w, h) / setHots(json) / showIme()
//   native -> JS: MC.recv(ev, data)   (mc_ui_send dari source/samp, thread apa pun)
//   mc_ui_show(0/1): sorok seluruh lapisan bila menu GTA terbuka (source/samp/game_mobile/doors.cpp)
// Sentuhan: WebView ambil sentuhan HANYA dalam kawasan panas (setHot / setHots, pecahan skrin, contoh pulau + teks log
// chat S4) atau bila modal terbuka (setModal). Tempat lain hitTest pulang nil, jadi sentuhan terus ke paparan SDL
// (kawalan game). S4: tinggi papan kekunci iOS ke mcui (MC.recv "kbh", pecahan skrin) supaya bar chat duduk atas
// papan kekunci; skrol WebView dikunci (iOS cuba tatal halaman untuk tunjuk input).
import UIKit
import WebKit

private final class MCUiWebView: WKWebView {
    var modal = false {
        didSet { NotificationCenter.default.post(name: mcUiPanelChanged, object: nil) }
    }
    var hotRects: [CGRect] = []  // pecahan skrin 0-1 (mcui updHot)

    // takuk / pulau dinamik diketahui atau berubah (tetingkap baru, telefon dipusing)
    override func safeAreaInsetsDidChange() {
        super.safeAreaInsetsDidChange()
        MCUiOverlay.measureSides(self)
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        MCUiOverlay.measureSides(self)
    }

    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        if !modal {
            let b = bounds
            let inside = hotRects.contains { h in
                let r = CGRect(x: h.minX * b.width, y: h.minY * b.height, width: h.width * b.width,
                               height: h.height * b.height)
                return r.width > 0 && r.height > 0 && r.contains(point)
            }
            if !inside {
                return nil
            }
        }
        return super.hitTest(point, with: event)
    }
}

private final class MCUiOverlay: NSObject, WKScriptMessageHandler, WKNavigationDelegate, UIScrollViewDelegate {
    static let shared = MCUiOverlay()
    static let handlerName = "mcui"

    private(set) var webView: MCUiWebView?
    private var loaded = false
    private var queued: [String] = []
    private var hidden = false  // mc_ui_show(0): menu GTA terbuka
    // bahagian lebar skrin yang tertutup di satu sisi: ditulis thread UI, dibaca thread game (mc_samp_platform_side_inset)
    private(set) static var sideInset: Float = 0

    static func measureSides(_ view: UIView) {
        let width = view.bounds.width
        guard width > view.bounds.height else { return }  // belum landskap: tepi atas / bawah telefon
        let covered = Float(max(view.safeAreaInsets.left, view.safeAreaInsets.right) / width)
        if covered != sideInset {
            sideInset = covered
            mcLog("[MC-IOS] mcui: \(Int(view.bounds.width))x\(Int(view.bounds.height)) points, safe area left \(Int(view.safeAreaInsets.left))"
                  + " right \(Int(view.safeAreaInsets.right)) bottom \(Int(view.safeAreaInsets.bottom))")
        }
    }

    private static let shim = """
    (function(){
      function post(o){ try { window.webkit.messageHandlers.mcui.postMessage(o); } catch(e) {} }
      window.mcNative = {
        send: function(ev, json){ post({f:"send", ev:String(ev), a:(json == null ? "[]" : String(json))}); },
        setModal: function(m){ post({f:"modal", v:!!m}); },
        setHot: function(x, y, w, h){ post({f:"hot", x:+x || 0, y:+y || 0, w:+w || 0, h:+h || 0}); },
        setHots: function(json){ post({f:"hots", r:String(json)}); },
        showIme: function(){ post({f:"ime"}); }
      };
      var orig = console.log;
      console.log = function(){
        try { post({f:"log", t:Array.prototype.slice.call(arguments).join(" ")}); } catch(e) {}
        try { orig.apply(console, arguments); } catch(e) {}
      };
      window.addEventListener("error", function(e){
        post({f:"log", t:"JS error: " + e.message + " (" + (e.filename || "") + ":" + (e.lineno || 0) + ")"});
      });
    })();
    """

    func install(in window: UIWindow) {
        guard webView == nil else { return }
        guard let parent = window.rootViewController?.view else {
            mcLog("[MC-IOS] mcui: SDL window has no view, UI not installed")
            return
        }
        guard let url = Bundle.main.url(forResource: "index", withExtension: "html", subdirectory: "assets/mcui") else {
            mcLog("[MC-IOS] mcui: assets/mcui/index.html missing from the bundle, UI not installed")
            return
        }
        let config = WKWebViewConfiguration()
        let ucc = config.userContentController
        ucc.add(self, name: Self.handlerName)
        ucc.addUserScript(WKUserScript(source: Self.shim, injectionTime: .atDocumentStart, forMainFrameOnly: true))
        config.allowsInlineMediaPlayback = true
        config.mediaTypesRequiringUserActionForPlayback = []
        config.defaultWebpagePreferences.preferredContentMode = .mobile  // iPad: <meta viewport> dipakai macam di iPhone

        let wv = MCUiWebView(frame: parent.bounds, configuration: config)
        wv.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        wv.isOpaque = false
        wv.backgroundColor = .clear
        wv.scrollView.backgroundColor = .clear
        wv.scrollView.isScrollEnabled = false
        wv.scrollView.bounces = false
        wv.scrollView.contentInsetAdjustmentBehavior = .never
        wv.scrollView.delegate = self
        wv.navigationDelegate = self
        if #available(iOS 16.4, *) {
            wv.isInspectable = true
        }
        wv.isHidden = hidden
        parent.addSubview(wv)
        webView = wv
        // akses baca ke assets/: mcui guna fon ../launcher/media/fonts
        wv.loadFileURL(url, allowingReadAccessTo: url.deletingLastPathComponent().deletingLastPathComponent())
        let center = NotificationCenter.default
        center.addObserver(self, selector: #selector(keyboardChange(_:)),
                           name: UIResponder.keyboardWillChangeFrameNotification, object: nil)
        center.addObserver(self, selector: #selector(keyboardHide(_:)),
                           name: UIResponder.keyboardWillHideNotification, object: nil)
        mcLog("[MC-IOS] mcui: transparent WebView installed \(Int(parent.bounds.width))x\(Int(parent.bounds.height)) points, "
              + "touches pass through to the game except UI areas")
    }

    // S4: tinggi papan kekunci (termasuk bar cadangan) sebagai pecahan tinggi WebView -> mcui kbh (bar chat atas papan)
    @objc private func keyboardChange(_ note: Notification) {
        guard let wv = webView, let end = note.userInfo?[UIResponder.keyboardFrameEndUserInfoKey] as? CGRect else { return }
        let frame = wv.convert(end, from: nil)
        let height = max(0, wv.bounds.maxY - frame.minY)
        sendKeyboard(height >= 1 && wv.bounds.height > 0 ? height / wv.bounds.height : 0)
    }

    @objc private func keyboardHide(_ note: Notification) {
        sendKeyboard(0)
    }

    private var lastKeyboard: CGFloat = -1

    private func sendKeyboard(_ fraction: CGFloat) {
        let f = (fraction * 1000).rounded() / 1000
        if f == lastKeyboard { return }
        lastKeyboard = f
        mcLog("[MC-IOS] mcui: keyboard \(Int(f * 100))% of the screen")
        send(ev: "kbh", json: String(format: "%.3f", Double(f)))
    }

    // iOS tatal WebView untuk tunjuk input yang difokus: lapisan UI mesti kekal di tempat (bar chat diletak oleh mcui)
    func scrollViewDidScroll(_ scrollView: UIScrollView) {
        if scrollView.contentOffset != .zero {
            scrollView.contentOffset = .zero
        }
    }

    // Sorok/tunjuk seluruh lapisan (menu GTA terbuka). Tersorok: hitTest tak dipanggil, sentuhan terus ke game.
    func show(_ visible: Bool) {
        hidden = !visible
        webView?.isHidden = hidden
    }

    func send(ev: String, json: String) {
        let evJs = MCBridge.jsonQuote(ev)
        let js = "window.MC&&MC.recv(\(evJs),\(json))"
        if loaded {
            webView?.evaluateJavaScript(js) { _, jsError in
                if let jsError {
                    mcLog("[MC-IOS] mcui: MC.recv(\(ev)) failed: \(jsError.localizedDescription)")
                }
            }
        } else if queued.count < 256 {
            queued.append(js)
        }
    }

    func userContentController(_ ucc: WKUserContentController, didReceive message: WKScriptMessage) {
        guard let o = message.body as? [String: Any], let f = o["f"] as? String else { return }
        switch f {
        case "send":
            let ev = o["ev"] as? String ?? ""
            let a = o["a"] as? String ?? "[]"
            mc_ui_receive(ev, a)
        case "modal":
            webView?.modal = o["v"] as? Bool ?? false
        case "hot":
            func n(_ k: String) -> CGFloat { CGFloat((o[k] as? NSNumber)?.doubleValue ?? 0) }
            webView?.hotRects = [CGRect(x: n("x"), y: n("y"), width: n("w"), height: n("h"))]
        case "hots":
            // [[x, y, w, h], ...] pecahan skrin (pulau / butang pilih kelas + teks log chat)
            let text = o["r"] as? String ?? "[]"
            if let data = text.data(using: .utf8),
               let list = try? JSONSerialization.jsonObject(with: data) as? [[NSNumber]] {
                webView?.hotRects = list.compactMap { v in
                    v.count == 4 ? CGRect(x: CGFloat(v[0].doubleValue), y: CGFloat(v[1].doubleValue),
                                          width: CGFloat(v[2].doubleValue), height: CGFloat(v[3].doubleValue)) : nil
                }
            }
        case "ime":
            break  // Android sahaja (iOS: papan kekunci keluar bila input difokus dalam ketikan)
        case "log":
            mcLog("[MC-IOS] mcui JS: \(o["t"] as? String ?? "")")
        default:
            break
        }
    }

    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
        loaded = true
        mcLog("[MC-IOS] mcui: index.html loaded, \(queued.count) queued messages sent")
        let all = queued
        queued.removeAll()
        for js in all {
            webView.evaluateJavaScript(js, completionHandler: nil)
        }
    }

    func webView(_ webView: WKWebView, didFail navigation: WKNavigation!, withError error: Error) {
        mcLog("[MC-IOS] mcui: load failed: \(error.localizedDescription)")
    }

    func webView(_ webView: WKWebView, didFailProvisionalNavigation navigation: WKNavigation!,
                 withError error: Error) {
        mcLog("[MC-IOS] mcui: open failed: \(error.localizedDescription)")
    }

    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) {
        // proses WebContent dibunuh iOS (memori): muat semula; mcui hantar "ready" dan SA-MP hantar keadaan semula
        mcLog("[MC-IOS] mcui: WebView process ended, reloading")
        loaded = false
        self.webView?.modal = false
        webView.reload()
    }
}

// Untuk halaman dari server (web/MCWebPages.swift): mereka di bawah lapisan ni, kecuali yang difokus semasa tiada panel terbuka
var mcUiView: UIView? { MCUiOverlay.shared.webView }
var mcUiPanelOpen: Bool { MCUiOverlay.shared.webView?.modal ?? false }
let mcUiPanelChanged = Notification.Name("MCUiPanelChanged")

@_cdecl("mc_ui_install")
public func mcUiInstall(_ window: UnsafeMutableRawPointer?) {
    guard let window else { return }
    let w = Unmanaged<UIWindow>.fromOpaque(window).takeUnretainedValue()
    if Thread.isMainThread {
        MCUiOverlay.shared.install(in: w)
    } else {
        DispatchQueue.main.async { MCUiOverlay.shared.install(in: w) }
    }
}

@_cdecl("mc_samp_platform_side_inset")
public func mcSampPlatformSideInset() -> Float {
    return MCUiOverlay.sideInset
}

@_cdecl("mc_ui_send")
public func mcUiSend(_ ev: UnsafePointer<CChar>?, _ json: UnsafePointer<CChar>?) {
    guard let ev, let json else { return }
    let e = String(cString: ev)
    let j = String(cString: json)
    DispatchQueue.main.async { MCUiOverlay.shared.send(ev: e, json: j) }
}

@_cdecl("mc_ui_show")
public func mcUiShow(_ visible: Int32) {
    let n = visible != 0
    DispatchQueue.main.async { MCUiOverlay.shared.show(n) }
}
