#!/usr/bin/env python3
"""Python 3, tools/cef_check/site.py <port> <alamat lain>: laman untuk ujian telefon (phone_steps.h), pada port dan port + 1. <alamat lain> = mesin ni pada
port + 1 seperti yang telefon nampak (http://10.0.2.2:8378/): laman lain untuk iframe."""
import http.server
import sys
import threading

PORT, OTHER = int(sys.argv[1]), sys.argv[2]
FIRST = f"""<!doctype html><html><head><meta name=viewport content="width=device-width, initial-scale=1"><style>body{{margin:0}}
#box{{position:fixed;left:10vw;top:20vh;width:45vw;height:50vh;background:#ff2e78}}
#b{{position:absolute;left:5vw;top:5vh;width:12vw;height:8vh}}
#i{{position:absolute;left:5vw;top:36vh;width:30vw;height:8vh;border:0;padding:0;background:#fff;font-size:16px}}</style></head>
<body><div id=box><button id=b>Click</button><input id=i></div>
<iframe src="{OTHER}inner" style="position:fixed;left:0;top:0;width:1px;height:1px;border:0"></iframe><script>
let n = 0; b.onclick = () => cef.emit('click', ++n); i.oninput = () => cef.emit('typed', i.value); i.onblur = () => cef.emit('left'); addEventListener('keydown', e => cef.emit('key', e.key));
cef.on('say', (...a) => cef.emit('heard', ...a)); cef.on('loose', () => cef.set_focus(false));
cef.on('size', () => cef.emit('size', innerWidth, innerHeight));
let sound; cef.on('sound', async () => {{
  if (!sound) {{
    const n = 8000, b = new DataView(new ArrayBuffer(44 + n)), t = (o, s) => [...s].forEach((c, i) => b.setUint8(o + i, c.charCodeAt(0)));
    t(0, 'RIFF'); b.setUint32(4, 36 + n, true); t(8, 'WAVEfmt '); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 1, true);
    b.setUint32(24, 8000, true); b.setUint32(28, 8000, true); b.setUint16(32, 1, true); b.setUint16(34, 8, true); t(36, 'data'); b.setUint32(40, n, true);
    for (let i = 0; i < n; i++) b.setUint8(44 + i, 128);
    sound = new Audio(URL.createObjectURL(new Blob([b.buffer], {{type: 'audio/wav'}}))); sound.loop = true;
    try {{ await sound.play(); }} catch (e) {{ cef.emit('sound', String(e)); return; }}
  }}
  cef.emit('sound', sound.paused ? 'paused' : sound.muted ? 'muted' : 'playing');
}});</script></body></html>"""
INNER = "<!doctype html><script>cef.emit('inner', 'yes')</script>"
PAGES = {
    "/first": FIRST,
    "/inner": INNER,
    "/second": """<!doctype html><html><head><meta name=viewport content="width=device-width, initial-scale=1"></head><body style="margin:0">
<div style="position:fixed;left:40vw;top:45vh;width:30vw;height:45vh;background:#145adc"></div></body></html>""",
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
