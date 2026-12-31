/* JS, platform/shared/launcher/samp_settings.js, launcher semua platform (iOS, Android, PC).
 * Tab "SA-MP" di depan tetapan launcher (S20, gaya dipilih user 23 Dis 2026: gambar settings_launcher.png):
 *   Server Address  alamat server awam "IP:port" (sampAddress), kosong = cari server ujian dalam WiFi yang sama
 *   SA-MP Client    ON = terus masuk dunia SA-MP, OFF = GTA asal tanpa SA-MP (samp), untuk tahu bug datang dari SA-MP atau GTA
 *                   (docs/PELAN_FASA.md "Cara asingkan bug")
 *   FPS Limit       sampFps = kunci fpslimit dalam SAMP/sa-mp.cfg; 90 dan 120 hanya bila skrin mampu (screenHz) dan teras SA-MP platform
 *                   tu membenarkan (fpsMost). PC: baris ni duduk dalam tab Graphics (platform/pc/launcher/page.js)
 * index.html launcher Android tak diubah: skrip ni dipasang selepas index.html dimuat (iOS: WKUserScript atDocumentEnd,
 * LauncherViewController). Tab hanya keluar bila native kata enjin ada SA-MP (getSettings().sampAllowed), jadi app Android
 * lama tak terkesan. Semua nilai disimpan native (setSetting).
 */
(function () {
  "use strict";
  var open = null;  // kotak alamat yang sedang dipapar
  var NET = typeof S !== "undefined" && S.pc ? "network" : "WiFi";

  /* Sama dengan mc_samp_server_address (source/samp/core/network.cpp): "host", "host:port", "samp://host:port".
   * Pulang alamat kemas, "" = kosong, null = bukan alamat. */
  function cleanAddress(text) {
    var t = String(text == null ? "" : text).replace(/\s+/g, "").replace(/^samp:\/\//i, "").replace(/\/+$/, "");
    if (!t) return "";
    var m = /^([A-Za-z0-9._-]{1,253})(?::(\d{1,5}))?$/.exec(t);
    if (!m) return null;
    var port = m[2] ? +m[2] : 7777;
    return port >= 1 && port <= 65535 ? m[1] + ":" + port : null;
  }

  function fpsChoices() {
    var hz = Math.min(+S.settings.screenHz || 60, +S.settings.fpsMost || 120), now = +S.settings.sampFps, list = [30, 60];
    if (hz >= 90) list.push(90);
    if (hz >= 120) list.push(120);
    if (now && list.indexOf(now) < 0) list.push(now);  // nilai lain dari sa-mp.cfg atau /fpslimit
    return list.sort(function (a, b) { return a - b; });
  }

  function saveAddress(input) {
    var clean = cleanAddress(input.value), before = String(S.settings.sampAddress || "");
    if (clean === null) {
      input.parentNode.classList.remove("bad");
      void input.parentNode.offsetWidth;
      input.parentNode.classList.add("bad");
      island("err", "Server address must be IP:port");
      return;
    }
    input.parentNode.classList.remove("bad");
    input.value = clean;
    if (clean === before) return;
    S.settings.sampAddress = clean;
    call("setSetting", "sampAddress", clean);
    island("ok", clean ? "Server saved" : "Test server on this " + NET);
    call("query");
  }

  function addressBox() {
    var box = document.createElement("div"), input = document.createElement("input");
    box.className = "sampaddr";
    input.type = "text";
    input.value = String(S.settings.sampAddress || "");
    input.placeholder = "IP:port";
    input.maxLength = 260;
    [["autocomplete", "off"], ["autocapitalize", "off"], ["autocorrect", "off"], ["spellcheck", "false"], ["inputmode", "url"],
      ["enterkeyhint", "done"], ["aria-label", "Server Address"]].forEach(function (a) { input.setAttribute(a[0], a[1]); });
    input.addEventListener("keydown", function (e) { if (e.key === "Enter") input.blur(); });
    input.addEventListener("change", function () { saveAddress(input); });
    box.appendChild(input);
    open = input;
    return box;
  }

  /* Kotak akan dibuang dari halaman (tab lain, BACK) sebelum "change": simpan dulu kalau alamatnya sah */
  function leaveAddress() {
    var input = open;
    open = null;
    if (input && cleanAddress(input.value) !== null) saveAddress(input);
  }

  try {
    if (typeof TABS === "undefined" || typeof renderTab !== "function") return;
    var known = {};
    try { known = JSON.parse(call("getSettings") || "{}"); } catch (e) { known = {}; }
    if (known.sampAllowed !== true && known.sampAllowed !== "true") return;

    IC.s = '<path d="M4 6h16v5H4zM4 13h16v5H4zM8 8.5h.01M8 15.5h.01"/>';
    [TABS, typeof TABS_PC !== "undefined" ? TABS_PC : null].forEach(function (tabs) {
      if (!tabs || tabs.some(function (t) { return t.id === "s"; })) return;
      var rows = [
        { k: "sampAddress", n: "Server Address", d: "Public server, IP:port. Empty = test server on this " + NET + ".", t: "addr" },
        { k: "samp", n: "SA-MP Client", d: "OFF = original GTA without SA-MP.", t: "sw" }];
      if (!tabs.some(function (t) { return t.opts.some(function (o) { return o.k === "sampFps"; }); }))
        rows.push({ k: "sampFps", n: "FPS Limit", d: "90 and 120 only on 120 Hz phones.", t: "seg", v: [30, 60] });
      tabs.unshift({ id: "s", name: "SA-MP", opts: rows });
    });

    var style = document.createElement("style");
    style.textContent = ".sampaddr{flex:none;width:clamp(150px,23vw,230px);height:30px;padding:0 11px;display:flex;align-items:center;" +
      "background:rgba(0,0,0,.45);box-shadow:inset 0 0 0 1px rgba(255,46,77,.6)}" +
      ".sampaddr:focus-within{box-shadow:inset 0 0 0 1px var(--red)}" +
      ".sampaddr.bad{box-shadow:inset 0 0 0 2px var(--red);animation:bad .4s}" +
      ".sampaddr input{flex:1;min-width:0;background:none;border:none;outline:none;color:#fff;font:400 13px Mono,monospace}" +
      ".sampaddr input::placeholder{color:rgba(255,255,255,.3)}";
    (document.head || document.documentElement).appendChild(style);

    var draw = renderTab, screen = show;
    show = function (id) {
      leaveAddress();
      screen(id);
    };
    renderTab = function (id) {
      leaveAddress();
      tabsList().forEach(function (tab) {
        tab.opts.forEach(function (o) { if (o.k === "sampFps") o.v = fpsChoices(); });
      });
      draw(id);
      var tab = tabsList().filter(function (t) { return t.id === S.tab; })[0] || tabsList()[0];
      if (tab.id === "s") $("setBody").firstChild.appendChild(addressBox());
    };
  } catch (e) { console.log("[MC] samp_settings.js: " + e); }
})();
