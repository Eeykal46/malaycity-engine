# Python 3, tools/test_server/windows_check.py, Windows (CI test_server.yml): buka START.bat, tunggu server, tanya macam launcher (query SA-MP),
# semak voice + menu + bot, dan START.bat kedua menolak sebab port dipakai. Keluar 1 kalau ada yang gagal.
#   python windows_check.py <folder MALAYCITY_test_server>
import os, socket, struct, subprocess, sys, time

top = os.path.abspath(sys.argv[1])
bat = os.path.join(top, "START.bat")
out = open("start.log", "wb")
server = subprocess.Popen([bat], stdout=out, stderr=out, stdin=subprocess.DEVNULL, cwd=os.environ["TEMP"])
failed = 0


def text():
    return open("start.log", "rb").read().decode("cp1252", "replace")


def check(name, ok):
    global failed
    failed += not ok
    print("CHECK %-60s %s" % (name, "PASS" if ok else "FAIL"))


def query(kind):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(3)
    s.sendto(b"SAMP" + bytes([127, 0, 0, 1]) + struct.pack("<H", 7777) + kind, ("127.0.0.1", 7777))
    try:
        return s.recv(2048)[11:]
    except OSError:
        return b""


for _ in range(80):
    if "Legacy Network started" in text() or server.poll() is not None:
        break
    time.sleep(0.5)
info = query(b"i")
second = subprocess.run([bat, "check"], capture_output=True, stdin=subprocess.DEVNULL, timeout=60)
log = text()
print(log)
rule = subprocess.run(["netsh", "advfirewall", "firewall", "show", "rule", "name=MALAYCITY test server", "verbose"], capture_output=True, text=True).stdout
print(rule)
print("server info:", info)
address = [l for l in log.splitlines() if "PHONE ADDRESS" in l]
check("phone address is shown", bool(address) and ":7777" in address[0] and "ipconfig" not in address[0])
check("server listens on 7777", "Legacy Network started on port 7777" in log)
check("server answers like the launcher asks", b"MALAYCITY TEST" in info)
check("voice plugin loaded on its fixed port", "port 7778" in log and "[VOICE] ready, stream for everyone made" in log)
check("menu + bot", "[MENU] ready: 54 tests" in log and "could NOT" not in log)
check("plugin malaycity and the script of the CEF pages", "[malaycity] cef: on" in log and "[test] pages come from https://malaycity.com/ceftest/" in log)
check("key test", "[KEYS] ready" in log)
check("test gamemode", "MALAYCITY Engine test gamemode" in log)
check("a second START.bat says the port is used", second.returncode == 1 and b"already using port 7777" in second.stdout)
check("firewall: this program, UDP, same network only", top.lower() in rule.lower() and "UDP" in rule and "LocalSubnet" in rule)
check("server still runs", server.poll() is None)
subprocess.run(["taskkill", "/f", "/im", "omp-server.exe"], capture_output=True)
sys.exit(failed > 0)
