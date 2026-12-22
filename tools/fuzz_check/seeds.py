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
    33: b"FDPIZA" + b"\0" * 26,
    34: pack("HIH", 5, 1, 999),
    35: pack("i", 6000),
    36: pack("HI", 1, 0xFF0000FF) + POS + pack("fBHH", 50.0, 1, 0xFFFF, 0xFFFF) + b"\0",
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
    81: pack("H", 7),
    82: b"\xff" + POS + POS + pack("iB", 1000, 1),
    83: Bits().flag(1).data(pack("I", 0xFF0000FF)).out(),
    84: pack("H", 7) + MATERIAL,
    85: pack("H", 1),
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
    111: b"\x01",
    113: Bits().data(pack("HI", 1, 0)).flag(1).data(pack("iI", 18645, 2) + ZERO + ZERO + pack("3fII", 1, 1, 1, 0, 0)).out(),
    116: pack("I", 0),
    117: Bits().flag(0).data(pack("H", 7)).out(),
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
}


def vehicle(vid, model):
    return (pack("Hi", vid, model) + POS + pack("fBBfBIIBBB", 90.0, 3, 1, 1000.0, 0, 0, 0, 0, 0, 0) + b"\0" * 14 +
            pack("BII", 0, 0, 0))


RPCS[164] = vehicle(12, 520)
ON_FOOT = pack("HhhH", 1, 0, -128, 8) + POS + b"\x80\x40\x20\x10" + pack("B", 0xF8) + pack("BB", 24, 0) + b"\0" * 24
PACKETS = {
    207: ON_FOOT,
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


def ui(event, args):
    return pack("BBH", 3, event, len(args)) + args


OBJECT = pack("Hi", 7, 19341) + POS + ZERO + pack("fBHH", 200.0, 0, 0xFFFF, 0xFFFF) + b"\x01" + b"\x01" + MATERIAL
WORLD = (rpc(44, OBJECT) + rpc(164, vehicle(3, 411)) + rpc(164, vehicle(6, 435)) + rpc(95, RPCS[95]) +
         rpc(134, RPCS[134]) + rpc(61, RPCS[61]) + frame())


def main(folder):
    os.makedirs(folder, exist_ok=True)
    files = {"world": WORLD}
    for n, d in RPCS.items():
        files["rpc_%03d" % n] = WORLD + rpc(n, d) + frame()
    for n, d in PACKETS.items():
        files["packet_%03d" % n] = WORLD + packet(n, d) + frame() + packet(n, d) + frame(20)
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
