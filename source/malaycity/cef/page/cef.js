// JavaScript, source/malaycity/cef/page/cef.js, semua platform (WebView Android, WKWebView iOS, WebView2 PC). Dijalankan sebelum skrip
// pertama setiap halaman CEF, dan setiap iframe di dalamnya. Memberi halaman objek `cef` yang sama dengan samp-cef.
//   halaman -> app: satu teks "jenis\nnama\nteks"
//   app -> halaman: __mcCef(nama, [hujah]), __mcCef.silence(senyap), __mcCef.typing(), __mcCef.leave()
(function () {
  'use strict';
  if (window.__mcCef) return;
  var inside = window !== window.top;  // dalam iframe: lewat halaman utama, hanya ia yang bercakap dengan app
  var app = function () {};
  if (!inside) {
    if (window.mcWeb) {
      var android = window.mcWeb;
      app = function (text) { android.said(text); };
    } else if (window.webkit && webkit.messageHandlers && webkit.messageHandlers.mcWeb) {
      var iphone = webkit.messageHandlers.mcWeb;
      app = function (text) { iphone.postMessage(text); };
    } else if (window.chrome && chrome.webview) {
      var pc = chrome.webview;
      app = function (text) { pc.postMessage(text); };
    }
  }
  var has = function (name) { return Object.prototype.hasOwnProperty.call(events, name); };
  var events = {};

  function say(kind, name, text) {
    var message = kind + '\n' + String(name).replace(/\n/g, ' ') + '\n' + text;
    if (inside) window.top.postMessage({mcCefSay: message}, '*');
    else app(message);
  }

  function frames(message) {
    for (var i = 0; i < window.frames.length; i++) window.frames[i].postMessage(message, '*');
  }

  // ---- teks yang PAWN terima

  function number(n) {
    if (n === Infinity) return 'inf';
    if (n === -Infinity) return '-inf';
    var text = String(n);
    if (text.indexOf('e') < 0) return text;  // 1e+21 dan 1e-7 ditulis penuh: floatval PAWN tak kenal tatatanda tu
    return Math.abs(n) >= 1 ? n.toLocaleString('en-US', {useGrouping: false, maximumFractionDigits: 0}) : n.toFixed(20).replace(/\.?0+$/, '');
  }

  function text(value) {
    switch (typeof value) {
      case 'string': return value;
      case 'boolean': return value ? '1' : '0';
      case 'number': return number(value);
      default: return 'CEF_NULL';
    }
  }

  function yes(value) { return value === true || value === 1 ? '1' : '0'; }

  // ---- cef

  window.cef = {
    version: '0.1.0',
    on: function (name, callback) {
      if (arguments.length !== 2 || typeof callback !== 'function') return;
      name = String(name);
      if (!has(name)) events[name] = [];
      events[name].push(callback);
    },
    off: function (name, callback) {
      name = String(name);
      var at = has(name) ? events[name].indexOf(callback) : -1;
      if (at >= 0) events[name].splice(at, 1);
    },
    emit: function (name) {
      if (typeof name !== 'string') return;
      say('emit', name, Array.prototype.slice.call(arguments, 1).map(text).join(' '));
    },
    hide: function (on) { if (arguments.length === 1) say('hide', yes(on), ''); },
    set_focus: function (on) { if (arguments.length === 1) say('focus', yes(on), ''); }
  };

  function deliver(name, values) {
    (has(name) ? events[name].slice() : []).forEach(function (callback) {
      try {
        callback.apply(window, values);
      } catch (error) {
        setTimeout(function () { throw error; }, 0);  // macam ralat biasa: window.onerror halaman dan log app nampak
      }
    });
    frames({mcCefEvent: [name, values]});
  }

  // ---- halaman yang disorok terus jalan tanpa bunyi. Hanya untuk WebView yang tiada suis bunyi sendiri

  var silent = false, playing = [], contexts = [];

  function hush(element) {
    if (silent && !element.muted) element.mcLoud = element.muted = true;
    else if (!silent && element.mcLoud) element.mcLoud = element.muted = false;
  }

  function silence(on) {
    silent = on;
    playing.concat(Array.prototype.slice.call(document.querySelectorAll('audio,video'))).forEach(hush);
    contexts = contexts.filter(function (c) { return c.state !== 'closed'; });
    contexts.forEach(function (c) {
      if (on && c.state === 'running') c.mcLoud = !!c.suspend();
      else if (!on && c.mcLoud) c.mcLoud = !c.resume();
    });
    frames({mcCefSilence: on});
  }

  if (window.HTMLMediaElement) {
    var play = HTMLMediaElement.prototype.play;
    HTMLMediaElement.prototype.play = function () {  // new Audio() tak pernah masuk document
      var element = this;
      if (playing.indexOf(element) < 0) {
        playing.push(element);
        ['pause', 'ended'].forEach(function (end) {
          element.addEventListener(end, function () { playing = playing.filter(function (e) { return e !== element; }); });
        });
      }
      hush(element);
      return play.apply(element, arguments);
    };
    document.addEventListener('play', function (e) { hush(e.target); }, true);
  }
  ['AudioContext', 'webkitAudioContext'].forEach(function (name) {
    if (!window[name] || !window.Proxy) return;
    window[name] = new Proxy(window[name], {
      construct: function (original, values, self) {
        var made = Reflect.construct(original, values, self);
        contexts.push(made);
        if (silent) silence(true);
        return made;
      }
    });
  });

  // ---- telefon

  // Kotak yang sedang ditaip, [atas, bawah] sebagai pecahan tinggi skrin: app menaikkan halaman supaya papan kekunci tak menutupnya
  function typing() {
    var e = document.activeElement;
    if (!e || e === document.body || e === document.documentElement) return null;
    var box = e.getBoundingClientRect();
    return [box.top / window.innerHeight, box.bottom / window.innerHeight];
  }

  // Papan kekunci telefon ditutup: kotak yang ditaip dilepaskan
  function leave() {
    var e = document.activeElement;
    if (e && e !== document.body && e.blur) e.blur();
  }

  // Sebaik <head> habis dibaca. Halaman yang tak menyebut skrin telefon direka untuk PC: disusun pada 1280 x 720 atau lebih, kemudian
  // dikecilkan. Dua ketikan pantas pada butang bukan zum
  function prepare() {
    if (!document.head || (!document.body && document.readyState === 'loading')) return;
    watch.disconnect();
    document.removeEventListener('DOMContentLoaded', prepare);
    if (navigator.maxTouchPoints > 0) {
      var style = document.createElement('style');
      style.textContent = 'html{touch-action:pan-x pan-y}';
      document.head.insertBefore(style, document.head.firstChild);
    }
    if (document.querySelector('meta[name="viewport"]')) return;
    var w = Math.max(screen.width, screen.height), h = Math.min(screen.width, screen.height), meta = document.createElement('meta');
    meta.name = 'viewport';
    meta.content = 'width=' + Math.round(Math.max(1280, h ? 720 * w / h : 0));
    document.head.appendChild(meta);
  }

  document.addEventListener('focusin', function () { say('typing', '', ''); });  // Android: kotak lain, mungkin lebih rendah

  deliver.silence = silence;
  deliver.typing = typing;
  deliver.leave = leave;
  Object.defineProperty(window, '__mcCef', {value: deliver});

  window.addEventListener('message', function (e) {
    var data = e.data;
    if (!data || typeof data !== 'object') return;
    var ours = true;
    if (!inside && typeof data.mcCefSay === 'string') app(data.mcCefSay);
    else if (inside && e.source === window.parent && Array.isArray(data.mcCefEvent)) deliver(data.mcCefEvent[0], data.mcCefEvent[1]);
    else if (inside && e.source === window.parent && typeof data.mcCefSilence === 'boolean') silence(data.mcCefSilence);
    else ours = false;
    if (ours) e.stopImmediatePropagation();
  }, true);
  if (inside) return;

  window.addEventListener('error', function (e) {
    if (e.message) say('error', '', e.message + ' (' + (e.filename || '') + ':' + (e.lineno || 0) + ')');
  });
  var watch = new MutationObserver(prepare);
  watch.observe(document, {childList: true, subtree: true});
  document.addEventListener('DOMContentLoaded', prepare);
})();
