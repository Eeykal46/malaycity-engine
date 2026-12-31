// JavaScript, platform/pc/launcher/page.js, PC. WebView2 menjalankannya sebelum source/ui/launcher/index.html (launcher.cpp page_script):
// jambatan window.MCNative dengan nama fungsi yang sama dengan telefon, tab tetapan PC, dan bar atas untuk menyeret tetingkap.
(function () {
'use strict';
var cache = window.MCPC || {};  // tetapan semasa halaman dibuka; kemudian __mcSetCache

function post(fn, args) { window.mcNative.send(fn, JSON.stringify(args)); }
function text(v) { return String(v == null ? '' : v); }

var native = window.MCNative = {
  getSettings: function () { return JSON.stringify(cache); },  // halaman mahu jawapan terus
  setSetting: function (k, v) {
    k = text(k); v = text(v);
    cache[k] = v === 'true' || v === 'false' ? v === 'true' : v === '' || isNaN(+v) ? v : +v;
    post('setSetting', [k, v]);
  }
};
['ready', 'check', 'download', 'verifyAll', 'query', 'exitApp', 'minimize', 'microphones'].forEach(function (fn) { native[fn] = function () { post(fn, []); }; });
['setNick', 'play', 'openUrl', 'copyText', 'pickFolder', 'micTest'].forEach(function (fn) { native[fn] = function (v) { post(fn, [text(v)]); }; });
window.__mcSetCache = function (settings) { cache = settings || {}; };

// Dipanggil selepas skrip index.html, setting_rows.js dan voice_settings.js, sebelum samp_settings.js (tab SA-MP). Tab pilihan user 31 Dis
// 2026 (tools/demo/demo_pc.py, demo_pc_stats.py): baris keluar bila fungsinya dah ada; Anti-Aliasing, Draw Distance dan tab Controls datang dengan fasa P5
window.mcPcTabs = function () {
  var old = {};
  TABS_PC.forEach(function (t) { old[t.id] = t; });
  IC.gfx = '<rect x="3" y="4" width="18" height="12"/><path d="M8 20h8M12 16v4"/>';
  TABS_PC = [
    {id: 'gfx', name: 'Graphics', opts: [
      {k: 'display', n: 'Display Mode', d: 'Full Screen uses the whole monitor. ALT+TAB works in both.', t: 'seg', v: ['Full Screen', 'Window']},
      {k: 'resolution', n: 'Resolution', d: 'Size of the game window.', t: 'seg', v: cache.resolutions || ['1280x720'],
       show: function () { return S.settings.display === 'Window'; }},
      {k: 'sampFps', n: 'FPS Limit', d: '90 only when the monitor can show it.', t: 'seg', v: [30, 60]}]},
    mcVoiceTab(), old.l, old.f];
};

// WebView2 yang baru menyeret tetingkap sendiri (CSS app-region), dan acara ni tak sampai ke sini; yang lama perlu dibantu
document.addEventListener('pointerdown', function (e) {
  if (e.button === 0 && e.clientY < 54 && !e.target.closest('button,input,a,.box')) post('drag', []);
});

document.addEventListener('keydown', function (e) {  // ESC = butang Back telefon
  if (e.key !== 'Escape' || e.repeat) return;
  var on = document.activeElement;
  if (on && on.tagName === 'INPUT' && on.type !== 'range') on.blur();
  else if (window.MCL) MCL.on('back');
});
document.addEventListener('dragstart', function (e) { e.preventDefault(); });
})();
