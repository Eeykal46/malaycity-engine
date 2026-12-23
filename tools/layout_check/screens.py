# Python 3, tools/layout_check/screens.py. Saiz skrin landskap yang UI mesti muat (arahan user 23 Dis 2026: ikut skrin masing-masing).
# (nama, lebar, tinggi dalam titik / dp / piksel CSS, tepi selamat kiri, kanan, atas, bawah). iPhone: nilai Apple (landskap); yang
# ada simulator disahkan oleh tools/ios_screen_check. PC: lapisan PC zum halaman, jadi halaman nampak tinggi 480 (page_height).
PHONES = [
    ("iPhone SE 1", 568, 320, 0, 0, 0, 0),
    ("iPhone 8 / SE 3", 667, 375, 0, 0, 0, 0),
    ("iPhone 8 Plus", 736, 414, 0, 0, 0, 0),
    ("iPhone 13 mini", 812, 375, 50, 50, 0, 21),
    ("iPhone X / 11 Pro", 812, 375, 44, 44, 0, 21),
    ("iPhone 13 / 14 / 16e", 844, 390, 47, 47, 0, 21),
    ("iPhone 15 / 16", 852, 393, 59, 59, 0, 21),
    ("iPhone 17 Pro", 874, 402, 62, 62, 0, 21),
    ("iPhone XR / 11", 896, 414, 48, 48, 0, 21),
    ("iPhone Air", 912, 420, 68, 68, 0, 20),
    ("iPhone 14 Plus", 926, 428, 47, 47, 0, 21),
    ("iPhone 15 Pro Max", 932, 430, 59, 59, 0, 21),
    ("iPhone 17 Pro Max", 956, 440, 62, 62, 0, 21),
    ("Android 480x800", 533, 320, 0, 0, 0, 0),
    ("Android 16:9", 640, 360, 0, 0, 0, 0),
    ("Android 18:9", 720, 360, 24, 0, 0, 0),
    ("Android 20:9", 800, 360, 32, 0, 0, 0),
    ("Android 21:9", 840, 360, 0, 0, 0, 0),
    ("Android Pixel", 915, 412, 48, 0, 0, 0),
    ("Android Xiaomi", 873, 393, 36, 0, 0, 0),
]
LARGE = [
    ("Android fold open", 841, 673, 0, 0, 0, 0),
    ("Android tablet 16:10", 1280, 800, 0, 0, 0, 24),
    ("iPad mini", 1133, 744, 0, 0, 24, 20),
    ("iPad 4:3", 1024, 768, 0, 0, 20, 0),
    ("iPad Pro 13", 1376, 1032, 0, 0, 24, 20),
    ("PC 4:3 1024x768", 1024, 768, 0, 0, 0, 0),
    ("PC 5:4 1280x1024", 1280, 1024, 0, 0, 0, 0),
    ("PC 16:9 1366x768", 1366, 768, 0, 0, 0, 0),
    ("PC 16:9 1920x1080", 1920, 1080, 0, 0, 0, 0),
    ("PC 21:9 3440x1440", 3440, 1440, 0, 0, 0, 0),
    ("PC 4K", 3840, 2160, 0, 0, 0, 0),
]
