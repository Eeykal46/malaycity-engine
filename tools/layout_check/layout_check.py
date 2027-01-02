# Python 3, tools/layout_check/layout_check.py, Linux/macOS/CI (Playwright + Chrome, Pillow).
# Layout ikut skrin masing-masing (arahan user 23 Dis 2026): mcui SEBENAR (source/ui/mcui/index.html) dengan setiap keadaan dalam
# states.py, dan launcher SEBENAR (platform/ios/launcher) dengan setiap skrinnya, dibuka pada setiap saiz dalam screens.py dan diukur:
# butang di dalam kawasan selamat (takuk, bar rumah) dan cukup besar untuk jari, panel tak terkeluar skrin, tiada yang bertindih,
# teks butang tak terpotong. Butang sentuh GTA sendiri (gta_buttons.py) juga dikira: tak di belakang takuk, tak ditutup UI kita.
#
#   python3 -I tools/layout_check/layout_check.py <folder hasil> [--sheets] [--page game|launcher] [--state name] [--screen text]
#   python3 -I tools/layout_check/layout_check.py <job.json> --export      skrip yang sama untuk simulator iPhone (tools/ios_screen_check)
#   python3 -I tools/layout_check/layout_check.py <folder> --judge         nilai ukuran yang simulator hantar (*.json) dengan peraturan sama
#
# --sheets: gambar setiap keadaan di semua skrin (sheet_<page>_<state>.jpg). Keluar 1 kalau ada yang gagal.
import argparse
import asyncio
import io
import json
import math
import os
import pathlib
import re
import shutil
import string
import sys
import tempfile

try:
    from PIL import Image, ImageDraw, ImageFont
    from playwright.async_api import async_playwright
except ImportError:  # Mac GitHub: --export dan --judge sahaja
    if "--export" not in sys.argv and "--judge" not in sys.argv:
        raise

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))
import gta_buttons  # noqa: E402
import launcher_scripts  # noqa: E402
import screens  # noqa: E402
import states  # noqa: E402

NATIVE = ("<script>window.mcNative={send:function(){},setModal:function(){},setHot:function(){},setHots:function(j){window.__hots=JSON.parse(j)},"
          "showIme:function(){}}</script>\n")
FREEZE = ("<style>*,*::before,*::after{animation-duration:.01s!important;animation-delay:0s!important;animation-iteration-count:1!important;"
          "transition:none!important}</style>\n")
# yang ditekan jari: (nama, pemilih)
CONTROLS = [("dialog button", "#dl .gabtn"), ("question button", "#wa .gabtn"), ("dialog input", "#dl .dinp"), ("spawn button", "#spw .spb"), ("key", "#kp .k13"),
            ("passenger seat button", "#pb"), ("menu button", "#mn .gabtn"), ("player search", "#sbSearch"), ("close player list", "#sb .gahd .gasq"),
            ("chat bar button", "#cb .gasq"), ("chat input", "#cb .cbin"), ("editor button", "#oeB .b .f"), ("TALK button", "#tk")]
ROUND = ("passenger seat button", "TALK button")
PANELS = [("dialog", "#dl .panel"), ("question", "#wa .panel"), ("player list", "#sb .panel"), ("server menu", "#mn .panel"), ("notice", "#isl"),
          ("loading chip", "#ld .ldChip"), ("network graphs", "#net"), ("kill row", "#kf .kfp"), ("chat log", "#ch"), ("chat bar", "#cb .cbar"), ("editor bar", "#oeB"), ("editor value", "#oeV")]
# pasangan yang tak boleh bertindih bila dua-dua nampak
APART = [("#isl", "#ch .l"), ("#isl", "#kf .kfp"), ("#isl", "#kp .k13"), ("#ch .l", "#kp .k13"), ("#ch .l", "#kf .kfp"), ("#ch .l", "#spw .spb"),
         ("#kf .kfp", "#pb"), ("#kf .kfp", "#mn .panel"), ("#pb", "#ch .l"), ("#pb", "#kp .k13"), ("#pb", "#isl"), ("#pb", "#mn .panel"), ("#mn .panel", "#ch .l"),
         ("#mn .panel", "#isl"), ("#cb .cbar", "#ch .l"), ("#cb .cbar", "#kf .kfp"), ("#oeB", "#ch .l"), ("#oeB", "#kp .k13"), ("#sb .panel", "#isl"), ("#oeV", "#oeB"),
         ("#spw .spb", "#kp .k13"), ("#kf .kfp", "#kp .k13"), ("#kf .kfp", "#kpTip"), ("#pb", "#kpTip"), ("#tk", "#isl"), ("#tk", "#ch .l"),
         ("#tk", "#kf .kfp"), ("#tk", "#pb"), ("#tk", "#kp .k13"), ("#tk", "#mn .panel"), ("#tk", "#oeB"), ("#tk", "#oeV"), ("#tk", "#spw .spb"),
         ("#net", "#isl"), ("#wa .panel", "#isl")]
# /pagesize 20 + tulisan paling besar: pilihan pemain sendiri, log chat boleh lalu di atas baris kill feed (z-index lebih tinggi) dan
# di bawah butang TALK, dan kill feed yang ditolaknya ke bawah sampai ke butang tu di telefon paling kecil
ALLOWED = {"chat_20_lines": [("#ch .l", "#kf .kfp"), ("#tk", "#ch .l"), ("#tk", "#kf .kfp")]}
# keadaan yang butang GTA kelihatan: jalan kaki, dalam kereta, kedai + kasino. PC tiada butang sentuh.
WITH_GTA = {"play": ("foot", "car", "shop"), "play_notice": ("foot", "car", "shop"), "voice": ("foot", "car", "shop"), "keys_open": ("foot", "car", "shop"),
            "near_vehicle": ("foot",), "chat_20_lines": ("foot", "car", "shop"), "server_menu": ("foot",)}
WITH_PC_HUD = ("play", "play_notice", "voice", "voice_locked", "typing", "server_menu", "object_editor", "chat_20_lines", "connecting")
# deretan kekunci terbuka lalu di atas butang tembak kiri GTA (dan mesin air / keluar kasino di tempat yang sama) beberapa piksel di
# telefon rendah: sementara, pemain sendiri yang buka
# /pagesize 20 + fon paling besar: tulisan sahaja lalu di atas butang stereng (ketikan di situ tetap milik GTA, chHot dalam mcui)
# butang penumpang duduk di tempat butang tukar senjata GTA: C++ (passenger_button_place) alih ke atas bila GTA tunjuk butang tu
ALLOWED_GTA = {"near_vehicle": ["SWAP_WEAPONS"], "keys_open": ["VC_SHOOT_ALT", "MISSION_START", "GAMBLING_QUIT"], "chat_20_lines": ["SHOOT_RIGHT", "STEER_RIGHT"]}
# launcher
L_CONTROLS = [("top button", "#nav .nb"), ("name box", "#nickPill"), ("PLAY", "#btnPlay"), ("news card", "#cards .card"),
              ("news arrow", ".arrows .nb"), ("social button", "#social .nb"), ("tab", "#tabs .tab"), ("switch", "#setBody .sw"),
              ("setting button", "#setBody .btn"), ("slider", ".rng input"), ("device", ".devs button"), ("key", ".keys button"), ("server address", ".sampaddr"), ("message button", "#modalBtns .btn"), ("retry", "#dlRetry"), ("news row", "#nl .ni"),
              ("news filter", "#chips .chip")]
L_PANELS = [("player panel", ".screen.on .ppanel"), ("download bar", ".screen.on .dlbar"), ("tip", ".screen.on .tipbox"),
            ("news picture", ".screen.on .feat"), ("settings", ".screen.on #setBody"), ("message", "#modal.on .box"), ("notice", "#island"),
            ("title", ".screen.on .hero h1"), ("splash", ".screen.on .splin")]
L_APART = [(".hero h1", ".ppanel"), (".hero", ".nhead"), (".hero", ".cards"), (".hero", ".ppanel"), (".cards", ".ppanel"), ("#island", ".brand"),
           ("#island", "#nav"), (".tipbox", ".dlbar"), (".feat", ".nlist"), ("#tabs", "#setBody"), (".brand", "#nav")]
L_LONG = ("Developer Mode On", "Check & repair will REPLACE the files you changed on the phone with the hosting files. Continue?",
          [{"t": "Cancel"}, {"t": "Replace", "red": True}])
# telefon: tetapan dari jambatan palsu (tanpa jawapan getSettings, tab SA-MP tak keluar)
L_SETTINGS = """Object.assign(S.settings, {samp: true, sampAllowed: true, sampAddress: 'play.uifserver.net:7776', sampFps: 60, screenHz: 120,
  voice: true, micVolume: 100, voicesVolume: 80, microphone: 'Headset (Logitech G435 Gaming Headset)'});
  N = {getSettings: () => JSON.stringify(S.settings)}"""
LAUNCHER = {  # keadaan -> skrip (halaman dah siap di skrin utama)
    "home": "goMain()",
    "news": "openNews(1)",
    "settings_samp": "openSettings()",
    "settings_voice": "openSettings(); renderTab('v'); MCL.on('microphones', ['Headset (Logitech G435 Gaming Headset)', 'Microphone Array (Intel\u00ae Smart Sound Technology "
                      "for Digital Microphones)', 'Microphone (Realtek High Definition Audio)', 'Webcam C270', 'Line In (USB Audio Device)'])",
    "settings_voice_end": "MCL.on('micTest', {state: 'listen', level: 70}); document.getElementById('setBody').scrollTop = 9999",
    "settings_voice_failed": "MCL.on('micTest', {state: 'failed', level: 0})",
    "settings_voice_blocked": "MCL.on('micTest', {state: 'denied', level: 0})",
    "settings_launcher": "renderTab('l')",
    "settings_files": "renderTab('f')",
    "download": "S.dlActive = true; H.progress({done: 1.2e9, total: 3.1e9, speed: 6.4e6, file: 'texdb/gta3/gta3.pvr.dat'}); show('sDl')",
    "download_error": "H.dlerror({message: 'Download failed', detail: 'The connection was lost after 4 tries (texdb/gta3/gta3.pvr.dat).'})",
    "message": "show('sMain'); goMain(); modal(%s)" % ", ".join(json.dumps(x) for x in L_LONG),
}
LAUNCHER_PC = {  # selain yang di atas
    "settings_graphics": "openSettings(); renderTab('gfx')",
    "settings_graphics_window": "openSettings(); S.settings.display = 'Window'; renderTab('gfx')",
    "settings_controls": "openSettings(); Object.assign(S.settings.keys, {passenger: 'Backspace', chat: 'BracketLeft', jump: 'ControlRight'}); renderTab('k'); "
                         "document.querySelectorAll('.keys button')[4].click()",
}
L_CONTENT = {"hero": {"label": "NEW UPDATE_01 \u00b7 CITY NIGHTS", "title": "YOUR CITY.", "title2": "YOUR STORY.",
                      "text": "Jobs, businesses, gangs and police, all played by real players."},
             "social": [{"name": n, "url": "#"} for n in ("discord", "tiktok", "website")],
             **{k: [{"title": "Vehicle sync", "title2": "smoother", "text": "Other players' helis, boats and bikes now move smoothly.",
                     "date": "15 NOV", "image": f"media/news{i}.jpg"}] for i, k in enumerate(("update", "event", "rules"), 1)},
             "tips": [{"title": "READ THE", "title2": "RULES", "text": "Read the server rules on Discord before you start roleplaying."}]}


def pc_keys():
    """Kekunci asal setiap kerja, dan nama setiap kekunci, dari platform/pc/cpp/key_bindings.cpp."""
    source = (REPO / "platform/pc/cpp/key_bindings.cpp").read_text(encoding="utf-8")
    names = {f"Key{c}": c for c in string.ascii_uppercase}
    names.update((f"{pad}{d}", f"{'NUM ' if pad == 'Numpad' else ''}{d}") for pad in ("Digit", "Numpad") for d in range(10))
    names.update((code, json.loads(f'"{name}"')) for code, name in re.findall(r'^\s+\{"(\w+)", "([^"]+)", (?:SDL|MC)_', source, re.M))
    return dict(re.findall(r'\{"(\w+)", "(\w+)"\}', source[source.index("Action Actions[]"):source.index("int find_code")])), names


def pc_launcher_script():
    """Skrip yang launcher PC pasang sebelum halaman (platform/pc/launcher/launcher.cpp page_script), dengan jambatan kosong."""
    shared, folder = REPO / "platform/shared/launcher", "C:\\Users\\Haikal Zulkifli\\Desktop\\Games\\MALAYCITY\\data"
    settings = {"samp": True, "sampAllowed": True, "sampAddress": "play.uifserver.net:7776", "sampFps": 60, "fpsMost": 120, "screenHz": 144,
                "display": "Full Screen", "resolution": "1600x900", "resolutions": ["1280x720", "1600x900", "1920x1080", "2560x1440"],
                "picture": "3840x2160", "pictures": ["1280x720", "1600x900", "1920x1080", "2560x1440", "3840x2160"], "antialiasing": "Off",
                "drawDistance": 100, "mouse": 40, "flyWithMouse": True, "steerWithMouse": False, "keys": pc_keys()[0], "keyNames": pc_keys()[1],
                "voice": True, "micVolume": 100, "voicesVolume": 80, "microphone": "Headset (Logitech G435 Gaming Headset)",
                "installPath": folder, "dataDir": folder, "version": "0.1.0 (120)", "deviceId": "3fa9c01b27de", "devMode": False, "devAllowed": True}
    rows, voice, hide, samp = ((shared / f"{n}_settings.js" if n != "rows" else shared / "setting_rows.js").read_text(encoding="utf-8")
                               for n in ("rows", "voice", "hide", "samp"))
    return ("window.MCPC=%s;window.mcNative={send:()=>{}};\n%s\ndocument.addEventListener('DOMContentLoaded',()=>{%s%s\nmcPcTabs();\n%s\n"
            "mcHideSettings([],true);\n%s\n});" % (json.dumps(settings), (REPO / "platform/pc/launcher/page.js").read_text(encoding="utf-8"),
                                                   rows, voice, hide, samp))


PC_START = """(content) => { MCL.on('state', {version: '0.1.0', abi: 'Windows', nick: 'Haikal_Zulkifli', settings: JSON.parse(MCNative.getSettings())});
  MCL.on('content', content); MCL.on('check', {status: 'ok', server: {name: 'TEST'}}); }"""
MEASURE = """([controls, panels, apart]) => {
  const shown = e => { const s = getComputedStyle(e), r = e.getBoundingClientRect();
    if (s.visibility === 'hidden' || s.display === 'none' || r.width < 1 || r.height < 1) return false;
    for (let p = e; p; p = p.parentElement) if (+getComputedStyle(p).opacity < 0.05) return false;
    return true; };
  // baris yang ditatal keluar dari kotak dia sendiri tak dikira
  const cut = e => { let r = e.getBoundingClientRect(), b = {l: r.left, t: r.top, r: r.right, b: r.bottom};
    for (let p = e.parentElement; p; p = p.parentElement) { const o = getComputedStyle(p).overflowY; if (o === 'visible') continue;
      const q = p.getBoundingClientRect(); b = {l: Math.max(b.l, q.left), t: Math.max(b.t, q.top), r: Math.min(b.r, q.right), b: Math.min(b.b, q.bottom)}; }
    return b; };
  const all = s => [...document.querySelectorAll(s)].filter(shown);
  const pick = list => list.flatMap(([name, s]) => all(s).filter(e => { const c = cut(e), r = e.getBoundingClientRect();
      return e.closest('#nl,#setBody,#dlBody,#mnRows,#sbList,#chips') ? c.b - c.t > r.height * .9 && c.r - c.l > r.width * .9 : true; })
    .map((e, i) => { const r = e.getBoundingClientRect();
    return {name: name + (e.id ? ' #' + e.id : ' ' + i), l: r.left, t: r.top, r: r.right, b: r.bottom,
      cut: e.scrollWidth > e.clientWidth + 1 && getComputedStyle(e).overflowX !== 'auto' && e.clientWidth > 0 ? e.scrollWidth - e.clientWidth : 0}; }));
  const hits = [];
  for (const [a, b] of apart) for (const x of all(a)) for (const y of all(b)) { if (x.contains(y) || y.contains(x)) continue;
    const p = cut(x), q = cut(y), w = Math.min(p.r, q.r) - Math.max(p.l, q.l), h = Math.min(p.b, q.b) - Math.max(p.t, q.t);
    if (w > 1 && h > 1) { hits.push([a, b, Math.round(w), Math.round(h)]); break; } }
  const scale = window.visualViewport ? visualViewport.scale : 1;
  // satu baris log chat = --chb (telefon 10.58 px) x saiz fon pilihan pemain (iPhone landskap besarkan teks sendiri kalau text-size-adjust tak dimatikan)
  const lines = all('#ch .l').map(e => e.getBoundingClientRect().height), css = n => parseFloat(getComputedStyle(document.documentElement).getPropertyValue(n));
  const line = lines.length ? [Math.min(...lines), css('--chb') * (css('--chk') || 1)] : null;
  // log chat = baris penuh sahaja (tiada baris terpotong separuh di atas)
  const log = all('#ch')[0], half = line && log ? Math.abs(log.getBoundingClientRect().height / line[0] - Math.round(log.getBoundingClientRect().height / line[0])) * line[0] : 0;
  return {w: innerWidth, h: innerHeight, scale, line, half, controls: pick(controls), panels: pick(panels), hits}; }"""
failed = 0


def report(ok, text):
    global failed
    failed += not ok
    if not ok:
        print("FAIL " + text, flush=True)


def judge(where, m, safe, state="", smallest=27):
    """safe = kiri, kanan, atas, bawah dalam piksel halaman."""
    left, right, _, bottom = safe
    w, h = m["w"], m["h"]
    for c in m["controls"]:
        report(c["l"] >= left - 1 and c["r"] <= w - right + 1 and c["t"] >= -1 and c["b"] <= h - bottom * 0.6 + 1,
               f"{where}: {c['name']} outside the safe area ({c['l']:.0f},{c['t']:.0f} - {c['r']:.0f},{c['b']:.0f}) of {w}x{h}, "
               f"safe left {left:.0f} right {right:.0f} bottom {bottom:.0f}")
        size = min(c["r"] - c["l"], c["b"] - c["t"]) * m["scale"]
        report(size >= smallest, f"{where}: {c['name']} only {size:.0f} points for a finger")
        report(c["cut"] == 0, f"{where}: {c['name']} text cut by {c['cut']} px")
    for p in m["panels"]:
        report(p["l"] >= -1 and p["r"] <= w + 1 and p["t"] >= -1 and p["b"] <= h + 1,
               f"{where}: {p['name']} outside the screen ({p['l']:.0f},{p['t']:.0f} - {p['r']:.0f},{p['b']:.0f}) of {w}x{h}")
    if m["line"]:
        report(abs(m["line"][0] - m["line"][1]) < 0.7, f"{where}: a chat line is {m['line'][0]:.1f} px high instead of {m['line'][1]:.1f}")
    report(m["half"] < 0.8, f"{where}: the top line of the chat log is cut ({m['half']:.1f} px)")
    for a, b, ow, oh in m["hits"]:
        report((a, b) in ALLOWED.get(state, []), f"{where}: {a} covers {b} by {ow}x{oh}")


def gta_boxes(name, w, h, left, right, state):
    if name.startswith("PC"):
        return gta_buttons.pc_boxes(w, h) if state in WITH_PC_HUD else []
    tablet = "iPad" in name or "tablet" in name or "fold" in name
    return [b for buttons in WITH_GTA.get(state, ()) for b in gta_buttons.boxes(w, h, tablet, left, right, buttons)]


def judge_gta(where, boxes, m, w, left, right, state):
    """Butang GTA: di dalam skrin yang nampak, dan tak ditutup oleh UI kita (petak UI dalam piksel halaman)."""
    k = w / m["w"]
    for name, x0, y0, x1, y1 in boxes:
        report(x0 >= left - 1 and x1 <= w - right + 1, f"{where}: GTA button {name} behind the edge of the screen ({x0:.0f} - {x1:.0f} of {w})")
        report(y0 >= 0 or not where.startswith("PC"), f"{where}: GTA {name} cut at the top ({y0:.0f})")
        for e in m["controls"] + m["panels"]:
            ow, oh = min(x1, e["r"] * k) - max(x0, e["l"] * k), min(y1, e["b"] * k) - max(y0, e["t"] * k)
            if e["name"].startswith(ROUND):  # dua bulatan; butang GTA sendiri pun bersentuh 2 piksel di skrin 21:9
                apart = math.hypot((x0 + x1 - (e["l"] + e["r"]) * k) / 2, (y0 + y1 - (e["t"] + e["b"]) * k) / 2)
                ow = oh = (x1 - x0 + (e["r"] - e["l"]) * k) / 2 - apart - 2
            report(ow <= 1 or oh <= 1 or name in ALLOWED_GTA.get(state, []), f"{where}: {e['name']} covers GTA button {name} by {ow:.0f}x{oh:.0f}")


async def picture(page, view_width, safe, label, m, w, gta=()):
    left, right, bottom = safe
    shot = Image.open(io.BytesIO(await page.screenshot())).convert("RGB")
    d = ImageDraw.Draw(shot, "RGBA")
    k = shot.width / view_width
    for box in ((0, 0, left * k, shot.height), (shot.width - right * k, 0, shot.width, shot.height),
                (0, shot.height - bottom * k, shot.width, shot.height)):
        if box[2] - box[0] > 1 and box[3] - box[1] > 1:
            d.rectangle(box, fill=(0, 0, 0, 70))
    k = shot.width / w
    for _, x0, y0, x1, y1 in gta:
        d.ellipse((x0 * k, y0 * k, x1 * k, y1 * k), fill=(0, 0, 0, 80), outline=(255, 255, 255, 190), width=2)
    return label + (f"  page {m['w']}x{m['h']}" if m["w"] != w else ""), shot


def export(path):
    """Kerja untuk app simulator: setiap halaman, keadaan (skrip) dan skrip ukuran. Tiada Python atau Playwright di sana."""
    freeze = "document.head.insertAdjacentHTML('beforeend', %s);" % json.dumps(FREEZE)
    close = "document.getElementById('modal').classList.remove('on');"
    measure = "JSON.stringify((%s)(%s))"
    # "play" dulu: dibuka pada muatan pertama halaman, masa iOS baru nak beritahu tepi takuk (yang lain: halaman dimuat semula)
    order = sorted(states.STATES.items(), key=lambda s: s[0] != "play")
    job = {
        "game": {"file": "mcui/index.html", "setup": freeze,
                 "states": [[n, "for (const [e, d] of %s) MC.recv(e, d); %s; 0" % (json.dumps(e), js or "0")] for n, (e, js) in order],
                 "measure": measure % (MEASURE, json.dumps([CONTROLS, PANELS, APART]))},
        "launcher": {"file": "launcher/index.html", "setup": freeze + L_SETTINGS + ";" + launcher_scripts.phone() + ";0",
                     "states": [[n, "%s %s; 0" % (close, js)] for n, js in LAUNCHER.items()],
                     "measure": measure % (MEASURE, json.dumps([L_CONTROLS, L_PANELS, L_APART]))},
    }
    pathlib.Path(path).write_text(json.dumps(job), encoding="utf-8")
    print(f"{path}: game {len(job['game']['states'])} states, launcher {len(job['launcher']['states'])} states")
    return 0


def judge_measured(folder):
    """Ukuran dari simulator: {name, w, h, left, right, top, bottom, page, states: {name: ukuran}}."""
    files = sorted(pathlib.Path(folder).glob("*.json"))
    count = 0
    for path in files:
        d = json.loads(path.read_text(encoding="utf-8"))
        name = path.stem.rsplit("_", 1)[0].replace("_", " ").strip()  # iOS 16+ tak beri nama peranti kepada app
        w, h, edges = d["w"], d["h"], (d["left"], d["right"], d["top"], d["bottom"])
        listed = [s for s in screens.PHONES + screens.LARGE if s[1] == round(w) and s[2] == round(h) and "iP" in s[0]]
        sizes = set()
        for state, m in d["states"].items():
            count += 1
            where, s = f"{name} {w:.0f}x{h:.0f} {d['page']} {state}", m["scale"]
            sizes.add((m["w"], m["h"], round(s, 3)))
            judge(where, m, [e / s for e in edges], state, 27 if d["page"] == "game" else 24)
            if d["page"] == "game":
                judge_gta(where, gta_boxes(name, w, h, edges[0], edges[1], state), m, w, edges[0], edges[1], state)
        report(d["states"], f"{name} {d['page']}: nothing measured")
        print(f"{name} (iOS {d['ios']}): {w:.0f}x{h:.0f} points, safe area {edges}, {d['page']} page {sorted(sizes)}, {len(d['states'])} states")
        if listed and tuple(listed[0][3:]) != tuple(edges):
            print(f"  note: screens.py has {listed[0][3:]} for {listed[0][0]}")
    print(f"{len(files)} pages measured in the simulator, {count} states, {failed} problems")
    return 1 if failed or not files else 0


async def main(args):
    os.makedirs(args.out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="layout_check_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media", work / "launcher/media")
    html = (work / "mcui/index.html").read_text(encoding="utf-8")
    page_file = work / "mcui/check.html"
    page_file.write_text(html.replace("<head>", "<head>\n" + NATIVE, 1).replace("</head>", FREEZE + "</head>", 1), encoding="utf-8")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    font = ImageFont.truetype(str(REPO / "source/ui/mcui/f/LiberationSans-Bold.ttf"), 15)
    wanted = [(n, v) for n, v in {**states.STATES, **states.STATES_PC}.items() if not args.state or args.state == n]
    todo = [s for s in screens.PHONES + screens.LARGE if not args.screen or args.screen.lower() in s[0].lower()]
    shots = {n: {} for n, _ in wanted}
    # launcher: kad + mesej tanpa animasi masuk
    l_page = REPO / "source/ui/launcher/index.html"
    launcher_file = work / "launcher/check.html"
    launcher_file.write_text(l_page.read_text(encoding="utf-8").replace("</head>", FREEZE + "</head>", 1), encoding="utf-8")
    l_wanted = [(n, v) for n, v in {**LAUNCHER, **LAUNCHER_PC}.items() if not args.state or args.state == n]
    l_todo = [s for s in todo if not s[0].startswith("PC")]
    if len(l_todo) < len(todo):
        l_todo.append(("PC launcher", *screens.PC_LAUNCHER, 0, 0, 0, 0))
    l_shots = {n: {} for n, _ in l_wanted}
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else p.chromium.launch(headless=True))
        gate = asyncio.Semaphore(4)

        async def one_screen(name, w, h, left, right, top, bottom):
            pc = name.startswith("PC")
            zoom = screens.pc_zoom(w, h) if pc else 1.0
            view = {"width": round(w / zoom), "height": round(h / zoom)}
            async with gate:
                context = await browser.new_context(viewport=view, device_scale_factor=1.5 if args.sheets else 1, is_mobile=not pc,
                                                    has_touch=not pc)
                for state, (events, script) in wanted:
                    if state in states.STATES_PC and not pc:
                        continue
                    page = await context.new_page()
                    errors = []
                    page.on("pageerror", lambda e: errors.append(str(e)))
                    cdp = await context.new_cdp_session(page)
                    await cdp.send("Emulation.setSafeAreaInsetsOverride",
                                   {"insets": {"left": left, "right": right, "top": top, "bottom": bottom}})
                    await page.goto(page_file.as_uri() + ("?pc=1" if pc else ""))
                    if args.sheets:
                        await page.add_style_tag(content="html{background:linear-gradient(#6fa3d8 0 52%,#4f8a4a 52%)!important}")
                    await page.evaluate("(l) => { for (const [e, d] of l) MC.recv(e, d); }", events)
                    if script:
                        await page.evaluate(script)
                    await page.evaluate("document.fonts.ready")
                    await page.wait_for_timeout(260)
                    m = await page.evaluate(MEASURE, [CONTROLS, PANELS, APART])
                    s = m["scale"]
                    judge(f"{name} {w}x{h} {state}", m, (left / s, right / s, top / s, bottom / s), state, 20 if pc else 27)
                    gta = gta_boxes(name, w, h, left, right, state)
                    judge_gta(f"{name} {w}x{h} {state}", gta, m, w, left, right, state)
                    report(not errors, f"{name} {state}: script errors {errors}")
                    if args.sheets:
                        shots[state][(name, w, h)] = await picture(page, view["width"], (left, right, bottom), f"{name}  {w}x{h}", m, w,
                                                                       gta)
                    await page.close()
                await context.close()

        async def one_launcher(name, w, h, left, right, top, bottom):
            async with gate:
                pc = name.startswith("PC")
                context = await browser.new_context(viewport={"width": w, "height": h}, device_scale_factor=1.5 if args.sheets else 1,
                                                    is_mobile=not pc, has_touch=not pc)
                page = await context.new_page()
                errors = []
                page.on("pageerror", lambda e: errors.append(str(e)))
                cdp = await context.new_cdp_session(page)
                await cdp.send("Emulation.setSafeAreaInsetsOverride",
                               {"insets": {"left": left, "right": right, "top": top, "bottom": bottom}})
                if pc:
                    await page.add_init_script(pc_launcher_script())
                    await page.goto(launcher_file.as_uri() + "?pc=1")
                    await page.evaluate(PC_START, L_CONTENT)
                else:
                    await page.goto(launcher_file.as_uri() + "#main")
                await page.wait_for_function("S.screen === 'sMain'", timeout=30000)
                await page.wait_for_timeout(900)
                if not pc:
                    await page.evaluate(L_SETTINGS)
                    await page.add_script_tag(content=launcher_scripts.phone())
                for state, script in l_wanted:
                    if state in LAUNCHER_PC and not pc:
                        continue
                    await page.evaluate("() => { document.getElementById('modal').classList.remove('on'); %s; }" % script)
                    await page.evaluate("document.fonts.ready")
                    await page.wait_for_timeout(700)
                    m = await page.evaluate(MEASURE, [L_CONTROLS, L_PANELS, L_APART])
                    s = m["scale"]
                    judge(f"{name} {w}x{h} launcher {state}", m, (left / s, right / s, top / s, bottom / s), smallest=24)
                    if args.sheets:
                        l_shots[state][(name, w, h)] = await picture(page, w, (left, right, bottom), f"{name}  {w}x{h}", m, w)
                report(not errors, f"{name} launcher: script errors {errors}")
                await context.close()

        jobs = [one_screen(*s) for s in todo] if args.page != "launcher" else []
        jobs += [one_launcher(*s) for s in l_todo] if args.page != "game" else []
        await asyncio.gather(*jobs)
        await browser.close()
    if args.sheets:
        sheets = [(f"game_{n}", f, todo) for n, f in shots.items() if f] + [(f"launcher_{n}", f, l_todo) for n, f in l_shots.items() if f]
        for state, found, order in sheets:
            images = [found[k[:3]] for k in order if k[:3] in found]
            cell, cols = 620, 3
            rows = [images[i:i + cols] for i in range(0, len(images), cols)]
            heights = [max(round(im.height * cell / im.width) for _, im in r) + 26 for r in rows]
            sheet = Image.new("RGB", (cols * (cell + 8), sum(heights)), (12, 12, 16))
            draw, y = ImageDraw.Draw(sheet), 0
            for r, height in zip(rows, heights):
                for i, (label, im) in enumerate(r):
                    draw.text((i * (cell + 8) + 6, y + 5), label, font=font, fill=(235, 235, 240))
                    sheet.paste(im.resize((cell, round(im.height * cell / im.width)), Image.LANCZOS), (i * (cell + 8), y + 24))
                y += height
            sheet.save(os.path.join(args.out, f"sheet_{state}.jpg"), quality=82)
    shutil.rmtree(work, ignore_errors=True)
    print(f"{len(todo)} screens: game interface {len(wanted) if args.page != 'launcher' else 0} states, "
          f"launcher {len(l_wanted) if args.page != 'game' else 0} states, {failed} problems")
    return 1 if failed else 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("out")
    parser.add_argument("--sheets", action="store_true")
    parser.add_argument("--page", choices=["game", "launcher"])
    parser.add_argument("--state")
    parser.add_argument("--screen")
    parser.add_argument("--export", action="store_true")
    parser.add_argument("--judge", action="store_true")
    a = parser.parse_args()
    sys.exit(export(a.out) if a.export else judge_measured(a.out) if a.judge else asyncio.run(main(a)))
