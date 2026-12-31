// JavaScript, source/ui/mcui/pc.js, PC sahaja (dimuat selepas skrip index.html bila html.pc). WebView2: platform/pc/cpp/mc_pc_ui.cpp.
// Papan kekunci dan penunjuk tetikus untuk halaman mcui yang sama dengan telefon.
//   MC.key('chat' | 'players')   T / TAB ditekan semasa game memegang papan kekunci; true = kotak chat terbuka
//   MC.type(teks)                huruf yang ditaip sebelum kotak chat sempat memegang papan kekunci
//   mcNative.setPointer(1 | 0)   halaman perlukan penunjuk walaupun tiada panel terbuka (dalam game, tetikus = kamera)
//   mcNative.takeKeys(1 | 0)     kotak carian senarai pemain memegang papan kekunci
// Panel yang terbuka (setModal) memegang papan kekunci, jadi kekuncinya dibaca di sini. Senarai pemain sahaja yang tidak: pemain masih berjalan.
(function () {
'use strict';
var P = MC.page, S = P.S, $ = function (id) { return document.getElementById(id); };

var opener = '';   // kekunci yang membuka chat: selagi ditahan, ulangannya bukan huruf
MC.key = function (what) {
  var list = P.listOnly();
  if (list) P.closeSb();
  if (P.anyModal()) return false;
  if (what === 'chat') { opener = 't'; P.openChat('', true); }
  else if (what === 'players' && S.conn && !list) P.openSb();
  return !!S.cb;
};

/* \n = ENTER, \b = BACKSPACE, \x1b = ESC. Yang sempat ditaip dalam kotak sendiri datang selepasnya. */
MC.type = function (early) {
  if (!S.cb) return;
  var box = $('cbIn'), text = [], end = '';
  Array.from(early).some(function (c) {
    if (c === '\n' || c === '\x1b') { end = c; return true; }
    if (c === '\b') text.pop(); else text.push(c);
  });
  box.value = (text.join('') + (end ? '' : box.value)).slice(0, box.maxLength);
  box.setSelectionRange(box.value.length, box.value.length);
  box.dispatchEvent(new Event('input'));
  if (end === '\n') P.chatSend();
  else if (end) MC.back();
};

/* ---------- penunjuk ---------- */
var pointer = false;
function needPointer() {
  var now = !!(S.spw || S.mn || S.oe || S.so || S.sb);
  if (now === pointer) return;
  pointer = now;
  try { window.mcNative.setPointer(now); } catch (e) {}
}

/* ---------- kotak carian ---------- */
var typing = false;
function takeKeys(on) {
  if (on === typing) return;
  typing = on;
  try { window.mcNative.takeKeys(on ? 1 : 0); } catch (e) {}
}
$('sb').addEventListener('pointerdown', function (e) { takeKeys(!!e.target.closest('#sbSearch')); });
MC.changed = function () {   // panel dibuka atau ditutup
  needPointer();
  if (!S.sb) takeKeys(false);
};

/* ---------- selepas setiap event dari game ---------- */
var recv = MC.recv;
MC.recv = function (ev, d) {
  recv(ev, d);
  needPointer();
  if (ev === 'players') document.querySelector('#sb .gat').textContent = P.clean(S.srv) || 'Players';
};

/* ---------- papan kekunci dalam panel ---------- */
function scrollLog(pages) { var ch = $('ch'); ch.scrollTop += pages * ch.clientHeight; }

function listKey(key) {   // dialog senarai
  var d = P.dialog(), last = d.rows.length - 1, page = 8;
  var to = {ArrowUp: d.sel - 1, ArrowDown: d.sel + 1, PageUp: d.sel - page, PageDown: d.sel + page, Home: 0, End: last}[key];
  if (to === undefined) return false;
  d.sel = Math.max(0, Math.min(last, to));
  document.querySelectorAll('#dlList tr[data-i]').forEach(function (tr, i) {
    tr.classList.toggle('on', i === d.sel);
    if (i === d.sel) tr.scrollIntoView({block: 'nearest'});
  });
  return true;
}

addEventListener('keydown', function (e) {
  var k = e.key, used = true;
  if (!e.repeat) opener = '';
  if (e.repeat && k.toLowerCase() === opener) used = true;
  else if (k === 'Escape') { if (!e.repeat) MC.back(); }
  else if (S.cb) {
    if (k === 'ArrowUp' || k === 'ArrowDown') P.hist(k === 'ArrowUp' ? 1 : -1);
    else if (k === 'PageUp' || k === 'PageDown') scrollLog(k === 'PageUp' ? -1 : 1);
    else used = k === 'Tab';
  } else if (S.dl) {
    if (P.dialog() && P.dialog().rows.length && listKey(k)) used = true;
    else if (k === 'Enter' && !e.repeat) P.dlgResp(1);
    else used = false;
  } else if (S.sb && k === 'Tab') { if (!e.repeat) P.closeSb(); }
  else used = false;
  if (used) { e.preventDefault(); e.stopPropagation(); }
}, true);
document.addEventListener('contextmenu', function (e) { e.preventDefault(); });
document.addEventListener('dragstart', function (e) { e.preventDefault(); });

try { window.mcNative.send('ready', '[]'); } catch (e) {}
})();
