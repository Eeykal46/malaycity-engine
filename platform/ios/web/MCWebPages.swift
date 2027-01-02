// Swift, platform/ios/web/MCWebPages.swift, iOS arm64.
// Halaman web atas game (source/malaycity/include/mc_web.h): satu WKWebView lutsinar setiap halaman, di antara gambar game dan mcui. Halaman
// yang difokus naik ke atas mcui dan memegang setiap sentuhan, kecuali semasa panel mcui (chat, dialog) terbuka.
// Padanan WebPages.java + WebPage.java Android. Arahan datang dari thread game, semuanya dijalankan dalam thread UI mengikut urutan.
import UIKit
import WebKit

private final class MCPageView: WKWebView {
    var takesTouches = false

    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        takesTouches ? super.hitTest(point, with: event) : nil
    }
}

private final class MCWebPage: NSObject, WKNavigationDelegate, WKUIDelegate, UIScrollViewDelegate {
    private static let mostRestarts = 5

    let number: Int32
    let view: MCPageView
    private var address: String
    private var shown = false
    private var covered: Bool
    private var broken = false     // tak dapat dimuat: halaman lama jangan terus nampak
    private var opened = false     // sesuatu pernah siap dimuat
    private var status: Int32 = 200  // 0 = halaman http yang server belum menjawab
    private var back = false         // history.back(): dari ingatan, tanpa jawapan server
    private var restarts = 0
    private var asking: [(Bool) -> Void] = []     // mikrofon: menunggu jawapan pemain
    private var box: UIAlertController?           // alert, confirm atau prompt yang sedang terbuka
    private var boxClosed: (() -> Void)?

    init(number: Int32, address: String, covered: Bool, settings: WKWebViewConfiguration) {
        self.number = number
        self.address = address
        self.covered = covered
        view = MCPageView(frame: .zero, configuration: settings)
        super.init()
        view.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        view.isOpaque = false
        view.backgroundColor = .clear
        view.scrollView.backgroundColor = .clear
        view.scrollView.bounces = false
        view.scrollView.showsVerticalScrollIndicator = false
        view.scrollView.showsHorizontalScrollIndicator = false
        view.scrollView.contentInsetAdjustmentBehavior = .never
        view.scrollView.delegate = self
        view.allowsLinkPreview = false
        view.navigationDelegate = self
        view.uiDelegate = self
        apply()
    }

    func load(_ address: String) {
        self.address = address
        closeBox()
        // ruang dan huruf bukan Latin: pelayar menukarnya sendiri, URL iOS lama menolak
        var good = CharacterSet.urlQueryAllowed
        good.insert(charactersIn: "%#[]")
        guard let url = URL(string: address) ?? URL(string: address.addingPercentEncoding(withAllowedCharacters: good) ?? "") else {
            mcLog("[MC-IOS] cef: not an address: \(address)")
            return fail()
        }
        view.load(URLRequest(url: url))
    }

    func show(_ on: Bool) {
        shown = on
        apply()
    }

    func cover(_ on: Bool) {
        covered = on
        apply()
    }

    // WKWebView tiada suis bunyi untuk satu halaman: cef.js menyenyapkannya
    private func apply() {
        view.isHidden = !shown || broken || covered
        script("window.__mcCef&&__mcCef.silence(\(!shown || covered))")
    }

    func script(_ text: String) {
        view.evaluateJavaScript(text, completionHandler: nil)
    }

    // Web Inspector Safari di Mac, lewat kabel
    func tools(_ on: Bool) {
        if #available(iOS 16.4, *) {
            view.isInspectable = on
        }
    }

    // Jawapan pemain kepada soalan mikrofon. Kebenaran iOS untuk app ditanya oleh iOS sendiri
    func answer(_ yes: Bool) {
        asking.forEach { $0(yes) }
        asking = []
    }

    func close() {
        answer(false)
        closeBox()
        view.uiDelegate = nil
        view.navigationDelegate = nil
        view.scrollView.delegate = nil
        view.stopLoading()
        view.removeFromSuperview()
    }

    // iOS menatal halaman supaya kotak yang ditaip nampak, tapi tak selalu mengembalikannya
    func keyboardGone() {
        let scroll = view.scrollView, lowest = max(0, scroll.contentSize.height - scroll.bounds.height)
        if scroll.contentOffset.y > lowest {
            scroll.setContentOffset(CGPoint(x: scroll.contentOffset.x, y: lowest), animated: true)
        }
    }

    func scrollViewWillBeginZooming(_ scrollView: UIScrollView, with view: UIView?) {
        scrollView.pinchGestureRecognizer?.isEnabled = false
    }

    // ---- alert, confirm, prompt, mikrofon. Skrip halaman menunggu jawapannya, dan WebKit menghentikan app kalau ia tak pernah sampai

    private func ask(_ message: String, text: String? = nil, cancel: Bool, answer: @escaping (Bool, String?) -> Void) {
        closeBox()
        guard !view.isHidden, var screen = view.window?.rootViewController else { return answer(false, nil) }
        while let above = screen.presentedViewController, !above.isBeingDismissed {
            screen = above
        }
        let new = UIAlertController(title: view.url?.host, message: message, preferredStyle: .alert)
        let done = { [weak self, weak new] (yes: Bool) -> Void in
            self?.box = nil
            self?.boxClosed = nil
            answer(yes, yes ? new?.textFields?.first?.text : nil)
        }
        if let text = text {
            new.addTextField { $0.text = text }
        }
        if cancel {
            new.addAction(UIAlertAction(title: "Cancel", style: .cancel) { _ in done(false) })
        }
        new.addAction(UIAlertAction(title: "OK", style: .default) { _ in done(true) })
        box = new
        boxClosed = { done(false) }
        screen.present(new, animated: true)
        if new.presentingViewController == nil {
            done(false)
        }
    }

    private func closeBox() {
        box?.dismiss(animated: false)
        boxClosed?()
    }

    func webView(_ webView: WKWebView, runJavaScriptAlertPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping () -> Void) {
        ask(message, cancel: false) { _, _ in completionHandler() }
    }

    func webView(_ webView: WKWebView, runJavaScriptConfirmPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (Bool) -> Void) {
        ask(message, cancel: true) { yes, _ in completionHandler(yes) }
    }

    func webView(_ webView: WKWebView, runJavaScriptTextInputPanelWithPrompt prompt: String, defaultText: String?, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (String?) -> Void) {
        ask(prompt, text: defaultText ?? "", cancel: true) { _, text in completionHandler(text) }
    }

    @available(iOS 15.0, *)
    func webView(_ webView: WKWebView, requestMediaCapturePermissionFor origin: WKSecurityOrigin, initiatedByFrame frame: WKFrameInfo, type: WKMediaCaptureType,
                 decisionHandler: @escaping (WKPermissionDecision) -> Void) {
        guard type == .microphone else { return decisionHandler(.deny) }
        asking.append { decisionHandler($0 ? .grant : .deny) }
        let port = origin.port == 0 ? "" : ":\(origin.port)"
        mc_web_said(number, "ask\nmicrophone\n\(origin.`protocol`)://\(origin.host)\(port)")
    }

    // ---- muatan

    private func fail() {
        broken = true
        apply()
        mc_web_loaded(number, 0)
    }

    func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        // pautan ke app lain (tel:, itms-apps:) tak dibuka dari halaman server
        let good = ["http", "https", "data", "about", "blob"].contains(action.request.url?.scheme?.lowercased() ?? "")
        if good && action.targetFrame?.isMainFrame == true {
            back = action.navigationType == .backForward
        }
        decisionHandler(good ? .allow : .cancel)
    }

    func webView(_ webView: WKWebView, didStartProvisionalNavigation navigation: WKNavigation!) {
        status = !back && ["http", "https"].contains(webView.url?.scheme?.lowercased() ?? "http") ? 0 : 200
    }

    func webView(_ webView: WKWebView, decidePolicyFor response: WKNavigationResponse, decisionHandler: @escaping (WKNavigationResponsePolicy) -> Void) {
        if response.isForMainFrame, let http = response.response as? HTTPURLResponse {
            status = Int32(http.statusCode)
        }
        decisionHandler(.allow)
    }

    func webView(_ webView: WKWebView, didCommit navigation: WKNavigation!) {
        broken = false
        apply()
    }

    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
        if status == 0 {  // port yang WebKit larang: halaman kosong, tanpa ralat
            mcLog("[MC-IOS] cef: cannot load \(address): no answer from a server")
            return fail()
        }
        opened = true
        restarts = 0
        apply()
        mc_web_loaded(number, status)
    }

    func webView(_ webView: WKWebView, didFail navigation: WKNavigation!, withError error: Error) {
        ended(error)
    }

    func webView(_ webView: WKWebView, didFailProvisionalNavigation navigation: WKNavigation!, withError error: Error) {
        ended(error)
    }

    private func ended(_ error: Error) {
        let why = error as NSError
        if why.domain == NSURLErrorDomain && why.code == NSURLErrorCancelled {
            return  // alamat lain diminta semasa yang ni masih dimuat
        }
        if why.domain == "WebKitErrorDomain" && why.code == 102 && opened {
            return  // pautan muat turun: halaman kekal
        }
        mcLog("[MC-IOS] cef: cannot load \(address): \(why.domain) \(why.code) \(why.localizedDescription)")
        fail()
    }

    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) {
        restarts += 1
        if restarts > Self.mostRestarts {
            mcLog("[MC-IOS] cef: the WebView process of page \(number) keeps ending, page given up")
            return fail()
        }
        mcLog("[MC-IOS] cef: WebView process ended, page opened again")
        answer(false)
        load(webView.url?.absoluteString ?? address)
    }
}

private final class MCWebPages: NSObject, WKScriptMessageHandler {
    static let shared = MCWebPages()

    private enum Command: Int32 {  // McWebCommand
        case open = 1, close, load, show, focus, script, showAll, tools, answer
    }

    private var pages: [MCWebPage] = []  // ikut susunan dibuka
    private var focused: MCWebPage?
    private var covered = false  // menu GTA terbuka
    private let cef: String

    override init() {
        let file = Bundle.main.url(forResource: "cef", withExtension: "js", subdirectory: "assets/cef")
        cef = file.flatMap { try? String(contentsOf: $0, encoding: .utf8) } ?? ""
        super.init()
        if cef.isEmpty {
            mcLog("[MC-IOS] cef: assets/cef/cef.js missing from the bundle")
        }
        let center = NotificationCenter.default
        center.addObserver(self, selector: #selector(panelChanged), name: mcUiPanelChanged, object: nil)
        center.addObserver(self, selector: #selector(keyboardGone), name: UIResponder.keyboardDidHideNotification, object: nil)
    }

    func run(_ code: Int32, _ number: Int32, _ value: Int32, _ text: String) {
        guard let command = Command(rawValue: code) else { return }
        if command == .open {
            return open(number, text)
        }
        if command == .showAll {
            covered = value == 0
            pages.forEach { $0.cover(covered) }
            return arrange()
        }
        guard let page = pages.first(where: { $0.number == number }) else { return }
        switch command {
        case .close:
            pages.removeAll { $0 === page }
            if focused === page {
                focus(nil)
            }
            page.close()
        case .load:
            page.load(text)
        case .show:
            page.show(value != 0)
        case .focus:
            if value != 0 {
                focus(page)
            } else if focused === page {
                focus(nil)
            }
        case .script:
            page.script(text)
        case .tools:
            page.tools(value != 0)
        case .answer:
            page.answer(value != 0)
        case .open, .showAll:
            break
        }
    }

    private func open(_ number: Int32, _ address: String) {
        guard let parent = mcUiView?.superview else {
            mcLog("[MC-IOS] cef: the interface is not there, no pages")
            return mc_web_loaded(number, 0)
        }
        let settings = WKWebViewConfiguration()
        settings.allowsInlineMediaPlayback = true
        settings.mediaTypesRequiringUserActionForPlayback = []
        settings.defaultWebpagePreferences.preferredContentMode = .mobile  // iPad: <meta viewport> dipakai macam di iPhone
        settings.userContentController.add(self, name: "mcWeb")
        settings.userContentController.addUserScript(WKUserScript(source: cef, injectionTime: .atDocumentStart, forMainFrameOnly: false))
        let page = MCWebPage(number: number, address: address, covered: covered, settings: settings)
        page.view.frame = parent.bounds
        pages.append(page)
        arrange()
        page.load(address)
    }

    private func focus(_ page: MCWebPage?) {
        if focused === page { return }
        focused?.view.endEditing(true)
        focused?.view.resignFirstResponder()
        focused = page
        arrange()
        if !mcUiPanelOpen {
            page?.view.becomeFirstResponder()  // papan kekunci iPad
        }
    }

    @objc private func panelChanged() {
        if mcUiPanelOpen {
            focused?.view.endEditing(true)  // papan kekunci untuk kotak dalam halaman; mcui membukanya semula untuk kotaknya sendiri
        }
        arrange()
    }

    // Halaman di bawah mcui ikut susunan dibuka; yang difokus paling atas
    private func arrange() {
        guard let ui = mcUiView, let parent = ui.superview else { return }
        for page in pages {
            let front = page === focused && !mcUiPanelOpen
            page.view.takesTouches = front && !covered
            if front {
                parent.addSubview(page.view)
            } else {
                parent.insertSubview(page.view, belowSubview: ui)
            }
        }
    }

    @objc private func keyboardGone() {
        pages.forEach { $0.keyboardGone() }
    }

    func userContentController(_ controller: WKUserContentController, didReceive message: WKScriptMessage) {
        guard let text = message.body as? String, let page = pages.first(where: { $0.view === message.webView }) else { return }
        mc_web_said(page.number, text)
    }
}

@_cdecl("mc_web_command")
public func mcWebCommand(_ command: Int32, _ page: Int32, _ value: Int32, _ text: UnsafePointer<CChar>?) {
    let words = text.map { String(cString: $0) } ?? ""
    DispatchQueue.main.async { MCWebPages.shared.run(command, page, value, words) }
}
