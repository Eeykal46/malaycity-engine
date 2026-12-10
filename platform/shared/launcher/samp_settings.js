/* JS, platform/shared/launcher/samp_settings.js, launcher semua platform (iOS sekarang; Android F5, PC F6 nanti).
 * Tambah suis "SA-MP Client" dalam tab Game Files tetapan launcher, sebelum Device ID. index.html launcher Android
 * tak diubah: skrip ni dipasang selepas index.html dimuat (iOS: WKUserScript atDocumentEnd, LauncherViewController).
 * Baris hanya keluar bila native kata enjin ada suis ni (settings.sampAllowed), jadi app Android lama tak terkesan.
 * Nilai disimpan native (setSetting "samp"): ON = terus masuk dunia SA-MP, OFF = GTA asal tanpa SA-MP, untuk tahu
 * bug datang dari SA-MP atau GTA (docs/PELAN_FASA.md "Cara asingkan bug").
 */
(function () {
  try {
    if (typeof TABS === "undefined") return;
    var row = {
      k: "samp", n: "SA-MP Client", t: "sw",
      d: "ON: go straight into the SA-MP world. OFF: original GTA without SA-MP, to tell whether a bug comes from SA-MP or GTA.",
      show: function () { return S.settings.sampAllowed === true || S.settings.sampAllowed === "true"; }
    };
    [TABS, typeof TABS_PC !== "undefined" ? TABS_PC : null].forEach(function (tabs) {
      if (!tabs) return;
      tabs.forEach(function (tab) {
        if (tab.id !== "f" || !tab.opts) return;
        for (var i = 0; i < tab.opts.length; i++) if (tab.opts[i].k === "samp") return;
        var at = tab.opts.length;
        for (var j = 0; j < tab.opts.length; j++) if (tab.opts[j].k === "deviceId") { at = j; break; }
        tab.opts.splice(at, 0, row);
      });
    });
  } catch (e) { console.log("[MC] samp_settings.js: " + e); }
})();
