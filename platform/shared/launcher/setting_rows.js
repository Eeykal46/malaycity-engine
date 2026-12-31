/* JS, platform/shared/launcher/setting_rows.js, launcher semua platform (iOS, Android, PC).
 * Dua jenis baris tetapan yang index.html tiada:
 *   {t: "range", k, n, d, min, max, step, unit, def}   slider; nilai disimpan (setSetting) bila dilepaskan
 *   {make: function (row) { ... }}                       isi sendiri: row = baris yang index.html sudah buat (nama + keterangan)
 * index.html tak diubah. Dipasang selepasnya, sebelum skrip lain yang membungkus renderTab (samp_settings.js). */
(function () {
  "use strict";
  if (typeof renderTab !== "function") return;
  var style = document.createElement("style");
  style.textContent = ".rng{flex:none;width:clamp(190px,24vw,300px);display:flex;align-items:center;gap:14px;font:400 14px Mono,monospace}" +
    ".rng span{flex:none;min-width:42px;text-align:right}" +
    ".rng input{-webkit-appearance:none;appearance:none;flex:1;min-width:0;height:28px;margin:0;background:none;outline:none;cursor:pointer}" +
    ".rng input::-webkit-slider-runnable-track{height:4px;background:linear-gradient(90deg,var(--red) calc(6px + (100% - 12px)*var(--at)),rgba(255,255,255,.16) 0)}" +
    ".rng input::-webkit-slider-thumb{-webkit-appearance:none;width:12px;height:20px;margin-top:-8px;background:#fff;clip-path:polygon(4px 0,100% 0,calc(100% - 4px) 100%,0 100%)}" +
    ".rng input:focus-visible::-webkit-slider-thumb{background:var(--red)}";
  (document.head || document.documentElement).appendChild(style);

  function range(o) {
    var box = document.createElement("div"), input = document.createElement("input"), text = document.createElement("span");
    box.className = "rng";
    input.type = "range";
    input.min = o.min;
    input.max = o.max;
    input.step = o.step || 1;
    input.value = S.settings[o.k] == null ? o.def : S.settings[o.k];
    input.setAttribute("aria-label", o.n);
    function show() {
      input.style.setProperty("--at", (input.value - o.min) / (o.max - o.min));
      text.textContent = input.value + (o.unit || "");
    }
    input.addEventListener("input", show);
    input.addEventListener("change", function () {
      S.settings[o.k] = +input.value;
      call("setSetting", o.k, input.value);
    });
    show();
    box.appendChild(input);
    box.appendChild(text);
    return box;
  }

  var draw = renderTab;
  renderTab = function (id) {
    draw(id);
    var tab = tabsList().filter(function (t) { return t.id === S.tab; })[0] || tabsList()[0], rows = [].slice.call($("setBody").children);
    tab.opts.filter(function (o) { return !o.show || o.show(); }).forEach(function (o, i) {
      if (o.t === "range") rows[i].appendChild(range(o));
      if (o.make) o.make(rows[i]);
    });
  };
})();
