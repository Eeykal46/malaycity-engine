#!/usr/bin/env python3
# Python 3, mc/samp/test/npc/make_rec.py, CI (pawn.yml) atau mesin pembangun.
# Jana rakaman NPC SA-MP 0.3.7 (.rec on-foot) untuk ujian S3: MC_Walker berdiri 2 s, jalan ke timur di jalan depan
# rumah CJ (Grove Street), berhenti 2 s, lari balik ke barat, berhenti 1 s. Skrip NPC npc/mc_walk.pwn main semula bila
# habis (kira-kira 25 s satu pusingan).
# S5b: rakaman kedua mc_show (arg "show"): MC_Walker berdiri di jalan dan buat special action ikut urutan /s5b langkah
# 16-24 (setiap satu 4 s): telefon, angkat tangan, bir (teguk di tengah), gari, angkat barang, kencing, tari, jetpack
# (naik 4 m), biasa. Animasi u32 = ID jadual SA-MP (mc/samp/core/anim_names.cpp) | bendera << 16 (delta 4, bit 8 loop).
# S5c: rakaman ketiga mc_aim (arg "aim"): MC_Walker berdiri di jalan, muka ke selatan (arah spawn) dan ikut urutan
# /s5c langkah 6-10 (setiap satu 4 s): pegang M4, bidik (KEY_HANDBRAKE 128), bidik + tembak (+ KEY_FIRE 4), Desert
# Eagle bidik + tembak, tangan kosong. NPC tiada aim 203: telefon bidik lurus ke hadapan ped.
# Format (SA-MP wiki ".rec file"): kepala 8 bait (int 1000, int 2 = on-foot), kemudian blok 72 bait = u32 masa (ms) +
# ONFOOT_SYNC_DATA 68 bait (lr, ud, kekunci, pos xyz, quaternion w x y z, nyawa, perisai, senjata, aksi khas, laju xyz,
# surf xyz, id kenderaan surf, animasi). Laju dalam unit GTA (meter setiap frame 50 fps).
#   python3 make_rec.py <output.rec> [walk | show | aim]
import math
import struct
import sys

STEP_MS = 100
ROAD_Y = -1674.0      # jalan depan rumah CJ
ROAD_Z = 13.5         # macam SPAWN_Z mc_test.pwn (kedudukan ped, kira-kira 1 m atas tanah)
WEST_X = 2482.0
EAST_X = 2504.0
WALK_SPEED = 1.5      # m/s
RUN_SPEED = 4.5       # m/s
KEY_WALK = 1024
UD_FORWARD = 0xFF80   # kayu bedik ke depan (-128)
HEADING_EAST = -math.pi / 2   # arah GTA: 0 = utara (+y), positif = lawan jam (ke barat)
HEADING_WEST = math.pi / 2


def quaternion(heading):
    # konvensyen client SA-MP (CQuaternion::SetFromMatrix): pusing h pada paksi z -> w = cos(h/2), z = -sin(h/2)
    return math.cos(heading / 2), 0.0, 0.0, -math.sin(heading / 2)


def block(time_ms, x, heading, speed_x, keys, ud, special=0, anim=0, z=ROAD_Z, speed_z=0.0, weapon=0):
    w, qx, qy, qz = quaternion(heading)
    return struct.pack("<IHHH3f4fBBBB3f3fHI", time_ms, 0, ud, keys, x, ROAD_Y, z, w, qx, qy, qz,
                       100, 0, weapon, special, speed_x / 50.0, 0.0, speed_z / 50.0, 0.0, 0.0, 0.0, 0, anim)


# S5b: special action SA-MP + ID animasi (jadual anim_names.cpp)
SHOW_X = 2493.0
ANIM_LOOP = 0x0104 << 16   # delta 4 + loop
ANIM_ONCE = 0x0004 << 16   # delta 4
BAR_DNK_STNDM_LOOP = 16
PAULNMAC_PISS_LOOP = 984
WOP_DANCE_LOOP = 1745
WOP_DANCE_B1 = 1729


def build_show():
    blocks = []
    time_ms = 0

    def hold(ms, special, anim=0, z=ROAD_Z, speed_z=0.0):
        nonlocal time_ms
        for _ in range(ms // STEP_MS):
            blocks.append(block(time_ms, SHOW_X, HEADING_WEST, 0.0, 0, 0, special, anim, z, speed_z))
            time_ms += STEP_MS

    hold(4000, 11)                                     # 16 telefon
    hold(4000, 10)                                     # 17 angkat tangan
    hold(1500, 20)                                     # 18 bir di tangan
    hold(2000, 20, BAR_DNK_STNDM_LOOP | ANIM_ONCE)     #    teguk
    hold(500, 20)
    hold(4000, 24)                                     # 19 gari
    hold(4000, 25)                                     # 20 angkat barang
    hold(4000, 68, PAULNMAC_PISS_LOOP | ANIM_LOOP)     # 21 kencing
    hold(2000, 5, WOP_DANCE_LOOP | ANIM_LOOP)          # 22 tari
    hold(1000, 5, WOP_DANCE_B1 | ANIM_ONCE)            #    gerak tari
    hold(1000, 5, WOP_DANCE_LOOP | ANIM_LOOP)
    for i in range(20):                                # 23 jetpack: naik 4 m dalam 2 s, terapung 2 s
        rise = min(i, 19) * 0.2 if i < 20 else 4.0
        blocks.append(block(time_ms, SHOW_X, HEADING_WEST, 0.0, 0, 0, 2, 0, ROAD_Z + rise, 2.0))
        time_ms += STEP_MS
    hold(2000, 2, 0, ROAD_Z + 4.0)
    hold(3000, 0)                                      # 24 biasa
    return blocks, time_ms


# S5c: senjata + kekunci on-foot (KEY_HANDBRAKE = bidik atas kaki, KEY_FIRE = tembak)
KEY_FIRE = 4
KEY_AIM = 128
WEAPON_DEAGLE = 24
WEAPON_M4 = 31
HEADING_SOUTH = math.pi


def build_aim():
    blocks = []
    time_ms = 0

    def hold(ms, weapon, keys):
        nonlocal time_ms
        for _ in range(ms // STEP_MS):
            blocks.append(block(time_ms, SHOW_X, HEADING_SOUTH, 0.0, keys, 0, weapon=weapon))
            time_ms += STEP_MS

    hold(4000, WEAPON_M4, 0)                       # 6 M4 di tangan
    hold(4000, WEAPON_M4, KEY_AIM)                 # 7 bidik
    hold(4000, WEAPON_M4, KEY_AIM | KEY_FIRE)      # 8 bidik + tembak
    hold(4000, WEAPON_DEAGLE, KEY_AIM | KEY_FIRE)  # 9 Desert Eagle bidik + tembak
    hold(3000, 0, 0)                               # 10 tangan kosong
    return blocks, time_ms


def build():
    blocks = []
    time_ms = 0

    def stand(x, heading, ms):
        nonlocal time_ms
        for _ in range(ms // STEP_MS):
            blocks.append(block(time_ms, x, heading, 0.0, 0, 0))
            time_ms += STEP_MS

    def move(x0, x1, speed, heading, keys):
        nonlocal time_ms
        direction = 1.0 if x1 > x0 else -1.0
        steps = int(round(abs(x1 - x0) / speed * 1000 / STEP_MS))
        for i in range(steps):
            x = x0 + direction * speed * i * STEP_MS / 1000.0
            blocks.append(block(time_ms, x, heading, direction * speed, keys, UD_FORWARD))
            time_ms += STEP_MS

    stand(WEST_X, HEADING_EAST, 2000)
    move(WEST_X, EAST_X, WALK_SPEED, HEADING_EAST, KEY_WALK)
    stand(EAST_X, HEADING_WEST, 2000)
    move(EAST_X, WEST_X, RUN_SPEED, HEADING_WEST, 0)
    stand(WEST_X, HEADING_EAST, 1000)
    return blocks, time_ms


def main():
    if len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and sys.argv[2] not in ("walk", "show", "aim")):
        print("usage: make_rec.py <output.rec> [walk | show | aim]", file=sys.stderr)
        return 2
    kind = sys.argv[2] if len(sys.argv) == 3 else "walk"
    blocks, duration = build_show() if kind == "show" else build_aim() if kind == "aim" else build()
    with open(sys.argv[1], "wb") as f:
        f.write(struct.pack("<ii", 1000, 2))
        for b in blocks:
            assert len(b) == 72
            f.write(b)
    print("%s: %d blocks x 72 bytes, %.1f s" % (sys.argv[1], len(blocks), duration / 1000.0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
