// Swift, platform/ios/platform/MCUiLapisan.swift, iOS arm64.
// Lapisan UI dalam game (SA-MP ON): WKWebView lutsinar atas paparan GL SDL yang muat HTML mcui
// (MalayCity.app/assets/mcui/index.html, dari mc/ui/mcui, sama dengan WebView app Android lama).
//
// Jambatan sama dengan Android (McUi.java):
//   JS -> native: window.mcNative.send(ev, json) / setModal(bool) / setHot(x, y, w, h) / showIme()
//   native -> JS: MC.recv(ev, data)   (mc_ui_hantar dari mc/samp, thread apa pun)
//   mc_ui_tunjuk(0/1): sorok seluruh lapisan bila menu GTA terbuka (mc/samp/game_mobile/pintu.cpp)
// Sentuhan: WebView ambil sentuhan HANYA dalam kawasan panas (setHot, pecahan skrin, contoh pulau) atau bila modal
// terbuka (setModal). Tempat lain hitTest pulang nil, jadi sentuhan terus ke paparan SDL (kawalan game).
import UIKit
import WebKit

private final class MCUiWebView: WKWebView {
    var modal = false
    var panas = CGRect.zero  // pecahan skrin 0-1 (mcui updHot)

    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        if !modal {
            let b = bounds
            let r = CGRect(x: panas.minX * b.width, y: panas.minY * b.height,
                           width: panas.width * b.width, height: panas.height * b.height)
            if r.width <= 0 || r.height <= 0 || !r.contains(point) {
                return nil
            }
        }
        return super.hitTest(point, with: event)
    }
}

private final class MCUiLapisan: NSObject, WKScriptMessageHandler, WKNavigationDelegate {
    static let shared = MCUiLapisan()
    static let handlerName = "mcui"

    private var webView: MCUiWebView?
    private var dimuat = false
    private var beratur: [String] = []
    private var tersorok = false  // mc_ui_tunjuk(0): menu GTA terbuka

    private static let shim = """
    (function(){
      function kirim(o){ try { window.webkit.messageHandlers.mcui.postMessage(o); } catch(e) {} }
      window.mcNative = {
        send: function(ev, json){ kirim({f:"send", ev:String(ev), a:(json == null ? "[]" : String(json))}); },
        setModal: function(m){ kirim({f:"modal", v:!!m}); },
        setHot: function(x, y, w, h){ kirim({f:"hot", x:+x || 0, y:+y || 0, w:+w || 0, h:+h || 0}); },
        showIme: function(){ kirim({f:"ime"}); }
      };
      var asal = console.log;
      console.log = function(){
        try { kirim({f:"log", t:Array.prototype.slice.call(arguments).join(" ")}); } catch(e) {}
        try { asal.apply(console, arguments); } catch(e) {}
      };
      window.addEventListener("error", function(e){
        kirim({f:"log", t:"ralat JS: " + e.message + " (" + (e.filename || "") + ":" + (e.lineno || 0) + ")"});
      });
    })();
    """

    func pasang(dalam window: UIWindow) {
        guard webView == nil else { return }
        guard let induk = window.rootViewController?.view else {
            mcLog("[MC-IOS] mcui: tetingkap SDL tiada paparan, UI tak dipasang")
            return
        }
        guard let url = Bundle.main.url(forResource: "index", withExtension: "html", subdirectory: "assets/mcui") else {
            mcLog("[MC-IOS] mcui: assets/mcui/index.html tiada dalam bundle, UI tak dipasang")
            return
        }
        let config = WKWebViewConfiguration()
        let ucc = config.userContentController
        ucc.add(self, name: Self.handlerName)
        ucc.addUserScript(WKUserScript(source: Self.shim, injectionTime: .atDocumentStart, forMainFrameOnly: true))
        config.allowsInlineMediaPlayback = true
        config.mediaTypesRequiringUserActionForPlayback = []

        let wv = MCUiWebView(frame: induk.bounds, configuration: config)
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
        wv.isHidden = tersorok
        induk.addSubview(wv)
        webView = wv
        // akses baca ke assets/: mcui guna fon ../launcher/media/fonts
        wv.loadFileURL(url, allowingReadAccessTo: url.deletingLastPathComponent().deletingLastPathComponent())
        mcLog("[MC-IOS] mcui: WebView lutsinar dipasang \(Int(induk.bounds.width))x\(Int(induk.bounds.height)) titik, "
              + "sentuhan lalu ke game kecuali kawasan UI")
    }

    // Sorok/tunjuk seluruh lapisan (menu GTA terbuka). Tersorok: hitTest tak dipanggil, sentuhan terus ke game.
    func tunjuk(_ nampak: Bool) {
        tersorok = !nampak
        webView?.isHidden = tersorok
    }

    func hantar(ev: String, json: String) {
        let evJs = MCBridge.jsonQuote(ev)
        let js = "window.MC&&MC.recv(\(evJs),\(json))"
        if dimuat {
            webView?.evaluateJavaScript(js) { _, ralat in
                if let ralat {
                    mcLog("[MC-IOS] mcui: MC.recv(\(ev)) gagal: \(ralat.localizedDescription)")
                }
            }
        } else if beratur.count < 256 {
            beratur.append(js)
        }
    }

    func userContentController(_ ucc: WKUserContentController, didReceive message: WKScriptMessage) {
        guard let o = message.body as? [String: Any], let f = o["f"] as? String else { return }
        switch f {
        case "send":
            let ev = o["ev"] as? String ?? ""
            let a = o["a"] as? String ?? "[]"
            mc_ui_terima(ev, a)
        case "modal":
            webView?.modal = o["v"] as? Bool ?? false
        case "hot":
            func n(_ k: String) -> CGFloat { CGFloat((o[k] as? NSNumber)?.doubleValue ?? 0) }
            webView?.panas = CGRect(x: n("x"), y: n("y"), width: n("w"), height: n("h"))
        case "ime":
            mcLog("[MC-IOS] mcui: showIme (papan kekunci chat: fasa S4)")
        case "log":
            mcLog("[MC-IOS] mcui JS: \(o["t"] as? String ?? "")")
        default:
            break
        }
    }

    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
        dimuat = true
        mcLog("[MC-IOS] mcui: index.html dimuat, \(beratur.count) mesej beratur dihantar")
        let semua = beratur
        beratur.removeAll()
        for js in semua {
            webView.evaluateJavaScript(js, completionHandler: nil)
        }
    }

    func webView(_ webView: WKWebView, didFail navigation: WKNavigation!, withError error: Error) {
        mcLog("[MC-IOS] mcui: gagal muat: \(error.localizedDescription)")
    }

    func webView(_ webView: WKWebView, didFailProvisionalNavigation navigation: WKNavigation!,
                 withError error: Error) {
        mcLog("[MC-IOS] mcui: gagal buka: \(error.localizedDescription)")
    }

    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) {
        // proses WebContent dibunuh iOS (memori): muat semula; mcui hantar "ready" dan SA-MP hantar keadaan semula
        mcLog("[MC-IOS] mcui: proses WebView tamat, muat semula")
        dimuat = false
        webView.reload()
    }
}

@_cdecl("mc_ui_pasang")
public func mcUiPasang(_ window: UnsafeMutableRawPointer?) {
    guard let window else { return }
    let w = Unmanaged<UIWindow>.fromOpaque(window).takeUnretainedValue()
    if Thread.isMainThread {
        MCUiLapisan.shared.pasang(dalam: w)
    } else {
        DispatchQueue.main.async { MCUiLapisan.shared.pasang(dalam: w) }
    }
}

@_cdecl("mc_ui_hantar")
public func mcUiHantar(_ ev: UnsafePointer<CChar>?, _ json: UnsafePointer<CChar>?) {
    guard let ev, let json else { return }
    let e = String(cString: ev)
    let j = String(cString: json)
    DispatchQueue.main.async { MCUiLapisan.shared.hantar(ev: e, json: j) }
}

@_cdecl("mc_ui_tunjuk")
public func mcUiTunjuk(_ nampak: Int32) {
    let n = nampak != 0
    DispatchQueue.main.async { MCUiLapisan.shared.tunjuk(n) }
}
