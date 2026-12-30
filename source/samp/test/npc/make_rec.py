#!/usr/bin/env python3
# Python 3, source/samp/test/npc/make_rec.py, CI (pawn.yml) atau mesin pembangun.
# Jana rakaman NPC SA-MP 0.3.7 (.rec on-foot) untuk ujian S3: MC_Walker berdiri 2 s, jalan ke timur di jalan depan
# rumah CJ (Grove Street), berhenti 2 s, lari balik ke barat, berhenti 1 s. Skrip NPC npc/mc_walk.pwn main semula bila
# habis (kira-kira 25 s satu pusingan).
# S5b: rakaman kedua mc_show (arg "show"): MC_Walker berdiri di jalan dan buat special action ikut urutan /s5b langkah
# 16-24 (setiap satu 4 s): telefon, angkat tangan, bir (teguk di tengah), gari, angkat barang, kencing, tari, jetpack
# (naik 4 m), biasa. Animasi u32 = ID jadual SA-MP (source/samp/core/anim_names.cpp) | bendera << 16 (delta 4, bit 8 loop).
# S5c: rakaman ketiga mc_aim (arg "aim"): MC_Walker berdiri di jalan, muka ke selatan (arah spawn) dan ikut urutan
# /s5c langkah 6-10 (setiap satu 4 s): pegang M4, bidik (KEY_HANDBRAKE 128), bidik + tembak (+ KEY_FIRE 4), Desert
# Eagle bidik + tembak, tangan kosong. NPC tiada aim 203: telefon bidik lurus ke hadapan ped.
# S9f: rakaman mc_arms (arg "arms"): MC_Walker berdiri di tempat rakaman mc_aim, muka ke TIMUR (sepanjang jalan) dan
# ikut urutan /s9f: RPG bidik + tembak satu roket, bom tangan (KEY_FIRE 0.6 s), molotov (0.3 s), flamethrower (api 2 s),
# satchel (0.4 s), detonator (tekan 0.3 s), tangan kosong; kira-kira 25 s. SA-MP tiada sync projektil: telefon tembak /
# baling / sembur sendiri ikut senjata + kekunci dalam sync on-foot (S9f), jadi NPC cukup untuk uji.
# S9j: rakaman PEMANDU mc_low (arg "low"): Savanna berhidraulik diam di jalan MC_Walker (2493, -1674, arah barat),
# kekunci dari masa ke masa: hon (KEY_CROUCH) 1.5 s = naik, KEY_ANALOG_UP 3-5 s = roda depan, KEY_ANALOG_LEFT 6-8 s =
# roda kiri, KEY_ANALOG_DOWN + RIGHT 9-11 s = belakang kanan, hon 12 s = turun; 14 s. Telefon jalankan HydraulicControl
# GTA ikut kekunci ni (S9j, R5 pad pemain lain).
# S9i: rakaman mc_para (arg "para"): MC_Walker turun dengan payung terjun di tempat rakaman mc_aim, 40 m ke tanah dalam
# 14 s, senjata 46 + animasi PARACHUTE (terjun bebas, buka, terapung, belok kiri, terapung, mendarat), kemudian senjata 0
# di tanah (payung dibuang). Telefon cipta objek payung 3131 pada ped dia ikut animasi (S9i, R5 ProcessParachuteEvent).
# S6b: rakaman keempat mc_drive (arg "drive", rakaman PEMANDU): MC_Walker dalam Sultan putih (mc_test.pwn /s6b langkah
# 2 PutPlayerInVehicle, skrip NPC mula rakaman dalam OnNPCEnterVehicle) di jalan MC_Walker (y -1674), muka ke barat:
# diam 2 s, pecut ke barat (KEY_SPRINT) sampai x 2478, brek (KEY_JUMP), berhenti 2 s, undur balik ke timur (KEY_JUMP,
# brek undur = KEY_SPRINT) ke tempat mula, diam 2 s (kira-kira 21 s, skrip NPC main berulang). Nyawa kenderaan 1000
# masa maju, 600 dari saat berhenti (telefon: asap enjin ikut nyawa dalam sync 200).
# S8c: rakaman kelima mc_surf (arg "surf"): MC_Walker menumpang Sultan (S6Car2 = kenderaan 2) yang telefon pandu
# (mc_test.pwn /s8c langkah 6, mesej "MC_S8C_SURF"): setiap blok on-foot bawa id surf 2 + offset atas bumbung dalam
# ruang kenderaan (x kanan, y hadapan, z atas). Kedudukan dunia = atas bumbung Sultan di tempat mula (server guna untuk
# strim); telefon letak ped di matriks Sultan x offset (jambatan remote_gta.cpp surf_remote). Berdiri, muka ke barat,
# 40 s.
# Format (SA-MP wiki ".rec file"): kepala 8 bait (int 1000, int 2 = on-foot), kemudian blok 72 bait = u32 masa (ms) +
# ONFOOT_SYNC_DATA 68 bait (lr, ud, kekunci, pos xyz, quaternion w x y z, nyawa, perisai, senjata, aksi khas, laju xyz,
# surf xyz, id kenderaan surf, animasi). Laju dalam unit GTA (meter setiap frame 50 fps). Pemandu: kepala (int 1000,
# int 1), blok 67 bait = u32 masa + INCAR_SYNC_DATA 63 bait (id kenderaan, lr, ud, kekunci, quaternion w x y z, pos xyz,
# laju xyz, f32 nyawa kenderaan, nyawa, perisai, senjata, siren, gear, u16 treler, f32 laju keretapi); samp-npc tolak
# fail yang saiznya bukan gandaan 67 (bot/net/netgame.cpp decomp SA-MP).
#   python3 make_rec.py <output.rec> [walk | show | aim | drive | surf | arms | para | low]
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


# S9f: senjata projektil + kawasan (id senjata SA-MP = GTA)
WEAPON_GRENADE = 16
WEAPON_MOLOTOV = 18
WEAPON_RPG = 35
WEAPON_FLAME = 37
WEAPON_SATCHEL = 39
WEAPON_DETONATOR = 40


def build_arms():
    blocks = []
    time_ms = 0

    def hold(ms, weapon, keys):
        nonlocal time_ms
        for _ in range(ms // STEP_MS):
            blocks.append(block(time_ms, SHOW_X, HEADING_EAST, 0.0, keys, 0, weapon=weapon))
            time_ms += STEP_MS

    hold(2000, WEAPON_RPG, 0)                    # RPG di tangan
    hold(1500, WEAPON_RPG, KEY_AIM)              # bidik ke timur
    hold(1000, WEAPON_RPG, KEY_AIM | KEY_FIRE)   # tembak: satu roket (isi semula RPG lebih lama dari ni)
    hold(1500, WEAPON_RPG, 0)
    hold(1500, WEAPON_GRENADE, 0)
    hold(600, WEAPON_GRENADE, KEY_FIRE)          # tekan 0.6 s = baling jauh sikit
    hold(3000, WEAPON_GRENADE, 0)                # bom tangan meletup lepas ~3 s
    hold(1000, WEAPON_MOLOTOV, 0)
    hold(300, WEAPON_MOLOTOV, KEY_FIRE)          # baling dekat: api atas jalan
    hold(2500, WEAPON_MOLOTOV, 0)
    hold(1000, WEAPON_FLAME, 0)
    hold(2000, WEAPON_FLAME, KEY_FIRE)           # api flamethrower 2 s
    hold(1000, WEAPON_FLAME, 0)
    hold(1000, WEAPON_SATCHEL, 0)
    hold(400, WEAPON_SATCHEL, KEY_FIRE)          # satchel dibaling atas jalan
    hold(1500, WEAPON_SATCHEL, 0)
    hold(1000, WEAPON_DETONATOR, 0)
    hold(300, WEAPON_DETONATOR, KEY_FIRE)        # letup: satchel dia sahaja
    hold(2000, 0, 0)                             # tangan kosong
    return blocks, time_ms


# S9j: hidraulik (kekunci a_samp dalam kenderaan)
KEY_CROUCH = 2           # hon
KEY_ANALOG_UP = 2048
KEY_ANALOG_DOWN = 4096
KEY_ANALOG_LEFT = 8192
KEY_ANALOG_RIGHT = 16384
LOW_X = 2493.0           # S9J_X mc_test.pwn (Savanna di jalan MC_Walker)


def build_low():
    blocks = []
    steps = [(0, 1500, 0), (1500, 1800, KEY_CROUCH), (1800, 3000, 0), (3000, 5000, KEY_ANALOG_UP), (5000, 6000, 0),
             (6000, 8000, KEY_ANALOG_LEFT), (8000, 9000, 0), (9000, 11000, KEY_ANALOG_DOWN | KEY_ANALOG_RIGHT),
             (11000, 12000, 0), (12000, 12300, KEY_CROUCH), (12300, 14000, 0)]
    for start, end, keys in steps:
        for time_ms in range(start, end, STEP_MS):
            blocks.append(drive_block(time_ms, LOW_X, 0.0, keys, 1000.0))
    return blocks, 14000


# S9i: payung terjun (ID jadual anim_names.cpp, senjata 46)
WEAPON_PARACHUTE = 46
PARA_SKYDIVE = 958
PARA_FLOAT = 965
PARA_LAND = 967
PARA_OPEN = 971
PARA_STEERL = 976


def build_para():
    blocks = []
    time_ms = 0
    z = ROAD_Z + 40.0

    def hold(ms, weapon, anim, drop_per_s):
        nonlocal time_ms, z
        for _ in range(ms // STEP_MS):
            z = max(ROAD_Z, z - drop_per_s * STEP_MS / 1000.0)
            speed = -drop_per_s if z > ROAD_Z else 0.0
            blocks.append(block(time_ms, SHOW_X, HEADING_EAST, 0.0, 0, 0, 0, anim, z, speed, weapon))
            time_ms += STEP_MS

    hold(1000, WEAPON_PARACHUTE, PARA_SKYDIVE | ANIM_LOOP, 8.0)   # terjun bebas
    hold(1000, WEAPON_PARACHUTE, PARA_OPEN | ANIM_ONCE, 4.0)      # payung dibuka
    hold(6000, WEAPON_PARACHUTE, PARA_FLOAT | ANIM_LOOP, 2.6)     # terapung
    hold(2000, WEAPON_PARACHUTE, PARA_STEERL | ANIM_LOOP, 2.6)    # belok kiri
    hold(4000, WEAPON_PARACHUTE, PARA_FLOAT | ANIM_LOOP, 2.6)
    hold(1000, WEAPON_PARACHUTE, PARA_LAND | ANIM_ONCE, 10.0)     # mendarat (tanah)
    hold(2000, 0, 0, 0.0)                                          # payung dibuang: senjata 0
    return blocks, time_ms


# S6b: rakaman pemandu (Sultan, jalan MC_Walker)
DRIVE_START_X = 2507.5   # S6B_START_X mc_test.pwn (Sultan diletak di sini langkah 1)
DRIVE_END_X = 2478.0
DRIVE_Y = -1674.0        # jalan MC_Walker (ROAD_Y)
DRIVE_Z = 13.2           # tengah Sultan atas jalan (anggaran; telefon betulkan beza kecil ikut sync)
DRIVE_VEHICLE = 2        # S6Car2 mc_test.pwn (samp-npc hantar id kenderaan yang NPC duduk)
KEY_SPRINT = 8           # minyak
KEY_JUMP = 32            # brek / undur
FORWARD_SPEED = 6.0      # m/s
REVERSE_SPEED = 4.0


def drive_block(time_ms, x, speed_x, keys, health):
    w, qx, qy, qz = quaternion(HEADING_WEST)
    return struct.pack("<IHHHH4f3f3ffBBBBBHf", time_ms, DRIVE_VEHICLE, 0, 0, keys, w, qx, qy, qz,
                       x, DRIVE_Y, DRIVE_Z, speed_x / 50.0, 0.0, 0.0, health, 100, 0, 0, 0, 0, 0, 0.0)


def build_drive():
    blocks = []
    time_ms = 0

    def hold(x, ms, health):
        nonlocal time_ms
        for _ in range(ms // STEP_MS):
            blocks.append(drive_block(time_ms, x, 0.0, 0, health))
            time_ms += STEP_MS

    def move(x0, x1, top, accel_s, brake_s, go_keys, brake_keys, health):
        # laju trapezium: pecut accel_s, laju tetap, brek brake_s; sampel setiap STEP_MS, sampel akhir tepat di x1
        nonlocal time_ms
        direction = 1.0 if x1 > x0 else -1.0
        distance = abs(x1 - x0)
        cruise = (distance - top * (accel_s + brake_s) / 2.0) / top
        total = accel_s + cruise + brake_s
        steps = int(math.ceil(total * 1000 / STEP_MS))
        for i in range(steps + 1):
            t = min(i * STEP_MS / 1000.0, total)
            if t < accel_s:
                v = top * t / accel_s
                s = top * t * t / (2.0 * accel_s)
                keys = go_keys
            elif t < accel_s + cruise:
                v = top
                s = top * accel_s / 2.0 + top * (t - accel_s)
                keys = go_keys
            else:
                left = total - t
                v = top * left / brake_s
                s = distance - top * left * left / (2.0 * brake_s)
                keys = brake_keys if left > 0.0 else 0
            blocks.append(drive_block(time_ms, x0 + direction * s, direction * v, keys, health))
            time_ms += STEP_MS

    hold(DRIVE_START_X, 2000, 1000.0)
    move(DRIVE_START_X, DRIVE_END_X, FORWARD_SPEED, 2.0, 2.0, KEY_SPRINT, KEY_JUMP, 1000.0)  # maju ke barat
    hold(DRIVE_END_X, 2000, 600.0)
    move(DRIVE_END_X, DRIVE_START_X, REVERSE_SPEED, 1.0, 1.0, KEY_JUMP, KEY_SPRINT, 600.0)  # undur ke timur
    hold(DRIVE_START_X, 2000, 600.0)
    return blocks, time_ms


# S8c: menumpang Sultan (id kenderaan 2). Bumbung Sultan ~0.7 m atas tengah kenderaan (DRIVE_Z 13.2, jalan ~12.5,
# tinggi Sultan ~1.4 m) + tengah ped ~1 m atas kaki = z 1.7; y -0.3 = atas kabin.
SURF_VEHICLE = 2
SURF_OFFSET = (0.0, -0.3, 1.7)
SURF_MS = 40000


def build_surf():
    blocks = []
    w, qx, qy, qz = quaternion(HEADING_WEST)
    x = DRIVE_START_X - SURF_OFFSET[1]   # Sultan muka ke barat: y hadapan -0.3 = 0.3 m ke timur
    for i in range(SURF_MS // STEP_MS):
        blocks.append(struct.pack("<IHHH3f4fBBBB3f3fHI", i * STEP_MS, 0, 0, 0, x, DRIVE_Y, DRIVE_Z + SURF_OFFSET[2],
                                  w, qx, qy, qz, 100, 0, 0, 0, 0.0, 0.0, 0.0, SURF_OFFSET[0], SURF_OFFSET[1],
                                  SURF_OFFSET[2], SURF_VEHICLE, 0))
    return blocks, SURF_MS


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
    kinds = ("walk", "show", "aim", "drive", "surf", "arms", "para", "low")
    if len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and sys.argv[2] not in kinds):
        print("usage: make_rec.py <output.rec> [walk | show | aim | drive | surf | arms | para | low]", file=sys.stderr)
        return 2
    kind = sys.argv[2] if len(sys.argv) == 3 else "walk"
    builders = {"walk": build, "show": build_show, "aim": build_aim, "drive": build_drive, "surf": build_surf,
                "arms": build_arms, "para": build_para, "low": build_low}
    blocks, duration = builders[kind]()
    rec_type, size = (1, 67) if kind in ("drive", "low") else (2, 72)  # 1 pemandu, 2 on-foot
    with open(sys.argv[1], "wb") as f:
        f.write(struct.pack("<ii", 1000, rec_type))
        for b in blocks:
            assert len(b) == size
            f.write(b)
    print("%s: %d blocks x %d bytes, %.1f s" % (sys.argv[1], len(blocks), size, duration / 1000.0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
