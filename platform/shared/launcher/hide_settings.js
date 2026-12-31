/* JS, platform/shared/launcher/hide_settings.js, launcher semua platform (iOS, Android, PC).
 * Sorok tetapan + butang yang belum berfungsi dalam enjin ni (arahan user 8 Dis 2026: butang yang tak berfungsi jangan letak).
 * index.html tak diubah: platform pasang skrip ni selepas halaman dimuat, kemudian panggil
 *   mcHideSettings(["firstPerson", "voice"], false)
 *     hidden   kunci tetapan yang dibuang dari senarai TABS (telefon) dan TABS_PC
 *     noMusic  true = tiada media/music.mp3 dalam app: tetapan muzik + butang bunyi pun disorok
 */
window.mcHideSettings = function (hidden, noMusic) {
  "use strict";
  hidden = (hidden || []).concat(noMusic ? ["music"] : []);
  function visible(tabs) {
    return tabs.map(function (t) {
      var b = Object.assign({}, t);
      b.opts = (t.opts || []).filter(function (o) { return !(o.k && hidden.indexOf(o.k) >= 0); });
      return b;
    }).filter(function (t) { return t.opts.length > 0; });
  }
  try {
    if (typeof TABS !== "undefined" && TABS && TABS.map) TABS = visible(TABS);
    if (typeof TABS_PC !== "undefined" && TABS_PC && TABS_PC.map) TABS_PC = visible(TABS_PC);
  } catch (e) { console.log("[MC] filter TABS: " + e); }
  if (noMusic) {
    var st = document.createElement("style");
    st.textContent = "#bSnd{display:none!important}";
    (document.head || document.documentElement).appendChild(st);
  }
  console.log("[MC] settings hidden (not working yet): " + hidden.join(", "));
};
