// JavaScript (canvas 2D, tiada pustaka), source/ui/mcui/loading.js, dimuat oleh index.html. WebView Android 88+, WKWebView iOS, lapisan HTML PC.
// Skrin muat "cip M" (pilihan user 27 Dis 2026), ganti gambar muat GTA. Tiada tulisan, tiada butang; effect sendiri tunjuk peratus:
//   1. arus masuk ikut 52 wayar dari tepi skrin ke kaki cip, satu demi satu ikut arah jam
//   2. bingkai cip menyala keliling, macam bar
//   3. logo M menyala dari bawah ke atas
// Denyut kecil terus bergerak dalam wayar yang dah menyala, jadi skrin nampak hidup walaupun peratus diam. Siap: cahaya keluar ikut wayar,
// kemudian lapisan pudar dan game nampak. Semua ukuran dikira dari saiz skrin (u = tinggi / 390): telefon, tablet dan PC sama rupa.
//
// Peratus datang dari GTA (platform/shared/loading/mc_loading.cpp, event "ld" dalam index.html):
//   McLoading.set({p: 0..1, to: 0..1, in: saat, samp: 0|1})
//                                        keluar kalau belum. p = sekarang; cahaya terus bergerak ke arah `to`, dijangka sampai dalam `in`
//                                        saat, dan tak melepasinya sebelum tanda GTA yang seterusnya. Tak pernah turun dalam satu muatan
//   McLoading.set({wait: 1})             GTA siap, SA-MP sedang menyambung: tunggu net(), paling lama WAIT saat
//   McLoading.set({off: 1})              siap
//   McLoading.net(ok)                    dari index.html: bersambung, atau ada notis masalah yang pemain mesti nampak
//   McLoading.on()                       skrin tertutup sekarang? (butang Back dan sentuhan ditahan)
//   McLoading.onchange                   dipanggil bila on() bertukar
//   McLoading.film(saat)                 jam dari luar, untuk rakaman dan ujian (tools/demo/film_loading.py, check_loading.py)
(function () {
'use strict';
var RED = '#FF2E4D', PINK = '#FFC9D1', DIM = '#4a2430', LOGO = '../launcher/media/logo.png';
// bentuk logo M (dari saluran alfa logo.png): garis aras berhenti di tepi huruf. Topeng gambar tak boleh: WebView tolak topeng dari file://
var SHAPE = 'polygon(7.2% 3.7%,7.2% 76.4%,30.5% 95.9%,30.7% 47.1%,49.6% 61.9%,68.9% 47.5%,69.1% 96.1%,92.4% 76.4%,92.2% 3.9%,50% 34.4%)';
var WAIT = 6;            // saat menunggu server selepas GTA siap; lepas tu notis sambungan mcui ambil alih
var SILENT = 90;         // tiada berita dari game selama ni: jangan tutup skrin selamanya
var MAX_PIXELS = 1.6e6;  // satu kanvas; ada tiga sebesar skrin, dan game sedang memuat datanya sendiri
var CSS = '#ld{position:fixed;top:0;right:0;bottom:0;left:0;z-index:99;overflow:hidden;background:#000;touch-action:none}' +
  '#ld .ldAll{position:absolute;top:0;right:0;bottom:0;left:0;animation:ldIn .4s ease-out both}@keyframes ldIn{from{opacity:0}to{opacity:1}}' +
  '#ld canvas{position:absolute;top:0;left:0;width:100%;height:100%}#ld .ldChip,#ld .ldLogo,#ld .ldGlow{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%)}' +
  '#ld .ldChip canvas{position:static;display:block}#ld .ldGlow{border-radius:50%;opacity:.16;background:radial-gradient(circle closest-side,rgba(255,46,77,.19) 26%,rgba(255,46,77,0))}' +
  '#ld .ldLogo img,#ld .ldLogo i{position:absolute;top:0;left:0;width:100%;height:100%;display:block}#ld .ldOff{filter:grayscale(.92) brightness(.34) contrast(1.05)}' +
  '#ld .ldLevel{-webkit-clip-path:' + SHAPE + ';clip-path:' + SHAPE + '}' +
  '#ld .ldLevel b{position:absolute;left:0;right:0;height:26%;background:linear-gradient(180deg,rgba(255,90,112,0) 26%,rgba(255,130,148,.42) 45%,#fff 49.2%,#fff 50.8%,rgba(255,120,138,.6) 54%,rgba(255,46,77,0) 78%)}';

var state = 'off';       // off, run (menutup skrin), end (100 %, cahaya terakhir), fade (game dah nampak)
var el = null, wrap, amb, logo, lit, level, A, B, C, a, b, c, spark;
var W = 0, H = 0, u = 1, k = 1, cx = 0, cy = 0, S = 0, tracks = [], frameRing = [];
var P = 0, shown = 0, samp = false, waitFrom = null, heard = 0, step = null, endFrom = 0, surgeFrom = null, last = 0, painted = 0, filmTime = null;

function clock() { return filmTime === null ? performance.now() / 1000 : filmTime; }
function changed() { try { if (api.onchange) api.onchange(); } catch (e) {} }

/* ---------- garis ---------- */
function random(seed) { var s = seed; return function () { s = s * 16807 % 2147483647; return s / 2147483647; }; }
function gap(p, q) { return Math.hypot(q[0] - p[0], q[1] - p[1]); }
function length(q) { var d = 0; for (var i = 1; i < q.length; i++) d += gap(q[i - 1], q[i]); return d; }
function between(p, q, f) { return [p[0] + (q[0] - p[0]) * f, p[1] + (q[1] - p[1]) * f]; }
function point(q, d) {
  for (var i = 1; i < q.length; i++) { var l = gap(q[i - 1], q[i]); if (d <= l || i === q.length - 1) return between(q[i - 1], q[i], l ? Math.min(1, d / l) : 0); d -= l; }
  return q[0];
}
function part(q, d) {
  var out = [q[0]];
  for (var i = 1; i < q.length; i++) { var l = gap(q[i - 1], q[i]); if (d <= l) { out.push(between(q[i - 1], q[i], l ? d / l : 0)); return out; } out.push(q[i]); d -= l; }
  return out;
}
function line(g, q) { g.moveTo(q[0][0], q[0][1]); for (var i = 1; i < q.length; i++) g.lineTo(q[i][0], q[i][1]); }

/* ---------- papan litar: 13 kaki setiap sisi, wayar mengembang 45 darjah ke tepi skrin ---------- */
function build() {
  var N = 13, step = 9 * u, pin = 8 * u, R = random(77), t = [], i;
  function far(n) { return Math.abs(n - 6); }
  function side(n, dir) {      // kanan 1, kiri -1. Sebahagian wayar berhenti di komponen kecil, yang lain sampai ke tepi skrin
    var y = cy + (n - 6) * step, x = S + pin, ty = cy + (n - 6) * 26.4 * u, bend = x + (9 + 4.6 * (6 - far(n))) * u, q = [[x, y], [bend, y]];
    if (ty !== y) q.push([bend + Math.abs(ty - y), ty]);
    var full = far(n) === 6 || far(n) === 0 || R() < .42, min = q[q.length - 1][0] + 34 * u, max = W / 2 - 34 * u;
    full = full || max < min;
    q.push([full ? W / 2 + 14 * u : min + (max - min) * (.25 + .75 * R()), ty]);
    return { q: q.map(function (p) { return [cx + dir * p[0], p[1]]; }), part: !full, side: dir > 0 ? 'r' : 'l' };
  }
  function pole(n, dir) {      // bawah 1, atas -1
    var x = (n - 6) * step, y = S + pin, s = n > 6 ? 1 : n < 6 ? -1 : 0, bend = y + (5 + 3.4 * (6 - far(n))) * u, fx = (n - 6) * 36 * u;
    var end = H / 2 + 14 * u, d = Math.abs(fx - x), q = [[x, y], [x, bend]];
    if (!s) q.push([x, end]);
    else if (bend + d >= end) q.push([x + s * (end - bend), end]);
    else q.push([fx, bend + d], [fx, end]);
    return { q: q.map(function (p) { return [cx + p[0], cy + dir * p[1]]; }), part: false, side: dir > 0 ? 'b' : 't' };
  }
  for (i = 6; i < N; i++) t.push(pole(i, -1));
  for (i = 0; i < N; i++) t.push(side(i, 1));
  for (i = N - 1; i >= 0; i--) t.push(pole(i, 1));
  for (i = N - 1; i >= 0; i--) t.push(side(i, -1));
  for (i = 0; i < 6; i++) t.push(pole(i, -1));
  t.forEach(function (w) { w.q.reverse(); w.len = length(w.q); w.start = null; w.hit = null; w.run = .62; w.part_lit = false; w.off = R(); w.gap = 1.5 + R() * 1.6; });
  return t;
}
function chipPath(g, x, y, s, cut) {
  g.beginPath(); g.moveTo(x - s + cut, y - s); g.lineTo(x + s, y - s); g.lineTo(x + s, y + s - cut); g.lineTo(x + s - cut, y + s);
  g.lineTo(x - s, y + s); g.lineTo(x - s, y - s + cut); g.closePath();
}
function pinRect(g, w) {
  var p = w.q[w.q.length - 1], l = 8 * u, t = 4.2 * u, x = p[0], y = p[1];
  if (w.side === 'r') g.fillRect(x - l, y - t / 2, l, t); else if (w.side === 'l') g.fillRect(x, y - t / 2, l, t);
  else if (w.side === 't') g.fillRect(x - t / 2, y, t, l); else g.fillRect(x - t / 2, y - l, t, l);
}
function component(g, w, on) {
  var p = w.q[0], x = p[0] + (w.side === 'r' ? 11 : -11) * u, y = p[1], ww = 22 * u, hh = 10 * u;
  if (!on) { g.fillStyle = '#0b090b'; g.strokeStyle = 'rgba(255,255,255,.16)'; g.lineWidth = .8 * u; g.beginPath(); g.rect(x - ww / 2, y - hh / 2, ww, hh); g.fill(); g.stroke(); }
  g.fillStyle = on ? '#ff8a9a' : '#5d5459';
  g.fillRect(x - ww / 2 - 1.5 * u, y - hh / 2 + 1.2 * u, 4.5 * u, hh - 2.4 * u); g.fillRect(x + ww / 2 - 3 * u, y - hh / 2 + 1.2 * u, 4.5 * u, hh - 2.4 * u);
}
function board(chip) {
  var g = a, R = random(5), i, j, x, y, q, m;
  m = g.createRadialGradient(cx, cy, S * .6, cx, cy, Math.max(W, H) * .62); m.addColorStop(0, '#1d070d'); m.addColorStop(.5, '#0e0508'); m.addColorStop(1, '#060304');
  g.fillStyle = m; g.fillRect(0, 0, W, H);
  g.fillStyle = 'rgba(255,255,255,.042)'; for (x = cx % (9 * u); x < W; x += 9 * u) for (y = cy % (9 * u); y < H; y += 9 * u) g.fillRect(x - .5 * u, y - .5 * u, u, u);
  g.lineJoin = 'round'; g.lineCap = 'round'; g.lineWidth = 2.4 * u; g.strokeStyle = 'rgba(255,255,255,.026)';   // wayar samar di lapisan bawah
  for (i = 0; i < 20 * W / H; i++) {
    x = Math.round(R() * W / (9 * u)) * 9 * u; y = Math.round(R() * H / (9 * u)) * 9 * u; q = [[x, y]];
    for (j = 0; j < 3; j++) { var d = [[1, 0], [0, 1], [1, 1], [1, -1], [-1, 0], [0, -1]][Math.floor(R() * 6)], l = (2 + Math.floor(R() * 9)) * 9 * u; x += d[0] * l; y += d[1] * l; q.push([x, y]); }
    g.beginPath(); line(g, q); g.stroke();
  }
  tracks.forEach(function (w) { g.strokeStyle = DIM; g.lineWidth = 2.3 * u; g.beginPath(); line(g, w.q); g.stroke(); if (w.part) component(g, w, false); });
  g.fillStyle = '#575055'; tracks.forEach(function (w) { pinRect(g, w); });
  g.save(); g.shadowColor = 'rgba(0,0,0,.9)'; g.shadowBlur = 30 * u * k; g.shadowOffsetY = 5 * u * k; chipPath(g, cx, cy, S, 15 * u); g.fillStyle = '#151214'; g.fill(); g.restore();
  // badan cip: kanvas kecil sendiri, di atas wayar yang menyala
  var s = S + 2 * u; chip.width = chip.height = Math.round(2 * s * k); chip.style.width = chip.style.height = 2 * s + 'px';
  g = chip.getContext('2d'); g.setTransform(k, 0, 0, k, 0, 0);
  m = g.createLinearGradient(0, 0, 2 * s, 2 * s); m.addColorStop(0, '#3a3237'); m.addColorStop(.22, '#1d191c'); m.addColorStop(.6, '#100e10'); m.addColorStop(1, '#292226');
  chipPath(g, s, s, S, 15 * u); g.fillStyle = m; g.fill(); g.lineWidth = .9 * u; g.strokeStyle = 'rgba(255,255,255,.22)'; g.stroke();
  chipPath(g, s, s, S - 7 * u, 12.5 * u); m = g.createRadialGradient(s, s, 4 * u, s, s, S); m.addColorStop(0, '#160a0e'); m.addColorStop(1, '#070506'); g.fillStyle = m; g.fill();
  g.lineWidth = 1.6 * u; g.strokeStyle = '#3a1a23'; g.stroke();
}

/* ---------- lukisan bergerak ---------- */
function glow(g, q) {          // cahaya tanpa blur (blur mahal di telefon lama): garis lebar yang makin nipis
  g.lineJoin = 'round'; g.lineCap = 'round'; g.beginPath(); line(g, q); g.strokeStyle = RED;
  [[18, .05], [13.5, .07], [9.5, .10], [6.2, .18], [2.6, 1]].forEach(function (s) { g.globalAlpha = s[1]; g.lineWidth = s[0] * u; g.stroke(); });
  g.strokeStyle = PINK; g.globalAlpha = .6; g.lineWidth = .75 * u; g.stroke(); g.globalAlpha = 1;
}
function dot(size, alpha, p) { c.globalAlpha = Math.max(0, Math.min(1, alpha)); c.drawImage(spark, p[0] - size / 2, p[1] - size / 2, size, size); c.globalAlpha = 1; }
// Wayar yang dah siap, dalam kanvas sendiri. Bila satu bertambah, semuanya dilukis semula dari kosong: WebView 113 dalam emulator hanya
// mengemas kini kawasan yang disentuh, dan wayar yang dilukis sebelum itu hilang dari skrin.
function relight() {
  b.clearRect(0, 0, W, H);
  tracks.forEach(function (w) { if (w.hit === null) return; if (w.part) component(b, w, true); glow(b, w.q); b.fillStyle = '#ff93a2'; pinRect(b, w); });
}
function fit() {
  var v = window.visualViewport, before = tracks;
  W = el.clientWidth || innerWidth; H = el.clientHeight || innerHeight;
  k = Math.max(1, Math.min(2, (window.devicePixelRatio || 1) * (v && v.scale || 1))); k = Math.min(k, Math.sqrt(MAX_PIXELS / (W * H)));
  u = Math.min(H / 390, W / 640); cx = W / 2; cy = H / 2; S = 74 * u;
  [A, B, C].forEach(function (x) { x.width = Math.round(W * k); x.height = Math.round(H * k); x.getContext('2d').setTransform(k, 0, 0, k, 0, 0); });
  logo.style.width = logo.style.height = 112 * u + 'px'; amb.style.width = amb.style.height = 6.6 * S + 'px'; lit.style.filter = 'drop-shadow(0 0 ' + 8 * u + 'px rgba(255,46,77,.75))';
  tracks = build();
  before.forEach(function (o, i) { var w = tracks[i]; w.start = o.start; w.hit = o.hit; w.run = o.run; });   // telefon dipusing / tetingkap diubah
  board(wrap.querySelector('.ldChip canvas'));
  relight();
  var s = S - 7 * u, cut = 12.5 * u; frameRing = [[cx, cy - s], [cx + s, cy - s], [cx + s, cy + s - cut], [cx + s - cut, cy + s], [cx - s, cy + s], [cx - s, cy - s + cut], [cx - s + cut, cy - s], [cx, cy - s]];
}
function draw(now, dt) {
  var ending = state !== 'run', i, w, f, d, q, more = false;
  shown += (P - shown) * Math.min(1, dt * (ending ? 14 : 5)); if (P >= 1 && shown > .99) shown = 1;
  c.clearRect(0, 0, W, H); c.globalCompositeOperation = 'lighter';
  for (i = 0; i < tracks.length; i++) {
    w = tracks[i]; if (w.start === null || now < w.start) continue;
    f = (now - w.start) / w.run;
    if (f < 1 && w.hit === null) {
      d = w.len * (1 - Math.pow(1 - f, 1.7)); q = point(w.q, d); if (w.part) component(c, w, true); glow(c, part(w.q, d)); dot(34 * u, 1, q); dot(17 * u, 1, q);
    } else {
      if (w.hit === null) { w.hit = now; more = true; }
      f = (now - w.hit) / .42; if (f < 1) dot((16 + 26 * f) * u, (1 - f) * .95, w.q[w.q.length - 1]);
      d = ((now - w.hit) / w.gap + w.off * .4) % 1; if (d < .62) dot(11 * u, .95 * Math.min(1, d * 9, (.62 - d) * 9), point(w.q, w.len * d / .62));
    }
  }
  if (more) relight();
  if (shown > .002) { var l = length(frameRing); glow(c, part(frameRing, l * shown)); if (shown < 1) dot(20 * u, 1, point(frameRing, l * shown)); }
  c.globalCompositeOperation = 'source-over';
  var top = (.03 + .935 * (1 - shown)) * 100;
  lit.style.clipPath = lit.style.webkitClipPath = 'inset(' + top.toFixed(2) + '% -20% -20% -20%)';
  level.style.top = (top - 13).toFixed(2) + '%'; level.style.opacity = shown > .01 && shown < 1 ? 1 : 0; amb.style.opacity = (.16 + .84 * shown).toFixed(3);
}
function surge(now) {          // 100 %: cahaya keluar dari cip ikut setiap wayar, kemudian lapisan pudar
  if (surgeFrom === null) surgeFrom = now;
  var t = now - surgeFrom, f = Math.min(1, t / .62), e = 1 - Math.pow(1 - f, 2.4), r = S * .9 + e * Math.max(W * .62, H), v = 1 - f * f, g;
  if (f < 1) {
    g = c.createRadialGradient(cx, cy, Math.max(0, r - 190 * u), cx, cy, r);
    g.addColorStop(0, 'rgba(255,120,140,0)'); g.addColorStop(.62, 'rgba(255,150,165,.45)'); g.addColorStop(.93, '#fff'); g.addColorStop(1, 'rgba(255,255,255,0)');
    c.globalCompositeOperation = 'lighter'; c.lineJoin = 'round'; c.lineCap = 'round'; c.strokeStyle = g; c.beginPath(); tracks.forEach(function (w) { line(c, w.q); });
    [[13, .10], [8, .20], [2.9, 1]].forEach(function (x) { c.lineWidth = x[0] * u; c.globalAlpha = x[1] * v; c.stroke(); }); c.globalAlpha = 1;
    dot(S * 3.4, Math.pow(1 - f, 2) * .5, [cx, cy]); c.globalCompositeOperation = 'source-over';
  }
  logo.style.transform = 'translate(-50%,-50%) scale(' + (1 + .08 * Math.sin(Math.min(1, t / .45) * Math.PI)).toFixed(4) + ')';
  if (t > .34) { if (state === 'end') { state = 'fade'; el.style.pointerEvents = 'none'; changed(); } el.style.opacity = Math.max(0, 1 - (t - .34) / .4).toFixed(3); }
  if (t > .76) close();
}

/* ---------- jam ---------- */
function bar(part) { return .03 + (samp ? .87 : .95) * Math.max(0, Math.min(1, part)); }
function between_marks(now) {  // di mana muatan sepatutnya sekarang: lurus, dan makin perlahan kalau tanda seterusnya lambat
  var x = (now - step.at) / step.takes, f = x < 1 ? .85 * x : 1 - .15 / (1 + 5.7 * (x - 1));
  return step.from + (step.to - step.from) * f;
}
function frame(now) {
  var dt = Math.max(0, Math.min(.1, now - last)), i, n = 0; last = now;
  if (state === 'run') {
    if (step && waitFrom === null) P = Math.max(P, bar(between_marks(now)));
    if (waitFrom !== null) { P = Math.max(P, Math.min(.985, .9 + (now - waitFrom) * .014)); if (now - waitFrom > WAIT) finish(); }
    if (now - heard > SILENT) finish();
  }
  for (i = 0; i < tracks.length; i++) {
    var w = tracks[i];
    if (w.start === null && P * tracks.length > i + .001) { w.start = now + (state === 'run' ? i % 3 * .05 : n++ * .012); if (state !== 'run') w.run = .36; }
    if (state !== 'run' && w.hit === null && now - endFrom > .8) { w.start = Math.min(w.start, now - w.run); }   // pemain dah boleh main: jangan tunggu wayar terakhir
  }
  draw(now, dt);
  if (state !== 'run' && shown === 1 && tracks.every(function (w) { return w.hit !== null; })) surge(now);
}
function loop(ms) {
  if (state === 'off') return;
  requestAnimationFrame(loop);
  if (filmTime !== null || ms - painted < 30) return;   // 30 bingkai sesaat cukup: telefon sedang sibuk memuat game
  painted = ms; frame(ms / 1000);
}
function open() {
  if (el) close();
  if (!document.getElementById('ldCss')) { var s = document.createElement('style'); s.id = 'ldCss'; s.textContent = CSS; document.head.appendChild(s); }
  el = document.createElement('div'); el.id = 'ld';
  el.innerHTML = '<div class="ldAll"><canvas></canvas><i class="ldGlow"></i><canvas></canvas><div class="ldChip"><canvas></canvas></div><canvas></canvas>' +
    '<div class="ldLogo"><img class="ldOff" src="' + LOGO + '" alt=""><img class="ldOn" src="' + LOGO + '" alt=""><i class="ldLevel"><b></b></i></div></div>';
  document.body.appendChild(el);
  wrap = el.firstChild; amb = wrap.querySelector('.ldGlow'); logo = wrap.querySelector('.ldLogo'); lit = wrap.querySelector('.ldOn'); level = wrap.querySelector('.ldLevel b');
  A = wrap.children[0]; B = wrap.children[2]; C = wrap.children[4]; a = A.getContext('2d'); b = B.getContext('2d'); c = C.getContext('2d');
  spark = document.createElement('canvas'); spark.width = spark.height = 64;
  var g = spark.getContext('2d'), r = g.createRadialGradient(32, 32, 0, 32, 32, 32);
  r.addColorStop(0, '#fff'); r.addColorStop(.14, 'rgba(255,240,242,.95)'); r.addColorStop(.34, 'rgba(255,120,140,.42)'); r.addColorStop(1, 'rgba(255,46,77,0)'); g.fillStyle = r; g.fillRect(0, 0, 64, 64);
  P = 0; shown = 0; step = null; waitFrom = null; surgeFrom = null; tracks = []; state = 'run'; heard = last = clock();
  fit(); draw(last, 0); addEventListener('resize', fit); requestAnimationFrame(loop); changed();
}
function finish() { if (state !== 'run') return; state = 'end'; P = 1; endFrom = clock(); }
function close() {
  if (!el) return;
  removeEventListener('resize', fit); state = 'off'; tracks = [];
  [A, B, C, spark].forEach(function (x) { x.width = x.height = 0; });   // memori kanvas dilepas terus, bukan bila pengutip sampah sempat
  el.parentNode.removeChild(el); el = null; changed();
}

var api = window.McLoading = {
  onchange: null,
  set: function (d) {
    if (!d) return;
    if (d.off) return finish();
    if (d.wait) { if (state === 'run') { heard = waitFrom = clock(); } return; }
    if (state !== 'run') open();
    samp = !!d.samp; heard = clock(); waitFrom = null;
    var from = +d.p || 0, takes = +d['in'] || 0;
    step = takes > 0 && +d.to > from ? { from: from, to: +d.to, takes: takes, at: heard } : null;
    P = Math.max(P, bar(from));
  },
  net: function () { if (state === 'run' && waitFrom !== null) finish(); },
  on: function () { return state === 'run' || state === 'end'; },
  film: function (t) { filmTime = t; if (state !== 'off') frame(t); return state; },
  look: function () { return { state: state, p: +P.toFixed(4), shown: +shown.toFixed(4), tracks: tracks.length, lit: tracks.filter(function (w) { return w.hit !== null; }).length, w: W, h: H, k: +k.toFixed(3) }; }
};
})();
