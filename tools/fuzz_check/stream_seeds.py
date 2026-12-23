#!/usr/bin/env python3
"""Python 3, tools/fuzz_check/stream_seeds.py. Input permulaan untuk stream_fuzz.cpp (S17): nada ujian
tools/stream_check/data dan jawapan HTTP yang betul (radio ICY, chunked, redirect, senarai main).

    stream_seeds.py <output folder>"""
import os
import struct
import sys

out = sys.argv[1]
data = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "stream_check", "data")
os.makedirs(out, exist_ok=True)


def save(name, content):
    with open(os.path.join(out, name), "wb") as f:
        f.write(content)


files = {n: open(os.path.join(data, n), "rb").read() for n in sorted(os.listdir(data))}
for name, d in files.items():
    save("raw_" + name, b"\0\0" + d[:12000])
    save("cut_" + name, b"\1\x21" + d[:7000])
mp3, ogg = files["tone440.mp3"][:9000], files["tone550.ogg"]
wav = b"RIFF\0\0\0\0WAVE" + b"LIST" + struct.pack("<I", 4) + b"abcd" + b"fmt " + struct.pack(
    "<IHHIIHH", 16, 1, 2, 22050, 88200, 4, 16) + b"data" + struct.pack("<I", 400) + bytes(range(200)) * 2
save("raw_wav", b"\0\0" + wav)
save("raw_id3", b"\0\0ID3\4\0\0\0\0\2\0" + b"x" * 256 + mp3[:4000])
save("chain_ogg", b"\0\0" + ogg + files["tone880.ogg"])
NEXT = b"\xff\xfe\xfd"
icy = b"".join(mp3[i:i + 1024] + (b"\3StreamTitle='A - B';StreamUrl='';" + b"\0" * 15 if i == 1024 else b"\0")
               for i in range(0, 8192, 1024))
save("http_icy", b"\2\0ICY 200 OK\r\nicy-name:Tone FM\r\nicy-metaint:1024\r\nContent-Type: audio/mpeg\r\n\r\n" + icy)
save("http_plain", b"\2\0HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n" % len(mp3) + mp3)
save("http_chunked", b"\2\0HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n800;a=b\r\n" + ogg[:2048] + b"\r\n%x\r\n" %
     (len(ogg) - 2048) + ogg[2048:] + b"\r\n0\r\n\r\n")
save("http_redirect", b"\2\0HTTP/1.1 302 Found\r\nLocation: /a b?c\r\n\r\n" + NEXT +
     b"HTTP/1.0 200 OK\r\nContent-Type: audio/wav\r\n\r\n" + wav)
save("http_pls", b"\2\0HTTP/1.0 200 OK\r\nContent-Type: audio/x-scpls\r\n\r\n[playlist]\nFile1=http://a.b:8000/x\nFile2=y z\n" +
     NEXT + b"HTTP/1.1 206 OK\r\nContent-Length: 500\r\n\r\n" + mp3[:500])
save("http_m3u", b"\2\0HTTP/1.0 200 OK\r\nContent-Type: audio/x-mpegurl\r\n\r\n#EXTM3U\n#EXTINF:1,x\n//a.b/x\n" + NEXT +
     b"HTTP/1.0 200 OK\r\n\r\n" + mp3)
save("http_100", b"\2\0HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 404 No\r\n\r\n")
print(len(os.listdir(out)), "seeds in", out)
