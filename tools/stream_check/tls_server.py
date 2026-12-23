# Python 3, tools/stream_check/tls_server.py, Linux (openssl). Lagu https:// S19c.
# Pintu TLS di depan server HTTP biasa: setiap nama di bawah satu port, sambungan TLS dibuka dan bait dihantar terus ke
# server HTTP. TLS di sini OpenSSL (Python), lain dari Mbed TLS dalam client. Sijil + akar ujian dibuat setiap kali.
#
#   python3 -I tools/stream_check/tls_server.py <folder sijil> <port HTTP> [nama=port ...]
#
# Tanpa nama=port: semua nama, port sendiri. Baris "nama port" setiap satu, lepas tu "ready". Akar ujian: <folder>/ca.pem.
import os
import socket
import ssl
import subprocess
import sys
import threading

FOLDER = sys.argv[1]
TARGET = int(sys.argv[2])
WANTED = dict(a.split("=") for a in sys.argv[3:])

# nama: (sijil, versi TLS, cipher, cara)
V12, V13 = ssl.TLSVersion.TLSv1_2, ssl.TLSVersion.TLSv1_3
DOORS = {
    "tls13": ("good", V13, V13, None, ""),
    "tls12": ("good", V12, V12, None, ""),
    "chacha": ("good", V12, V12, "ECDHE-RSA-CHACHA20-POLY1305", ""),
    "cbc": ("good", V12, V12, "ECDHE-RSA-AES128-SHA", ""),
    "ecdsa": ("ecdsa", V12, V13, None, ""),
    "expired": ("expired", V12, V13, None, ""),
    "future": ("future", V12, V13, None, ""),
    "othername": ("othername", V12, V13, None, ""),
    "unknown": ("unknown", V12, V13, None, ""),
    "nochain": ("nochain", V12, V13, None, ""),     # sijil perantara tak dihantar
    "static": ("good", V12, V12, "AES128-GCM-SHA256", ""),  # tukar kunci RSA lama: client tak terima
    "cut": ("good", V12, V13, None, "cut"),         # ditutup selepas ClientHello
    "silent": ("good", V12, V13, None, "silent"),   # tak pernah jawab
    "rude": ("good", V12, V13, None, "rude"),       # tamat tanpa close_notify
}


def openssl(*args):
    r = subprocess.run(["openssl", *args], cwd=FOLDER, capture_output=True, text=True)
    if r.returncode:
        sys.exit("openssl " + " ".join(args) + "\n" + r.stderr)


def certificates():
    os.makedirs(FOLDER, exist_ok=True)
    with open(os.path.join(FOLDER, "ca.cnf"), "w") as f:
        f.write("""[ca]
default_ca = d
[d]
new_certs_dir = .
database = index.txt
rand_serial = yes
default_md = sha256
policy = p
unique_subject = no
copy_extensions = copy
[p]
commonName = supplied
[inter]
basicConstraints = critical,CA:TRUE
keyUsage = critical,keyCertSign
""")
    open(os.path.join(FOLDER, "index.txt"), "w").close()
    for name in ("ca", "stranger"):
        openssl("req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", name + ".key", "-out", name + ".pem", "-days", "30",
                "-subj", f"/CN=MALAYCITY test root {name}", "-addext", "keyUsage=critical,keyCertSign")

    def issue(name, subject, san, by, start, end, key="rsa:2048", extra=()):
        openssl("req", "-newkey", *key.split(), "-nodes", "-keyout", name + ".key", "-out", name + ".csr", "-subj", "/CN=" + subject,
                *(("-addext", "subjectAltName=" + san) if san else ()))
        openssl("ca", "-batch", "-config", "ca.cnf", "-cert", by + ".pem", "-keyfile", by + ".key", "-startdate", start, "-enddate", end,
                "-in", name + ".csr", "-out", name + ".pem", "-notext", *extra)

    old, now, soon, far = "20200101000000Z", "20250101000000Z", "20450101000000Z", "20490101000000Z"
    issue("inter", "MALAYCITY test intermediate", "", "ca", now, far, extra=("-extensions", "inter"))
    here = "DNS:localhost,IP:127.0.0.1"
    issue("good", "localhost", here, "inter", now, far)
    issue("ecdsa", "localhost", here, "inter", now, far, "ec -pkeyopt ec_paramgen_curve:P-256")
    issue("expired", "localhost", here, "inter", old, "20200201000000Z")
    issue("future", "localhost", here, "inter", soon, far)
    issue("othername", "radio.example", "DNS:radio.example", "inter", now, far)
    issue("unknown", "localhost", here, "stranger", now, far)
    issue("nochain", "localhost", here, "inter", now, far)
    inter = open(os.path.join(FOLDER, "inter.pem")).read()
    for name in ("good", "ecdsa", "expired", "future", "othername"):
        with open(os.path.join(FOLDER, name + ".pem"), "a") as f:
            f.write(inter)


def pump(source, target):
    try:
        while data := source.recv(16384):
            target.sendall(data)
    except OSError:
        pass


def serve(raw, context, how):
    if how == "silent":
        raw.recv(65536)
        while raw.recv(65536):
            pass
        return raw.close()
    if how == "cut":
        raw.recv(65536)
        return raw.close()
    try:
        door = context.wrap_socket(raw, server_side=True)
    except (ssl.SSLError, OSError) as e:
        print("refused by the client:", e, file=sys.stderr)
        return raw.close()
    inside = socket.create_connection(("127.0.0.1", TARGET))
    back = threading.Thread(target=pump, args=(door, inside), daemon=True)
    back.start()
    pump(inside, door)
    try:
        if how == "rude":
            door.shutdown(socket.SHUT_RDWR)  # TCP sahaja
        else:
            door.unwrap()
    except (ssl.SSLError, OSError, ValueError):
        pass
    for s in (door, inside):
        s.close()


def listen(name, port):
    cert, low, high, ciphers, how = DOORS[name]
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version, context.maximum_version = low, high
    if ciphers:
        context.set_ciphers(ciphers + ":@SECLEVEL=0")
    context.load_cert_chain(os.path.join(FOLDER, cert + ".pem"), os.path.join(FOLDER, cert + ".key"))
    s = socket.create_server(("127.0.0.1", port), backlog=64)
    print(name, s.getsockname()[1])

    def loop():
        while True:
            raw, _ = s.accept()
            threading.Thread(target=serve, args=(raw, context, how), daemon=True).start()
    threading.Thread(target=loop, daemon=True).start()


certificates()
for name, port in (WANTED or {n: 0 for n in DOORS}).items():
    listen(name, int(port))
print("ready", flush=True)
sys.stdin.read()  # hidup sampai pemanggil tutup stdin
