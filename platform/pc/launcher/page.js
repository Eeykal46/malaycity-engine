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
    cache[k] = k === 'keys' ? JSON.parse(v) : v === 'true' || v === 'false' ? v === 'true' : v === '' || isNaN(+v) ? v : +v;
    post('setSetting', [k, v]);
  }
};
['ready', 'check', 'download', 'verifyAll', 'query', 'exitApp', 'minimize', 'microphones'].forEach(function (fn) { native[fn] = function () { post(fn, []); }; });
['setNick', 'play', 'openUrl', 'copyText', 'pickFolder', 'micTest'].forEach(function (fn) { native[fn] = function (v) { post(fn, [text(v)]); }; });
window.__mcSetCache = function (settings) { cache = settings || {}; };

// Kekunci (tab Controls): klik kotaknya, kemudian tekan kekunci atau butang tetikus yang baru; ESC = batal. Yang sudah dipakai bertukar tempat.
// settings.keys {kerja: KeyboardEvent.code atau "Mouse" + butang} dan keyNames {kekunci: nama}: platform/pc/cpp/key_bindings.cpp
var ACTIONS = [['forward', 'Forward'], ['backward', 'Backward'], ['left', 'Left'], ['right', 'Right'], ['sprint', 'Sprint'], ['jump', 'Jump'],
  ['crouch', 'Crouch'], ['aim', 'Aim'], ['fire', 'Fire'], ['enter', 'Enter / Exit Car'], ['passenger', 'Passenger'], ['lookback', 'Look Back'],
  ['chat', 'Chat'], ['list', 'Player List'], ['voice', 'Voice']];
var waiting = '';   // kerja yang menunggu kekunci baru
var boxes = {};
function drawKeys() {
  ACTIONS.forEach(function (a) {
    var now = a[0] === waiting, code = S.settings.keys[a[0]];
    boxes[a[0]].textContent = now ? 'PRESS A KEY' : S.settings.keyNames[code] || code;
    boxes[a[0]].classList.toggle('hot', now);
  });
}
function wait(action) { waiting = action; drawKeys(); }
function choose(code) {
  var keys = S.settings.keys, before = keys[waiting];
  if (!S.settings.keyNames[code]) { island('err', 'This key cannot be used'); return; }
  ACTIONS.forEach(function (a) { if (keys[a[0]] === code) keys[a[0]] = before; });
  keys[waiting] = code;
  call('setSetting', 'keys', JSON.stringify(keys));
  wait('');
}
function keyGrid(row) {
  var grid = document.createElement('div');
  grid.className = 'keys';
  waiting = '';
  ACTIONS.forEach(function (a) {
    var cell = document.createElement('div'), b = document.createElement('button');
    cell.textContent = a[1];
    b.className = 'cb fx';
    b.setAttribute('aria-label', a[1]);
    b.onclick = function () { wait(a[0]); };
    boxes[a[0]] = cell.appendChild(b);
    grid.appendChild(cell);
  });
  row.parentNode.insertBefore(grid, row.nextSibling);
  drawKeys();
}
function mine(e) { e.preventDefault(); e.stopImmediatePropagation(); }
addEventListener('keydown', function (e) {
  if (!waiting) return;
  mine(e);
  if (e.repeat) return;
  if (e.code === 'Escape') wait(''); else choose(e.code);
}, true);
addEventListener('mousedown', function (e) {
  if (!waiting) return;
  mine(e);
  choose('Mouse' + e.button);
  // lepas dan "click" butang yang sama bukan untuk halaman (ia ditekan di atas tab atau kotak lain); butang 4 dan 5 = Back dan Forward pelayar
  var names = ['mouseup', 'click', 'auxclick', 'contextmenu'];
  function rest(e) { mine(e); if (e.type === 'mouseup') setTimeout(function () { names.forEach(function (n) { removeEventListener(n, rest, true); }); }, 50); }
  names.forEach(function (n) { addEventListener(n, rest, true); });
}, true);
addEventListener('blur', function () { if (waiting) wait(''); });

// Dipanggil selepas skrip index.html, setting_rows.js dan voice_settings.js, sebelum samp_settings.js (tab SA-MP). Tab pilihan user 31 Dis
// 2026 (tools/demo/demo_pc.py, demo_pc_stats.py)
window.mcPcTabs = function () {
  var old = {}, style = document.createElement('style');
  function full() { return S.settings.display !== 'Window'; }
  style.textContent = '.keys{display:grid;grid-template-columns:repeat(3,1fr);gap:7px 26px;padding:13px 0 4px}' +
    '.keys div{display:flex;justify-content:space-between;align-items:center;gap:8px;font:600 13.5px Inter,sans-serif;color:rgba(255,255,255,.82)}' +
    '.keys button{flex:none;min-width:76px;height:29px;padding:0 10px;font:400 13px Mono,monospace;letter-spacing:.06em;color:#fff;--c:6px;--fill:rgba(255,255,255,.07);--bd:rgba(255,46,77,.5)}' +
    '.keys .hot{--fill:var(--red);--bd:var(--red)}';
  document.head.appendChild(style);
  TABS_PC.forEach(function (t) { old[t.id] = t; });
  IC.gfx = '<rect x="3" y="4" width="18" height="12"/><path d="M8 20h8M12 16v4"/>';
  IC.k = '<rect x="2" y="6" width="20" height="12"/><path d="M6 10h.01M10 10h.01M14 10h.01M18 10h.01M8 14h8"/>';
  TABS_PC = [
    {id: 'gfx', name: 'Graphics', opts: [
      {k: 'display', n: 'Display Mode', d: 'Full Screen uses the whole monitor. ALT+TAB works in both.', t: 'seg', v: ['Full Screen', 'Window']},
      {k: 'picture', n: 'Resolution', d: 'Size of the game picture. Lower gives more FPS.', t: 'seg', v: cache.pictures || [], show: full},
      {k: 'resolution', n: 'Resolution', d: 'Size of the game window.', t: 'seg', v: cache.resolutions || ['1280x720'], show: function () { return !full(); }},
      {k: 'sampFps', n: 'FPS Limit', d: '90 and more only when the monitor can show it.', t: 'seg', v: [30, 60]},
      {k: 'antialiasing', n: 'Anti-Aliasing', d: 'Smooth edges. Choose Off on a slow PC.', t: 'seg', v: ['Off', '2x', '4x']},
      {k: 'drawDistance', n: 'Draw Distance', d: 'How far away buildings are drawn.', t: 'range', min: 0, max: 100, step: 5, unit: '%', def: 100}]},
    {id: 'k', name: 'Controls', opts: [
      {k: 'mouse', n: 'Mouse Sensitivity', d: 'Speed of the camera and of aiming.', t: 'range', min: 1, max: 100, unit: '%', def: 40},
      {k: 'flyWithMouse', n: 'Fly With Mouse', d: 'Aircraft follow the mouse.', t: 'sw'},
      {k: 'steerWithMouse', n: 'Steer With Mouse', d: 'Cars follow the mouse.', t: 'sw', make: keyGrid}]},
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
