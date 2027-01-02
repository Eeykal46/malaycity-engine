# Python 3, tools/layout_check/states.py. Keadaan UI yang disemak di semua saiz skrin: acara MC.recv yang sama bentuk dengan teras C++
# (source/samp/core), dengan isi paling penuh yang server boleh hantar. Dipakai layout_check.py (Chrome) dan simulator iPhone
# (tools/ios_screen_check, lewat states.json).
#
#   python3 -I tools/layout_check/states.py <fail states.json>
import json
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import gta_buttons  # noqa: E402

NAMES = ["Haikal_Zulkifli", "[MCRP]Farid_Aiman.77", "megalove", "Dr_Psycho", "Kajii", "Ali_Bakar", "Nurul_Izzah_Kamal", "xX_Shadow_Xx",
         "whistlindiesel", "Ayman_Abeda", "MANGello", "fwrobby"]
CHAT = [("FFFFFF", None, "Welcome to {00FF00}UIF - United Islands Freeroam{FFFFFF}, type {FF0000}/help {FFFFFF}to see every command."),
        ("00FFFF", None, "* Online players: 141"),
        ("00FFFF", None, "* Go to {FF0000}uifserver.net/vip {00FFFF}for information about {00FF00}Very Important Player (VIP)"),
        ("FFFFFF", "Farid_Aiman", "jom race dekat LS airport, siapa nak ikut cepat sikit sebelum server penuh lagi sekali malam ni"),
        ("A9C4E4", None, "Server: megalove has won the deathmatch with 12 kills. Next round starts in 30 seconds, get ready!"),
        ("FFFFFF", "Haikal", "ok"), ("FF6347", None, "You need to wait 5 seconds before using this command again."),
        ("FFFFFF", "Nurul_Izzah_Kamal", "/teleport tak jalan ke?"), ("33AA33", None, "Kajii has joined the server."),
        ("FFFFFF", "Kajii", "hello everyone")]
CONNECTED = [["conn", 1]]
KILLS = [["kill", {"k": NAMES[i], "kc": c, "v": NAMES[i + 3], "vc": "FFFFFF", "r": r, "me": m}]
         for i, (c, r, m) in enumerate((("33CCFF", 31, 0), ("FF9900", 24, 1), ("66FF66", 54, 0)))]


def chat(lines=10):
    out = []
    for color, name, text in CHAT[:lines]:
        line = {"c": color, "t": text}
        if name:
            line.update(n=name, nc="33CCFF")
        out.append(["cmsg", line])
    return out


LOGIN = {"id": 2, "st": 3, "t": "{00FF00}UIF - Login",
         "m": "{FFFFFF}This name is registered.\n\n\\ - Your account? Enter your password and click 'Login'.\n\n"
              "\\ - Not your account? Change your name in the launcher, then join again.", "b1": "Login", "b2": "Forgot Pass"}
TELEPORT = {"id": 30, "st": 5, "t": "{00FF00}Where would you like to go?",
            "m": "Teleport\tPlayers\n" + "\n".join(f"{{00FF00}}{t}\t{n}" for t, n in (
                ("Freeroam", 93), ("Deathmatch", 0), ("Race", 0), ("Derby", 0), ("Fall", 0), ("Los Santos Airport", 12), ("Area 51", 4),
                ("Mount Chiliad", 7), ("San Fierro Docks", 1), ("Las Venturas Strip", 9), ("Bayside", 0), ("Blueberry", 2))),
            "b1": "OK", "b2": "Cancel"}
SHOP = {"id": 41, "st": 5, "t": "Vehicle Shop - Grotti San Fierro (page 1 of 4)",
        "m": "Vehicle\tPrice\tTop speed\tStock\n" + "\n".join(
            f"{v}\t{{4ADE80}}${p}\t{s} km/h\t{n} left" for v, p, s, n in (
                ("Infernus", "95,000", 240, 3), ("Turismo", "85,000", 235, 12), ("Super GT", "105,000", 230, 1), ("Sultan", "35,000", 185, 40),
                ("Mountain Bike", "500", 80, 100), ("NRG-500", "20,000", 176, 7), ("Combine Harvester", "250,000", 98, 2),
                ("Police Maverick (rent only)", "1,000,000", 160, 1))), "b1": "Buy", "b2": "Close"}
RULES = {"id": 3, "st": 0, "t": "Server Rules",
         "m": "{FFFFFF}" + "\n".join(f"{i}. {t}" for i, t in enumerate((
             "No cheats, mods or hacks of any kind. This includes speed hacks, aim help and trainers for single player.",
             "Respect all players and admins, also when you do not agree with them.", "No deathmatch in the safe zones.",
             "Use {3EE6FF}/report{FFFFFF} to contact an admin.", "No spam, no advertisements, no links to other servers.",
             "Do not use bugs. Tell an admin with {3EE6FF}/bug{FFFFFF} instead, there is a reward for every new one.",
             "Speak English in the main chat.", "https://uifserver.net/forum/viewtopic.php?f=4&t=10253&sid=0c9e1f2ab77d4b40aa91f7"), 1)) +
              "\n\n{9A9AA2}Breaking the rules = kick or ban.", "b1": "Accept", "b2": "Decline"}
NAME = {"id": 5, "st": 1, "t": "Change your name", "m": "Enter a new name (3 to 20 letters):", "b1": "OK", "b2": ""}
PLACES = ["Los Santos Airport", "Grove Street", "Unity Station", "Santa Maria Beach", "Mount Chiliad", "San Fierro Airport", "Area 51",
          "Las Venturas Strip", "Bayside", "Palomino Creek", "Montgomery", "Blueberry"]
MENU = {"id": 5, "t": "~r~Ammu~w~Nation ~y~San Fierro", "two": 1, "on": 1, "h": ["Weapon", "Price"],
        "r": [[p, f"${(i + 1) * 1250}", 0 if i == 6 else 1] for i, p in enumerate(PLACES)]}
PLAYERS = {"srv": "UIF - United Islands Freeroam", "me": 54, "p": [[54, "Haikal_tmp8", "FF0000", 0, 201, 0]] + [
    [i, NAMES[i % len(NAMES)] + (f"_{i}" if i >= len(NAMES) else ""), ("33CCFF", "FF9900", "66FF66", "D858D0")[i % 4], i * 137 % 100000,
     30 + i * 7 % 400, 0] for i in range(140) if i != 54]}
TALK = [["tk", {"v": 1, "x": 0}]]  # M4b butang TALK: server dengan voice chat
PLAY = CONNECTED + chat() + [["kp", 1]] + KILLS + TALK
# S6c butang penumpang: tempat yang C++ hantar (seat_gta.cpp passenger_button_place) = kiri butang kereta GTA pada susun atur skrin ni
NEAR_VEHICLE = """(() => {
  const w = innerWidth, h = innerHeight, a = w / h, u = w / 640, tablet = Math.min(w, h) * (window.visualViewport ? visualViewport.scale : 1) >= 600;
  const [x, y, size] = %s[(tablet ? 'tablet' : 'phone') + (a >= 1.5 ? '' : tablet ? '_4x3' : '_3x2')];
  const e = document.body.appendChild(document.createElement('div'));
  e.style.cssText = 'position:fixed;width:var(--gx);height:1px';
  const moved = e.getBoundingClientRect().width, r = size * (a > 1.9 ? 0.85 : 1) * u;
  e.remove();
  MC.recv('pb', [(x * u - moved - Math.max(53 * u, 2 * r + 4 * u)) / w, y / 448, r / w]);
})()""" % json.dumps({k: v["ENTER_CAR"] for k, v in gta_buttons.ON_FOOT.items()})
NOTE = [["note_srv", json.dumps({"k": "info", "t": "Now playing: The Very Long Orchestra Name - A Song Title That Never Ends (Extended Live Mix)",
                                 "s": "Radio Suara Malaysia FM", "ms": 600000})]]

# M4: siapa sedang bercakap (voice chat); nama pemain paling panjang, nama saluran yang skrip server boleh beri
VOICE = [["spk", [[1003, "WWWW_Ahmad_Zaki_Harimau1", "Police radio channel 12 (San Fierro)", "3355FF"], [7, "Siti", "Near", "FF0000"],
                  [9, "Budi", "Near", "FF0000"]]]]

# F5 di PC (graf 60 saat: FPS, ping, turun, naik)
NETWORK = {"fps": 60, "ping": 38, "loss": 0.0, "down": 18.4, "up": 6.1, "near": 14, "veh": 87, "vmod": 41, "obj": 612, "lag": 1, "rate": 30, "car": 0,
           "st": 214, "sm": 512, "mem": 912,
           "h": [[60 - (i % 17 == 5) * (8 + i % 11) for i in range(120)], [{42: 58, 43: 96, 44: 84, 45: 47}.get(i, 36 + i * 7 % 5) for i in range(120)],
                 [round(15 + i * 13 % 7 + 5 * math.sin(i / 14), 1) for i in range(120)], [round(5 + i * 5 % 3 * .7, 1) for i in range(120)]]}

# nama -> (acara, skrip selepas acara atau "")
STATES = {
    "loading": ([["ld", {"p": 0.62, "samp": 1}]], ""),
    "connecting": ([["cst", {"k": "spin", "t": "Connecting to server\u2026"}]], ""),
    "login": (CONNECTED + chat(3) + [["dlg", LOGIN]], ""),
    "class_selection": (CONNECTED + chat() + [["spawn", {"v": 1, "c": 107, "n": 311, "s": 299}]] + TALK, ""),
    "place_list": (CONNECTED + chat(3) + [["dlg", TELEPORT]], ""),
    "shop_list": (CONNECTED + [["dlg", SHOP]], ""),
    "long_message": (CONNECTED + [["dlg", RULES]], ""),
    "input": (CONNECTED + [["dlg", NAME]], ""),
    "microphone": (CONNECTED + chat(3) + [["web_ask", {"site": "malaycity.com"}]], ""),
    "microphone_over_dialog": (CONNECTED + [["dlg", LOGIN], ["web_ask", {"site": "a-very-long-name-of-a-web-site.example.com:8443"}]], ""),
    "play": (PLAY, ""),
    "play_notice": (PLAY + NOTE, ""),
    "voice": (PLAY + VOICE + [["mic", {"st": 1, "t": 0}]], ""),
    "voice_locked": (PLAY + [["mic", {"st": 2, "t": 599}]], ""),
    "voice_muted": (PLAY + [["tk", {"v": 1, "x": 1}]], ""),
    "keys_open": (PLAY + [["sa", {"f": "PUT PHONE AWAY", "use": "SMOKE"}], ["tds", 1]], ""),
    "near_vehicle": (PLAY, NEAR_VEHICLE),
    "server_menu": (PLAY + [["menu", MENU]], ""),
    "server_menu_wide": (PLAY + [["menu", {**MENU, "r": [[p + " and the shop next to it", a, on] for p, a, on in MENU["r"]]}]], ""),
    "players": (PLAY + [["sb_show", 1], ["players", PLAYERS]], ""),
    "typing": (PLAY + [["chat", 0], ["kbh", 0.52]], ""),
    "object_editor": (PLAY + [["oe", {"m": 1, "a": 1}], ["oev", "ROTATE Z|-179.9\u00b0"]], ""),
    "chat_20_lines": (CONNECTED + chat() + chat() + [["chat_opts", {"ts": 1, "fs": 5, "ps": 20, "fw": 700, "ff": ""}], ["kp", 1]] + KILLS + TALK, ""),
}

STATES_PC = {  # F1 dan F5: PC sahaja
    "pc_keys": (PLAY, "MC.recv('tk', {v: 1, x: 0, k: 66}); MC.key('help')"),
    "pc_graphs": (PLAY + NOTE + [["stats", NETWORK]], ""),
}

if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: states.py <states.json>")
    with open(sys.argv[1], "w", encoding="utf-8") as f:
        json.dump({k: v[0] for k, v in STATES.items()}, f, ensure_ascii=False)
