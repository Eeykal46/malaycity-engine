#!/usr/bin/env python3
# Python 3, mc/samp/test/npc/make_rec.py, CI (pawn.yml) atau mesin pembangun.
# Jana rakaman NPC SA-MP 0.3.7 (.rec on-foot) untuk ujian S3: MC_Walker berdiri 2 s, jalan ke timur di jalan depan
# rumah CJ (Grove Street), berhenti 2 s, lari balik ke barat, berhenti 1 s. Skrip NPC npc/mc_walk.pwn main semula bila
# habis (kira-kira 25 s satu pusingan).
# Format (SA-MP wiki ".rec file"): kepala 8 bait (int 1000, int 2 = on-foot), kemudian blok 72 bait = u32 masa (ms) +
# ONFOOT_SYNC_DATA 68 bait (lr, ud, kekunci, pos xyz, quaternion w x y z, nyawa, perisai, senjata, aksi khas, laju xyz,
# surf xyz, id kenderaan surf, animasi). Laju dalam unit GTA (meter setiap frame 50 fps).
#   python3 make_rec.py <output.rec>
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


def block(time_ms, x, heading, speed_x, keys, ud):
    w, qx, qy, qz = quaternion(heading)
    return struct.pack("<IHHH3f4fBBBB3f3fHI", time_ms, 0, ud, keys, x, ROAD_Y, ROAD_Z, w, qx, qy, qz,
                       100, 0, 0, 0, speed_x / 50.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0, 0)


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
    if len(sys.argv) != 2:
        print("usage: make_rec.py <output.rec>", file=sys.stderr)
        return 2
    blocks, duration = build()
    with open(sys.argv[1], "wb") as f:
        f.write(struct.pack("<ii", 1000, 2))
        for b in blocks:
            assert len(b) == 72
            f.write(b)
    print("%s: %d blocks x 72 bytes, %.1f s" % (sys.argv[1], len(blocks), duration / 1000.0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
