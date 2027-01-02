#!/usr/bin/env python3
"""Python 3, tools/cef_check/site.py <port> <alamat lain>: laman untuk ujian telefon (phone_steps.h) dan Windows (tools/pc/ui_check.py), pada port dan port + 1. <alamat lain> = mesin ni pada
port + 1 seperti yang telefon nampak (http://10.0.2.2:8378/): laman lain untuk iframe."""
import http.server
import sys
import threading

PORT, OTHER = int(sys.argv[1]), sys.argv[2]
FIRST = """<!doctype html><html><head><meta name=viewport content="width=device-width, initial-scale=1"><style>body{margin:0}
#box{position:fixed;left:10vw;top:20vh;width:45vw;height:50vh;background:#ff2e78}
#b{position:absolute;left:5vw;top:5vh;width:12vw;height:8vh}
#i{position:absolute;left:5vw;top:36vh;width:30vw;height:8vh;border:0;padding:0;background:#fff;font-size:16px}
#s{position:absolute;left:5vw;top:20vh;width:30vw;height:8vh;font-size:16px}</style></head>
<body><div id=box><button id=b>Click</button><select id=s><option>One<option>Two<option>Three</select><input id=i></div>
<iframe src="{OTHER}inner" style="position:fixed;left:0;top:0;width:1px;height:1px;border:0"></iframe><script>
let n = 0; b.onclick = () => cef.emit('click', ++n); i.oninput = () => cef.emit('typed', i.value); i.onblur = () => cef.emit('left');
addEventListener('keydown', e => { cef.emit('key', e.key); if (e.key === 'F2') clip(); });
const clip = () => navigator.clipboard ? navigator.clipboard.readText().then(t => cef.emit('clip', t), e => cef.emit('clip', e.name)) : cef.emit('clip', 'none');
cef.on('clip', clip);
s.onchange = () => cef.emit('chosen', s.value);
cef.on('say', (...a) => cef.emit('heard', ...a)); cef.on('loose', () => cef.set_focus(false));
cef.on('size', () => cef.emit('size', innerWidth, innerHeight)); cef.on('seen', () => cef.emit('seen', document.visibilityState));
const gains = [], make = BaseAudioContext.prototype.createGain;  // yang cef.js buat di depan pembesar suara
BaseAudioContext.prototype.createGain = function () { const g = make.call(this); gains.push(g); return g; };
const rest = ms => new Promise(r => setTimeout(r, ms));
const peak = async x => {  // paling kuat dalam 1.5 saat: WebKit diam sekejap setiap kali <audio loop> bermula semula
  const d = new Uint8Array(x.fftSize); let most = 128;
  for (let i = 0; i < 15; i++) { await rest(100); x.getByteTimeDomainData(d); most = Math.max(most, ...d); }
  return Math.round((most - 128) / 1.28);
};
const wave = loud => {
  const n = 8000, b = new DataView(new ArrayBuffer(44 + n)), t = (o, s) => [...s].forEach((c, i) => b.setUint8(o + i, c.charCodeAt(0)));
  t(0, 'RIFF'); b.setUint32(4, 36 + n, true); t(8, 'WAVEfmt '); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 1, true);
  b.setUint32(24, 8000, true); b.setUint32(28, 8000, true); b.setUint16(32, 1, true); b.setUint16(34, 8, true); t(36, 'data'); b.setUint32(40, n, true);
  for (let i = 0; i < n; i++) b.setUint8(44 + i, 128 + loud * Math.sin(i * Math.PI / 8));
  return URL.createObjectURL(new Blob([b.buffer], {type: 'audio/wav'}));
};
let sound, context; cef.on('sound', async () => {  // sound <paused | playing> <kuat Web Audio, peratus>
  if (!sound) {
    sound = new Audio(wave(0)); sound.loop = true;
    context = new AudioContext(); context.createOscillator().connect(context.destination);
    try { await sound.play(); } catch (e) { cef.emit('sound', String(e)); return; }
  }
  cef.emit('sound', sound.paused ? 'paused' : 'playing', Math.round(gains[0].gain.value * 100));
});
cef.on('tone', async () => {  // kuat elemen <audio> yang halaman mahu separuh: tone <volume> <yang benar-benar keluar, peratus; -1 = tak lalu Web Audio>
  // dan kalau lalu Web Audio: own <nada buatan Web Audio sendiri, peratus> <keadaan>
  const before = gains.length, t = new Audio(wave(127)); t.loop = true; t.volume = .5;
  try { await t.play(); } catch (e) { cef.emit('tone', String(e)); return; }
  await rest(1500);
  const said = [t.volume, -1];
  if (gains.length > before) {
    const g = gains[gains.length - 1], c = g.context, a = c.createAnalyser(), o = c.createOscillator(), own = c.createAnalyser();
    g.connect(a); o.connect(own); o.start();
    said.splice(1, 1, await peak(a), 'own', await peak(own), c.state); o.stop();
  }
  cef.emit('tone', ...said); t.pause();
});
cef.on('tones', async () => {  // bila bunyi <audio> sampai ke Web Audio dalam WebKit ni: satu nombor setiap 250 ms, jam elemennya dan peristiwanya
  const long = seconds => {
    const n = 8000 * seconds, b = new DataView(new ArrayBuffer(44 + n)), t = (o, s) => [...s].forEach((c, i) => b.setUint8(o + i, c.charCodeAt(0)));
    t(0, 'RIFF'); b.setUint32(4, 36 + n, true); t(8, 'WAVEfmt '); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 1, true);
    b.setUint32(24, 8000, true); b.setUint32(28, 8000, true); b.setUint16(32, 1, true); b.setUint16(34, 8, true); t(36, 'data'); b.setUint32(40, n, true);
    for (let i = 0; i < n; i++) b.setUint8(44 + i, 128 + 127 * Math.sin(i * Math.PI / 8));
    return URL.createObjectURL(new Blob([b.buffer], {type: 'audio/wav'}));
  };
  const now = x => { const d = new Uint8Array(x.fftSize); x.getByteTimeDomainData(d); return Math.round((Math.max(...d) - 128) / 1.28); };
  const again = (t, ms) => t.addEventListener('seeked', () => { t.pause(); ms ? setTimeout(() => t.play(), ms) : t.play(); });
  const ways = {
    'loop': t => { t.loop = true; },
    'loop 3': t => { t.loop = true; },
    'ended play': t => { t.onended = () => t.play(); },
    'ended 0 play': t => { t.onended = () => { t.currentTime = 0; t.play(); }; },
    'ended 0 seeked play': t => { t.onended = () => { t.onseeked = () => t.play(); t.currentTime = 0; }; },
    'ended load play': t => { t.onended = () => { t.load(); t.play(); }; },
    'loop, pause play': t => { t.loop = true; again(t, 0); },
    'loop, pause 60 ms play': t => { t.loop = true; again(t, 60); },
    'loop 3, pause play': t => { t.loop = true; again(t, 0); },
    'seek 3': t => { setTimeout(() => { t.currentTime = .2; }, 1000); },
    'seek 3, pause play': t => { again(t, 0); setTimeout(() => { t.currentTime = .2; }, 1000); },
    'pause 3': t => { setTimeout(() => { t.pause(); setTimeout(() => t.play(), 300); }, 1000); },
    'cef.js loop': t => { t.loop = true; t.volume = .5; },
    'cef.js 3': t => { t.volume = .5; },
  };
  for (const way of Object.keys(ways)) {
    const before = gains.length, t = new Audio(long(/3/.test(way) ? 3 : 1)), seen = [], from = Date.now();
    let c, a;
    if (/cef.js/.test(way)) ways[way](t);
    else {
      c = new AudioContext(); a = c.createAnalyser();
      c.createMediaElementSource(t).connect(a); a.connect(c.destination);
      ways[way](t);
    }
    for (const e of ['seeking', 'seeked', 'ended', 'pause', 'playing', 'waiting', 'emptied']) t.addEventListener(e, () => seen.push(e + '!' + (Date.now() - from)));
    try { await t.play(); } catch (e) { cef.emit('tones', way, e.name); continue; }
    if (!c) {
      if (gains.length === before) { cef.emit('tones', way, 'no Web Audio'); t.pause(); continue; }
      const g = gains[gains.length - 1]; a = g.context.createAnalyser(); g.connect(a);
    }
    for (let i = 0; i < 16; i++) { await rest(250); seen.push(now(a) + '@' + t.currentTime.toFixed(2)); }
    cef.emit('tones', way + ':', seen.join(' ')); t.onended = null; t.loop = false; t.pause(); if (c) c.close();
  }
  cef.emit('tones', 'end');
});
cef.on('alert', () => { alert('Hello'); cef.emit('alert', 'closed'); });
cef.on('confirm', () => cef.emit('confirm', confirm('Sure?')));
cef.on('prompt', () => cef.emit('prompt', String(prompt('Your name?', 'Ali'))));
cef.on('microphone', async () => {
  if (!navigator.mediaDevices) return cef.emit('microphone', 'none');
  try { const m = await navigator.mediaDevices.getUserMedia({audio: true}); cef.emit('microphone', m.getAudioTracks()[0].readyState); m.getTracks().forEach(t => t.stop()); }
  catch (e) { cef.emit('microphone', e.name); }
});
cef.on('camera', () => navigator.mediaDevices && navigator.mediaDevices.getUserMedia({audio: true, video: true}).then(() => 'live', e => e.name).then(x => cef.emit('camera', x)));
</script></body></html>""".replace("{OTHER}", OTHER)
INNER = "<!doctype html><script>cef.emit('inner', 'yes')</script>"
PAGES = {
    "/memory": """<!doctype html><script>cef.emit('kept', localStorage.getItem('a') || 'nothing', document.cookie || 'nothing');
localStorage.setItem('a', 'yes'); document.cookie = 'a=yes; max-age=9999999; path=/'</script>""",
    "/first": FIRST,
    "/inner": INNER,
    "/second": """<!doctype html><html><head><meta name=viewport content="width=device-width, initial-scale=1"></head><body style="margin:0">
<div style="position:fixed;left:40vw;top:45vh;width:30vw;height:45vh;background:#145adc"></div>
<script>addEventListener('keydown', e => cef.emit('key', e.key, e.keyCode))</script></body></html>""",
    "/plain": "<!doctype html><html><head><title>PC</title></head><body><script>onload = () => setTimeout(() => cef.emit('size', innerWidth, innerHeight), 300)</script></body></html>",
}


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        path = self.path.split("?")[0]
        if path == "/moved":
            self.send_response(302)
            self.send_header("Location", "/inner?moved")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        page = PAGES.get(path)
        body = (page or "nothing here").encode()
        self.send_response(200 if page else 404)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


for port in (PORT + 1, PORT):
    server = http.server.ThreadingHTTPServer(("0.0.0.0", port), Site)
    threading.Thread(target=server.serve_forever).start()
