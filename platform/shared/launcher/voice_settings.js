/* JS, platform/shared/launcher/voice_settings.js, launcher semua platform. Tab "Voice", susunan A pilihan user 31 Dis 2026
 * (tools/demo/demo_pc_stats.py), sama di PC dan telefon. Perlu setting_rows.js.
 *   mcVoiceTab()        tab untuk TABS_PC. Nilai dalam getSettings(): voice, micVolume 0..200, voicesVolume 0..100, microphone (nama peranti,
 *                       kosong = yang lalai dalam sistem)
 *   mcPhoneVoiceTab()   telefon: letak tab ni di tempat tab Voice asal index.html (satu suis) dalam TABS
 * Jambatan native:
 *   MCNative.microphones()       -> MCL.on("microphones", [nama, ...])
 *   MCNative.micTest(mula?)      -> MCL.on("micTest", {state: "listen" | "play" | "off" | "failed" | "denied", level: 0..100}), ~20 kali
 *                                   sesaat; "denied" = pemain tak benarkan mikrofon dalam telefon */
window.mcVoiceTab = function () {
  "use strict";
  var CELLS = 24;
  var names = null, list = null;                    // null = belum dijawab
  var state = "off", cells = [], button = null;

  function open() { return S.screen === "sSet" && S.tab === "v"; }
  function make(tag, name, parent) {
    var e = document.createElement(tag);
    e.className = name;
    parent.appendChild(e);
    return e;
  }

  function fill() {
    var now = String(S.settings.microphone || ""), all = [""].concat(names || []);
    if (now && all.indexOf(now) < 0) all.push(now);
    list.innerHTML = "";
    all.forEach(function (name) {
      var b = make("button", "cb fx" + (name === now ? " on" : ""), list), gone = name && names && names.indexOf(name) < 0;
      make("i", "", b);
      make("span", "", b).textContent = name || (names && !names.length ? "No microphone found" : "Default device");
      if (gone) make("em", "", b).textContent = " (not connected)";
      b.onclick = function () {
        S.settings.microphone = name;
        call("setSetting", "microphone", name);
        fill();
      };
    });
  }
  function devices(row) {
    row.style.borderBottom = "none";
    list = document.createElement("div");
    list.className = "devs";
    row.parentNode.insertBefore(list, row.nextSibling);
    fill();
    call("microphones");
  }
  H.microphones = function (found) {
    if (names && names.join("\n") === found.join("\n")) return;
    names = found;
    if (open()) fill();
  };
  setInterval(function () { if (open() && state === "off") call("microphones"); }, 3000);  // yang baru dicucuk

  function show(level) {
    cells.forEach(function (c, i) { c.className = i < Math.round(level * CELLS / 100) ? "on" : ""; });
    button.textContent = state === "listen" ? "SPEAK" : state === "play" ? "PLAYING" : "TEST";
    button.className = "btn cb fx " + (state === "off" ? "glass" : "hot");
  }
  function test(row) {
    var box = make("div", "lvl", row), bar = make("div", "", box);
    cells = [];
    for (var i = 0; i < CELLS; i++) cells.push(make("i", "", bar));
    button = make("button", "", box);
    button.onclick = function () { call("micTest", state === "off"); };
    show(0);
  }
  H.micTest = function (d) {
    state = d.state === "failed" || d.state === "denied" ? "off" : d.state;
    if (!open()) {  // pemain sudah ke tab atau skrin lain
      if (state !== "off") call("micTest", false);
      return;
    }
    show(d.level);
    if (d.state === "failed") island("err", "Microphone did not open");
    if (d.state === "denied")
      modal("Microphone Blocked", "Open the phone's settings, choose MALAYCITY and allow the microphone. Then press TEST again.", [{t: "OK", red: true}]);
  };

  var style = make("style", "", document.head || document.documentElement);
  style.textContent = ".devs{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:5px;padding:3px 0 13px;border-bottom:1px solid rgba(255,255,255,.07)}" +
    ".devs button{display:flex;align-items:center;gap:12px;height:38px;padding:0 14px;font:600 13.6px Inter,sans-serif;color:rgba(255,255,255,.84);text-align:left;" +
    "--c:7px;--fill:rgba(255,255,255,.045);--bd:rgba(255,255,255,.12)}" +
    ".devs .on{--fill:rgba(255,46,77,.16);--bd:var(--red);color:#fff}" +
    ".devs span{min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}" +
    ".devs em{flex:none;margin-left:-6px;font-style:normal}" +
    ".devs i{flex:none;width:9px;height:9px;margin-left:2px;transform:rotate(45deg);box-shadow:inset 0 0 0 1.5px rgba(255,255,255,.45)}" +
    ".devs .on i{background:var(--red);box-shadow:0 0 9px rgba(255,46,77,.9)}" +
    ".lvl{flex:none;display:flex;align-items:center;gap:14px}.lvl .btn{width:92px;padding:0}" +
    ".lvl div{display:flex;gap:3px;width:clamp(150px,24vw,300px)}" +
    ".lvl i{flex:1;height:15px;background:rgba(255,255,255,.12);clip-path:polygon(3px 0,100% 0,calc(100% - 3px) 100%,0 100%)}.lvl i.on{background:var(--red)}";

  return {id: "v", name: "Voice", opts: [
    {k: "voice", n: "Voice Chat", d: "Hear other players and talk to them.", t: "sw"},
    {n: "Microphone", d: "The one that other players hear.", make: devices},
    {k: "micVolume", n: "Microphone Volume", d: "How loud you are for other players.", t: "range", min: 0, max: 200, step: 5, unit: "%", def: 100},
    {n: "Microphone Test", d: "Press TEST and speak. After 4 seconds you hear your own voice.", make: test},
    {k: "voicesVolume", n: "Voices Volume", d: "How loud other players are.", t: "range", min: 0, max: 100, step: 5, unit: "%", def: 100}]};
};

window.mcPhoneVoiceTab = function () {
  var at = TABS.map(function (t) { return t.id; }).indexOf("v");
  TABS.splice(Math.max(at, 0), at < 0 ? 0 : 1, mcVoiceTab());
};
