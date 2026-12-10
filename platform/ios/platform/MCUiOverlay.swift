// Swift, platform/ios/platform/MCUiOverlay.swift, iOS arm64.
// Lapisan UI dalam game (SA-MP ON): WKWebView lutsinar atas paparan GL SDL yang muat HTML mcui
// (MalayCity.app/assets/mcui/index.html, dari mc/ui/mcui, sama dengan WebView app Android lama).
//
// Jambatan sama dengan Android (McUi.java):
//   JS -> native: window.mcNative.send(ev, json) / setModal(bool) / setHot(x, y, w, h) / showIme()
//   native -> JS: MC.recv(ev, data)   (mc_ui_send dari mc/samp, thread apa pun)
//   mc_ui_show(0/1): sorok seluruh lapisan bila menu GTA terbuka (mc/samp/game_mobile/doors.cpp)
// Sentuhan: WebView ambil sentuhan HANYA dalam kawasan panas (setHot, pecahan skrin, contoh pulau) atau bila modal
// terbuka (setModal). Tempat lain hitTest pulang nil, jadi sentuhan terus ke paparan SDL (kawalan game).
import UIKit
import WebKit

private final class MCUiWebView: WKWebView {
    var modal = false
    var hotRect = CGRect.zero  // pecahan skrin 0-1 (mcui updHot)

    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        if !modal {
            let b = bounds
            let r = CGRect(x: hotRect.minX * b.width, y: hotRect.minY * b.height,
                           width: hotRect.width * b.width, height: hotRect.height * b.height)
            if r.width <= 0 || r.height <= 0 || !r.contains(point) {
                return nil
            }
        }
        return super.hitTest(point, with: event)
    }
}

private final class MCUiOverlay: NSObject, WKScriptMessageHandler, WKNavigationDelegate {
    static let shared = MCUiOverlay()
    static let handlerName = "mcui"

    private var webView: MCUiWebView?
    private var loaded = false
    private var queued: [String] = []
    private var hidden = false  // mc_ui_show(0): menu GTA terbuka

    private static let shim = """
    (function(){
      function post(o){ try { window.webkit.messageHandlers.mcui.postMessage(o); } catch(e) {} }
      window.mcNative = {
        send: function(ev, json){ post({f:"send", ev:String(ev), a:(json == null ? "[]" : String(json))}); },
        setModal: function(m){ post({f:"modal", v:!!m}); },
        setHot: function(x, y, w, h){ post({f:"hot", x:+x || 0, y:+y || 0, w:+w || 0, h:+h || 0}); },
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

        let wv = MCUiWebView(frame: parent.bounds, configuration: config)
        wv.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        wv.isOpaque = false
        wv.backgroundColor = .clear
        wv.scrollView.backgroundColor = .clear
        wv.scrollView.isScrollEnabled = false
        wv.scrollView.bounces = false
        wv.scrollView.contentInsetAdjustmentBehavior = .never
        wv.navigationDelegate = self
        if #available(iOS 16.4, *) {
            wv.isInspectable = true
        }
        wv.isHidden = hidden
        parent.addSubview(wv)
        webView = wv
        // akses baca ke assets/: mcui guna fon ../launcher/media/fonts
        wv.loadFileURL(url, allowingReadAccessTo: url.deletingLastPathComponent().deletingLastPathComponent())
        mcLog("[MC-IOS] mcui: transparent WebView installed \(Int(parent.bounds.width))x\(Int(parent.bounds.height)) points, "
              + "touches pass through to the game except UI areas")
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
            webView?.hotRect = CGRect(x: n("x"), y: n("y"), width: n("w"), height: n("h"))
        case "ime":
            mcLog("[MC-IOS] mcui: showIme (chat keyboard: phase S4)")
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
        webView.reload()
    }
}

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
