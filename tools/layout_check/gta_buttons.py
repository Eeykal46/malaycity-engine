# Python 3, tools/layout_check/gta_buttons.py.
# Di mana GTA SA mudah alih lukis butang sentuhnya sendiri, untuk semakan layout (butang GTA dilukis oleh game, bukan halaman mcui).
# Kedudukan lalai GTA dalam skrin maya 640 x 448: pusat x, pusat y, saiz (nama ikut data/TouchDefault*.cfg tanpa awalan). GTA pilih
# salah satu daripada empat susun atur ikut peranti (telefon / tablet) dan nisbah skrin (CTouchInterface::LoadDefaultConfigFile).
# Kiraan petak = CWidget::Update dan mc/samp/core/touch_layout.h (butang tepi keluar dari takuk).
SMALL, MEDIUM, LARGE, LARGER = 17, 24, 29, 32

ON_FOOT = {
    "phone": {"ENTER_CAR": (607, 246, MEDIUM), "ATTACK": (607, 310, MEDIUM), "VC_SHOOT": (553, 310, MEDIUM), "VC_SHOOT_ALT": (31, 247, MEDIUM),
              "SWAP_WEAPONS": (554, 246, MEDIUM), "SPRINT": (603, 381, LARGE)},
    "phone_3x2": {"ENTER_CAR": (600, 251, LARGE), "ATTACK": (599, 315, LARGE), "VC_SHOOT": (538, 315, LARGE), "VC_SHOOT_ALT": (37, 240, LARGE),
                  "SWAP_WEAPONS": (606, 192, MEDIUM), "SPRINT": (598, 383, LARGER)},
    "tablet": {"ENTER_CAR": (606, 245, MEDIUM), "ATTACK": (606, 310, MEDIUM), "VC_SHOOT": (554, 310, MEDIUM), "VC_SHOOT_ALT": (33, 248, MEDIUM),
               "SWAP_WEAPONS": (606, 180, MEDIUM), "SPRINT": (601, 380, LARGE)},
    "tablet_4x3": {"ENTER_CAR": (605, 284, MEDIUM), "ATTACK": (552, 335, MEDIUM), "VC_SHOOT": (605, 335, MEDIUM), "VC_SHOOT_ALT": (32, 228, MEDIUM),
                   "SWAP_WEAPONS": (606, 219, MEDIUM), "SPRINT": (601, 389, LARGE)},
}
IN_CAR = {
    "phone": {"HORN": (614, 191, SMALL), "CAM_TOGGLE": (613, 143, SMALL), "CAR_SHOOT": (554, 310, MEDIUM), "SHOOT_LEFT": (42, 310, MEDIUM),
              "SHOOT_RIGHT": (97, 310, MEDIUM), "HANDBRAKE": (607, 310, MEDIUM), "HYDRAULICS": (554, 245, MEDIUM), "ACCELERATE": (602, 380, LARGE),
              "BRAKE": (541, 381, LARGE), "STEER_LEFT": (36, 380, LARGE), "STEER_RIGHT": (99, 381, LARGE)},
    "phone_3x2": {"HORN": (606, 139, MEDIUM), "CAM_TOGGLE": (606, 192, MEDIUM), "CAR_SHOOT": (538, 315, LARGE), "SHOOT_LEFT": (41, 315, LARGE),
                  "SHOOT_RIGHT": (106, 315, LARGE), "HANDBRAKE": (601, 315, LARGE), "HYDRAULICS": (538, 249, LARGE),
                  "ACCELERATE": (598, 383, LARGER), "BRAKE": (529, 383, LARGER), "STEER_LEFT": (41, 383, LARGER), "STEER_RIGHT": (111, 383, LARGER)},
    "tablet": {"HORN": (613, 185, SMALL), "CAM_TOGGLE": (613, 138, SMALL), "CAR_SHOOT": (554, 310, MEDIUM), "SHOOT_LEFT": (42, 310, MEDIUM),
               "SHOOT_RIGHT": (97, 310, MEDIUM), "HANDBRAKE": (606, 310, MEDIUM), "HYDRAULICS": (554, 245, MEDIUM), "ACCELERATE": (601, 380, LARGE),
               "BRAKE": (541, 380, LARGE), "STEER_LEFT": (38, 380, LARGE), "STEER_RIGHT": (99, 380, LARGE)},
    "tablet_4x3": {"HORN": (612, 240, SMALL), "CAM_TOGGLE": (612, 130, SMALL), "CAR_SHOOT": (552, 335, MEDIUM), "SHOOT_LEFT": (42, 335, MEDIUM),
                   "SHOOT_RIGHT": (97, 335, MEDIUM), "HANDBRAKE": (605, 335, MEDIUM), "HYDRAULICS": (552, 284, MEDIUM),
                   "ACCELERATE": (601, 389, LARGE), "BRAKE": (539, 389, LARGE), "STEER_LEFT": (38, 389, LARGE), "STEER_RIGHT": (100, 389, LARGE)},
}
EDGE_ROOM, SHIFT_LIMIT = 10.0, 60.0  # mc/samp/core/touch_layout.h


def shift(width, left, right):
    """Sejauh mana butang tepi masuk ke dalam (unit GTA)."""
    return max(0.0, min(SHIFT_LIMIT, max(left, right) / width * 640 - EDGE_ROOM))


def boxes(width, height, tablet, left, right, in_car):
    """[(nama, kiri, atas, kanan, bawah)] dalam titik skrin."""
    aspect = width / height
    kind = ("tablet" if tablet else "phone") + ("" if aspect >= 1.5 else "_4x3" if tablet else "_3x2")
    small = 0.85 if aspect > 1.9 else 1.0
    moved = shift(width, left, right)
    out = []
    for name, (x, y, size) in (IN_CAR if in_car else ON_FOOT)[kind].items():
        x += moved if x < 160 else -moved if x > 480 else 0
        r = size * small * width / 640  # WIDGET_FLAG_PRESERVE_ASPECT: tinggi ikut skala lebar
        cx, cy = x * width / 640, y * height / 448
        out.append((name, cx - r, cy - r, cx + r, cy + r))
    return out
