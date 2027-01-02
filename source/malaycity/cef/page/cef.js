// JavaScript, source/malaycity/cef/page/cef.js, semua platform (WebView Android, WKWebView iOS, WebView2 PC). Dijalankan sebelum skrip
// pertama setiap halaman CEF, dan setiap iframe di dalamnya. Memberi halaman objek `cef` yang sama dengan samp-cef.
//   halaman -> app: satu teks "jenis\nnama\nteks"
//   app -> halaman: __mcCef(nama, [hujah]), __mcCef.silence(senyap), __mcCef.volume(0..1), __mcCef.key(...), __mcCef.typing(), __mcCef.leave()
(function () {
  'use strict';
  if (window.__mcCef) return;
  var inside = window !== window.top;  // dalam iframe: lewat halaman utama, hanya ia yang bercakap dengan app
  var iphone = !!(window.webkit && webkit.messageHandlers);
  var app = function () {};
  if (!inside) {
    if (window.mcWeb) {
      var android = window.mcWeb;
      app = function (text) { android.said(text); };
    } else if (window.webkit && webkit.messageHandlers && webkit.messageHandlers.mcWeb) {
      var handler = webkit.messageHandlers.mcWeb;
      app = function (text) { handler.postMessage(text); };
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

  // ---- bunyi: kuatnya ikut bunyi GTA, dan halaman yang disorok terus jalan dalam senyap

  var silent = false, level = 1;
  var playing = [], contexts = [];  // elemen yang sedang dimainkan (new Audio() tak masuk document), AudioContext yang ada bunyi
  var wishes = new WeakMap();       // elemen -> {volume, muted} yang halaman minta; yang sebenar = itu x loud()
  var gates = new WeakMap();        // AudioContext -> GainNode di depan pembesar suara

  function loud() { return silent ? 0 : level; }

  var media = window.HTMLMediaElement && HTMLMediaElement.prototype;
  var real = {};
  if (media) ['volume', 'muted'].forEach(function (name) { real[name] = Object.getOwnPropertyDescriptor(media, name); });
  function read(element, name) { return real[name] ? real[name].get.call(element) : element[name]; }
  function write(element, name, value) {
    if (read(element, name) === value) return;
    if (real[name]) real[name].set.call(element, value);
    else element[name] = value;
  }

  function wish(element) {
    var w = wishes.get(element);
    if (!w) wishes.set(element, w = {volume: read(element, 'volume'), muted: read(element, 'muted')});
    return w;
  }

  function tune(element) {
    var w = wish(element), now = loud();
    write(element, 'muted', w.quiet = w.muted || now === 0 || iphone && w.volume === 0);
    if (iphone) {
      write(element, 'volume', 1);
      through(element, w, now);
    } else if (now) write(element, 'volume', w.set = w.volume * now);
  }

  // iPhone: skrip tak boleh mengubah kuat elemen, hanya GainNode boleh. Bunyi dari laman lain tanpa CORS jadi senyap lewat jalan tu: ia kekal penuh
  var mixer;
  function through(element, w, now) {
    if (w.gain) {
      w.gain.gain.value = w.muted ? 0 : w.volume * now;
      mixer.resume();
      return;
    }
    if (!now || w.volume * now === 1 || !window.AudioContext || !reachable(element)) return;
    // WebKit: yang disambung semasa ia baru hendak berbunyi kekal senyap. Sebelum tu atau selepas tu baik
    if (element.readyState > 0 && !element.paused && !element.currentTime) return void later(element, w);
    mixer = mixer || new AudioContext();
    w.gain = mixer.createGain();
    connect.call(mixer.createMediaElementSource(element), w.gain);
    connect.call(w.gain, mixer.destination);
    through(element, w, now);
  }

  function later(element, w) {
    if (w.waiting) return;
    w.waiting = true;
    element.addEventListener('timeupdate', function () {
      w.waiting = false;
      tune(element);
    }, {once: true});
  }

  // Bunyi yang Web Audio boleh baca
  function reachable(element) {
    var source = element.querySelector('source[src]'), from = element.currentSrc || element.src || (source ? source.src : '');
    if (!from || element.srcObject || /\.m3u8?([?#]|$)/i.test(from)) return false;
    return /^(blob|data):/.test(from) || element.crossOrigin !== null || new URL(from).origin === location.origin;
  }

  function sound() {
    playing.concat(Array.prototype.slice.call(document.querySelectorAll('audio,video'))).forEach(tune);
    contexts = contexts.filter(function (c) { return c.state !== 'closed'; });
    contexts.forEach(function (c) { gates.get(c).gain.value = loud(); });
    frames({mcCefSound: [silent, level]});
  }

  if (media) {
    if (real.volume && real.muted) {
      Object.defineProperty(media, 'volume', {
        configurable: true, enumerable: true,
        get: function () { return wishes.has(this) ? wishes.get(this).volume : read(this, 'volume'); },
        set: function (value) {
          var w = wish(this);
          real.volume.set.call(this, value);  // nilai yang salah: ralat yang sama macam biasa
          w.volume = Number(value);
          tune(this);
        }
      });
      Object.defineProperty(media, 'muted', {
        configurable: true, enumerable: true,
        get: function () { return wishes.has(this) ? wishes.get(this).muted : read(this, 'muted'); },
        set: function (on) { wish(this).muted = !!on; tune(this); }
      });
    }
    var start = function (element) {
      if (playing.indexOf(element) < 0) playing.push(element);
      tune(element);
      if (wish(element).watched) return;
      wish(element).watched = true;
      ['pause', 'ended'].forEach(function (end) {
        element.addEventListener(end, function () { playing = playing.filter(function (e) { return e !== element; }); });
      });
      if (iphone) element.addEventListener('loadedmetadata', function () { tune(element); });  // baru sekarang alamatnya diketahui
    };
    var play = media.play;
    media.play = function () {
      start(this);
      return play.apply(this, arguments);
    };
    document.addEventListener('play', function (e) { start(e.target); }, true);  // autoplay, butang <video controls>
    document.addEventListener('volumechange', function (e) {                     // pemain menukarnya dengan <video controls>
      var w = wishes.get(e.target), now = loud();
      if (!w || !now) return;
      if (read(e.target, 'muted') !== w.quiet) w.muted = w.quiet = !w.quiet;
      if (!iphone && read(e.target, 'volume') !== w.set) w.volume = Math.min(1, (w.set = read(e.target, 'volume')) / now);
    }, true);
  }

  // Yang disambung terus ke pembesar suara lalu satu GainNode dulu. OfflineAudioContext tak berbunyi: dibiarkan
  var connect = window.AudioNode && AudioNode.prototype.connect;
  function speaker(node) {
    var context = node && window.AudioDestinationNode && node instanceof AudioDestinationNode && node.context;
    if (!context || context.startRendering) return null;
    var gate = gates.get(context);
    if (!gate) {
      gates.set(context, gate = context.createGain());
      gate.gain.value = loud();
      connect.call(gate, node);
      contexts.push(context);
    }
    return gate;
  }
  if (connect) ['connect', 'disconnect'].forEach(function (name) {
    var original = AudioNode.prototype[name];
    AudioNode.prototype[name] = function (to) {
      var gate = speaker(to), values = Array.prototype.slice.call(arguments);
      if (gate) values[0] = gate;
      var made = original.apply(this, values);
      return gate && made ? to : made;
    };
  });

  // ---- kamera tiada. Ditolak di sini: kalau tak, permintaan kamera + mikrofon bertanya pemain tentang mikrofon dahulu, kemudian gagal juga

  var devices = window.MediaDevices && MediaDevices.prototype, capture = devices && devices.getUserMedia;
  if (capture) devices.getUserMedia = function (wanted) {
    if (wanted && wanted.video) return Promise.reject(new DOMException('Pages in the game have no camera', 'NotAllowedError'));
    return capture.apply(this, arguments);
  };

  // ---- iPhone: WKWebView yang app sorok masih dikira nampak. document.hidden dan visibilitychange jadi macam di platform lain

  var seen = function () {};
  var covered = iphone && Object.getOwnPropertyDescriptor(Document.prototype, 'hidden');
  if (covered && covered.get) (function () {
    var hidden = function () { return silent || covered.get.call(document); }, last = hidden();
    Object.defineProperty(document, 'hidden', {configurable: true, get: hidden});
    Object.defineProperty(document, 'visibilityState', {configurable: true, get: function () { return hidden() ? 'hidden' : 'visible'; }});
    document.addEventListener('visibilitychange', function (e) {
      if (hidden() === last) e.stopImmediatePropagation();  // app ke latar sedangkan halaman memang sudah tersorok
      last = hidden();
    }, true);
    seen = function () { if (hidden() !== last) document.dispatchEvent(new Event('visibilitychange', {bubbles: true})); };
  })();

  // ---- kekunci untuk halaman yang mendengar tanpa memegang fokus (cef_always_listen_keys). held = McKeyHeld

  function key(down, name, code, number, held, repeat) {
    var target = document.activeElement || document.body || document.documentElement || document;
    if (target.contentWindow) return void target.contentWindow.postMessage({mcCefKey: Array.prototype.slice.call(arguments)}, '*');
    var place = /^(Shift|Control|Alt|Meta)(Left|Right)|^(Numpad)/.exec(code);
    var side = !place ? 0 : place[3] ? 3 : place[2] === 'Left' ? 1 : 2;  // KeyboardEvent.location
    var send = function (type, letter) {
      var event = new KeyboardEvent(type, {
        key: name, code: code, location: side, repeat: !!repeat, bubbles: true, cancelable: true, composed: true, view: window,
        shiftKey: !!(held & 1), ctrlKey: !!(held & 2), altKey: !!(held & 4), metaKey: !!(held & 8)
      });
      var all = {keyCode: letter || number, which: letter || number, charCode: letter};
      Object.keys(all).forEach(function (one) { Object.defineProperty(event, one, {value: all[one]}); });
      return target.dispatchEvent(event);
    };
    var letter = name === 'Enter' ? 13 : name.length === 1 && !(held & 14) ? name.charCodeAt(0) : 0;
    if (send(down ? 'keydown' : 'keyup', 0) && down && letter) send('keypress', letter);
  }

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

  deliver.silence = function (on) { silent = on; sound(); seen(); };
  deliver.volume = function (to) { level = to; sound(); };
  deliver.key = key;
  deliver.typing = typing;
  deliver.leave = leave;
  Object.defineProperty(window, '__mcCef', {value: deliver});

  window.addEventListener('message', function (e) {
    var data = e.data;
    if (!data || typeof data !== 'object') return;
    var ours = true;
    var above = inside && e.source === window.parent;
    if (!inside && data.mcCefSay === 'start\n\n') e.source.postMessage({mcCefSound: [silent, level]}, '*');
    else if (!inside && typeof data.mcCefSay === 'string') app(data.mcCefSay);
    else if (above && Array.isArray(data.mcCefEvent)) deliver(data.mcCefEvent[0], data.mcCefEvent[1]);
    else if (above && Array.isArray(data.mcCefKey)) key.apply(null, data.mcCefKey);
    else if (inside && Array.isArray(data.mcCefSound) && (above || e.source === window.top)) {
      silent = data.mcCefSound[0];
      level = data.mcCefSound[1];
      sound();
      seen();
    } else ours = false;
    if (ours) e.stopImmediatePropagation();
  }, true);
  say('start', '', '');  // app memberitahu kuat bunyi sekarang
  if (inside) return;

  window.addEventListener('error', function (e) {
    if (e.message) say('error', '', e.message + ' (' + (e.filename || '') + ':' + (e.lineno || 0) + ')');
  });
  var watch = new MutationObserver(prepare);
  watch.observe(document, {childList: true, subtree: true});
  document.addEventListener('DOMContentLoaded', prepare);
})();
