/* JS, platform/shared/launcher/hide_settings.js, launcher semua platform (iOS, Android; PC F6 nanti).
 * Sorok tetapan + butang yang belum berfungsi dalam enjin ni (arahan user 8 Dis 2026: butang yang tak berfungsi jangan letak).
 * index.html tak diubah: platform pasang skrip ni selepas halaman dimuat, kemudian panggil
 *   mcHideSettings(["firstPerson", "voice"], false)
 *     hidden   kunci tetapan yang dibuang dari senarai TABS
 *     noMusic  true = tiada media/music.mp3 dalam app: tetapan muzik + butang bunyi pun disorok
 */
window.mcHideSettings = function (hidden, noMusic) {
  "use strict";
  hidden = (hidden || []).concat(noMusic ? ["music"] : []);
  try {
    if (typeof TABS !== "undefined" && TABS && TABS.map) {
      TABS = TABS.map(function (t) {
        var b = Object.assign({}, t);
        b.opts = (t.opts || []).filter(function (o) { return !(o.k && hidden.indexOf(o.k) >= 0); });
        return b;
      }).filter(function (t) { return t.opts.length > 0; });
    }
  } catch (e) { console.log("[MC] filter TABS: " + e); }
  if (noMusic) {
    var st = document.createElement("style");
    st.textContent = "#bSnd{display:none!important}";
    (document.head || document.documentElement).appendChild(st);
  }
  console.log("[MC] settings hidden (not working yet): " + hidden.join(", "));
};
