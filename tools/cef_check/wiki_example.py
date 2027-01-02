#!/usr/bin/env python3
"""Python 3, tools/cef_check/wiki_example.py: contoh HUD dari wiki samp-cef, yang kebanyakan skrip server bermula darinya. Skrip dan halamannya diambil
dari wiki tanpa diubah, kecuali alamat hosting yang wiki suruh tukar.

    python3 tools/cef_check/wiki_example.py <klon samp-cef.wiki.git> <folder hasil>     -> wiki_hud.pwn, wiki_hud.html
"""
import pathlib
import re
import sys

page = (pathlib.Path(sys.argv[1]) / "Creating-and-using-browsers.md").read_text(encoding="utf-8")
out = pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
block = lambda kind: re.search(r"```" + kind + r"\n(.*?)```", page, re.S).group(1)
script = block("pawn").replace("http://your-hosting.com", "http://127.0.0.1:8080/wiki_hud.html")
assert "wiki_hud" in script
(out / "wiki_hud.html").write_text(block("html"), encoding="utf-8")
# contohnya sebahagian gamemode: yang selebihnya ditambah di sekelilingnya
(out / "wiki_hud.pwn").write_text("#include <a_samp>\n" + script + """
main() {}
public OnGameModeInit() return AddPlayerClass(0, 1958.3783, 1343.1572, 15.3746, 269.1425, 0, 0, 0, 0, 0, 0);
""", encoding="utf-8")
