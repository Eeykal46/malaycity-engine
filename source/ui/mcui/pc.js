// JavaScript, source/ui/mcui/pc.js, PC sahaja (dimuat selepas skrip index.html bila html.pc). WebView2: platform/pc/cpp/mc_pc_ui.cpp.
// Papan kekunci dan penunjuk tetikus untuk halaman mcui yang sama dengan telefon.
//   MC.key('chat', kekunci)      T, ` atau F6 ditekan semasa game memegang papan kekunci; true = kotak chat terbuka
//   MC.key('players' | 'older' | 'newer' | 'help')   TAB, PAGE UP, PAGE DOWN, F1
//   MC.type(teks)                huruf yang ditaip sebelum kotak chat sempat memegang papan kekunci
//   MC.away()                    tetingkap lain di depan (ALT+TAB)
//   mcNative.setPointer(sebab)   halaman perlukan penunjuk walaupun tiada panel terbuka (dalam game, tetikus = kamera): lihat needPointer
//   mcNative.takeKeys(1 | 0)     kotak carian senarai pemain memegang papan kekunci
//   send('hotkey', nama, 1 | 0), send('vkey', kod, 1 | 0), send('picture'), send('window')   kekunci F, voice chat, F8 dan ALT+ENTER yang
//                                ditekan semasa halaman memegang papan kekunci (selain tu mc_pc_ui.cpp sendiri yang membacanya)
// Panel yang terbuka (setModal) memegang papan kekunci, jadi kekuncinya dibaca di sini. Senarai pemain sahaja yang tidak: pemain masih berjalan.
(function () {
'use strict';
var P = MC.page, S = P.S, $ = function (id) { return document.getElementById(id); };

var opener = '';   // kekunci yang membuka chat: selagi ditahan, ulangannya bukan huruf
var kept = '';     // teks yang sudah ada dalam kotak semasa ia dibuka
function openKey(k) { opener = k === 'SPACE' ? ' ' : k.toLowerCase(); P.openChat('', true); kept = $('cbIn').value; }
MC.key = function (what, key) {
  if (what === 'older' || what === 'newer') { scrollLog(what === 'older' ? -1 : 1); return false; }
  if (what === 'help') { help(); return false; }
  var list = P.listOnly();
  if (list) P.closeSb();
  if (P.anyModal()) return false;
  if (what === 'chat') openKey(key || '');
  else if (what === 'players' && S.conn && !list) P.openSb();
  return !!S.cb;
};
MC.away = function () { P.closeChat(); P.closeSb(); };

/* \n = ENTER, \b = BACKSPACE, \x1b = ESC. Yang sempat ditaip dalam kotak sendiri datang selepasnya. */
MC.type = function (early) {
  if (!S.cb) return;
  var box = $('cbIn'), text = Array.from(kept), end = '';
  var after = box.value.indexOf(kept) === 0 ? box.value.slice(kept.length) : box.value;
  Array.from(early).some(function (c) {
    if (c === '\n' || c === '\x1b') { end = c; return true; }
    if (c === '\b') text.pop(); else text.push(c);
  });
  box.value = (text.join('') + (end ? '' : after)).slice(0, box.maxLength);
  box.setSelectionRange(box.value.length, box.value.length);
  box.dispatchEvent(new Event('input'));
  if (end === '\n') P.chatSend();
  else if (end) MC.back();
};

/* ---------- penunjuk ---------- */
// 1 = sentiasa. 2 = menu server: bila server membekukan pemain sahaja, selain tu tetikus masih kamera dan menu guna papan kekunci. 3 = pilih /
// edit objek: SPACE ditahan = pusing kamera.
var pointer = 0;
function needPointer() {
  var now = S.spw || S.sb ? 1 : S.oe || S.so ? 3 : S.mn ? 2 : 0;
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

/* ---------- kotak taip memegang papan kekunci: klik di sebelahnya (SAY, bilangan huruf, teks dialog) tak melepaskannya ---------- */
addEventListener('mousedown', function (e) {
  var box = e.target.closest('#cb .cbar, #dl .panel'), input = box && box.querySelector('input');
  if (input && e.target !== input) e.preventDefault();
}, true);

/* ---------- senarai pemain: klik menandakan nama, klik dua kali memilihnya (OnPlayerClickPlayer) ---------- */
$('sbList').addEventListener('click', function (e) {
  if (e.detail > 1) return;
  e.stopPropagation();
  var row = e.target.closest('.row');
  document.querySelectorAll('#sbList .row.mark').forEach(function (r) { r.classList.remove('mark'); });
  if (row) row.classList.add('mark');
}, true);

/* ---------- senarai dalam dialog: klik menandakan baris, klik dua kali = butang kiri. Telefon: ketik baris yang ditanda sekali lagi ---------- */
$('dlBody').addEventListener('click', function (e) {
  if (e.detail < 2 && e.target.closest('tr.on')) e.stopPropagation();
}, true);

/* ---------- pilih TextDraw: penunjuk di atasnya menandakannya, tanpa ditekan ---------- */
var over = 0, at = [0, 0];
function hover(e) {
  if (e.buttons & 1) return;   // sedang ditekan: index.html yang menghantarnya
  at = [e.clientX / innerWidth, e.clientY / innerHeight];
  if (!over) over = requestAnimationFrame(function () { over = 0; if (S.tds) P.send('td_touch', 1, at[0], at[1]); });
}
$('tds').addEventListener('pointermove', hover);
$('tds').addEventListener('pointerup', hover);
$('tds').addEventListener('pointerleave', function (e) { if (S.tds && !(e.buttons & 1)) P.send('td_touch', 3, 0, 0); });

var listed = false;
MC.changed = function () {   // panel dibuka atau ditutup
  var list = !!S.sb;
  needPointer();
  if (!list) takeKeys(false);
  if (list === listed) return;
  listed = list;
  look.toggle('list', list);   // senarai pemain menutup chat, kill feed dan HUD GTA, macam SA-MP PC
  P.send('hotkey', 'list', list ? 1 : 0);
};

/* ---------- selepas setiap event dari game ---------- */
var recv = MC.recv, look = document.body.classList;
MC.recv = function (ev, d) {
  recv(ev, d);
  if (ev === 'chat_mode') { look.toggle('chn', d === 1); look.toggle('ch0', d === 0); }   // F7: 1 tanpa garis tepi, 0 tersembunyi
  else if (ev === 'kf_on') look.toggle('kf0', !d);     // F9
  else if (ev === 'clean') look.toggle('clean', !!d);  // F10 ditahan
  else if (ev === 'tk') voiceKey = d.v ? d.k : 0;
  else if (ev === 'keys') changed = d;                 // kekunci yang pemain tukar dalam launcher
  else if (ev === 'stats') statistics(d);              // F5 ditahan
  needPointer();
  if (ev === 'players') document.querySelector('#sb .gat').textContent = P.clean(S.srv) || 'Players';
};

/* ---------- F5 ditahan: graf 60 saat yang lepas, kiri atas (pilihan user 31 Dis 2026). Nombor: source/samp/core/net_stats.cpp ---------- */
var POINTS = 120, GRAPH_W = 320, GRAPH_H = 62;
var net = null;   // kotaknya: {el, set(nama, teks)}, dibuat kali pertama F5 ditekan
function lineOf(values, top, fill) {   // nilai -1 = belum diukur: garis terputus di situ. Yang terbaru di tepi kanan
  var parts = [[]];
  values.forEach(function (v, i) {
    if (v < 0) { if (parts[parts.length - 1].length) parts.push([]); return; }
    parts[parts.length - 1].push(((POINTS - values.length + i) * GRAPH_W / (POINTS - 1)).toFixed(1) + ' ' + (GRAPH_H - 4 - (GRAPH_H - 10) * Math.min(1, v / top)).toFixed(1));
  });
  return parts.filter(function (p) { return p.length; }).map(function (p) {
    var line = p.join('L');
    return fill ? 'M' + parseFloat(p[0]) + ' ' + GRAPH_H + 'L' + line + 'L' + parseFloat(p[p.length - 1]) + ' ' + GRAPH_H + 'Z' : 'M' + line;
  }).join('');
}
function netBox() {
  var graph = function (key, name, unit) {
    return '<div class="g"><div class="t"><small>' + name + '</small><b><span data-v="' + key + '"></span><i>' + unit + '</i></b></div>' +
      '<svg viewBox="0 0 ' + GRAPH_W + ' ' + GRAPH_H + '"><path class="grid" d="M0 15.5H320M0 31.5H320M0 46.5H320"/><path class="area" data-p="' + key + 'Area"/><path data-p="' + key +
      '"/><path class="two" data-p="' + key + 'Two"/></svg></div>';
  };
  var rows = [['loss', 'Loss'], ['near', 'Players'], ['veh', 'Vehicles'], ['obj', 'Objects'], ['lag', 'Lag comp'], ['rate', 'Send'], ['st', 'Stream'], ['mem', 'Game']];
  var el = document.createElement('div'), at = {};
  el.id = 'net';
  el.innerHTML = '<div class="h"><b>NETWORK</b><small>LAST 60 S</small></div>' + graph('fps', 'FPS', '') + graph('ping', 'PING', 'ms') + graph('speed', 'DOWN / UP', 'KB/s') +
    '<div class="l">' + rows.map(function (r) { return '<div><span>' + r[1] + '</span><em data-v="' + r[0] + '"></em></div>'; }).join('') + '</div>';
  el.querySelectorAll('[data-v],[data-p]').forEach(function (e) { at[e.dataset.v || 'path_' + e.dataset.p] = e; });
  document.body.appendChild(el);
  return {
    text: function (name, value) { at[name].textContent = value; },
    draw: function (name, values, least, second) {
      var top = Math.max.apply(null, [least].concat(values, second || [])) * 1.08;
      at['path_' + name + 'Area'].setAttribute('d', lineOf(values, top, true));
      at['path_' + name].setAttribute('d', lineOf(values, top));
      if (second) at['path_' + name + 'Two'].setAttribute('d', lineOf(second, top));
    }
  };
}
function statistics(d) {
  look.toggle('net', !!d);
  if (!d) return;
  net = net || netBox();
  net.text('fps', d.fps);
  net.text('ping', d.ping < 0 ? '-' : d.ping);
  net.text('speed', d.down.toFixed(1) + ' / ' + d.up.toFixed(1));
  net.draw('fps', d.h[0], 60);
  net.draw('ping', d.h[1], 100);
  net.draw('speed', d.h[2], 10, d.h[3]);
  net.text('loss', d.loss.toFixed(1) + ' %');
  net.text('near', d.near);
  net.text('veh', d.veh);
  net.text('obj', d.obj);
  net.text('lag', d.lag);
  net.text('rate', d.rate + ' ms');
  net.text('st', d.st + ' MB');
  net.text('mem', d.mem + ' MB');
}

/* ---------- F1: senarai kekunci dalam kotak dialog (pilihan user 31 Dis 2026) ---------- */
var voiceKey = 0;   // kekunci bercakap yang skrip server daftar (kod Windows), 0 = server tiada voice chat
var changed = {};   // kod Windows kekunci asal -> [nama, kod Windows] yang ditekan sekarang; kod 0 = butang tetikus
function keyName(code) {
  var names = {9: 'TAB', 16: 'SHIFT', 17: 'CTRL', 18: 'ALT', 20: 'CAPS LOCK', 32: 'SPACE', 33: 'PAGE UP', 34: 'PAGE DN', 192: '`'};
  if (changed[code]) return changed[code][0];
  if (names[code]) return names[code];
  if (code >= 48 && code <= 57 || code >= 65 && code <= 90) return String.fromCharCode(code);
  if (code >= 96 && code <= 105) return 'NUM ' + (code - 96);
  return code >= 112 && code <= 123 ? 'F' + (code - 111) : 'KEY ' + code;
}
function keyNames(codes) { return codes.map(keyName).join(', '); }
function pressed(e, usual) { return e.keyCode === (changed[usual] ? changed[usual][1] : usual); }
function help() {
  var open = P.dialog();
  if (open) { if (open.tag) P.dlgResp(1); return; }   // F1 sekali lagi menutupnya; dialog server tak diganggu
  if (P.listOnly()) P.closeSb();
  if (P.anyModal() && !S.cb) return;
  P.showDlg({tag: 'KEYBOARD', st: 0, t: 'SA-MP Keys', m: '', b1: 'OK', b2: ''});
  var rows = [[keyNames([84, 192, 117]), 'Chat'], [keyName(9), 'Player list'], ['F1', 'This list'], ['F4', 'Choose another class after the next death'],
    ['F5', 'Network graphs (hold)'],
    ['F7', 'Chat: normal, no outline, hidden'], ['F8', 'Save a picture'], ['F9', 'Kill feed on or off'], ['F10', 'Hide everything (hold)']];
  if (voiceKey) rows.push([keyName(voiceKey), 'Talk (hold)']);
  rows.push([changed[33] || changed[34] ? keyNames([33, 34]) : 'PAGE UP / DOWN', 'Older and newer chat lines'], [keyName(71), 'Enter a vehicle as passenger'],
    [keyNames([89, 78, 72, 50, 18]), "Keys for the server's own scripts"]);
  var box = document.querySelector('#dlBody .dtext');
  box.classList.add('keys');
  rows.forEach(function (row) {
    ['b', 'span'].forEach(function (tag, i) { box.appendChild(document.createElement(tag)).textContent = row[i]; });
  });
}

/* ---------- papan kekunci dalam panel ---------- */
function scrollLog(pages) { var ch = $('ch'); ch.scrollTop += pages * ch.clientHeight; }
$('ch').addEventListener('scroll', function () {
  this.classList.toggle('up', this.scrollTop + this.clientHeight < this.scrollHeight - 2);
});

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

var FKEYS = {F4: 'f4', F5: 'f5', F7: 'f7', F9: 'f9', F10: 'f10'};
var held = {};   // F5 dan F10 berkesan selagi ditahan
function letGo(k) { if (held[k]) { held[k] = false; P.send('hotkey', FKEYS[k], 0); } }

/* Voice chat: skrip server menamakan kekuncinya dengan kod Windows (= keyCode). Bukan semasa menaip. */
var talking = {};
function talk(code, on) {
  if (on) talking[code] = true; else delete talking[code];
  P.send('vkey', code, on ? 1 : 0);
}
addEventListener('keyup', function (e) {
  letGo(e.key);
  if (talking[e.keyCode]) talk(e.keyCode, false);
}, true);
addEventListener('blur', function () {
  Object.keys(talking).forEach(function (code) { talk(+code, false); });
  Object.keys(held).forEach(letGo);
});

addEventListener('keydown', function (e) {
  var k = e.key, used = true, focus = document.activeElement;
  if (!e.repeat) opener = '';
  if (!e.repeat && !(focus && focus.tagName === 'INPUT')) talk(e.keyCode, true);
  if (e.repeat && k.toLowerCase() === opener) used = true;
  else if (k === 'F4' && e.altKey) used = false;   // Windows menutup game
  else if (k === 'Enter' && e.altKey) { if (!e.repeat) P.send('window'); }   // seluruh skrin <-> tetingkap
  else if (FKEYS[k]) {
    if (!e.repeat) P.send('hotkey', FKEYS[k], 1);
    if (k === 'F5' || k === 'F10') held[k] = true;
  }
  else if (k === 'F8') { if (!e.repeat) P.send('picture'); }
  else if (k === 'F1') { if (!e.repeat) help(); }
  else if (k === 'F6') { if (!e.repeat) { if (S.cb) P.closeChat(); else openKey(k); } }
  else if (k === 'Escape') { if (!e.repeat) MC.back(); }
  else if (S.wa) used = false;   // soalan mikrofon dijawab dengan tetikus: ENTER jangan menjawab dialog di bawahnya
  else if (S.cb) {
    if (k === 'ArrowUp' || k === 'ArrowDown') P.hist(k === 'ArrowUp' ? 1 : -1);
    else if (k === 'PageUp' || k === 'PageDown') scrollLog(k === 'PageUp' ? -1 : 1);
    else used = k === 'Tab';
  } else if (S.dl) {
    if (P.dialog() && P.dialog().rows.length && listKey(k)) used = true;
    else if (k === 'Enter' && !e.repeat) P.dlgResp(1);
    else used = false;
  } else if (S.sb && pressed(e, 9)) { if (!e.repeat) P.closeSb(); }
  else if (S.tds && !P.anyModal() && (pressed(e, 84) || (changed[192] ? pressed(e, 192) : k === '`'))) openKey(k);   // pilih TextDraw: chat dan senarai masih boleh dibuka
  else if (S.tds && !P.anyModal() && pressed(e, 9)) P.openSb();
  else if (S.tds && !P.anyModal() && (k === 'PageUp' || k === 'PageDown')) scrollLog(k === 'PageUp' ? -1 : 1);
  else used = false;
  if (used) { e.preventDefault(); e.stopPropagation(); }
}, true);
document.addEventListener('contextmenu', function (e) { e.preventDefault(); });
document.addEventListener('dragstart', function (e) { e.preventDefault(); });

try { window.mcNative.send('ready', '[]'); } catch (e) {}
P.send('hotkey', 'graph', 1);   // game terus mengukur ping: graf F5 mahu 60 saat yang lepas
})();
