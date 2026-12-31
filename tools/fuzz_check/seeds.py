# Python 3, tools/fuzz_check/seeds.py: input permulaan ujian fuzz (fuzz_check.cpp) dari format RPC + paket SA-MP yang sah.
#   python3 tools/fuzz_check/seeds.py <corpus folder>
# Satu fail setiap RPC (selepas objek, kenderaan, pickup, TextDraw + pemain lain dicipta), satu fail setiap paket sync,
# dan satu fail yang campur semua. libFuzzer ubah suai dari sini.
import os
import struct
import sys


def pack(fmt, *values):
    return struct.pack("<" + fmt, *values)


class Bits:
    """BitStream RakNet: bit tertinggi dulu, bait tak semestinya selari."""

    def __init__(self):
        self.bits = []

    def flag(self, v):
        self.bits.append(1 if v else 0)
        return self

    def data(self, raw):
        for b in raw:
            self.bits += [(b >> i) & 1 for i in range(7, -1, -1)]
        return self

    def out(self):
        b = self.bits + [0] * (-len(self.bits) % 8)
        return bytes(sum(b[i + k] << (7 - k) for k in range(8)) for i in range(0, len(b), 8))


def s8(t):
    return pack("B", len(t)) + t


def s16(t):
    return pack("H", len(t)) + t


def s32(t):
    return pack("I", len(t)) + t


POS = pack("3f", 1960.0, 1345.0, 15.5)
ZERO = pack("3f", 0.0, 0.0, 0.0)
SPAWN = pack("BiB4f6i", 255, 7, 0, 1958.0, 1343.0, 15.3, 270.0, 24, 31, 0, 50, 100, 0)
TEXTDRAW = pack("B2fI2fIBBIBB2fH3ffhh", 0x1B, 0.5, 1.5, 0xFFFFFFFF, 400.0, 20.0, 0x80000000, 1, 1, 0xFF000000, 1, 1,
                320.0, 200.0, 411, 0.0, 0.0, 45.0, 1.0, 1, 1)
MATERIAL = pack("BBH", 1, 0, 19341) + s8(b"egg_texts") + s8(b"easter_egg01") + pack("I", 0xFFFF0000)
MATERIAL_TEXT = pack("BBB", 2, 1, 90) + s8(b"Arial") + pack("BBIIB", 24, 1, 0xFFFFFFFF, 0xFF000000, 1)
TEXT = b"Hello {FF0000}red ~r~world~n~two \xe9\xff [e:heart]"
# StringCompressor: "{33CCFF}Shop\n{FFFFFF}Press ~k~~CONVERSATION_YES~ \xe9"
PACKED_TEXT = bytes.fromhex("7400be522bc15e13b676ab158f94f56621435f29158ac562b158ac7ca79d991bdfab6bfab6d5b67698c6255e558c9562a54b"
                            "518c62ab6356956ab2adbe742100")



def menu(mid, columns, interactive=1, rows=(b"~g~Infernus", b"", b"Sultan \"x\" \xe9")):
    """RPC 76: teks 32 bait, sampah selepas penamat."""
    def t(text):
        return (text + b"\0" + bytes(range(0xCC, 0xEC)))[:32]
    data = pack("BI", mid, columns == 2) + t(b"Shop") + pack("%df" % (columns + 2), 200.0, 100.0, *([120.0] * columns))
    data += pack("13I", interactive, *([1] * 11 + [0]))
    return data + b"".join(t(b"Header %d" % c) + pack("B", len(rows)) + b"".join(map(t, rows)) for c in range(columns))


RPCS = {
    11: pack("H", 1) + s8(b"New_Name") + b"\x01",
    12: POS,
    13: POS,
    14: pack("f", 55.0),
    15: b"\x00",
    16: pack("I", 1057) + POS,
    17: pack("4f", 3000.0, -3000.0, 3000.0, -3000.0),
    18: pack("i", 500),
    19: pack("f", 90.0),
    20: b"",
    21: b"",
    22: pack("II", 24, 100),
    24: pack("H16b", 3, *([1] * 16)),
    26: pack("HHB", 1, 3, 0),
    27: b"",
    28: b"",
    29: pack("BB", 23, 30),
    30: b"\x01",
    32: pack("HBi4fIB11H", 2, 255, 101, 1961.0, 1340.0, 15.3, 0.0, 0xFF00FF00, 4, *([999] * 11)),
    33: b"FDPIZA\0" + b"\xCC\x7F\xFFjunk" * 3 + b"\x01" * 4,
    34: pack("HIH", 5, 1, 999),
    35: pack("i", 6000),
    36: pack("HI", 1, 0xFF0000FF) + POS + pack("fBHH", 50.0, 1, 0xFFFF, 0xFFFF) + PACKED_TEXT,
    37: b"",
    38: b"\x00" + POS + POS + pack("f", 5.0),
    39: b"",
    40: b"",
    41: s8(b"http://example.org/a.mp3") + POS + pack("fB", 50.0, 1),
    42: b"",
    43: pack("i", 615) + POS + pack("f", 100.0),
    44: pack("Hi", 8, 19341) + POS + ZERO + pack("fBHH", 0.0, 1, 3, 0xFFFF) + ZERO + ZERO + b"\x01" + b"\x01" + MATERIAL,
    45: pack("H", 7) + POS,
    46: pack("H", 7) + pack("3f", 10.0, 20.0, 30.0),
    47: pack("H", 7),
    55: pack("HHB", 1, 2, 24),
    56: b"\x05" + POS + pack("BIB", 52, 0xFFFFFFFF, 1),
    57: pack("HH", 3, 1010),
    58: pack("H", 1),
    59: pack("HIfI", 1, 0xFFFFFFFF, 50.0, 5000) + s8(TEXT),
    60: pack("I", 123456),
    61: pack("HB", 1, 2) + s8(b"Title") + s8(b"OK") + s8(b"Cancel") + b"\x00\x80\x55\xaa" * 8,
    63: pack("i", 9),
    65: pack("HB", 3, 1),
    66: pack("f", 50.0),
    67: pack("I", 24),
    68: SPAWN,
    69: pack("HB", 1, 3),
    70: pack("HB", 3, 0),
    71: b"",
    72: pack("HI", 1, 0x00FF00FF),
    73: pack("ii", 3, 3000) + s32(b"~r~Game ~k~~PED_JUMPING~ text"),
    74: b"",
    75: pack("HH", 7, 1) + ZERO + ZERO,
    79: POS + pack("If", 7, 10.0),
    80: pack("HB", 1, 0),
    76: menu(5, 2),
    77: b"\x05",
    78: b"\x05",
    81: pack("H", 7),
    82: Bits().flag(1).data(POS + pack("3f", 1970.0, 1345.0, 25.5) + pack("iB", 1000, 1)).out(),
    83: Bits().flag(1).data(pack("I", 0xFF0000FF)).out(),
    84: pack("H", 7) + MATERIAL,
    85: pack("H", 5),
    86: Bits().data(pack("H", 1) + s8(b"DANCING") + s8(b"dnce_M_a") + pack("f", 4.1)).flag(1).flag(0).flag(0).flag(0)
        .data(pack("i", 0)).out(),
    87: pack("H", 1),
    88: b"\x05",
    89: pack("HB", 1, 5),
    90: pack("3f", 0.1, 0.2, 0.3),
    91: b"\x00" + pack("3f", 0.1, 0.2, 0.3),
    93: pack("I", 0xFFFFFFFF) + s32(TEXT),
    94: b"\x05",
    95: pack("iii", 9, 1240, 2) + POS,
    96: pack("HIIII", 1, 3, 2, 1, 1),
    98: pack("HB", 3, 15),
    99: pack("H", 7) + POS + pack("3f", 1970.0, 1345.0, 15.5) + pack("f3f", 2.0, 0.0, 0.0, 90.0),
    101: pack("H", 1) + s8(TEXT),
    104: b"\x01",
    105: pack("H", 4) + s16(b"New ~g~text"),
    106: pack("HIIBB", 3, 0x02020202, 0x01010101, 5, 3),
    107: POS + pack("f", 3.0),
    108: pack("H4fI", 5, 1900.0, 1300.0, 2000.0, 1400.0, 0x80FF0000),
    111: b"\x01",
    112: pack("H4I", 1, 1, 560, 3, 16) + POS,
    113: Bits().data(pack("HI", 1, 0)).flag(1).data(pack("iI", 18645, 2) + ZERO + ZERO + pack("3fII", 1, 1, 1, 0, 0)).out(),
    116: pack("I", 0),
    117: Bits().flag(0).data(pack("H", 7)).out(),
    120: pack("H", 5),
    121: pack("HI", 5, 0x8000FF00),
    122: pack("H", 7),
    123: pack("H", 3) + s8(b"MC {FF0000}1"),
    124: pack("I", 1),
    126: pack("HB", 1, 1),
    127: pack("HB", 3, 1),
    128: b"\x01" + SPAWN,
    129: b"\x02",
    130: b"\x01",
    133: b"\x04",
    134: pack("H", 4) + TEXTDRAW + s16(b"Text ~r~draw~n~line ~k~~VEHICLE_HORN~"),
    135: pack("H", 4),
    137: pack("HIB", 3, 0xFFFF00FF, 1) + s8(b"Npc_Bot"),
    138: pack("HB", 1, 1),
    144: b"\x05",
    145: pack("BH", 24, 50),
    146: pack("f", 0.008),
    147: pack("Hf", 3, 300.0),
    148: pack("HH", 6, 3),
    149: pack("H", 3),
    152: b"\x08",
    153: pack("II", 5, 101),
    154: pack("HH", 1, 3),
    155: pack("Hii", 1, 100, 50) + pack("Hii", 5, 7, 30),
    156: b"\x03",
    157: POS,
    158: POS + b"\x02",
    159: pack("H", 3) + POS,
    160: pack("Hf", 3, 90.0),
    161: pack("HBB", 3, 1, 1),
    162: b"",
    163: pack("H", 1),
    165: pack("H", 3),
    166: pack("H", 1),
    167: b"\x01",
    169: pack("H", 7),
    170: b"\x80",
    171: pack("HI", 5, 211) + POS + pack("ffB", 90.0, 100.0, 0),
    172: pack("H", 5),
    173: Bits().data(pack("H", 5) + s8(b"DEALER") + s8(b"shop_pay") + pack("f", 4.1)).flag(1).flag(0).flag(0).flag(0)
        .data(pack("I", 0)).out(),
    174: pack("H", 5),
    175: pack("Hf", 5, 180.0),
    176: pack("H", 5) + POS,
    178: pack("Hf", 5, 0.0),
}


def vehicle(vid, model, angle=90.0):
    return (pack("Hi", vid, model) + POS + pack("fBBfBIIBBB", angle, 3, 1, 1000.0, 0, 0, 0, 0, 0, 0) + b"\0" * 14 +
            pack("BII", 0, 0, 0))


RPCS[164] = vehicle(12, 520)
PACKETS = {
    203: pack("HB9ffBB", 1, 53, *([0.5] * 9), 0.1, 0x40, 85),
    200: pack("HHHhhH", 1, 3, 0, 128, 0, 4) + b"\x80\x40\x20" + POS + b"\0" * 24,
    211: pack("HHBBBB", 1, 3, 1, 24, 100, 50) + pack("hhH", 0, 0, 0) + POS,
    206: pack("HBH", 1, 1, 5) + POS + POS + ZERO + b"\x18",
    209: pack("HHB", 1, 3, 0) + b"\0" * 36 + POS + ZERO + ZERO + pack("f", 900.0),
    210: pack("HH", 1, 6) + POS + pack("4f", 1, 0, 0, 0) + ZERO + ZERO,
    208: pack("iH", 1, 2) + b"\x80" + pack("3h", 100, 200, 10),
    32: b"", 36: b"", 37: b"", 31: b"", 29: b"", 34: pack("HII", 1, 2, 3) + b"\0" * 8, 12: s8(b"0123456789ABCDEF"),
}


def rpc(number, data):
    return pack("BBH", 0, number, len(data)) + data


def packet(number, data):
    return pack("BBH", 1, number, len(data)) + data


def frame(n=2):
    return pack("BBH", 2, n, 0)


def act(n):
    return pack("BBH", 5, n, 0)


def on_foot(weapon=0, action=0, animation=0, keys=0, walk=False, surf=0, pos=POS):
    """Paket 207 server -> client (selepas nombor paket) pemain 1."""
    b = Bits().data(pack("H", 1)).flag(False).flag(walk)
    if walk:
        b.data(pack("h", -128))
    b.data(pack("H", keys) + pos)
    for negative in (False, False, False, True):
        b.flag(negative)
    b.data(pack("3H", 0, 0, 23170) + pack("BBB", 0xF8, weapon, action) + pack("f", 0.1) + pack("3H", 40000, 40000, 32768))
    b.flag(surf)
    if surf:
        b.data(pack("H3f", surf, 0.0, 0.0, 1.0))
    b.flag(animation)
    if animation:
        b.data(pack("I", animation))
    return b.out()


def ui(event, args):
    return pack("BBH", 3, event, len(args)) + args


def pc(choice, x=1266.0, y=585.0):
    """Kekunci + tetikus PC (pc_input dalam fuzz_check.cpp)."""
    return pack("BBH2f", 4, 0x40 | choice, 8, x, y)


OBJECT = pack("Hi", 7, 19341) + POS + ZERO + pack("fBHH", 200.0, 0, 0xFFFF, 0xFFFF) + b"\x01" + b"\x01" + MATERIAL
WORLD = (rpc(44, OBJECT) + rpc(164, vehicle(3, 411)) + rpc(164, vehicle(6, 435)) + rpc(95, RPCS[95]) +
         rpc(134, RPCS[134]) + rpc(61, RPCS[61]) + rpc(108, RPCS[108]) + rpc(36, RPCS[36]) + rpc(171, RPCS[171]) +
         rpc(76, RPCS[76]) + frame())


def label(lid, player, vehicle):
    return rpc(36, pack("HI", lid, 0xFF3355FF) + pack("3f", 0.0, 0.0, 0.5) + pack("fBHH", 50.0, 1, player, vehicle) + PACKED_TEXT)


def main(folder):
    os.makedirs(folder, exist_ok=True)
    files = {"world": WORLD}
    for n, d in RPCS.items():
        files["rpc_%03d" % n] = WORLD + rpc(n, d) + frame()
    for n, d in PACKETS.items():
        files["packet_%03d" % n] = WORLD + packet(n, d) + frame() + packet(n, d) + frame(20)
    PACKETS[207] = on_foot(weapon=24, keys=8, walk=True)
    files["packet_207"] = WORLD + packet(207, PACKETS[207]) + frame() + packet(207, on_foot(surf=3)) + frame(20)
    # S15: label pada pemain + kenderaan, pemain di luar sempadan (berjalan kaki, lepas tu memandu)
    files["labels_attached"] = WORLD + label(2, 1, 0xFFFF) + label(1026, 0xFFFF, 3) + label(4, 5, 3) + frame(20)
    files["world_bounds"] = (WORLD + rpc(17, pack("4f", 1950.0, 1900.0, 1400.0, 1300.0)) + frame(20) + rpc(70, RPCS[70]) + act(2) +
                             frame(20) + rpc(17, pack("4f", 1990.0, 1970.0, 1400.0, 1350.0)) + frame(20))
    # S16: kamera bergerak, objek diikut, menonton pemain + kenderaan (keluar strim, mati, keluar server), sasaran kamera
    look = rpc(82, Bits().flag(0).data(POS + pack("3f", 1980.0, 1345.0, 15.5) + pack("iB", 500, 2)).out())
    on, off = rpc(124, pack("I", 1)), rpc(124, pack("I", 0))
    files["camera_moves"] = (WORLD + rpc(170, RPCS[170]) + rpc(82, RPCS[82]) + look + frame(20) + rpc(81, pack("H", 7)) +
                             rpc(99, RPCS[99]) + frame(60) + rpc(47, pack("H", 7)) + frame(10) + rpc(162, b"") + frame(10))
    files["spectate_player"] = (WORLD + on + rpc(126, pack("HB", 1, 1)) + frame(10) + act(23) + act(11) + frame(20) +
                                rpc(126, pack("HB", 1, 2)) + frame(5) + rpc(126, pack("HB", 1, 3)) + frame(5) +
                                rpc(166, pack("H", 1)) + frame(5) + rpc(162, b"") + frame(5) + rpc(138, pack("HB", 1, 1)) +
                                frame(5) + off + frame(20))
    files["spectate_quit"] = WORLD + on + rpc(126, pack("HB", 1, 1)) + frame(10) + rpc(138, pack("HB", 1, 1)) + frame(20)
    files["spectate_vehicle"] = (WORLD + rpc(70, pack("HB", 3, 0)) + frame(5) + on + rpc(127, pack("HB", 3, 1)) + frame(10) +
                                 rpc(165, pack("H", 3)) + frame(5) + rpc(14, pack("f", 0.0)) + frame(200) + frame(200) + off +
                                 frame(20))
    files["spectate_camera"] = (WORLD + on + rpc(157, POS) + rpc(158, POS + b"\x02") + frame(5) + rpc(82, RPCS[82]) + look +
                                frame(40) + rpc(81, pack("H", 7)) + frame(10) + rpc(74, b"") + off + frame(20))
    # S18: aktor (animasi, ditembak, dibidik, mati, ditunjuk semula, sasaran kamera) + menu server (pilih, keluar, tukar)
    files["actors"] = (WORLD + rpc(170, RPCS[170]) + rpc(173, RPCS[173]) + frame(30) + act(24) + act(25) + frame(5) + rpc(175, RPCS[175]) +
                       rpc(176, RPCS[176]) + frame(5) + rpc(178, RPCS[178]) + frame(5) + act(24) + rpc(171, RPCS[171]) + rpc(174, RPCS[174]) +
                       frame(5) + rpc(171, pack("HI", 5, 999) + POS + pack("ffB", 90.0, 100.0, 1)) + rpc(173, RPCS[173]) + frame(80) +
                       rpc(172, RPCS[172]) + act(24) + act(25) + frame(5))
    files["menus"] = (WORLD + rpc(77, b"\x05") + frame() + ui(23, b"[5,1]") + ui(23, b"[5,2]") + frame() + rpc(77, b"\x05") + frame() +
                      ui(24, b"[5]") + frame() + rpc(76, menu(6, 1)) + rpc(77, b"\x06") + rpc(77, b"\x05") + frame() + rpc(76, menu(5, 1)) +
                      rpc(78, b"\x06") + frame() + rpc(76, menu(7, 2, 0, [b"R" * 32] * 13)) + rpc(77, b"\x07") + ui(23, b"[7,0]") + ui(0, b"[]") +
                      frame() + ui(24, b"[7]") + frame())
    # kekunci PC: F4 (kelas), F7, F9, F10, anak panah + SHIFT semasa pilih kelas, kekunci voice, X; halaman hantar yang sama
    keys = b"".join(pc(k | 8) + frame() + pc(k) + frame() for k in range(8))
    files["pc_keys"] = WORLD + keys + ui(26, b"[66,1]") + ui(26, b"[66,0]") + pc(0x20 | 8) + frame() + pc(0x20) + pc(0x30) + pc(0x32) + frame(80)
    files["pc_keys_page"] = WORLD + b"".join(ui(25, b'["%s",%d]' % (k, d)) + frame() for k in (b"f4", b"f7", b"f9", b"f10", b"?") for d in (1, 0))
    files["pc_leave"] = pc(0x31) + frame(80) + keys
    files["pc_menu"] = (WORLD + rpc(77, b"\x05") + frame() + ui(27, b"[5,0]") + ui(27, b"[5,99]") + ui(27, b"[9,1]") + frame(20) +
                        rpc(76, menu(7, 2, 0, [b"R" * 32] * 13)) + rpc(77, b"\x07") + ui(27, b"[7,2]") + frame(20))
    files["pc_pointer"] = (WORLD + rpc(27, RPCS[27]) + b"".join(pc(0x10 | d, x, y) + frame() for x, y, d in (
        (845.0, 429.0, 0), (845.0, 429.0, 8), (845.0, 429.0, 0), (300.0, 600.0, 8), (300.0, 600.0, 0), (-1.0, -1.0, 0))) +
        rpc(117, RPCS[117]) + b"".join(pc(0x10 | d, x, y) + frame() for x, y, d in (
            (994.0, 429.0, 0), (994.0, 429.0, 8), (1100.0, 430.0, 8), (float("nan"), 1e30, 8), (-1.0, -1.0, 0))) + frame(20))
    # sudut yang bukan-bukan dari server: pemain sendiri, kenderaan, aktor, pemain lain
    files["angles"] = WORLD + b"".join(
        rpc(19, pack("f", turn)) + rpc(160, pack("Hf", 3, turn)) + rpc(175, pack("Hf", 5, turn)) + frame(3) +
        rpc(171, pack("HI", 9, 211) + POS + pack("ffB", turn, 100.0, 0)) + rpc(164, vehicle(8, 411, angle=turn)) +
        rpc(32, pack("HBi4fIB11H", 4, 255, 101, 1961.0, 1340.0, 15.3, turn, 0xFF00FF00, 4, *([999] * 11))) + frame(3)
        for turn in (765.0, -1.6e32, 3.0e38, float("inf"), float("nan")))
    # pemain lain: setiap aksi khas, animasi sync (ID + bendera), senjata + bidik
    moves = b""
    for action in (1, 2, 5, 6, 7, 8, 10, 11, 13, 20, 21, 22, 23, 24, 25, 68, 0):
        moves += packet(207, on_foot(action=action)) + frame(10)
    files["remote_actions"] = WORLD + moves
    moves = b""
    for animation in (0x1101 << 16 | 1660, 0x8004 << 16 | 1189, 0x0104 << 16 | 957, 0x0104 << 16 | 1027, 0):
        moves += packet(207, on_foot(weapon=46, animation=animation, pos=pack("3f", 1960.0, 1345.0, 300.0))) + frame(20)
    files["remote_animations"] = WORLD + moves
    moves = b""
    for weapon in (4, 9, 16, 17, 18, 24, 28, 31, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 46):
        moves += packet(207, on_foot(weapon=weapon, keys=128 | 4)) + packet(203, PACKETS[203]) + frame(10)
    files["remote_weapons"] = WORLD + moves
    # pemain sendiri: setiap senjata, setiap kenderaan bersenjata, menolak, bengkel mod, drive-by, treler, arahan tempatan
    moves = b""
    for weapon in (24, 28, 31, 35, 16, 39, 40, 37, 43):
        moves += rpc(22, pack("II", weapon, 50)) + act(7) + frame(20) + act(8) + frame(40)
    files["local_weapons"] = WORLD + moves + act(9) + act(12) + act(13) + act(14) + act(15) + act(16) + frame(20)
    for model in (407, 425, 432, 447, 464, 476, 520, 601, 411, 509, 537):
        files["drive_%d" % model] = (WORLD + rpc(164, vehicle(20, model)) + rpc(70, pack("HB", 20, 0)) + frame() + act(2) +
                                     act(19) + act(20) + act(21) + frame(30) + act(3) + frame(10) + act(17) + frame(20) +
                                     act(5) + frame(200) + act(1) + frame(80) + act(4) + frame(100))
        files["remote_drive_%d" % model] = (WORLD + rpc(164, vehicle(20, model)) + packet(
            200, pack("HHHhhH", 1, 20, 0, 128, 4 | 1, 4) + b"\x80\x40\x20" + POS + b"\0" * 24) + frame(10)) * 2
    files["enter"] = WORLD + act(0) + frame(120) + act(2) + frame(20) + act(1) + frame(90)
    files["passenger_driveby"] = (WORLD + rpc(22, pack("II", 28, 100)) + rpc(70, pack("HB", 3, 1)) + frame() +
                                  ui(12, b'["h"]') + frame(20) + act(7) + frame(60) + ui(12, b'["h"]') + frame(20))
    files["commands"] = WORLD + b"".join(ui(8, t) + frame() for t in (
        b'["/save a place"]', b'["/rs another"]', b'["/interior"]', b'["/headmove"]', b'["/rcon login x"]', b'["/hello 1"]',
        b'["hello world"]', b'["/q"]'))
    files["client_commands"] = (WORLD + rpc(170, b"\x80") + b"".join(ui(8, b'["/%s"]' % t) for t in (
        b"dl", b"ctd", b"timestamp", b"fontsize 5", b"fontsize", b"fontsize -99999999999", b"nametagstatus", b"audiomsg", b"mem",
        b"testdw", b"hudscalefix")) + frame(20) + packet(207, on_foot()) + frame(250) + rpc(165, pack("H", 3)) + frame(20) +
        packet(207, on_foot()) + frame(100) + ui(0, b"[]") + frame())
    files["keys"] = WORLD + b"".join(ui(12, b'["%s"]' % k) + frame(5) for k in (b"alt", b"f", b"h", b"y", b"n", b"2"))
    files["select_object"] = (WORLD + rpc(27, b"") + frame() + pack("BBH", 4, 4, 8) + pack("ff", 1266.0, 585.0) + frame() +
                              pack("BBH", 4, 0, 8) + pack("ff", 1266.0, 585.0) + frame() + rpc(28, b"") + frame())
    files["edit_attached"] = (WORLD + rpc(113, RPCS[113]) + frame() + rpc(116, RPCS[116]) + frame() + ui(18, b"[2]") +
                              pack("BBH", 4, 4, 8) + pack("ff", 1300.0, 585.0) + frame() + pack("BBH", 4, 4, 8) +
                              pack("ff", 1350.0, 500.0) + frame() + pack("BBH", 4, 0, 8) + pack("ff", 1350.0, 500.0) +
                              frame() + ui(18, b"[4]") + frame())
    # teks server yang cuba masukkan HTML ke mcui (check_ui.py: mesti keluar sebagai teks biasa)
    html = b"<img src=x onerror=P()>"
    bad = html + b"'\"&<b>x</b><script>P()</script>\t\\u003c{FF0000}"
    moves = rpc(137, pack("HIB", 3, 0xFFFF00FF, 0) + s8(html)) + rpc(11, pack("H", 1) + s8(html) + b"\x01")
    moves += rpc(93, pack("I", 0xFFFFFFFF) + s32(bad)) + rpc(101, pack("H", 3) + s8(bad)) + rpc(155, RPCS[155])
    moves += rpc(55, pack("HHB", 3, 1, 24)) + rpc(55, pack("HHB", 1, 3, 54)) + ui(1, b"[]") + frame(80)
    for style in range(6):
        moves += rpc(61, pack("HB", style, style) + s8(bad) + s8(bad) + s8(bad) + b"\x12\x34\x56\x78" * 40) + frame()
    moves += rpc(76, menu(8, 2, 1, [html, b"<b>x</b>'\"&~r~{FF0000}"])) + rpc(77, b"\x08") + frame()
    files["html"] = WORLD + moves
    sounds = b"".join(rpc(16, pack("I", n) + POS) + frame(5) for n in (147, 1, 1057, 3200, 0, 3200, 70000, 21002))
    files["sounds"] = (WORLD + sounds + frame(250) * 3 + rpc(112, RPCS[112]) + rpc(112, pack("H4I", 1, 0, 0, 0, 3) + POS) +
                       rpc(33, RPCS[33]) + rpc(41, RPCS[41]) + frame(20) + rpc(41, s8(b"http://[::1]:99999/") + POS + pack("fB", 0.0, 0)) +
                       frame(20) + rpc(41, s8(b"https://a.b:8443/x?\xff") + POS + pack("fB", 0.0, 0)) + frame(20) + rpc(41, s8(b"") + POS + pack("fB", 1.0, 1)) + frame() + rpc(42, b"") + rpc(33, b"\0" * 32) + frame())
    files["passenger"] = WORLD + rpc(70, pack("HB", 3, 1)) + frame() + packet(200, PACKETS[200]) + frame() + rpc(71, b"")
    files["driver"] = WORLD + rpc(70, pack("HB", 3, 0)) + frame() + rpc(148, RPCS[148]) + frame(30) + rpc(149, RPCS[149])
    files["material_text"] = WORLD + rpc(84, pack("H", 7) + MATERIAL_TEXT) + frame()
    files["edit"] = (WORLD + rpc(117, RPCS[117]) + frame() + pack("BBH", 4, 4, 8) + pack("ff", 1266.0, 585.0) + frame() +
                     pack("BBH", 4, 4, 8) + pack("ff", 1290.0, 600.0) + frame() + ui(18, b"[4]") + frame())
    files["ui"] = WORLD + b"".join(ui(i, a) for i, a in enumerate(
        [b"[]", b"[]", b"[]", b"[1]", b'[1,1,0,"text"]', b"[]", b"[]", b"[]", b'["hello \\u00e9"]', b"[]", b"[]", b"[]",
         b'["KEY_YES"]', b"[]", b"[]", b"[3,1]", b"[0,0.5,0.5]", b"[]", b"[1]", b"[]", b"[1]", b"[1]", b"[]"])) + frame()
    everything = WORLD + b"".join(rpc(n, d) for n, d in RPCS.items() if n not in (40, 130, 138, 163, 165, 47))
    files["everything"] = everything[:4096]
    for name, data in files.items():
        with open(os.path.join(folder, name), "wb") as f:
            f.write(data)
    print("%d seeds" % len(files))


if __name__ == "__main__":
    main(sys.argv[1])
