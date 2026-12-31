# Python 3, tools/layout_check/gta_buttons.py.
# Di mana GTA SA mudah alih lukis butang sentuhnya sendiri, untuk semakan layout (butang GTA dilukis oleh game, bukan halaman mcui).
# Kedudukan lalai GTA dalam skrin maya 640 x 448: pusat x, pusat y, saiz (nama ikut data/TouchDefault*.cfg tanpa awalan). GTA pilih
# salah satu daripada empat susun atur ikut peranti (telefon / tablet) dan nisbah skrin (CTouchInterface::LoadDefaultConfigFile).
# Kiraan petak = CWidget::Update dan source/samp/core/touch_layout.h (butang tepi keluar dari takuk).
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
# mesin air, kedai, kasino (yang di tempat sama sekali sahaja: STORE_BUY = STORE_ACCEPT, blackjack = PLACE_BET / REMOVE_BET / CONTINUE)
SHOP = {
    "phone": {"MISSION_START": (31, 170, MEDIUM), "STORE_ACCEPT": (535, 405, LARGE), "STORE_CANCEL": (600, 405, LARGE), "GAMBLING_QUIT": (30, 175, SMALL),
              "PLACE_BET": (605, 335, MEDIUM), "REMOVE_BET": (550, 335, MEDIUM), "GAMBLING_CONTINUE": (605, 405, MEDIUM),
              "MINIGAME_CANCEL": (610, 273, SMALL), "BLACK_JACK_DOUBLE": (550, 405, MEDIUM)},
    "phone_3x2": {"MISSION_START": (32, 181, MEDIUM), "STORE_ACCEPT": (530, 415, LARGE), "STORE_CANCEL": (600, 415, LARGE),
                  "GAMBLING_QUIT": (30, 175, SMALL), "PLACE_BET": (605, 350, MEDIUM), "REMOVE_BET": (550, 350, MEDIUM),
                  "GAMBLING_CONTINUE": (605, 410, MEDIUM), "MINIGAME_CANCEL": (610, 295, SMALL), "BLACK_JACK_DOUBLE": (550, 410, MEDIUM)},
    "tablet": {"MISSION_START": (33, 170, MEDIUM), "STORE_ACCEPT": (565, 415, SMALL), "STORE_CANCEL": (605, 415, SMALL),
               "GAMBLING_QUIT": (30, 175, SMALL), "PLACE_BET": (605, 340, MEDIUM), "REMOVE_BET": (550, 340, MEDIUM),
               "GAMBLING_CONTINUE": (605, 410, MEDIUM), "MINIGAME_CANCEL": (610, 280, SMALL), "BLACK_JACK_DOUBLE": (550, 410, MEDIUM)},
    "tablet_4x3": {"MISSION_START": (32, 170, MEDIUM), "STORE_ACCEPT": (547, 415, MEDIUM), "STORE_CANCEL": (600, 415, MEDIUM),
                   "GAMBLING_QUIT": (30, 175, SMALL), "PLACE_BET": (605, 355, MEDIUM), "REMOVE_BET": (550, 355, MEDIUM),
                   "GAMBLING_CONTINUE": (605, 410, MEDIUM), "MINIGAME_CANCEL": (610, 305, SMALL), "BLACK_JACK_DOUBLE": (550, 410, MEDIUM)},
}
SETS = {"foot": ON_FOOT, "car": IN_CAR, "shop": SHOP}
EDGE_ROOM, SHIFT_LIMIT = 10.0, 60.0  # source/samp/core/touch_layout.h
BELOW_KEYS_OPENER = {"MISSION_START": 247, "GAMBLING_QUIT": 247}  # sama


# PC (tiada butang sentuh): radar dan HUD, pusat x, pusat y, separuh lebar, separuh tinggi, dari TouchDefaultPhoneWidescreen.cfg / Phone3x2.cfg
PC_HUD = {"radar": (50, 70, 45, 45), "weapon and money": (555, 70, 75, 45)}
PC_HUD_3x2 = {"radar": (50, 60, 45, 45), "weapon and money": (555, 62, 75, 45)}


def pc_boxes(width, height):
    """Lebih lebar dari 2:1: dikecilkan ke penjurunya (source/graphics/window_size.cpp mc_pc_fit_widget)."""
    k = width / 640
    small = min(1, 2 * height / width)
    return [(name, (x * small if x < 320 else 640 - (640 - x) * small) * k - w * k * small, y * height / 448 - h * k * small,
             (x * small if x < 320 else 640 - (640 - x) * small) * k + w * k * small, y * height / 448 + h * k * small)
            for name, (x, y, w, h) in (PC_HUD if width / height >= 1.5 else PC_HUD_3x2).items()]


def shift(width, left, right):
    """Sejauh mana butang tepi masuk ke dalam (unit GTA)."""
    return max(0.0, min(SHIFT_LIMIT, max(left, right) / width * 640 - EDGE_ROOM))


def boxes(width, height, tablet, left, right, buttons):
    """[(nama, kiri, atas, kanan, bawah)] dalam titik skrin."""
    aspect = width / height
    kind = ("tablet" if tablet else "phone") + ("" if aspect >= 1.5 else "_4x3" if tablet else "_3x2")
    small = 0.85 if aspect > 1.9 else 1.0
    moved = shift(width, left, right)
    out = []
    for name, (x, y, size) in SETS[buttons][kind].items():
        x += moved if x < 160 else -moved if x > 480 else 0
        y = BELOW_KEYS_OPENER.get(name, y)
        r = size * small * width / 640  # WIDGET_FLAG_PRESERVE_ASPECT: tinggi ikut skala lebar
        cx, cy = x * width / 640, y * height / 448
        out.append((name, cx - r, cy - r, cx + r, cy + r))
    return out
