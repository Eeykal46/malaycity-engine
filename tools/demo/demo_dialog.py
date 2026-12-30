# Python 3, tools/demo/demo_dialog.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo S10 dialog SA-MP + senarai pemain: gaya A lama (source/ui/mcui/index.html #dl + #sb, pilihan user 4 Dis 2026 untuk
# app lama) + 4 konsep baru B-E (peraturan CLAUDE.md: tunjuk demo gambar dulu, user pilih, baru tulis kod).
# Setiap konsep = CSS (+ fungsi renderSb diganti) dalam salinan index.html SEBENAR, dipacu MC.recv('dlg' / 'players' /
# 'sb_show') macam kod native nanti, jadi isi dialog sama untuk semua. Demo sahaja: kod sebenar ditulis lepas user pilih.
#   A  lama: panel gelap bucu potong, garis merah kiri, tajuk Tektur glitch, teks mono
#   B  bingkai launcher: sudut potong 14px, garis 1px merah mengalir (macam .cb.flow launcher), butang launcher
#   C  kaca iOS: panel bulat kabur, tajuk tengah, senarai berkumpulan + tanda semak, butang bar bawah macam alert iOS
#   D  SA-MP PC klasik: kotak hitam lutsinar, Arial tebal putih, butang 1 kiri / butang 2 kanan di tengah,
#      tajuk lajur biru muda A9C4E4, senarai pemain = nama server + "Players: N" (tiada lajur tajuk)
#   E  helaian bawah + senarai sisi: dialog naik dari bawah (baris besar untuk ibu jari, butang penuh lebar),
#      senarai pemain laci kanan dengan jalur warna pemain
#
#   python3 -I tools/demo/demo_dialog.py <folder hasil>
#
# Hasil dialog_A.png .. dialog_E.png (setiap satu 4 keadaan: kata laluan, jadual kedai, kotak mesej, senarai pemain).
# Keputusan user 17 Dis 23:10: gaya B (dialog + senarai pemain), kod S10. index.html kini gaya B, jadi demo dibina dari
# index.html sebelum S10 (commit BASE_REV, gaya A lama) supaya gambar sama setiap kali; semakan kod sebenar lawan demo B:
# tools/demo/check_dialog.py.
import asyncio
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
BASE_REV = "1e0f3ff"  # index.html gaya A lama (sebelum kod S10)


def base_html():
    # index.html sebelum S10 dari git (folder masih bernama mc/ masa tu); tiada git: fail semasa (selepas S10 = gaya B, konsep A tak lagi gaya lama)
    try:
        return subprocess.check_output(["git", "-C", str(REPO), "show", BASE_REV + ":mc/ui/mcui/index.html"],
                                       stderr=subprocess.DEVNULL).decode("utf-8")
    except (OSError, subprocess.CalledProcessError):
        return (REPO / "source/ui/mcui/index.html").read_text(encoding="utf-8")

PLAYERS = {"srv": "MALAYCITY TEST S10", "me": 0, "p": [
    [0, "Haikal_Rahman", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0],
    [4, "Raju_Kumar", "FF8A3D", 23, 120, 0], [5, "Mei_Ling", "C084FC", 61, 37, 0],
    [7, "Faris_Hakim", "3EE6FF", 5, 210, 0], [9, "Nurul_Ain", "FF6FB1", 34, 66, 0],
    [12, "Kevin_Tan", "FFFFFF", 12, 88, 0], [15, "Danial_Iskandar", "4ADE80", 50, 45, 0]]}
CONNECTED = [["conn", 1], ["players", PLAYERS]]

LOGIN = {"id": 1, "st": 3, "t": "Login",
         "m": "{FFFFFF}Welcome back, {FF2E4D}Haikal_Rahman{FFFFFF}!\nThis name is registered.\n"
              "Enter your password below to log in.",
         "b1": "Login", "b2": "Quit"}
SHOP = {"id": 7, "st": 5, "t": "Vehicle Shop",
        "m": "Vehicle\tPrice\tTop speed\n"
             "Infernus\t{4ADE80}$95,000\t221 km/h\n"
             "Turismo\t{4ADE80}$85,000\t194 km/h\n"
             "Sultan\t{4ADE80}$35,000\t170 km/h\n"
             "NRG-500\t{4ADE80}$20,000\t176 km/h\n"
             "Sanchez\t{4ADE80}$5,000\t145 km/h",
        "b1": "Buy", "b2": "Close"}
RULES = {"id": 3, "st": 0, "t": "Server Rules",
         "m": "{FFFFFF}1. No cheats, mods or hacks.\n"
              "2. Respect all players and admins.\n"
              "3. No deathmatch in safe zones.\n"
              "4. Use {3EE6FF}/report{FFFFFF} to contact an admin.\n\n"
              "{9A9AA2}Breaking the rules = kick or ban.",
         "b1": "Accept", "b2": ""}

# (label, events, script after events)
STATES = [
    ("Password dialog (login) - input dialog looks the same", CONNECTED + [["dlg", LOGIN]],
     "() => { const i = document.getElementById('dlIn'); i.value = 'malaycity25'; i.blur(); }"),
    ("Tablist with headers (shop), row 3 picked - list / tablist look the same", CONNECTED + [["dlg", SHOP]],
     "() => document.querySelector('#dlList tr[data-i=\"2\"]').click()"),
    ("Message box (rules, one button)", CONNECTED + [["dlg", RULES]], ""),
    ("Player list (TAB key or tap the island)", CONNECTED + [["sb_show", 1]], ""),
]

FONTS = """
@font-face{font-family:DInter;src:url(../launcher/media/fonts/inter-latin-400-normal.woff2);font-weight:400}
@font-face{font-family:DInter;src:url(../launcher/media/fonts/inter-latin-600-normal.woff2);font-weight:500 600}
@font-face{font-family:DInter;src:url(../launcher/media/fonts/inter-latin-700-normal.woff2);font-weight:700}
@font-face{font-family:DInter;src:url(../launcher/media/fonts/inter-latin-800-normal.woff2);font-weight:800}
"""

# sudut potong + cincin 1px (sama .cb launcher): var --k = saiz potongan
CUT = "polygon(var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k))"
RING = ("polygon(evenodd,var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k),"
        "var(--k) 0,calc(var(--k) + .41px) 1px,1px calc(var(--k) + .41px),1px calc(100% - 1px),"
        "calc(100% - var(--k) - .41px) calc(100% - 1px),calc(100% - 1px) calc(100% - var(--k) - .41px),"
        "calc(100% - 1px) 1px,calc(var(--k) + .41px) 1px,var(--k) 0)")

# semua konsep baru: tiada .ga (panel), tajuk tanpa glitch, bahagian tambahan senarai pemain disorok dulu
BASE = FONTS + """
body #dl .panel,body #sb .panel{padding:0;gap:0}
body .gat{text-shadow:none!important;animation:none!important}
#sb .row .av,#sb .row .you,.sbsrv,.sbn{display:none}
#dlB2{width:auto}
#sbList .row{flex:none}   /* baris kekal tinggi asal, senarai tatal (A lama: baris mengecut bila ramai) */
"""

CSS_B = BASE + """
body.cB #dl .panel,body.cB #sb .panel{--k:14px;border:0;border-radius:0;box-shadow:none;background:none;isolation:isolate;
  clip-path:CUT}
body.cB #dl .panel::before,body.cB #sb .panel::before{content:"";position:absolute;inset:0;z-index:4;pointer-events:none;
  background:linear-gradient(110deg,rgba(255,46,77,.55) 0 38%,#ff6a80 47%,#fff 50%,#ff6a80 53%,rgba(255,46,77,.55) 62% 100%) 0 0/320% 100%;
  animation:bflow 5s linear infinite;animation-delay:-1.6s;clip-path:RING}
@keyframes bflow{from{background-position:130% 0}to{background-position:-30% 0}}
body.cB #dl .panel::after,body.cB #sb .panel::after{content:"";position:absolute;inset:0;z-index:-2;background:rgba(8,6,10,.86);
  -webkit-backdrop-filter:blur(12px);backdrop-filter:blur(12px)}
body.cB .gahd{height:46px;padding:0 18px;gap:10px;border-bottom:0;
  background:linear-gradient(90deg,rgba(255,46,77,.8),rgba(255,46,77,.15) 55%,rgba(255,46,77,0)) left bottom/100% 1px no-repeat}
body.cB .gat{font:900 16px McTek,Impact,sans-serif;letter-spacing:.05em;padding:2px 0}
body.cB .gat::before{content:"";display:inline-block;width:9px;height:14px;margin-right:10px;vertical-align:-1px;background:var(--red);
  clip-path:polygon(35% 0,100% 0,65% 100%,0 100%)}
body.cB .gatag{font:11px McMono,monospace;letter-spacing:.14em;color:rgba(255,255,255,.45)}
body.cB #dl #dlBody{padding:14px 18px 2px;gap:12px!important}
body.cB #dl .dtext{font:400 13.5px/1.6 DInter,Inter,sans-serif;color:#E4E4EA;padding:0}
body.cB #dl .dinp{--k:9px;position:relative;height:42px;border:0;border-radius:0;background:rgba(0,0,0,.5);padding:0 14px;gap:10px;clip-path:CUT}
body.cB #dl .dinp::before{content:"";position:absolute;inset:0;pointer-events:none;background:var(--red);clip-path:RING}
body.cB #dl .dinp .ico{stroke:var(--red)}
body.cB #dl .dinp input{font:600 15px DInter;letter-spacing:.14em}
body.cB #dl .dlist table{border-spacing:0 3px}
body.cB #dl .dlist th{font:400 10.5px McMono,monospace;letter-spacing:.14em;text-transform:uppercase;color:rgba(255,255,255,.42);height:20px;padding:0 12px}
body.cB #dl .dlist td{height:35px;padding:0 12px;font:600 13px DInter;color:rgba(255,255,255,.86);background:rgba(255,255,255,.04);border:0;border-radius:0}
body.cB #dl .dlist tr.on td{background:rgba(255,46,77,.17);color:#fff;box-shadow:inset 0 1px 0 rgba(255,46,77,.9),inset 0 -1px 0 rgba(255,46,77,.9)}
body.cB #dl .dlist tr.on td:first-child{box-shadow:inset 3px 0 0 var(--red),inset 0 1px 0 rgba(255,46,77,.9),inset 0 -1px 0 rgba(255,46,77,.9)}
body.cB #dl .dlist tr.on td:last-child{box-shadow:inset -1px 0 0 rgba(255,46,77,.9),inset 0 1px 0 rgba(255,46,77,.9),inset 0 -1px 0 rgba(255,46,77,.9)}
body.cB #dl .gaft{padding:12px 18px 16px;gap:10px}
body.cB .gabtn{--k:8px;position:relative;height:36px;min-width:104px;padding:0 22px;font:700 12px DInter;letter-spacing:.1em;
  text-transform:uppercase;background:rgba(255,255,255,.06);color:#fff;clip-path:CUT}
body.cB .gabtn::before{content:"";position:absolute;inset:0;pointer-events:none;background:rgba(255,255,255,.24);clip-path:RING}
body.cB .gabtn.p{background:var(--red);color:#fff}
body.cB .gabtn.p::before{background:#ff8a9a}
body.cB #sb .gahd{height:52px;gap:8px}
body.cB #sb .gat{flex:none}
body.cB #sbSearch{width:clamp(110px,19vw,160px)}
body.cB .sbn{display:inline-flex;align-items:center;height:20px;padding:0 8px;font:11px McMono,monospace;letter-spacing:.12em;color:#fff;
  background:rgba(255,46,77,.22);clip-path:polygon(5px 0,100% 0,calc(100% - 5px) 100%,0 100%)}
body.cB .sbn::after{content:" ONLINE";white-space:pre;color:rgba(255,255,255,.6)}
body.cB .gain{--k:9px;height:32px;padding:0 12px;clip-path:CUT;background:rgba(0,0,0,.5)!important}
body.cB .gain::before{background:rgba(255,255,255,.24);clip-path:RING}
body.cB .gain .ico{stroke:var(--red)}
body.cB .gain input{font:600 12.5px DInter}
body.cB .gasq{--k:7px;position:relative;width:32px;height:32px;background:rgba(255,255,255,.05);clip-path:CUT}
body.cB .gasq::before{content:"";position:absolute;inset:0;pointer-events:none;background:rgba(255,255,255,.22);clip-path:RING}
body.cB #sb .row{font:600 13px DInter;height:32px;margin:0 14px;padding:0 12px;border:0;border-radius:0}
body.cB #sb .row.h{font:400 10.5px McMono,monospace;letter-spacing:.14em;color:rgba(255,255,255,.42);height:26px;margin-top:6px}
body.cB #sbList{gap:3px;padding-bottom:12px}
body.cB #sbList .row{background:rgba(255,255,255,.04)}
body.cB #sbList .row.me{background:rgba(255,46,77,.17);box-shadow:inset 3px 0 0 var(--red),inset 0 0 0 1px rgba(255,46,77,.9)}
body.cB #sb .ping i{border-radius:0;width:7px;height:7px;transform:rotate(45deg)}
""".replace("CUT", CUT).replace("RING", RING)

CSS_C = BASE + """
body.cC #dl .panel,body.cC #sb .panel{border-radius:26px;background:rgba(34,31,36,.74);
  -webkit-backdrop-filter:blur(26px) saturate(1.7);backdrop-filter:blur(26px) saturate(1.7);
  border:1px solid rgba(255,255,255,.14);box-shadow:0 24px 64px rgba(0,0,0,.55),inset 0 1px 0 rgba(255,255,255,.08);overflow:hidden}
body.cC #dl .panel{width:min(500px,64vw)}
body.cC #dl .gahd{height:auto;flex-direction:column;align-items:center;justify-content:center;gap:4px;padding:15px 22px 2px;border:0}
body.cC .gat{font:800 17px DInter;letter-spacing:-.01em;text-transform:none}
body.cC .gatag{margin:0;font:600 10px DInter;letter-spacing:.08em;color:rgba(235,235,245,.45)}
body.cC #dl #dlBody{padding:8px 20px 0;gap:12px!important}
body.cC #dl .dtext{font:500 13.5px/1.55 DInter;color:rgba(255,255,255,.88);padding:0;text-align:center}
body.cC #dl .dinp{height:44px;border-radius:12px;background:rgba(118,118,128,.26);border:0;padding:0 14px;gap:10px}
body.cC #dl .dinp .ico{stroke:rgba(235,235,245,.6)}
body.cC #dl .dinp input{font:500 16px DInter;letter-spacing:.1em}
body.cC #dl .dlist{margin:0;border-radius:14px;background:rgba(118,118,128,.16)}
body.cC #dl .dlist table{border-spacing:0}
body.cC #dl .dlist th{font:600 10px DInter;letter-spacing:.08em;text-transform:uppercase;color:rgba(235,235,245,.48);height:30px;padding:0 14px;
  border-bottom:1px solid rgba(255,255,255,.08)}
body.cC #dl .dlist td{position:relative;height:34px;padding:0 14px;font:500 14px DInter;color:#fff;background:none;border:0;border-radius:0;
  border-bottom:1px solid rgba(255,255,255,.08)}
body.cC #dl .dlist tr:last-child td{border-bottom:0}
body.cC #dl .dlist tr.on td{background:rgba(255,46,77,.15);font-weight:700}
body.cC #dl .dlist tr.on td:last-child{padding-right:40px}
body.cC #dl .dlist tr.on td:last-child::after{content:"";position:absolute;right:17px;top:50%;width:6px;height:12px;
  border:solid #FF4D6A;border-width:0 2.5px 2.5px 0;transform:translateY(-62%) rotate(45deg)}
body.cC #dl .gaft{padding:0;gap:0;margin-top:16px;border-top:1px solid rgba(255,255,255,.12)}
body.cC #dl .gabtn,body.cC #dl .gaglow{flex:1}
body.cC .gabtn{height:48px;min-width:0;clip-path:none;background:none;font:500 16px DInter;letter-spacing:0;text-transform:none;color:rgba(255,255,255,.92)}
body.cC .gaglow{filter:none}
body.cC #dlB2{border-right:1px solid rgba(255,255,255,.12)}
body.cC .gabtn.p{color:#FF4D6A;font-weight:700;background:none}
body.cC #sb .panel{top:40px;bottom:12px;width:min(580px,76vw)}
body.cC #sb .gahd{height:58px;padding:0 14px 0 20px;border:0;gap:8px}
body.cC #sb .gat{font:800 20px DInter}
body.cC .sbn{display:inline-flex;align-items:center;height:22px;padding:0 9px;border-radius:999px;background:rgba(118,118,128,.3);
  font:700 11.5px DInter;color:rgba(255,255,255,.8)}
body.cC .gain{height:34px;border-radius:999px;background:rgba(118,118,128,.26)!important;clip-path:none;padding:0 12px}
body.cC .gain::before{content:none}
body.cC .gain .ico{stroke:rgba(235,235,245,.6)}
body.cC .gain input{font:500 13.5px DInter}
body.cC .gasq{width:34px;height:34px;border-radius:50%;clip-path:none;background:rgba(118,118,128,.26)}
body.cC .gasq .ico{stroke:rgba(255,255,255,.85)}
body.cC #sb .row{grid-template-columns:40px 1fr 66px 66px;height:38px;margin:0 12px;padding:0 10px;border:0;border-radius:12px;font:600 13.5px DInter}
body.cC #sb .row.h{height:22px;font:600 10px DInter;letter-spacing:.08em;color:rgba(235,235,245,.45)}
body.cC #sbList{gap:0;padding-bottom:10px}
body.cC #sbList .row{box-shadow:inset 0 -1px 0 rgba(255,255,255,.06)}
body.cC #sbList .row.me{background:rgba(255,46,77,.16);box-shadow:none}
body.cC #sb .row .n{display:flex;align-items:center;gap:9px}
body.cC #sb .row .n span{overflow:hidden;text-overflow:ellipsis}
body.cC #sb .row .av{display:flex;align-items:center;justify-content:center;width:24px;height:24px;border-radius:50%;flex:none;font-style:normal;
  font:800 11px DInter;color:#fff;background:var(--pc);box-shadow:inset 0 0 0 30px rgba(0,0,0,.45)}
body.cC #sb .row .you{display:inline-block;font:800 9.5px DInter;letter-spacing:.06em;color:#fff;background:#FF2E4D;padding:2px 6px;border-radius:999px}
"""

CSS_D = BASE + """
body.cD #dl .dim,body.cD #sb .dim{background:rgba(0,0,0,.25)}
body.cD #dl .panel{width:min(600px,80vw);border:0;border-radius:0;background:rgba(0,0,0,.78);box-shadow:none}
body.cD #dl .gahd{height:30px;padding:0 10px;border:0;background:rgba(0,0,0,.55)}
body.cD .gat{font:700 14px McSans,Arial,sans-serif;letter-spacing:0;text-transform:none;color:#fff}
body.cD #dl .gatag{display:none}
body.cD #dl #dlBody{padding:10px 12px 0;gap:10px!important}
body.cD #dl .dtext{font:700 13px/1.45 McSans,Arial,sans-serif;color:#fff;padding:0}
body.cD #dl .dinp{height:30px;border-radius:0;background:rgba(5,5,5,.94);border:1px solid rgba(255,255,255,.28);padding:0 8px}
body.cD #dl .dinp .ico,body.cD #dlEye{display:none}
body.cD #dl .dinp input{font:700 13px McSans,Arial,sans-serif}
body.cD #dl .dlist{margin:0}
body.cD #dl .dlist table{border-spacing:0}
body.cD #dl .dlist th{font:700 13px McSans,Arial,sans-serif;letter-spacing:0;text-transform:none;color:#A9C4E4;height:24px;padding:0 8px}
body.cD #dl .dlist td{height:24px;padding:0 8px;font:700 13px McSans,Arial,sans-serif;color:#fff;background:none;border:0;border-radius:0}
body.cD #dl .dlist .mc td+td,body.cD #dl .dlist .mc th+th{text-align:left}
body.cD #dl .dlist tr.on td{background:rgba(190,190,200,.34)}
body.cD #dl .gaft{flex-direction:row-reverse;justify-content:center;gap:12px;padding:12px 0}
body.cD .gabtn{height:28px;min-width:100px;padding:0 16px;clip-path:none;background:rgba(38,38,42,.96);border:1px solid rgba(255,255,255,.3);
  font:700 13px McSans,Arial,sans-serif;letter-spacing:0;text-transform:none;color:#fff}
body.cD .gaglow{filter:none}
body.cD .gabtn.p{background:rgba(38,38,42,.96);color:#fff}
body.cD #sb .panel{top:48px;bottom:auto;max-height:calc(100% - 60px);width:min(620px,78vw);border:0;border-radius:0;background:rgba(0,0,0,.78);box-shadow:none}
body.cD #sb .gahd{height:36px;padding:0 6px 0 12px;border:0;gap:8px;background:rgba(0,0,0,.55)}
body.cD #sb .gat{display:none}
body.cD .sbsrv{display:block;font:700 14px McSans,Arial,sans-serif;color:#fff;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;min-width:0}
body.cD .sbn{display:block;font:700 14px McSans,Arial,sans-serif;color:#fff;white-space:nowrap;margin-left:auto}
body.cD .sbn::before{content:"Players: "}
body.cD #sbSearch,body.cD #sbGame,body.cD #sbHud,body.cD #sbVoice{display:none}
body.cD .gasq{width:26px;height:26px;clip-path:none;background:rgba(38,38,42,.96);border:1px solid rgba(255,255,255,.3);margin-left:6px}
body.cD .gasq .ico{width:13px;height:13px}
body.cD #sb .row.h{display:none}
body.cD #sb .row{grid-template-columns:36px 1fr 70px 60px;height:22px;margin:0 6px;padding:0 6px;border:0;border-radius:0;font:700 13px McSans,Arial,sans-serif}
body.cD #sb .row .muted{color:#fff}
body.cD #sbList{gap:0;padding:6px 0}
body.cD #sbList .row.me{background:none}
body.cD #sb .ping i{display:none}
"""

CSS_E = BASE + """
body.cE #dl .dim{background:linear-gradient(180deg,rgba(5,2,3,.2),rgba(5,2,3,.75))}
body.cE #dl .panel{top:auto;bottom:0;left:50%;transform:translateX(-50%);margin:0;width:min(640px,84vw);max-height:92vh;
  border-radius:22px 22px 0 0;background:rgba(12,7,10,.96);border:1px solid rgba(255,255,255,.1);border-bottom:0;
  box-shadow:0 -14px 44px rgba(0,0,0,.6);padding-bottom:6px}
body.cE #dl .panel::before{content:"";position:absolute;left:50%;top:7px;width:40px;height:4px;margin-left:-20px;border-radius:9px;
  background:var(--red);box-shadow:0 0 10px rgba(255,46,77,.6)}
body.cE #dl .gahd{height:auto;padding:18px 20px 4px;border:0;gap:10px}
body.cE .gat{font:800 17px DInter;letter-spacing:-.01em;text-transform:none}
body.cE .gatag{font:10px McMono,monospace;letter-spacing:.14em;color:rgba(255,255,255,.45);background:rgba(255,255,255,.07);padding:4px 8px;border-radius:6px}
body.cE #dl #dlBody{padding:6px 20px 0;gap:12px!important}
body.cE #dl .dtext{font:500 14px/1.55 DInter;color:rgba(255,255,255,.86);padding:0}
body.cE #dl .dinp{height:48px;border-radius:14px;background:rgba(255,255,255,.06);border:1px solid rgba(255,46,77,.7);padding:0 16px;gap:12px}
body.cE #dl .dinp .ico{stroke:var(--red)}
body.cE #dl .dinp input{font:600 16px DInter;letter-spacing:.12em}
body.cE #dl .dlist table{border-spacing:0 4px}
body.cE #dl .dlist th{font:10.5px McMono,monospace;letter-spacing:.12em;text-transform:uppercase;color:rgba(255,255,255,.42);height:18px;padding:0 14px}
body.cE #dl .dlist td{height:38px;padding:0 14px;font:600 14px DInter;color:rgba(255,255,255,.88);background:rgba(255,255,255,.05);border:0}
body.cE #dl .dlist td:first-child{border-radius:12px 0 0 12px}
body.cE #dl .dlist td:last-child{border-radius:0 12px 12px 0}
body.cE #dl .dlist td:only-child{border-radius:12px}
body.cE #dl .dlist tr.on td{background:rgba(255,46,77,.2);color:#fff}
body.cE #dl .dlist tr.on td:first-child{box-shadow:inset 3px 0 0 var(--red)}
body.cE #dl .gaft{padding:12px 20px 8px;gap:10px}
body.cE #dl .gabtn,body.cE #dl .gaglow{flex:1}
body.cE .gabtn{height:46px;min-width:0;border-radius:14px;clip-path:none;background:rgba(255,255,255,.08);font:700 15px DInter;letter-spacing:.02em;
  text-transform:none;color:#fff}
body.cE .gaglow{filter:drop-shadow(0 0 10px rgba(255,46,77,.45))}
body.cE .gabtn.p{background:var(--red);color:#fff}
body.cE #sb .dim{background:linear-gradient(90deg,rgba(5,2,3,.15),rgba(5,2,3,.7))}
body.cE #sb .panel{left:auto;right:0;top:48px;bottom:8px;transform:none;width:min(430px,52vw);border-radius:22px 0 0 22px;
  background:rgba(12,7,10,.96);border:1px solid rgba(255,255,255,.1);border-right:0;box-shadow:-14px 0 44px rgba(0,0,0,.6)}
body.cE #sb .gahd{height:auto;flex-wrap:wrap;padding:14px 14px 8px 18px;border:0;gap:8px}
body.cE #sb .gat{font:800 18px DInter;text-transform:none}
body.cE .sbn{display:inline-flex;align-items:center;height:22px;padding:0 9px;border-radius:8px;background:rgba(255,46,77,.2);
  font:700 11.5px DInter;color:#fff;margin-right:auto}
body.cE #sb .gain{order:9;flex:1 1 100%;width:auto;margin:0;height:38px;border-radius:12px;clip-path:none;background:rgba(255,255,255,.06)!important;padding:0 12px}
body.cE .gain::before{content:none}
body.cE .gain .ico{stroke:var(--red)}
body.cE .gain input{font:500 13.5px DInter}
body.cE .gasq{width:34px;height:34px;border-radius:10px;clip-path:none;background:rgba(255,255,255,.07)}
body.cE #sb .row{grid-template-columns:34px 1fr 50px 58px;height:38px;margin:0 10px;padding:0 10px 0 14px;border:0;border-radius:12px;
  font:600 13.5px DInter;position:relative}
body.cE #sb .row.h{height:20px;font:10px McMono,monospace;letter-spacing:.12em;color:rgba(255,255,255,.42)}
body.cE #sbList{gap:3px;padding-bottom:12px}
body.cE #sbList .row{background:rgba(255,255,255,.045)}
body.cE #sbList .row::before{content:"";position:absolute;left:5px;top:7px;bottom:7px;width:3px;border-radius:3px;background:var(--pc)}
body.cE #sbList .row.me{background:rgba(255,46,77,.18)}
body.cE #sb .row .you{display:inline-block;margin-left:8px;font:800 9.5px DInter;letter-spacing:.06em;color:#fff;background:#FF2E4D;padding:2px 6px;border-radius:6px}
"""

# senarai pemain konsep baru: + nama server, bilangan, warna pemain (--pc), huruf awal (avatar C), tag YOU
RENDER_SB = """
function renderSb(){
  var q=$('sbQ').value.trim().toLowerCase(),h='',n=0,sv=$('sbSrv'),sn=$('sbN');
  if(sv)sv.textContent=S.srv||'';if(sn)sn.textContent=String(S.players.length);
  for(var k=0;k<S.players.length;k++){
    var p=S.players[k];
    if(q&&String(p[0])!==q&&String(p[1]).toLowerCase().indexOf(q)<0)continue;
    n++;
    h+='<div class="row'+(p[0]===S.me?' me':'')+'" data-id="'+p[0]+'" style="--pc:#'+p[2]+'"><div class="muted">'+p[0]+'</div>'+
       '<div class="n"><i class="av">'+esc(String(p[1]).charAt(0))+'</i><span style="color:#'+p[2]+'">'+esc(p[1])+'</span>'+
       (p[5]?' <span class="muted" style="font-size:10px">BOT</span>':'')+(p[0]===S.me?'<b class="you">YOU</b>':'')+'</div>'+
       '<div class="r">'+p[3]+'</div><div class="ping">'+p[4]+'<i style="background:'+pingCol(p[4])+'"></i></div></div>';
  }
  if(!n)h='<div class="muted" style="text-align:center;padding:18px">'+(S.players.length?'No match':'Loading...')+'</div>';
  $('sbList').innerHTML=h;
}
"""

CONCEPTS = {
    "A": ("OLD STYLE A (4 DEC, OLD APP)", None),
    "B": ("NEW B \u00b7 LAUNCHER FRAME", CSS_B),
    "C": ("NEW C \u00b7 iOS GLASS", CSS_C),
    "D": ("NEW D \u00b7 SA-MP PC CLASSIC", CSS_D),
    "E": ("NEW E \u00b7 BOTTOM SHEET + SIDE LIST", CSS_E),
}


def concept_page(base, key, css):
    html = base.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                        "#isl,#isl *{animation-play-state:paused!important}</style>\n</head>", 1)
    if css is None:
        return html
    for block in ('<div id="sb"', '<div id="dl"'):
        a = html.index(block)
        b = html.index('class="panel glass ga"', a)
        html = html[:b] + 'class="panel glass"' + html[b + len('class="panel glass ga"'):]
    head = '<div class="gat gx">Players</div>'
    assert html.count(head) == 1
    html = html.replace(head, head + '<span class="sbsrv" id="sbSrv"></span><span class="sbn" id="sbN"></span>')
    html = html.replace('<body class="gl2">', '<body class="gl2 c%s">' % key, 1)
    html = html.replace("</head>", "<style>" + css + "</style>\n</head>", 1)
    a = html.index("function renderSb(){")
    b = html.index("$('sbQ').addEventListener('input',renderSb);")
    return html[:a] + RENDER_SB.strip() + "\n" + html[b:]


async def shot(browser, url, events, script, path):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    for e, d in events:
        await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
        await h.wait_for_timeout(60)
    await h.wait_for_timeout(200)
    if script:
        await h.evaluate(script)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(600)
    await h.screenshot(path=str(path))
    await h.close()


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_dialog_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    base = base_html()
    title = ImageFont.truetype(str(REPO / "source/ui/mcui/f/tektur900y.ttf"), 34)
    small = ImageFont.truetype(str(REPO / "source/ui/mcui/f/tektur900y.ttf"), 22)
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await h.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.evaluate("document.fonts.ready")
        await h.wait_for_timeout(150)
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        for key, (name, css) in CONCEPTS.items():
            page = work / f"mcui/dialog_{key}.html"
            page.write_text(concept_page(base, key, css), encoding="utf-8")
            shots = []
            for i, (label, events, script) in enumerate(STATES):
                t = work / f"{key}_{i}.png"
                await shot(browser, page.as_uri(), events, script, t)
                shots.append((label, t))
            lh, sh = 76, 46
            image = Image.new("RGB", (W * SCALE, lh + (H * SCALE + sh) * len(shots)), (5, 7, 12))
            draw = ImageDraw.Draw(image)
            draw.text((24, lh // 2), name, font=title, anchor="lm",
                      fill=(255, 46, 77) if key != "A" else (255, 255, 255))
            y = lh
            for label, t in shots:
                draw.text((24, y + sh // 2), label.upper(), font=small, anchor="lm", fill=(170, 170, 178))
                image.paste(Image.open(t).convert("RGB"), (0, y + sh))
                y += sh + H * SCALE
            image.save(os.path.join(out, f"dialog_{key}.png"))
        await browser.close()
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_dialog.py <output folder>")
    asyncio.run(main(sys.argv[1]))
