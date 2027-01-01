#!/usr/bin/env python3
"""Python 3 (pustaka standard), tools/pc/ears.py: mendengar malaycity.exe di mesin Windows tanpa kad bunyi.

Pemacu ujian SDL sendiri (SDL_AUDIODRIVER=disk) menulis apa yang keluar dari pembesar suara ke satu fail: 44100 Hz, dua saluran, 16 bit
(platform/shared/openal). SDL membuka fail tu tanpa berkongsi, jadi fail biasa tak boleh dibaca selagi game hidup. Di sini "fail" tu ialah paip
bernama: satu thread membacanya dan menyimpannya dalam fail sendiri.
"""
import array
import ctypes
import math
import pathlib
import threading


def as_sdl(path, data):
    """Tulis macam pemacu "disk" SDL membuka dan menulis failnya (SDL_rwops.c, windows_file_open mod "wb")."""
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.CreateFileW.restype = ctypes.c_void_p
    kernel.CreateFileW.argtypes = [ctypes.c_wchar_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p]
    handle = kernel.CreateFileW(path, 0x40000000, 0, None, 2, 0x80, None)  # GENERIC_WRITE, tanpa berkongsi, CREATE_ALWAYS
    if handle in (None, ctypes.c_void_p(-1).value):
        raise ctypes.WinError(ctypes.get_last_error())
    done = ctypes.c_uint32()
    good = kernel.WriteFile(ctypes.c_void_p(handle), data, len(data), ctypes.byref(done), None)
    kernel.FlushFileBuffers(ctypes.c_void_p(handle))
    kernel.CloseHandle(ctypes.c_void_p(handle))
    return bool(good) and done.value == len(data)


class Ears:
    RATE = 44100

    def __init__(self, file, microphone=None):
        self.file, self.microphone, self.size = pathlib.Path(file), microphone, 0
        self.pipe = r"\\.\pipe\malaycity_" + self.file.stem
        self.kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        self.kernel.CreateNamedPipeW.restype = ctypes.c_void_p
        # dibaca sahaja, bait demi bait, satu pemain; 1 MB = 6 saat kalau thread kita lambat
        handle = self.kernel.CreateNamedPipeW(self.pipe, 1, 0, 1, 0, 1 << 20, 0, None)
        if handle in (None, ctypes.c_void_p(-1).value):
            raise ctypes.WinError(ctypes.get_last_error())
        self.handle, self.out = ctypes.c_void_p(handle), open(self.file, "wb", buffering=0)
        threading.Thread(target=self.listen, daemon=True).start()

    def listen(self):
        block, got = ctypes.create_string_buffer(1 << 16), ctypes.c_uint32()
        while True:
            self.kernel.ConnectNamedPipe(self.handle, None)  # menunggu game membuka pembesar suaranya
            while self.kernel.ReadFile(self.handle, block, len(block), ctypes.byref(got), None) and got.value:
                self.out.write(ctypes.string_at(block, got.value))
                self.size += got.value
            self.kernel.DisconnectNamedPipe(self.handle)  # ditutup; game boleh membukanya lagi

    def env(self):
        came = {"SDL_DISKAUDIOFILEIN": str(self.microphone)} if self.microphone else {}
        return {"SDL_AUDIODRIVER": "disk", "SDL_DISKAUDIOFILE": self.pipe, **came}

    def now(self):
        """Tempat dalam bunyi setakat ni (sampel)."""
        return self.size // 4

    def samples(self, start, end):
        with open(self.file, "rb") as f:
            f.seek(max(0, start) * 4)
            data = array.array("h", f.read(max(0, end - max(0, start)) * 4))
        return data[0::2], data[1::2]

    def tone(self, frequency, seconds=0.5, start=None, end=None):
        """Kuat satu nada, peratus kuat penuh: (kiri, kanan). Lalai: bunyi yang terakhir."""
        end = self.now() if end is None else end
        start = end - round(seconds * self.RATE) if start is None else start
        out = []
        for side in self.samples(start, end):
            n = len(side)
            if n < 1000:
                return 0.0, 0.0
            step, turn, a, b = 2 * math.pi * frequency / self.RATE, 2 * math.pi / n, 0.0, 0.0
            for i, v in enumerate(side):
                w = v * (1 - math.cos(turn * i))  # tingkap Hann: bunyi lain tak bocor ke frekuensi ni
                a += w * math.cos(step * i)
                b += w * math.sin(step * i)
            out.append(math.hypot(a, b) * 2 / n / 327.68)
        return tuple(out)

    def level(self, seconds=2.0):
        """Kuat semua bunyi (RMS), peratus kuat penuh."""
        sides = self.samples(self.now() - round(seconds * self.RATE), self.now())
        return max(math.sqrt(sum(v * v for v in s) / len(s)) if len(s) else 0.0 for s in sides) / 327.68
