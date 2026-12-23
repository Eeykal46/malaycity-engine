# Python 3 (pustaka standard sahaja), tools/net_test/radio_server.py, Linux (CI samp_test.yml + phase_test.sh "%radio").
# S17b: server lagu + radio kecil untuk PlayAudioStreamForPlayer dalam urutan /s17 mc_test.pwn. Bunyi = nada ujian
# tools/stream_check/data (dijana sendiri). Setiap permintaan dicetak dengan kepala yang client hantar.
#
#   python3 tools/net_test/radio_server.py <port>
#
#   /radio      Shoutcast v1 ("ICY 200 OK", tanpa hujung, tajuk bertukar selepas 9 s), nada 440 Hz
#   /drop       Icecast; sambungan pertama diputuskan selepas ~5 s bunyi, yang kedua terus (client sambung semula sendiri)
#   /song.mp3   fail MP3 ~20 s dengan Content-Length, nada 660 Hz mono 22050 Hz
#   /list.pls   senarai main: entri pertama 404, entri kedua /moved
#   /moved      302 ke /song.ogg
#   /song.ogg   fail Ogg Vorbis 4 s, Transfer-Encoding chunked, nada 880 Hz, tag artis + tajuk
#   lain        404
import os
import socket
import sys
import threading
import time

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "stream_check", "data")
INTERVAL = 4096        # bait audio antara dua blok metadata ICY
BYTES_PER_SECOND = 8052  # tone440.mp3
visits = {}
lock = threading.Lock()


def load(name):
    with open(os.path.join(DATA, name), "rb") as f:
        return f.read()


def metadata(title, last):
    if title == last:
        return b"\0"
    text = f"StreamTitle='{title}';StreamUrl='';".encode()
    text += b"\0" * (-len(text) % 16)
    return bytes([len(text) // 16]) + text


def radio(c, head, titles, limit):
    """Radio ikut kelajuan main dengan letusan 3 s di awal; titles = [(saat, tajuk)]; berhenti selepas limit saat."""
    c.sendall(head.encode())
    song, start, sent, at, last = load("tone440.mp3"), time.monotonic(), 0, 0, None
    while time.monotonic() - start < limit:
        now = time.monotonic() - start
        if sent > (now + 3.0) * BYTES_PER_SECOND:
            time.sleep(0.02)
            continue
        block = b""
        while len(block) < INTERVAL:
            part = song[at:at + INTERVAL - len(block)]
            block += part
            at = (at + len(part)) % len(song)
        sent += len(block)
        title = [t for s, t in titles if s <= now][-1]
        c.sendall(block + metadata(title, last))
        last = title


def serve(c, port):
    head = b""
    while b"\r\n\r\n" not in head and len(head) < 8192:
        data = c.recv(1024)
        if not data:
            return
        head += data
    lines = head.decode("latin-1").split("\r\n")
    print(" | ".join(line for line in lines if line), flush=True)
    path = lines[0].split(" ")[1] if lines[0].count(" ") >= 2 else ""
    with lock:
        count = visits[path] = visits.get(path, 0) + 1
    if path == "/radio":
        radio(c, "ICY 200 OK\r\nicy-notice1:<BR>test<BR>\r\nicy-name:Tone FM\r\nicy-genre:Test\r\nicy-pub:0\r\nicy-br:64\r\n"
                 f"content-type:audio/mpeg\r\nicy-metaint:{INTERVAL}\r\n\r\n",
              [(0, "Tone Maker - Concert A"), (9, "Tone Maker - Long Wave")], 600)
    elif path == "/drop":
        radio(c, "HTTP/1.0 200 OK\r\nServer: Icecast 2.4.4\r\nContent-Type: audio/mpeg\r\nCache-Control: no-cache\r\n"
                 f"icy-name:Broken FM\r\nicy-metaint:{INTERVAL}\r\n\r\n",
              [(0, "Tone Maker - Take %d" % count)], 2 if count == 1 else 600)
    elif path == "/song.mp3":
        song = load("tone660.mp3") * 5
        c.sendall(b"HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: %d\r\nConnection: close\r\n\r\n"
                  % len(song) + song)
    elif path == "/song.ogg":
        song = load("tone880.ogg")
        c.sendall(b"HTTP/1.1 200 OK\r\nContent-Type: application/ogg\r\nTransfer-Encoding: chunked\r\n\r\n")
        for i in range(0, len(song), 1000):
            part = song[i:i + 1000]
            c.sendall(b"%x\r\n" % len(part) + part + b"\r\n")
        c.sendall(b"0\r\n\r\n")
    elif path == "/list.pls":
        text = (f"[playlist]\r\nNumberOfEntries=2\r\nFile1=http://127.0.0.1:{port}/missing.mp3\r\nTitle1=Gone\r\n"
                f"File2=http://127.0.0.1:{port}/moved\r\nLength2=-1\r\nVersion=2\r\n").encode()
        c.sendall(b"HTTP/1.1 200 OK\r\nContent-Type: audio/x-scpls\r\nContent-Length: %d\r\n\r\n" % len(text) + text)
    elif path == "/moved":
        c.sendall(b"HTTP/1.1 302 Found\r\nLocation: /song.ogg\r\nContent-Length: 0\r\n\r\n")
    else:
        c.sendall(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n")


def visit(c, port):
    try:
        serve(c, port)
        c.shutdown(socket.SHUT_WR)
        c.settimeout(2)
        while c.recv(1024):
            pass
    except OSError:
        pass  # client tutup dulu (stream dihentikan)
    finally:
        c.close()


def main(port):
    s = socket.socket()
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("127.0.0.1", port))
    s.listen(16)
    print(f"radio server on port {port}", flush=True)
    while True:
        c, _ = s.accept()
        threading.Thread(target=visit, args=(c, port), daemon=True).start()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: radio_server.py <port>")
    main(int(sys.argv[1]))
