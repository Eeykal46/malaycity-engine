#!/usr/bin/env python3
"""Python 3 + Playwright + Pillow, tools/demo/demo_pc_stats.py: demo statistik F5 di PC (gaya 3 - 6) dan tab Voice dalam Settings launcher.

    python3 tools/demo/demo_pc_stats.py <folder gambar game 1920x1080> <folder keluar>

User 31 Dis 2026 16:28: "f1 ok , f11 buat lain aku nak letak di setting luar kat launcher , f5 cuba bagi demo lain sytle lain". Gaya 1 dan 2:
demo_pc_keys.py. Halaman mcui dan launcher sebenar (mod PC) atas gambar game sebenar dari workflow "PC screens" bahagian scenes.
Keluar: DEMO_PC_F5.jpg, DEMO_PC_launcher_voice.jpg.
"""
import asyncio
import json
import math
import pathlib
import random
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
SCENES, OUT = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
FONTS = REPO / "source/ui/mcui/f"
W, VIEW = 1600, 1351
NATIVE = "window.mcNative={send(){},setModal(){},setHots(){},setHot(){},setPointer(){},takeKeys(){}}"

STYLE = """
.ns{position:fixed;z-index:6;color:#fff;font-family:McMono,monospace}
.ns b{font-family:McTek,Impact,sans-serif;font-weight:900;letter-spacing:.01em}
.ns .ok{display:inline-block;width:8px;height:8px;background:#30D158;transform:rotate(45deg);margin-right:8px;box-shadow:0 0 8px rgba(48,209,88,.7)}
.ns small{color:rgba(255,255,255,.56);letter-spacing:.16em;text-transform:uppercase}

/* 3: jalur atas */
#s3{left:50%;top:0;width:940px;margin-left:-470px;filter:drop-shadow(0 6px 14px rgba(0,0,0,.45))}
#s3 .bar{display:flex;height:66px;background:rgba(8,6,10,.9);clip-path:polygon(0 0,100% 0,calc(100% - 20px) 100%,20px 100%);padding:0 34px}
#s3 .c{flex:1;display:flex;flex-direction:column;justify-content:center;align-items:center;position:relative;gap:1px}
#s3 .c+.c::before{content:"";position:absolute;left:0;top:16px;bottom:16px;width:2px;background:var(--red);transform:skewX(-14deg)}
#s3 small{font-size:11px}#s3 b{font-size:27px;line-height:30px}#s3 b i{font:400 13px McMono,monospace;color:rgba(255,255,255,.6);margin-left:5px}
#s3 .line{height:3px;background:var(--red);margin:0 21px}
#s3 .sub{margin:0 40px;height:29px;display:flex;justify-content:space-between;align-items:center;padding:0 24px;font-size:12.6px;letter-spacing:.05em;color:rgba(255,255,255,.86);
  background:rgba(8,6,10,.78);clip-path:polygon(0 0,100% 0,calc(100% - 12px) 100%,12px 100%)}
#s3 .sub u{text-decoration:none;color:var(--red)}

/* 4: meter */
#s4{left:50%;bottom:20px;width:700px;margin-left:-350px;filter:drop-shadow(0 8px 18px rgba(0,0,0,.5))}
#s4 svg{display:block;width:700px;height:236px}
#s4 .row{display:flex;justify-content:center;gap:0;height:46px;background:rgba(8,6,10,.9);margin:-6px 26px 0;clip-path:polygon(14px 0,calc(100% - 14px) 0,100% 100%,0 100%);padding:0 22px}
#s4 .row div{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center}
#s4 .row small{font-size:10px;letter-spacing:.12em}#s4 .row b{font-size:16px;line-height:18px}

/* 5: graf hidup */
#s5{right:22px;top:22px;width:352px;background:rgba(8,6,10,.88);clip-path:polygon(16px 0,100% 0,100% calc(100% - 16px),calc(100% - 16px) 100%,0 100%,0 16px);padding:0 0 12px}
#s5 .h{display:flex;justify-content:space-between;align-items:center;height:38px;padding:0 16px 0 22px;border-bottom:2px solid var(--red)}
#s5 .h b{font-size:15px}#s5 .h small{font-size:11px}
#s5 .g{padding:9px 16px 0}
#s5 .g .t{display:flex;justify-content:space-between;align-items:baseline}#s5 .g .t small{font-size:11.5px}#s5 .g .t b{font-size:21px;line-height:24px}
#s5 .g .t b i{font:400 12px McMono,monospace;color:rgba(255,255,255,.6);margin-left:4px}
#s5 svg{display:block;width:320px;height:62px;background:rgba(255,255,255,.035)}
#s5 .l{display:grid;grid-template-columns:1fr 1fr;gap:4px 20px;padding:12px 16px 0;font-size:12.6px}
#s5 .l div{display:flex;justify-content:space-between}#s5 .l span{color:rgba(255,255,255,.58)}

/* 6: papan tengah */
#s6{inset:0;background:rgba(5,2,4,.42);display:flex;align-items:center;justify-content:center}
#s6 .b{width:980px}
#s6 .h{display:flex;justify-content:space-between;align-items:flex-end;margin-bottom:10px}#s6 .h b{font-size:30px}#s6 .h small{font-size:13px;color:#fff}
#s6 .q{display:grid;grid-template-columns:repeat(12,1fr);gap:10px}
#s6 .q>div{background:rgba(8,6,10,.86);clip-path:polygon(14px 0,100% 0,100% calc(100% - 14px),calc(100% - 14px) 100%,0 100%,0 14px);padding:15px 20px 14px;position:relative}
#s6 .big{grid-column:span 3;height:132px;display:flex;flex-direction:column;justify-content:space-between;box-sizing:border-box}
#s6 .big::after{content:"";position:absolute;left:0;right:0;bottom:0;height:4px;background:var(--red)}
#s6 .big b{font-size:52px;line-height:52px}#s6 .big b i{font:400 17px McMono,monospace;color:rgba(255,255,255,.6);margin-left:7px}
#s6 .big small,#s6 .w small{font-size:12.6px}
#s6 .w{grid-column:span 4;height:142px;box-sizing:border-box}
#s6 .w p{display:flex;justify-content:space-between;margin:9px 0 0;font-size:14.6px;color:rgba(255,255,255,.62)}#s6 .w p span{color:#fff}
#s6 .m{display:flex;gap:3px;margin-top:6px}#s6 .m i{flex:1;height:9px;background:rgba(255,255,255,.13);clip-path:polygon(3px 0,100% 0,calc(100% - 3px) 100%,0 100%)}#s6 .m i.on{background:var(--red)}
"""


def gauge(cx, cy, r, value, top, unit, name, ticks):
    """Meter 240 darjah: bulatan gelap, garis kecil, lengkok merah, nombor."""
    def at(f, radius):
        a = math.radians(150 + 240 * f)
        return f"{cx + radius * math.cos(a):.1f} {cy + radius * math.sin(a):.1f}"

    f = min(1, value / top)
    arc = lambda a, b, c, w: f'<path d="M{at(a, r - 11)}A{r - 11} {r - 11} 0 {int((b - a) * 240 > 180)} 1 {at(b, r - 11)}" fill="none" stroke="{c}" stroke-width="{w}"/>'
    lines = "".join(f'<path d="M{at(i / ticks, r - 21)}L{at(i / ticks, r - (31 if i % 2 == 0 else 26))}" stroke="rgba(255,255,255,{.75 if i % 2 == 0 else .35})" stroke-width="2"/>'
                    for i in range(ticks + 1))
    size = r * .56
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="rgba(8,6,10,.9)"/><circle cx="{cx}" cy="{cy}" r="{r - 1}" fill="none" stroke="rgba(255,46,77,.5)" stroke-width="1.5"/>'
            + arc(0, 1, "rgba(255,255,255,.13)", 9) + arc(0, f, "#FF2E4D", 9) + lines +
            f'<path d="M{at(f, r - 40)}L{at(f, r - 6)}" stroke="#fff" stroke-width="3.5"/>'
            f'<text x="{cx}" y="{cy + size * .3}" text-anchor="middle" font-family="McTek" font-weight="900" font-size="{size}" fill="#fff">{value}</text>'
            f'<text x="{cx}" y="{cy + size * .3 + r * .23}" text-anchor="middle" font-family="McMono" font-size="{r * .17}" fill="rgba(255,255,255,.6)">{unit}</text>'
            f'<text x="{cx}" y="{cy + r - 9}" text-anchor="middle" font-family="McMono" font-size="{r * .185}" letter-spacing="2" fill="#fff">{name}</text>')


def graph(series, low, high, n=60):
    """series = [(warna, isi, nilai)]; 60 saat ke belakang."""
    out = "".join(f'<path d="M0 {y}H320" stroke="rgba(255,255,255,.08)"/>' for y in (15.5, 31.5, 46.5))
    for colour, fill, values in series:
        line = " ".join(f"{i * 320 / (n - 1):.1f},{58 - 52 * (v - low) / (high - low):.1f}" for i, v in enumerate(values))
        if fill:
            out += f'<polygon points="0,62 {line} 320,62" fill="{fill}"/>'
        out += f'<polyline points="{line}" fill="none" stroke="{colour}" stroke-width="2"/>'
    return f'<svg viewBox="0 0 320 62">{out}</svg>'


def styles():
    r = random.Random(7)
    ok = '<span class="ok"></span>'
    cell = lambda n, v, u="", good=False: f'<div class="c"><small>{ok if good else ""}{n}</small><b>{v}{f"<i>{u}</i>" if u else ""}</b></div>'
    strip = ('<div class="ns" id="s3"><div class="bar">' + cell("FPS", 60, good=True) + cell("Ping", 38, "ms", True) + cell("Loss", "0.0", "%", True) + cell("Down", "18.4", "KB/s") +
             cell("Up", "6.1", "KB/s") + '</div><div class="line"></div><div class="sub">' +
             "<u>/</u>".join(f"<span>{t}</span>" for t in ("14 players near", "87 vehicles", "612 objects", "lag comp 1", "send 30 ms", "stream 214 / 512 MB", "game 912 MB")) + "</div></div>")
    small = lambda n, v: f"<div><small>{n}</small><b>{v}</b></div>"
    meters = ('<div class="ns" id="s4"><svg viewBox="0 0 700 236">' + gauge(140, 142, 88, 60, 120, "FPS", "FRAMES", 12) + gauge(560, 142, 88, 18, 60, "KB/s", "DOWN", 12) +
              gauge(350, 118, 116, 38, 300, "ms", "PING", 15) + '</svg><div class="row">' + small("Loss", "0.0 %") + small("Up", "6.1 KB/s") + small("Players near", 14) + small("Vehicles", 87) +
              small("Objects", 612) + small("Memory", "912 MB") + "</div></div>")
    fps = [60 - (r.random() < .12) * r.randint(3, 16) - r.random() for _ in range(60)]
    ping = [38 + r.random() * 5 for _ in range(60)]
    ping[21:25] = [58, 96, 84, 47]
    down = [15 + 7 * r.random() + 5 * math.sin(i / 7) for i in range(60)]
    up = [5 + 2 * r.random() for _ in range(60)]
    block = lambda n, v, u, svg: f'<div class="g"><div class="t"><small>{n}</small><b>{v}<i>{u}</i></b></div>{svg}</div>'
    row = lambda n, v: f"<div><span>{n}</span>{v}</div>"
    live = ('<div class="ns" id="s5"><div class="h"><b>NETWORK</b><small>last 60 s</small></div>' + block("FPS", 60, "", graph([("#fff", "rgba(255,255,255,.08)", fps)], 20, 66)) +
            block("Ping", 38, "ms", graph([("#FF2E4D", "rgba(255,46,77,.22)", ping)], 0, 110)) +
            block("Down / Up", "18.4 / 6.1", "KB/s", graph([("#FF2E4D", "rgba(255,46,77,.22)", down), ("#fff", "", up)], 0, 32)) +
            '<div class="l">' + row("Loss", "0.0 %") + row("Players", 14) + row("Vehicles", 87) + row("Objects", 612) + row("Lag comp", 1) + row("Send", "30 ms") + row("Stream", "214 MB") +
            row("Game", "912 MB") + "</div></div>")
    big = lambda n, v, u, good=False: f'<div class="big"><small>{ok if good else ""}{n}</small><b>{v}<i>{u}</i></b></div>'
    bar = lambda on: '<div class="m">' + "".join(f'<i class="{"on" if i < on else ""}"></i>' for i in range(26)) + "</div>"
    board = ('<div class="ns" id="s6"><div class="b"><div class="h"><b>NETWORK STATS</b><small>HOLD F5</small></div><div class="q">' + big("FPS", 60, "", True) + big("Ping", 38, "ms", True) +
             big("Packet loss", "0.0", "%", True) + big("Download", "18.4", "KB/s") +
             '<div class="w"><small>Around you</small><p>Players<span>14</span></p><p>Vehicles<span>87 (41 models)</span></p><p>Objects<span>612</span></p></div>'
             '<div class="w"><small>Server</small><p>Upload<span>6.1 KB/s</span></p><p>Lag compensation<span>1</span></p><p>On foot send rate<span>30 ms</span></p></div>'
             f'<div class="w"><small>Memory</small><p>Streaming<span>214 / 512 MB</span></p>{bar(11)}<p>Game<span>912 MB</span></p>{bar(8)}</div></div></div></div>')
    return [("3 = JALUR ATAS", strip, (.13, 0, .87, .16)), ("4 = METER MACAM MOTOR", meters, (.21, .56, .79, 1)), ("5 = GRAF HIDUP", live, (.5, 0, 1, .66)), ("6 = PAPAN TENGAH", board, (.11, .23, .89, .77))]


# Tab Voice dalam Settings launcher sebenar. Dua susunan
VOICE = """(which => {
  if (!window.Old) {
    window.Old = Object.fromEntries(TABS_PC.map(t => [t.id, t]));
    IC.s = '<path d="M4 6h16v5H4zM4 13h16v5H4zM8 8.5h.01M8 15.5h.01"/>';
    IC.gfx = '<rect x="3" y="4" width="18" height="12"/><path d="M8 20h8M12 16v4"/>';
    document.head.insertAdjacentHTML('beforeend', `<style>
      .rng{width:300px;display:flex;align-items:center;gap:14px;flex:none;font:400 14px Mono,monospace}
      .rng div{flex:1;height:4px;background:rgba(255,255,255,.16);position:relative}
      .rng div i{position:absolute;left:0;top:0;bottom:0;background:var(--red)}
      .rng div b{position:absolute;top:-8px;width:12px;height:20px;margin-left:-6px;background:#fff;clip-path:polygon(4px 0,100% 0,calc(100% - 4px) 100%,0 100%)}
      .devs{display:grid;gap:5px;padding:3px 0 13px;border-bottom:1px solid rgba(255,255,255,.07)}
      .devs.two{grid-template-columns:1fr 1fr}
      .devs button{display:flex;align-items:center;gap:12px;height:38px;padding:0 14px;font:600 13.6px Inter,sans-serif;color:rgba(255,255,255,.84);text-align:left;--c:7px;--fill:rgba(255,255,255,.045);--bd:rgba(255,255,255,.12)}
      .devs button.on{--fill:rgba(255,46,77,.16);--bd:var(--red);color:#fff}
      .devs i{flex:none;width:9px;height:9px;margin-left:2px;transform:rotate(45deg);box-shadow:inset 0 0 0 1.5px rgba(255,255,255,.45)}
      .devs .on i{background:var(--red);box-shadow:0 0 9px rgba(255,46,77,.9)}
      .lvl{display:flex;align-items:center;gap:14px;flex:none}
      .lvl div{display:flex;gap:3px;width:300px}.lvl i{flex:1;height:15px;background:rgba(255,255,255,.12);clip-path:polygon(3px 0,100% 0,calc(100% - 3px) 100%,0 100%)}.lvl i.on{background:var(--red)}
      .two2{display:grid;grid-template-columns:1fr 1fr;gap:14px}
      .crd{--c:12px;--fill:rgba(255,255,255,.03);--bd:rgba(255,255,255,.12);padding:14px 18px 6px}
      .crd h5{margin:0 0 8px;font:900 15px Tektur,sans-serif;letter-spacing:.05em;color:#fff;display:flex;align-items:center;gap:10px}
      .crd h5 svg{width:18px;height:18px;stroke:var(--red)}
      .crd .rng{width:190px}.crd .lvl div{width:150px}.crd .lvl i:nth-child(n+16){display:none}.crd .lvl i:nth-child(n+10){background:rgba(255,255,255,.12)}
      .crd .opt .d{max-width:230px}</style>`);
  }
  const range = at => `<div class="rng"><div><i style="width:${at}%"></i><b style="left:${at}%"></b></div>${at}%</div>`;
  const level = '<div class="lvl"><div>' + Array.from({length: 24}, (_, i) => `<i class="${i < 14 ? 'on' : ''}"></i>`).join('') + '</div><button class="btn cb glass">TEST</button></div>';
  const row = (n, d, right) => `<div class="opt"><div><div class="n">${n}</div>${d ? `<div class="d">${d}</div>` : ''}</div>${right}</div>`;
  const sw = '<button class="sw cb on"><i></i></button>';
  const names = ['Default device', 'Headset (Logitech G435)', 'Microphone (Realtek Audio)', 'Webcam C270'];
  const list = two => `<div class="devs${two ? ' two' : ''}">` + names.map((n, i) => `<button class="cb${i === 1 ? ' on' : ''}"><i></i>${n}</button>`).join('') + '</div>';
  TABS_PC = [{id: 's', name: 'SA-MP', opts: []}, {id: 'gfx', name: 'Graphics', opts: []}, {id: 'v', name: 'Voice', opts: []}, Old.l, Old.f];
  renderTab('v');
  document.getElementById('setBody').innerHTML = which === 1
    ? row('Voice Chat', 'Hear other players and talk to them.', sw) + row('Microphone', 'The one that other players hear.', '') + list(true) +
      row('Microphone Volume', 'How loud you are for other players.', range(60)) + row('Microphone Test', 'Speak: the bar moves. TEST plays your own voice back.', level) +
      row('Voices Volume', 'How loud other players are.', range(80))
    : `<div class="two2" style="padding-top:12px"><div class="crd cb"><h5><svg class="ico" viewBox="0 0 24 24">${IC.v}</svg>MICROPHONE</h5>${list(false)}${row('Volume', 'How loud you are for others.', range(60))}${row('Test', 'Speak: the bar moves.', level)}</div>
       <div class="crd cb"><h5><svg class="ico" viewBox="0 0 24 24"><path d="M4 9v6h4l5 4V5L8 9zM16.5 8.5a5 5 0 0 1 0 7M19 6a8.5 8.5 0 0 1 0 12"/></svg>PLAYERS</h5>${row('Voice Chat', 'Hear other players and talk to them.', sw)}
       ${row('Voices Volume', 'How loud other players are.', range(80))}</div></div>`;
})"""


def label(d, x, y, text, size=34, colour=(255, 46, 77)):
    font = ImageFont.truetype(str(FONTS / "LiberationSans-Bold.ttf"), size)
    d.rectangle([x, y, x + d.textlength(text, font=font) + size * 1.6, y + size * 1.7], fill=colour)
    d.text((x + size * .8, y + size * .26), text, font=font, fill="white")


def board(title, line, parts, file):
    """parts = [(tajuk, gambar penuh, gambar dekat atau None)], untuk skrin telefon tegak."""
    h = W * 9 // 16
    closes = [c.resize((W, round(c.height * W / c.width)), Image.LANCZOS) if c else None for _, _, c in parts]
    sheet = Image.new("RGB", (W, 210 + sum(h + 74 + (c.height + 8 if c else 0) for c in closes)), (11, 5, 8))
    d = ImageDraw.Draw(sheet)
    d.text((36, 26), title, font=ImageFont.truetype(str(FONTS / "tektur900y.ttf"), 92), fill="white")
    d.text((40, 142), line, font=ImageFont.truetype(str(FONTS / "LiberationSans-Bold.ttf"), 38), fill=(200, 200, 208))
    y = 210
    for (text, full, _), close in zip(parts, closes):
        label(d, 0, y, text)
        sheet.paste(full.convert("RGB").resize((W, h), Image.LANCZOS), (0, y + 58))
        y += 58 + h
        if close:
            sheet.paste(close.convert("RGB"), (0, y + 8))
            label(d, W - 124, y + close.height - 33, "DEKAT", 24, (24, 16, 22))
            y += close.height + 8
        y += 16
    sheet.save(file, quality=88)
    print(file, sheet.size, f"{file.stat().st_size // 1024} KB")


async def main():
    OUT.mkdir(parents=True, exist_ok=True)
    temp = pathlib.Path(tempfile.mkdtemp())
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path) if path else p.chromium.launch())
        parts = []
        for i, (text, html, close) in enumerate(styles()):
            page = await browser.new_page(viewport={"width": VIEW, "height": 760}, device_scale_factor=2 * W / VIEW)
            page.on("pageerror", lambda e: print("PAGE ERROR", e))
            await page.add_init_script(NATIVE)
            await page.goto((REPO / "source/ui/mcui/index.html").as_uri() + "?pc=1")
            await page.evaluate("([u,css,html])=>{document.documentElement.style.background='#000 url('+JSON.stringify(u)+') center/100% 100%';document.body.style.background='none';"
                                "document.head.insertAdjacentHTML('beforeend','<style>'+css+'</style>');document.body.insertAdjacentHTML('beforeend',html);"
                                "document.querySelectorAll('#ch,#kf,#isl').forEach(e=>e.style.display='none')}", [(SCENES / "los_santos_day_clean.jpg").as_uri(), STYLE, html])
            await page.evaluate("Promise.all(['900 20px McTek','400 12px McMono','600 13px LInter'].map(f=>document.fonts.load(f)))")
            await page.wait_for_timeout(500)
            file = temp / f"f5_{i}.png"
            await page.screenshot(path=str(file))
            full = Image.open(file).convert("RGB")
            parts.append((text, full, full.crop([round(v * (full.width, full.height)[n % 2]) for n, v in enumerate(close)])))
            await page.close()
        board("PC: F5", "Tahan F5 = nampak, lepas = hilang. Angka contoh sahaja.", parts, OUT / "DEMO_PC_F5.jpg")

        page = await browser.new_page(viewport={"width": 1280, "height": 720}, device_scale_factor=1.5)
        page.on("pageerror", lambda e: print("PAGE ERROR", e))
        await page.goto((REPO / "source/ui/launcher/index.html").as_uri() + "?pc=1#main")
        await page.wait_for_function("S.screen === 'sMain'", timeout=30000)
        await page.wait_for_timeout(4500)  # kesan glitch sekali masa skrin dibuka mesti habis dulu
        await page.evaluate("openSettings()")
        await page.wait_for_timeout(3000)
        parts = []
        for which, text in ((1, "A = SATU SENARAI"), (2, "B = DUA KAD")):
            await page.evaluate(VOICE + f"({which})")
            await page.wait_for_timeout(700)
            file = temp / f"voice_{which}.png"
            await page.screenshot(path=str(file))
            full = Image.open(file).convert("RGB")
            parts.append((text, full, full.crop([round(v * (full.width, full.height)[n % 2]) for n, v in enumerate((.16, .085, 1, .69))])))
        board("LAUNCHER: VOICE", "Gear > tab Voice. Ganti kotak F11 dalam game.", parts, OUT / "DEMO_PC_launcher_voice.jpg")
        await browser.close()


asyncio.run(main())
